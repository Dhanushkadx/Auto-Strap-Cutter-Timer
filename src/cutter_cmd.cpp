#include "cutter_cmd.h"
#include "cutter_tele.h"
#include "statments.h"
#include "ConfigManager.h"
#include "clockConfig.h"
#include "core/domain_cmd.h"

// After any counter change: write it to flash immediately, then push a frame.
// Persisting straight away matters because these are the ONLY reset points —
// an operator reset that a power cut loses would silently come back, which is
// worse than not resetting at all. Publishing straight away means the operator
// sees the new value in the next frame instead of waiting out the interval.
static void persist_and_publish() {
    ConfigManager::saveSystemData(structSysData);
    cutter_tele_request_publish();
}

// Zero the per-day counters. Task2 context — callers must already be on Task2.
static void apply_day_reset() {
    structSysData.DpowerTime       = 0;
    structSysData.DrunTime         = 0;
    structSysData.DproductionCounter = 0;
    persist_and_publish();
}

// Runs on Task2, which owns every field touched here.
static void apply_cmd(const DomainCmd& c) {
    switch (c.cmd) {
        // Device-replacement only: set the lifetime production odometer. A
        // negative arg would wrap when stored in an unsigned counter, so it is
        // rejected rather than silently turned into ~4 billion.
        case CUT_CMD_SET_PRODUCTION:
            if (c.arg < 0) { Serial.println(F("cutter_cmd: negative value rejected")); break; }
            structSysData.productionCounter = (unsigned int)c.arg;
            Serial.printf("cutter_cmd: productionCounter set to %ld\n", (long)c.arg);
            persist_and_publish();
            break;

        case CUT_CMD_PUBLISH_NOW:
            cutter_tele_request_publish();
            break;

        case CUT_CMD_DAY_RESET:
            Serial.println(F("cutter_cmd: daily counters reset on request"));
            apply_day_reset();
            break;

        case CUT_CMD_SAVE_AND_RESTART:
            // Posted by the WiFi disconnect handler after its reconnect timeout.
            // Deliberately done HERE and not there: that handler runs on the
            // system event task, whose stack is ~2304 bytes by default, and
            // saveSystemData() puts a large StaticJsonDocument on it — far too
            // tight. On Task2 (10000-byte stack) it is comfortable, and the
            // counters it serialises belong to this task, so the snapshot is
            // consistent instead of racing the increments.
            Serial.println(F("cutter_cmd: saving counters, then restarting"));
            ConfigManager::saveSystemData(structSysData);
            delay(100);   // let the flash write settle and the log flush
            ESP.restart();
            break;

        default:
            Serial.printf("cutter_cmd: unknown cmd %u\n", c.cmd);
            break;
    }
}

void cutter_cmd_tick() {
    DomainCmd c;
    while (domain_cmd_take(&c)) apply_cmd(c);
}

void cutter_day_rollover_tick() {
    // Needs a real clock. Before the first NTP sync getDate() has nothing
    // meaningful to report, so skip rather than reset against a bogus date.
    if (!wifiIPgot) return;

    // Cheap gate: the date can only change once a day, so there is no reason to
    // hit the clock on every one of Task2's ~100 loops per second.
    static uint32_t s_lastCheckMs = 0;
    if (s_lastCheckMs && (uint32_t)(millis() - s_lastCheckMs) < 60000UL) return;
    s_lastCheckMs = millis();

    int today = 0;
    getDate(&today);
    if (today == 0 || today == structSysConfig.yesterDay) return;

    Serial.printf("cutter_cmd: day break %d -> %d, resetting daily counters\n",
                  structSysConfig.yesterDay, today);
    structSysConfig.yesterDay = today;
    ConfigManager::saveSystemConfig(structSysConfig);
    apply_day_reset();
}
