/*
 * daas © 2019–2026 Sebyone Srl
 *
 * File: drv_ble.cpp — daasiot-android, android-drivers-sdk
 *
 * BLE transport driver on blew (see drv_ble.hpp). The last line, DAAS_DRIVER(ble, ...), defines
 * daas_static_driver_ble(): the entry of the `ble` slot of _LINK_BLE, which libdaas looks up at run time before the
 * `ble5t` slot. Linked with the node, it takes the place of the "not linked" answer of libdaas_nodrivers.
 *
 * Compared with the driver of libdaas 0.24.4 it needs no internal header of libdaas:
 *   - the SID searched by a discovery beacon is read from the beacon itself (layout below), not by decoding a DME;
 *   - the local SID published by blew is set by the application (daas_ble_set_local_sid()), not read from agent_t.
 *
 * Contributors:
 *   Lorenzo Grillo <l.grillo@sebyone.it>
 *   Matteo Pagano <m.pagano@sebyone.com>
 *
 * This Source Code Form is subject to the terms of the Mozilla Public License, v. 2.0.
 * If a copy of the MPL was not distributed with this file, You can obtain one at https://mozilla.org/MPL/2.0/.
 * Copyright holder: Sebyone Srl (sebyone.it). Third-party licenses: THIRD-PARTY-NOTICES.md.
 *
 * Changes:
 *   2026-11-01  Lorenzo Grillo  libdaas 0.24.4 (source/drivers/implementation/ble/drv_ble.cpp of daas-api)
 *   2026-11-12  Lorenzo Grillo  esp32-drivers_sdk: DAAS_DRIVER(ble) entry, contract headers of the package only,
 *                               uri_ble_t parsed once (urn), beacon SID read from the beacon, local SID from the application
 *   2026-11-14  Lorenzo Grillo   daasiot-macos: macos-drivers_sdk, blew on CoreBluetooth
 *   2026-11-23  Lorenzo Grillo   daasiot-android: android-drivers_sdk, blew on the Android BLE stack
 *   2026-11-23  Lorenzo Grillo   1.0.1: scan and open timeouts of blew from android_drivers_sdk.hpp (scan 3 s)
 *   2026-11-23  Lorenzo Grillo   1.1.0: open_sub reuses an open link with the node; ping and link timeouts of blew
 *   2026-11-24  l.grillo@sebyone.it  android-drivers-sdk (conventions): blew precompiled by the DaaS Build Console
 *   2026-11-25  l.grillo@sebyone.it  2.0.0: blew 2.0, one link per node shared by the subs of that node; a parked
 *                                     link (no connection) is still open for the overlay
 */
#include <chrono>
#include "ble_config.hpp"

#include <atomic>
#include <cctype>
#include <string.h>

#include "local_ble.hpp"

// ---- uri ----------------------------------------------------------------------------------------------------------

uri_ble_t::uri_ble_t(const char* suri) {
    node_id[0] = '\0';
    if (suri == nullptr) return;
    for (int i = 0; i < BLE_NODE_ID_LEN; i++) {
        const char c = suri[i];
        if (!isxdigit((unsigned char)c)) return;   // too short or not hexadecimal: created stays false
        node_id[i] = (char)tolower((unsigned char)c);
    }
    node_id[BLE_NODE_ID_LEN] = '\0';
    created = true;
}

// ---- local SID ----------------------------------------------------------------------------------------------------

static std::atomic<uint64_t> s_local_sid{0};
static std::atomic<bool>     s_local_sid_set{false};

extern "C" void daas_ble_set_local_sid(uint64_t sid) {
    s_local_sid = sid;
    s_local_sid_set = true;
}

#if USE_BLE

#include "drv_ble.hpp"
#include "ble_version.hpp"

#define DAAS_LOG_DEFAULT_CAT DAAS_CAT_DRV
#include "helpers/logger.hpp"
#include "drivers/type/driver_entry.hpp"

// Discovery beacon of the daas protocol (6.x), little endian: typeset u16, origin DIN u64, searched SID u64, ...
// Only the SID is read here, to let blew connect only to the nodes of that SID.
static constexpr size_t BEACON_SID_OFFSET = 2 + 8;

static uint64_t le_u64(const uint8_t* p) {
    uint64_t v = 0;
    for (int i = 7; i >= 0; i--) v = (v << 8) | p[i];
    return v;
}

// SIDs may come as the user part (e.g. 100) or in the full form (user part << USER_PART_SHIFT): compare user parts.
static uint64_t sid_user_part(uint64_t sid) {
    return (sid >> USER_PART_SHIFT) != 0 ? (sid >> USER_PART_SHIFT) : sid;
}

/* Node id of a peer: from its uri class, parsed when the uri_t was made. */
static std::string node_id_of(const uri_t* u) {
    const uri_ble_t* b = u ? static_cast<const uri_ble_t*>(u->urn) : nullptr;
    if (b != nullptr && b->created) return std::string(b->node_id);
    return std::string();
}

#include <blew/Logging.h>

#ifndef DAAS_BLE_SUB_RELEASE_GRACE_MS
#define DAAS_BLE_SUB_RELEASE_GRACE_MS 3000   // a closed sub waits this long for close_sub() of the overlay
#endif
#ifndef DAAS_BLE_BEACON_QUEUE
#define DAAS_BLE_BEACON_QUEUE 4              // discovery beacons kept for the overlay (as datagram_mux_t)
#endif
#ifndef DAAS_BLE_IDLE_LINK_MS
#define DAAS_BLE_IDLE_LINK_MS 8000           // a link no stream uses for this long is closed
#endif
#ifndef DAAS_BLE_BEACON_MAX_AGE_MS
#define DAAS_BLE_BEACON_MAX_AGE_MS 2000      // a beacon older than this is not given to the overlay
#endif

/* Streams. The overlay reads a sub like a TCP connection: every open_sub() is a connection of its own, which the
   node sees as a new incoming one (auth packet first). blew keeps one link per pair of nodes, so the subs with a
   node are streams on that link, told apart by two bytes in front of every message (the scheme of
   drivers/datagram_mux.hpp of libdaas, plus the close):
       flags   FLAG_OPENED_BY_SENDER  the stream was opened by the sender of the message (open_sub())
               FLAG_OPEN              first message of the stream: the receiver creates its sub (incoming)
               FLAG_CLOSE             the sender closed the stream (close_sub()): no payload
       conn    id of the stream, chosen by its opener
   The link is blew's business (connection, parking, slots, a node that restarts): the driver never closes it for a
   stream. A link that closes (the node restarted, timeout) closes its streams. */
static constexpr uint8_t FLAG_OPENED_BY_SENDER = 0x01;
static constexpr uint8_t FLAG_CLOSE            = 0x02;
static constexpr uint8_t FLAG_OPEN             = 0x04;
static constexpr size_t  STREAM_HEADER         = 2;

drv_ble_t::drv_ble_t(idriver_event_t* event_incoming_connection_, int idriver_) {
    event_incoming_connection = event_incoming_connection_;
    _idriver    = idriver_;
    _state      = _UNDEFINED;
    enabled_uri = nullptr;
    _conn_seed  = static_cast<uint8_t>(std::chrono::steady_clock::now().time_since_epoch().count());
}

drv_ble_t::~drv_ble_t() {
    disable();
    _node.stop();
}

bool drv_ble_t::init(uri_t* l_uri) {
    if (!l_uri) return false;

    blew::link::Config cfg;
    cfg.node_id    = node_id_of(l_uri);
    cfg.name       = "daas_node";
    cfg.max_links  = _MAX_BT_LINKS;
    cfg.sid_source = [] { return (uint64_t)s_local_sid; };
    // Timings of blew: a dead link is freed after DAAS_BLE_LINK_TIMEOUT_MS, a scan blocks for
    // DAAS_BLE_SCAN_TIMEOUT_MS at most.
    cfg.scan_timeout  = std::chrono::milliseconds(DAAS_BLE_SCAN_TIMEOUT_MS);
    cfg.open_timeout  = std::chrono::milliseconds(DAAS_BLE_OPEN_TIMEOUT_MS);
    cfg.ping_interval = std::chrono::milliseconds(DAAS_BLE_PING_INTERVAL_MS);
    cfg.link_timeout  = std::chrono::milliseconds(DAAS_BLE_LINK_TIMEOUT_MS);

#if defined(ESP_PLATFORM) || defined(ESP32_BUILD)
    /* The log of blew (links, connections, slots) with the log of the driver: on the ESP32 it has no other way out. */
    blew::Logging::set_level(blew::Logging::Info);
    blew::Logging::set_callback([](blew::Logging::Level level, const std::string& module, const std::string& message) {
        if (level <= blew::Logging::Warn) LOGW("[%s] %s", module.c_str(), message.c_str());
        else LOGI("[%s] %s", module.c_str(), message.c_str());
    });
#endif

    _node = blew::link::Node::create(cfg);
    if (!_node.initialized()) {
        LOGE("[BLE] Invalid node id '%s' (8 hex digits expected)", l_uri->uri);
        return false;
    }

    /* A node linked to us (or came back after a restart, on a new link): its streams arrive as messages. */
    _node.set_on_accept([this](blew::link::Link link) {
        attach(link);
        LOGI("[BLE] Link with %s", link.remote_node().c_str());
    });

    /* A discovery beacon: queued until the overlay reads it. The node that sent it is answered with a stream on
       its link (open_sub()). One beacon per node, its latest: a node repeats its beacon until it is in a network,
       and the overlay may be busy for seconds (an open_sub() that scans); an old beacon read after the node
       joined looks like the node starting again, and the overlay drops the node it has just let in. */
    _node.set_on_discovery([this](const blew::Bytes& beacon, blew::link::Link link) {
        attach(link);
        std::lock_guard<std::mutex> lock(_mtx);
        for (auto it = _beacons.begin(); it != _beacons.end();)
            it = it->link == link ? _beacons.erase(it) : it + 1;
        if (_beacons.size() >= DAAS_BLE_BEACON_QUEUE) _beacons.pop_front();
        _beacons.push_back(beacon_t{beacon, link, std::chrono::steady_clock::now()});
        LOGI("[BLE] Discovery beacon from %s, %u bytes", link.remote_node().c_str(), (unsigned)beacon.size());
    });

    enabled_uri = l_uri;
    _state = _READY;
    LOGI("[BLE] Driver initialized, node %s", cfg.node_id.c_str());
    return true;
}

bool drv_ble_t::enable() {
    if (_state != _READY) return false;
    blew::Status s = _node.start();
    if (s != blew::Status::Ok) {
        LOGE("[BLE] Cannot start: %s", blew::to_string(s));
        return false;
    }
    _state = _ACTIVE;
    LOGI("[BLE] Driver enabled");
    return true;
}

void drv_ble_t::disable() {
    for (int i = 0; i < _MAX_BT_CONNECTIONS; i++) close_sub(i);
    if (_state == _ACTIVE) _node.stop();
    if (_state != _UNDEFINED) _state = _READY;
    std::lock_guard<std::mutex> lock(_mtx);
    _beacons.clear();
    _closes.clear();
    _discovery_link = blew::link::Link();
}

bool drv_ble_t::is_opened() {
    std::lock_guard<std::mutex> lock(_mtx);
    for (auto& s : _subs)
        if (s.in_use) return true;
    return false;
}

size_t drv_ble_t::available_locked(const sub_connection_t& s) {
    size_t total = 0;
    for (auto& m : s.rx) total += m.size();
    return total - s.rx_offset;
}

bool drv_ble_t::closed_locked(const sub_connection_t& s) {
    return s.remote_closed || !s.link.is_open();
}

/* The messages of the link go to on_link_message(). Asked again for a link already attached: the same. */
void drv_ble_t::attach(const blew::link::Link& link) {
    blew::link::Link l = link;
    l.set_on_message([this, link](const blew::Bytes& msg) { on_link_message(link, msg); });
}

int drv_ble_t::find_sub_locked(const blew::link::Link& link, bool opened_locally, uint8_t conn) {
    for (int i = 0; i < _MAX_BT_CONNECTIONS; i++) {
        const sub_connection_t& s = _subs[i];
        if (s.in_use && !s.remote_closed && s.opened_locally == opened_locally && s.conn == conn && s.link == link) return i;
    }
    return -1;
}

int drv_ble_t::allocate_sub_locked(const blew::link::Link& link, bool opened_locally, uint8_t conn) {
    /* In rotation: a sub index just freed is not handed out again at once. The overlay notices a closed sub on its
       own schedule; given at once to the next stream, it would read that stream's auth packet as frames of the old
       channel (alignment lost) and refuse it. */
    int isub = -1;
    for (int k = 0; k < _MAX_BT_CONNECTIONS && isub < 0; k++) {
        const int i = (_next_sub + k) % _MAX_BT_CONNECTIONS;
        if (!_subs[i].in_use) isub = i;
    }
    if (isub < 0) return -1;
    _next_sub = (isub + 1) % _MAX_BT_CONNECTIONS;
    sub_connection_t& s = _subs[isub];
    s.link           = link;
    s.rx.clear();
    s.rx_offset      = 0;
    s.in_use         = true;
    s.opened_locally = opened_locally;
    s.conn           = conn;
    s.opened_sent    = false;
    s.pending        = false;
    s.remote_closed  = false;
    s.closed_at      = std::chrono::steady_clock::time_point{};
    return isub;
}

void drv_ble_t::release_sub(int isub) {
    std::lock_guard<std::mutex> lock(_mtx);
    sub_connection_t& s = _subs[isub];
    s.link           = blew::link::Link();
    s.rx.clear();
    s.rx_offset      = 0;
    s.in_use         = false;
    s.opened_locally = false;
    s.conn           = 0;
    s.opened_sent    = false;
    s.pending        = false;
    s.remote_closed  = false;
}

/* A message of a link (blew's dispatcher thread): to the sub of its stream. Never sends from here: what is owed to
   the node (the close of a stream we do not have) goes out from run(), on the thread of the overlay. */
void drv_ble_t::on_link_message(const blew::link::Link& link, const blew::Bytes& msg) {
    if (msg.size() < STREAM_HEADER) return;
    const uint8_t flags  = msg[0];
    const uint8_t conn   = msg[1];
    const bool    theirs = (flags & FLAG_OPENED_BY_SENDER) != 0;   // a stream the node opened

    std::lock_guard<std::mutex> lock(_mtx);
    int  i      = find_sub_locked(link, !theirs, conn);
    bool refuse = false;
    if (theirs && (flags & FLAG_OPEN) && !(flags & FLAG_CLOSE)) {
        if (i >= 0) _subs[i].remote_closed = true;   // the node opened that id again: the old stream is over
        i = allocate_sub_locked(link, false, conn);
        if (i < 0) {
            LOGE("[BLE] No free sub for a stream of %s", link.remote_node().c_str());
            refuse = true;
        } else {
            _subs[i].pending = true;   // reported by run(), with its first bytes (the auth packet) already in
        }
    }
    if (i < 0) {
        refuse = refuse || !(flags & FLAG_CLOSE);    // a stream we do not have: the node is told it is closed
    } else if (flags & FLAG_CLOSE) {
        _subs[i].remote_closed = true;
    } else if (msg.size() > STREAM_HEADER) {
        _subs[i].rx.emplace_back(msg.begin() + STREAM_HEADER, msg.end());
    }
    if (refuse && _closes.size() < 16) {
        const uint8_t back = static_cast<uint8_t>((theirs ? 0 : FLAG_OPENED_BY_SENDER) | FLAG_CLOSE);
        _closes.push_back(owed_close_t{link, back, conn});
    }
}

int drv_ble_t::open_sub(const uri_t* r_uri, int& i_sub) {
    if (_state != _ACTIVE || !r_uri) return -1;
    const std::string peer = node_id_of(r_uri);
    if (peer.empty()) {
        LOGE("[BLE] Invalid remote uri '%s' (8 hex digits expected)", r_uri->uri);
        return -1;
    }

    /* The link with that node: the one it has already (whoever opened it, connected or parked), or a new one. */
    auto opened = _node.open(peer);
    if (!opened.ok()) {
        LOGI("[BLE] Impossible to open with %s: %s", r_uri->uri, blew::to_string(opened.status()));
        return -1;
    }
    attach(opened.value());

    uint8_t conn = 0;
    {
        std::lock_guard<std::mutex> lock(_mtx);
        if (_discovery_link == opened.value()) _discovery_link = blew::link::Link();   // it serves a stream now
        do {
            conn = ++_conn_seed;
        } while (conn == 0 || find_sub_locked(opened.value(), true, conn) >= 0);
        i_sub = allocate_sub_locked(opened.value(), true, conn);
    }
    if (i_sub < 0) {
        LOGE("[BLE] No free sub slots available");
        return -1;
    }
    LOGI("[BLE] Opened %s on sub %d (stream %u)", r_uri->uri, i_sub, (unsigned)conn);
    return 0;
}

void drv_ble_t::close_sub(int i_sub) {
    if (i_sub < 0 || i_sub >= _MAX_BT_CONNECTIONS) return;
    blew::link::Link link;
    uint8_t flags = 0, conn = 0;
    bool tell = false;
    {
        std::lock_guard<std::mutex> lock(_mtx);
        const sub_connection_t& s = _subs[i_sub];
        if (!s.in_use) return;
        link  = s.link;
        conn  = s.conn;
        flags = static_cast<uint8_t>((s.opened_locally ? FLAG_OPENED_BY_SENDER : 0) | FLAG_CLOSE);
        // The node knows the stream if it opened it, or if our first message went out.
        tell  = !closed_locally_unknown(s) && !closed_locked(s);
    }
    release_sub(i_sub);
    /* Only the stream: the link stays, for the other streams with the node and for the next ones. */
    if (tell) link.send(blew::Bytes{flags, conn});
}

int drv_ble_t::read(int i_sub, unsigned char* buff, int max_size) {
    if (i_sub < 0 || i_sub >= _MAX_BT_CONNECTIONS || max_size <= 0) return 0;
    std::lock_guard<std::mutex> lock(_mtx);
    sub_connection_t& s = _subs[i_sub];
    if (!s.in_use) return 0;

    /* The sub is a byte stream: a read may span several blew messages. */
    size_t done = 0;
    while (done < (size_t)max_size && !s.rx.empty()) {
        const blew::Bytes& msg = s.rx.front();
        size_t n = msg.size() - s.rx_offset;
        if (n > (size_t)max_size - done) n = (size_t)max_size - done;
        memcpy(buff + done, msg.data() + s.rx_offset, n);
        done        += n;
        s.rx_offset += n;
        if (s.rx_offset >= msg.size()) {
            s.rx.pop_front();
            s.rx_offset = 0;
        }
    }
    return (int)done;
}

int drv_ble_t::write(int i_sub, const unsigned char* buff, int size) {
    if (i_sub < 0 || i_sub >= _MAX_BT_CONNECTIONS || size < 0) return -1;
    blew::link::Link link;
    uint8_t flags = 0, conn = 0;
    {
        std::lock_guard<std::mutex> lock(_mtx);
        const sub_connection_t& s = _subs[i_sub];
        if (!s.in_use || s.remote_closed) return -1;
        link  = s.link;
        conn  = s.conn;
        flags = static_cast<uint8_t>(s.opened_locally ? FLAG_OPENED_BY_SENDER : 0);
        if (s.opened_locally && !s.opened_sent) flags |= FLAG_OPEN;
    }
    blew::Bytes msg;
    msg.reserve(STREAM_HEADER + (size_t)size);
    msg.push_back(flags);
    msg.push_back(conn);
    msg.insert(msg.end(), buff, buff + size);
    blew::Status st = link.send(msg);
    if (st != blew::Status::Ok) {
        LOGE("[BLE] Write on sub %d failed: %s", i_sub, blew::to_string(st));
        return -1;
    }
    if (flags & FLAG_OPEN) {
        std::lock_guard<std::mutex> lock(_mtx);
        sub_connection_t& s = _subs[i_sub];
        if (s.in_use && s.opened_locally && s.conn == conn && s.link == link) s.opened_sent = true;
    }
    return size;
}

/* Discards size bytes of the sub's stream (the rest of a DME the protocol gave up on). */
bool drv_ble_t::flush(int i_sub, int size) {
    if (i_sub < 0 || i_sub >= _MAX_BT_CONNECTIONS || size < 0) return false;
    std::lock_guard<std::mutex> lock(_mtx);
    sub_connection_t& s = _subs[i_sub];
    if (!s.in_use) return false;

    size_t left = (size_t)size;
    while (left > 0 && !s.rx.empty()) {
        const size_t in_front = s.rx.front().size() - s.rx_offset;
        if (left >= in_front) {
            left -= in_front;
            s.rx.pop_front();
            s.rx_offset = 0;
        } else {
            s.rx_offset += left;
            left = 0;
        }
    }
    return true;
}

int drv_ble_t::rx_data_ready(int i_sub) {
    if (i_sub < 0 || i_sub >= _MAX_BT_CONNECTIONS) return -1;
    std::lock_guard<std::mutex> lock(_mtx);
    const sub_connection_t& s = _subs[i_sub];
    if (!s.in_use) return -1;
    return (int)available_locked(s);
}

void drv_ble_t::run() {
    /* The closes owed to the nodes (streams we do not have). */
    std::deque<owed_close_t> closes;
    {
        std::lock_guard<std::mutex> lock(_mtx);
        closes.swap(_closes);
    }
    for (auto& c : closes)
        if (c.link.is_open()) c.link.send(blew::Bytes{c.flags, c.conn});

    /* Report the streams the nodes opened: on the core thread, without the lock, since incoming_request() reads the
       auth packet through rx_data_ready()/read(). A refused one is closed. */
    for (int i = 0; i < _MAX_BT_CONNECTIONS; i++) {
        bool report;
        {
            std::lock_guard<std::mutex> lock(_mtx);
            report = _subs[i].in_use && _subs[i].pending && !_subs[i].rx.empty();
            if (report) _subs[i].pending = false;
        }
        if (report && event_incoming_connection && event_incoming_connection->incoming_request(_idriver, i) < 0) {
            LOGW("[BLE] Connection on sub %d refused by the overlay", i);
            close_sub(i);
        }
    }

    /* Closed streams (closed by the node, or their link closed), once the overlay has read what they received. */
    for (int i = 0; i < _MAX_BT_CONNECTIONS; i++) {
        bool closed = false;
        {
            std::lock_guard<std::mutex> lock(_mtx);
            sub_connection_t& s = _subs[i];
            if (s.in_use && closed_locked(s) && s.rx.empty()) {
                /* Kept for the overlay, which closes it (close_sub) once check_sub_closed_connection() tells it;
                   released here only if it has not within DAAS_BLE_SUB_RELEASE_GRACE_MS. */
                const auto now = std::chrono::steady_clock::now();
                if (s.closed_at == std::chrono::steady_clock::time_point{}) s.closed_at = now;
                closed = now - s.closed_at > std::chrono::milliseconds(DAAS_BLE_SUB_RELEASE_GRACE_MS);
            }
        }
        if (closed) {
            LOGW("[BLE] Sub %d closed and not released by the overlay: released", i);
            release_sub(i);
        }
    }

    /* Links no stream uses (a discovery nobody answered, a node whose channels were closed): closed after
       DAAS_BLE_IDLE_LINK_MS. The connections of the radio are few (3 on an ESP32): kept by idle links, the node
       stops advertising and nobody can reach it, the main included. */
    const auto now = std::chrono::steady_clock::now();
    if (now - _idle_checked < std::chrono::milliseconds(1000)) return;
    _idle_checked = now;
    std::vector<blew::link::Link> idle;
    {
        std::vector<blew::link::Link> links = _node.links();
        std::lock_guard<std::mutex> lock(_mtx);
        std::map<std::string, std::chrono::steady_clock::time_point> since;
        for (auto& l : links) {
            if (!l.is_open()) continue;
            bool used = false;
            for (auto& s : _subs) used = used || (s.in_use && s.link == l);
            for (auto& b : _beacons) used = used || b.link == l;   // its beacon waits for the overlay
            if (used) continue;
            const std::string node = l.remote_node();
            auto it = _idle_since.find(node);
            const auto first = it == _idle_since.end() ? now : it->second;
            if (now - first > std::chrono::milliseconds(DAAS_BLE_IDLE_LINK_MS)) idle.push_back(l);
            else since[node] = first;
        }
        _idle_since.swap(since);
    }
    for (auto& l : idle) {
        LOGI("[BLE] Link with %s: no stream, closed", l.remote_node().c_str());
        l.close();
    }
}

int drv_ble_t::send_discovery_beacon(const char* packet, uint32_t packet_size) {
    if (_state != _ACTIVE || packet == nullptr || packet_size < BEACON_SID_OFFSET + 8) return -1;

    /* The link of our previous beacon, if no stream came of it: closed (the connections of the radio are few). */
    blew::link::Link stale;
    {
        std::lock_guard<std::mutex> lock(_mtx);
        if (_discovery_link.is_open()) {
            bool used = false;
            for (auto& s : _subs) used = used || (s.in_use && s.link == _discovery_link);
            if (!used) stale = _discovery_link;
        }
        _discovery_link = blew::link::Link();
    }
    if (stale.is_open()) stale.close();

    /* The SID the beacon searches: blew connects only to the nodes that publish it (0: any node). Until the local
       SID is set, it is also the SID this node publishes. */
    const uint64_t wanted = sid_user_part(le_u64(reinterpret_cast<const uint8_t*>(packet) + BEACON_SID_OFFSET));
    if (!s_local_sid_set && wanted != 0) s_local_sid = wanted;
    blew::link::Node::SidFilter filter;
    if (wanted != 0) filter = [wanted](uint64_t sid) { return sid_user_part(sid) == wanted; };

    auto link = _node.discover(blew::Bytes(packet, packet + packet_size), filter);
    if (!link.ok()) {
        LOGE("[BLE] No node accepted the discovery beacon: %s", blew::to_string(link.status()));
        return -1;
    }
    /* The node answers with a stream on this link: an incoming connection, like any other. */
    attach(link.value());
    std::lock_guard<std::mutex> lock(_mtx);
    _discovery_link = link.value();
    return 0;
}

int drv_ble_t::check_discovery_beacon(char* packet_out) {
    std::lock_guard<std::mutex> lock(_mtx);
    /* Not the old ones: see set_on_discovery(). */
    const auto now = std::chrono::steady_clock::now();
    while (!_beacons.empty() && now - _beacons.front().at > std::chrono::milliseconds(DAAS_BLE_BEACON_MAX_AGE_MS))
        _beacons.pop_front();
    if (_beacons.empty()) return -1;
    const blew::Bytes& b = _beacons.front().data;
    memset(packet_out, 0, DISCOVERY_PCKT_SIZE);
    memcpy(packet_out, b.data(), b.size() < (size_t)DISCOVERY_PCKT_SIZE ? b.size() : (size_t)DISCOVERY_PCKT_SIZE);
    _beacons.pop_front();
    return 0;
}

bool drv_ble_t::check_sub_closed_connection(int i_sub) {
    if (i_sub < 0 || i_sub >= _MAX_BT_CONNECTIONS) return true;
    std::lock_guard<std::mutex> lock(_mtx);
    return !_subs[i_sub].in_use || closed_locked(_subs[i_sub]);
}

// Spec §11.3: peripherals wake on advertising, few connection slots, notifications; same radio
// link. No pairing is performed by this driver, so no security flag is claimed. A connection is a
// point-to-point link between two devices: CHANNEL_AV_MULTIPLEXED stays clear.
cx_channel_declaration_t drv_ble_t::channel_declaration() const {
    return probe_make_declaration(CHANNEL_AV_ADVERTISING_WAKE | CHANNEL_AV_CONNECTION_SLOTS, 0, CHANNEL_PERF_NOTIFY,
                                  CHANNEL_EFF_TX_POWER_CONTROL | CHANNEL_EFF_SAME_LINK,
                                  probe_q16(0, 80), 0, probe_q16(0, 80), probe_q16(0, 70), 50, 100, 50, 0,
                                  cx_underlay_security_t::open_local);
}

// Link state and locality only: the RSSI of blew is not sampled here.
bool drv_ble_t::channel_sample(int i_sub, cx_driver_sample_t& out) {
    if (i_sub < 0 || i_sub >= _MAX_BT_CONNECTIONS) return false;
    std::lock_guard<std::mutex> lock(_mtx);
    if (!_subs[i_sub].in_use || !_subs[i_sub].link.is_connected()) return false;  // parked: no radio sample
    out = cx_driver_sample_t{};
    out.valid = cx_driver_sample_t::LINK_QUALITY | cx_driver_sample_t::LOCALITY;
    out.link_quality = CX_ONE;
    out.locality = 0;
    return true;
}

// The entry of the `ble` slot of _LINK_BLE: replaces "not linked" of libdaas_nodrivers.
DAAS_DRIVER(ble, drv_ble_t, uri_ble_t, _LINK_BLE, "BLE", DAAS_DRIVER_VERSION_BLE)

#endif // USE_BLE
