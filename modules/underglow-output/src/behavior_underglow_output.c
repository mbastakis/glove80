/*
 * SPDX-License-Identifier: MIT
 *
 * Per-key underglow colour showing the live state of a Bluetooth profile or of
 * USB. Modelled on behavior_underglow_indicators.c from moergo-sc/zmk#36; the
 * states are those of MoErgo's status display (zmk_led_generate_status).
 */

#define DT_DRV_COMPAT zmk_behavior_underglow_output

#include <zephyr/device.h>
#include <zephyr/kernel.h>
#include <zephyr/bluetooth/conn.h>
#include <drivers/behavior.h>
#include <zmk/behavior.h>
#include <zmk/event_manager.h>
#include <zmk/events/underglow_color_changed.h>

#if DT_HAS_COMPAT_STATUS_OKAY(DT_DRV_COMPAT)

#define UNDERGLOW_OUTPUT_USB 255

// Only the half that talks to the computers knows their state.
#if !IS_ENABLED(CONFIG_ZMK_SPLIT) || IS_ENABLED(CONFIG_ZMK_SPLIT_ROLE_CENTRAL)
#define IS_HOST_SIDE 1
#include <zmk/ble.h>
#include <zmk/endpoints.h>
#include <zmk/usb.h>
#include <zmk/events/ble_active_profile_changed.h>
#include <zmk/events/endpoint_changed.h>
#include <zmk/events/usb_conn_state_changed.h>
#else
#define IS_HOST_SIDE 0
#endif

struct underglow_output_config {
    uint32_t active;
    uint32_t connected;
    uint32_t paired;
    uint32_t unused;
    uint32_t pairing;
    uint32_t blink_ms;
};

#if IS_HOST_SIDE

static uint32_t painted_layers;
static bool blink_on;

static void refresh_work_cb(struct k_work *work) {
    blink_on = !blink_on;
    raise_zmk_underglow_color_changed(
        (struct zmk_underglow_color_changed){.layers = painted_layers, .wakeup = false});
}

static K_WORK_DELAYABLE_DEFINE(refresh_work, refresh_work_cb);

static int underglow_output_process(struct zmk_behavior_binding *binding,
                                    struct zmk_behavior_binding_event event) {
    const struct device *dev = zmk_behavior_get_binding(binding->behavior_dev);
    if (dev == NULL) {
        return 0;
    }
    const struct underglow_output_config *config = dev->config;
    struct zmk_endpoint_instance selected = zmk_endpoints_selected();

    painted_layers |= BIT(event.layer);

    if (binding->param1 == UNDERGLOW_OUTPUT_USB) {
#if IS_ENABLED(CONFIG_ZMK_USB)
        switch (zmk_usb_get_conn_state()) {
        case ZMK_USB_CONN_HID:
            return selected.transport == ZMK_TRANSPORT_USB ? config->active : config->connected;
        case ZMK_USB_CONN_POWERED:
            return config->paired;
        default:
            break;
        }
#endif
        return config->unused;
    }

#if IS_ENABLED(CONFIG_ZMK_BLE)
    uint8_t profile = binding->param1;
    switch (zmk_ble_profile_status(profile)) {
    case 2:
        return selected.transport == ZMK_TRANSPORT_BLE && selected.ble.profile_index == profile
                   ? config->active
                   : config->connected;
    case 1:
        return config->paired;
    default:
        break;
    }
    // An empty profile advertises for pairing only while it is the selected one.
    if (profile == zmk_ble_active_profile_index()) {
        // The repaint this triggers calls back here, which keeps the blink
        // going for as long as the key is on a visible layer.
        k_work_schedule(&refresh_work, K_MSEC(config->blink_ms));
        return blink_on ? config->pairing : config->unused;
    }
#endif
    return config->unused;
}

static int underglow_output_listener(const zmk_event_t *eh) {
    k_work_reschedule(&refresh_work, K_NO_WAIT);
    return ZMK_EV_EVENT_BUBBLE;
}

ZMK_LISTENER(behavior_underglow_output, underglow_output_listener);
ZMK_SUBSCRIPTION(behavior_underglow_output, zmk_endpoint_changed);
#if IS_ENABLED(CONFIG_ZMK_USB)
ZMK_SUBSCRIPTION(behavior_underglow_output, zmk_usb_conn_state_changed);
#endif

#if IS_ENABLED(CONFIG_ZMK_BLE)
ZMK_SUBSCRIPTION(behavior_underglow_output, zmk_ble_active_profile_changed);

// ZMK only raises an event when the selected profile connects or disconnects.
static void conn_changed(void) { k_work_reschedule(&refresh_work, K_MSEC(200)); }
static void conn_connected(struct bt_conn *conn, uint8_t err) { conn_changed(); }
static void conn_disconnected(struct bt_conn *conn, uint8_t reason) { conn_changed(); }

BT_CONN_CB_DEFINE(underglow_output_conn_cb) = {
    .connected = conn_connected,
    .disconnected = conn_disconnected,
};
#endif

#else

static int underglow_output_process(struct zmk_behavior_binding *binding,
                                    struct zmk_behavior_binding_event event) {
    return 0;
}

#endif // IS_HOST_SIDE

static const struct behavior_driver_api underglow_output_driver_api = {
    .binding_pressed = underglow_output_process,
    .locality = BEHAVIOR_LOCALITY_GLOBAL,
#if IS_ENABLED(CONFIG_ZMK_BEHAVIOR_METADATA)
    .get_parameter_metadata = zmk_behavior_get_empty_param_metadata,
#endif
};

#define UNDERGLOW_OUTPUT_INST(n)                                                                   \
    static const struct underglow_output_config underglow_output_config_##n = {                    \
        .active = DT_INST_PROP(n, active_color),                                                   \
        .connected = DT_INST_PROP(n, connected_color),                                             \
        .paired = DT_INST_PROP(n, paired_color),                                                   \
        .unused = DT_INST_PROP(n, unused_color),                                                   \
        .pairing = DT_INST_PROP(n, pairing_color),                                                 \
        .blink_ms = DT_INST_PROP(n, blink_ms),                                                     \
    };                                                                                             \
    BEHAVIOR_DT_INST_DEFINE(n, NULL, NULL, NULL, &underglow_output_config_##n, POST_KERNEL,        \
                            CONFIG_KERNEL_INIT_PRIORITY_DEFAULT, &underglow_output_driver_api);

DT_INST_FOREACH_STATUS_OKAY(UNDERGLOW_OUTPUT_INST)

#endif /* DT_HAS_COMPAT_STATUS_OKAY(DT_DRV_COMPAT) */
