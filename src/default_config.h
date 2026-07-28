/*
 * default_config.h
 *
 * ONE place for every compile-time default in the firmware. Edit here, not in
 * the scattered .cpp files — they all read from these macros.
 *
 * NOT here, on purpose:
 *   - FW_VER — a build flag in platformio.ini (OTA success-reporting reads it).
 *   - The MQTT CA certificate — a pinned cert, not an operator-tunable value;
 *     it stays inline in core/wifi_mqtt.cpp.
 */

#ifndef _DEFAULT_CONFIG_H
#define _DEFAULT_CONFIG_H

#include "pinsx.h"   // board-selection macro (IOT_PULSE_X) for the model block

// ── MQTT transport ─────────────────────────────────────────────────────────────
// Same broker and topic root as the sewing client: the backend Node-RED flows
// wildcard <root>/+/... and the EMQX ACL grants <root>/<MAC>/#, so a new device
// type needs no broker-side change — only its MAC enrolled.
#define DEFAULT_TOPIC_ROOT   "aquasew"                                  // topic prefix
#define DEFAULT_MQTT_HOST    "j0117d13.ala.asia-southeast1.emqxsl.com"  // EMQX Cloud, TLS
#define DEFAULT_MQTT_PORT    8883
#define DEFAULT_MQTT_USER    "gsmesp32"
#define DEFAULT_MQTT_PASS    "12345"

// ── WiFi STA seed credentials — THE single source of truth ────────────────────
// Seeds /wifi.json on first boot (wifi_creds.cpp), which is the store the STA
// link actually reads (initWiFi_STA -> wifi_creds_get_ssid). Also seeds the
// system_config wifissid_sta/wifipass_sta fields (ConfigManager) so there is one
// place to edit. After first boot the portal-saved /wifi.json wins at runtime.
#define DEFAULT_WIFI_SSID    "MAS-IoT"
#define DEFAULT_WIFI_PASS    "welcome@2026"

// ── WiFi enrollment portal (AP mode) ──────────────────────────────────────────
#define DEFAULT_PORTAL_AP_PREFIX  "StrapCutter-Setup-"  // SSID becomes <prefix><MAC4>
#define DEFAULT_PORTAL_AP_PASS    "pulsex2026"          // WPA2 requires >= 8 chars

// ── Telemetry pacing ──────────────────────────────────────────────────────────
#define DEFAULT_TELE_INTERVAL_S       60    // fallback when updates_interval unset
#define DEFAULT_HEARTBEAT_INTERVAL_S  300   // event_type "heartbeat" cadence

// ── system_config.json seed values (writeDefaultSystemConfig) ─────────────────
// These are RUNTIME-editable via the web UI; the values below are just what a
// factory-fresh config file is seeded with.
#define DEFAULT_HTTP_USER          "admin"
#define DEFAULT_HTTP_PASS          "admin"
#define DEFAULT_CFG_AP_SSID        ""
#define DEFAULT_CFG_AP_PASS        ""
#define DEFAULT_UPDATES_INTERVAL_S 30              // tele publish interval
#define DEFAULT_WIFI_RECONNECT_S   30
#define DEFAULT_REALTIME           false
#define DEFAULT_SERVER_PORT        "1883"

// ── Strap-cutter machine defaults ─────────────────────────────────────────────
// Cut-cycle timings. The cycle logic itself is unchanged by the IoT port; these
// only give the config-file seed a sane starting point.
#define DEFAULT_PRESCALE           1      // production pulses per counted unit
#define DEFAULT_CUTTER_TIMEOUT_MS  30000  // give up waiting on CUTTER_CONFIRM

// ── Board model string (hw_caps) ──────────────────────────────────────────────
#ifdef IOT_PULSE_X
  #define DEFAULT_BOARD_MODEL  "IOT_PULSE_X"
#else
  #define DEFAULT_BOARD_MODEL  "UNKNOWN"
#endif

#endif // _DEFAULT_CONFIG_H
