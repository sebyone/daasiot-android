/*
 * daas © 2019–2026 Sebyone Srl
 *
 * File: drv_ble.hpp — daasiot-android, android-drivers-sdk
 *
 * BLE transport driver of libdaas (idriver_t, driver ABI 2) on blew (ble-wrapper, precompiled by the DaaS Build Console), Android
 * BLE stack (Java side it.sebyone.blew). Connections, heartbeat, fragmentation and discovery are handled by blew::link; this class maps the
 * links onto the subs of idriver_t. It fills the `ble` slot of _LINK_BLE (daas_static_driver_ble()), which the
 * libdaas packages leave empty (libdaas_nodrivers): this is the BLE driver of daasiot-android.
 *
 * Built only with the headers of the libdaas package (drivers_sdk/include/) and the sources of this folder.
 *
 * Contributors:
 *   Paolo Lo Giacco <plogiacco@smartlab.it>
 *   Sebastiano Meduri <sebastiano.meduri@gmail.com>
 *   Lorenzo Grillo <l.grillo@sebyone.it>
 *   Matteo Pagano <m.pagano@sebyone.com>
 *
 * This Source Code Form is subject to the terms of the Mozilla Public License, v. 2.0.
 * If a copy of the MPL was not distributed with this file, You can obtain one at https://mozilla.org/MPL/2.0/.
 * Copyright holder: Sebyone Srl (sebyone.it). Third-party licenses: THIRD-PARTY-NOTICES.md.
 *
 * Changes:
 *   2026-11-01  Paolo Lo Giacco  libdaas 0.24.4 (source/drivers/implementation/ble/drv_ble.hpp of daas-api)
 *   2026-11-12  Lorenzo Grillo   esp32-drivers_sdk: specialized driver of the `ble` slot, built against
 *                                drivers_sdk/include of the libdaas package (no internal header of libdaas)
 *   2026-11-14  Lorenzo Grillo   daasiot-macos: macos-drivers_sdk, blew on CoreBluetooth
 *   2026-11-23  Lorenzo Grillo   daasiot-android: android-drivers_sdk, blew on the Android BLE stack
 *   2026-11-24  l.grillo@sebyone.it  android-drivers-sdk (conventions): blew precompiled by the DaaS Build Console
 */
#pragma once

#include <chrono>
#include "ble_config.hpp"

#if USE_BLE

#include <deque>
#include <vector>
#include <string>
#include <map>
#include <mutex>

#include <blew/link.h>

#include "interface/idriver.hpp"
#include "interface/idriver_event.hpp"

#include "local_ble.hpp"

#define BLE_MAX_MTU 512

class drv_ble_t : public idriver_t {
public:
    drv_ble_t(idriver_event_t* event_incoming_connection_, int idriver_);
    ~drv_ble_t() override;

    bool init(uri_t*) override;
    bool enable(void) override;
    void disable(void) override;
    void run() override;

    int  open_sub(const uri_t*, int&) override;
    void close_sub(int) override;

    int  read(int, unsigned char*, int) override;
    int  write(int isub_, const unsigned char* buff, int size) override;
    bool flush(int isub_, int size) override;
    int  rx_data_ready(int) override;

    link_t   get_link() override { return _LINK_BLE; }
    unsigned get_mtu() override { return BLE_MAX_MTU; }
    errno_t  get_status() override { return 0; }
    unsigned int get_max_subs() override { return _MAX_BT_CONNECTIONS; }

    bool is_active() override { return _state == _ACTIVE; }
    bool is_opened() override;

    int  send_discovery_beacon(const char* packet, uint32_t packet_size) override;
    int  check_discovery_beacon(char* packet) override;
    bool check_sub_closed_connection(int isub_) override;

    // channel-plans (spec §11.3)
    cx_channel_declaration_t channel_declaration() const override;
    bool channel_sample(int isub_, cx_driver_sample_t& out) override;

private:
    /* A sub: one byte stream of the overlay with a node, on the blew link of that node (see drv_ble.cpp). */
    struct sub_connection_t {
        blew::link::Link        link;
        std::deque<blew::Bytes> rx;           // received payloads, front one possibly partly read
        size_t                  rx_offset = 0;
        bool                    in_use = false;
        bool                    opened_locally = false;  // opened by open_sub(); else by the node
        uint8_t                 conn = 0;                // id of the stream on the link, chosen by its opener
        bool                    opened_sent = false;     // our first message (FLAG_OPEN) went out
        bool                    pending = false;         // opened by the node: to be reported by run()
        bool                    remote_closed = false;   // the node closed it
        std::chrono::steady_clock::time_point closed_at{};  // when run() saw it closed (zero: open)
    };
    /* A discovery beacon received, with the link it came on and when. */
    struct beacon_t {
        blew::Bytes      data;
        blew::link::Link link;
        std::chrono::steady_clock::time_point at;
    };
    /* The close of a stream we do not have, owed to the node: sent by run(). */
    struct owed_close_t {
        blew::link::Link link;
        uint8_t          flags;
        uint8_t          conn;
    };

    // Expect _mtx held.
    static size_t available_locked(const sub_connection_t& s);
    static bool   closed_locked(const sub_connection_t& s);
    static bool   closed_locally_unknown(const sub_connection_t& s) { return s.opened_locally && !s.opened_sent; }
    int  find_sub_locked(const blew::link::Link& link, bool opened_locally, uint8_t conn);
    int  allocate_sub_locked(const blew::link::Link& link, bool opened_locally, uint8_t conn);

    void release_sub(int isub);
    void attach(const blew::link::Link& link);
    void on_link_message(const blew::link::Link& link, const blew::Bytes& msg);

    idriver_event_t* event_incoming_connection;
    unsigned         _idriver;
    drv_state_t      _state;
    blew::link::Node _node;

    std::mutex       _mtx;
    sub_connection_t _subs[_MAX_BT_CONNECTIONS];
    int              _next_sub = 0;    // subs are handed out in rotation (allocate_sub_locked)
    uint8_t          _conn_seed = 0;   // ids of the streams we open

    std::deque<beacon_t>     _beacons;         // discovery beacons received, oldest first, one per node
    std::deque<owed_close_t> _closes;
    blew::link::Link         _discovery_link;  // of our last beacon, until a stream uses it
    std::map<std::string, std::chrono::steady_clock::time_point> _idle_since;   // links without streams, by node
    std::chrono::steady_clock::time_point _idle_checked{};
};

#endif // USE_BLE
