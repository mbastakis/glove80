/*
 * SPDX-License-Identifier: MIT
 *
 * Sends the keyboard's status to the computer over Raw HID (zzeneg/zmk-raw-hid),
 * for a status-bar item: the active layers, both halves' battery, and whether
 * the halves are linked. KeyPeek shares the channel and ignores this marker.
 *
 * Report (32 bytes, zero padded):
 *   0     0xF5 marker
 *   1     version (1)
 *   2-5   active layers, bit i = layer i, little endian
 *   6     left (central) battery %
 *   7     right (peripheral) battery %, 0xFF when unknown
 *   8     flags: bit 0 halves linked
 *   9     highest active layer
 *   10-31 its name, NUL terminated (truncated to 21 characters)
 *
 * A report goes out on every change and every HOST_STATUS_INTERVAL_S, so an app
 * that starts late has the full state within that interval.
 */

#include <string.h>
#include <zephyr/devicetree.h>
#include <zephyr/kernel.h>
#include <zephyr/sys/byteorder.h>
#include <zephyr/sys/util.h>

#include <raw_hid/events.h>
#include <zmk/battery.h>
#include <zmk/event_manager.h>
#include <zmk/events/battery_state_changed.h>
#include <zmk/events/layer_state_changed.h>
#include <zmk/keymap.h>
#include <zmk/split/central.h>

#define HOST_STATUS_MARKER 0xF5
#define HOST_STATUS_VERSION 1
#define HOST_STATUS_INTERVAL_S 10
#define NAME_OFFSET 10

static uint8_t report[CONFIG_RAW_HID_REPORT_SIZE];

// The Layout Editor's keymap gives layers no display-name, so fall back to the
// devicetree node name ("layer_QWERTY"), without its "layer_" prefix.
#define KEYMAP_NODE DT_COMPAT_GET_ANY_STATUS_OKAY(zmk_keymap)
#define NODE_NAME(node) DT_NODE_FULL_NAME(node)
static const char *const node_names[] = {DT_FOREACH_CHILD_SEP(KEYMAP_NODE, NODE_NAME, (, ))};

static const char *layer_name(zmk_keymap_layer_id_t id) {
    const char *name = zmk_keymap_layer_name(id);
    if (name && name[0]) {
        return name;
    }
    if (id >= ARRAY_SIZE(node_names)) {
        return "";
    }
    name = node_names[id];
    return strncmp(name, "layer_", 6) == 0 ? name + 6 : name;
}

static void send_status(void) {
    uint32_t layers = 0;
    for (zmk_keymap_layer_id_t i = 0; i < 32; i++) {
        if (zmk_keymap_layer_active(i)) {
            layers |= BIT(i);
        }
    }

    uint8_t right = 0xFF;
    bool linked = zmk_split_central_get_peripheral_battery_level(0, &right) == 0;
    if (!linked) {
        right = 0xFF;
    }

    zmk_keymap_layer_id_t top = zmk_keymap_layer_index_to_id(zmk_keymap_highest_layer_active());
    const char *name = layer_name(top);

    memset(report, 0, sizeof(report));
    report[0] = HOST_STATUS_MARKER;
    report[1] = HOST_STATUS_VERSION;
    sys_put_le32(layers, &report[2]);
    report[6] = zmk_battery_state_of_charge();
    report[7] = right;
    report[8] = linked ? BIT(0) : 0;
    report[9] = top;
    if (name) {
        strncpy((char *)&report[NAME_OFFSET], name, sizeof(report) - NAME_OFFSET - 1);
    }

    raise_raw_hid_sent_event(
        (struct raw_hid_sent_event){.data = report, .length = sizeof(report)});
}

static void send_work_cb(struct k_work *work) { send_status(); }
static K_WORK_DEFINE(send_work, send_work_cb);

static void tick_cb(struct k_timer *timer) { k_work_submit(&send_work); }
static K_TIMER_DEFINE(tick, tick_cb, NULL);

static int host_status_listener(const zmk_event_t *eh) {
    k_work_submit(&send_work);
    return ZMK_EV_EVENT_BUBBLE;
}

ZMK_LISTENER(host_status, host_status_listener);
ZMK_SUBSCRIPTION(host_status, zmk_layer_state_changed);
ZMK_SUBSCRIPTION(host_status, zmk_battery_state_changed);
ZMK_SUBSCRIPTION(host_status, zmk_peripheral_battery_state_changed);

static int host_status_init(void) {
    k_timer_start(&tick, K_SECONDS(HOST_STATUS_INTERVAL_S), K_SECONDS(HOST_STATUS_INTERVAL_S));
    return 0;
}

SYS_INIT(host_status_init, APPLICATION, CONFIG_APPLICATION_INIT_PRIORITY);
