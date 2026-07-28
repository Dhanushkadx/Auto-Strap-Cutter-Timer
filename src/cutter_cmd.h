#ifndef _CUTTER_CMD_H
#define _CUTTER_CMD_H

// ── Inbound commands: other tasks → Task2 (the cut-cycle state owner) ─────────
//
// Task2 owns every production counter and machine-state flag: logic_function()
// and its input handlers write them, cutter_tele builds frames from them.
// Nothing else may write them.
//
// That matters because the counters are read-modify-written (`counter++`). A
// write from another task can land between that read and its write, so the
// increment puts the old value back and the other task's write is silently lost.
// An operator presses "reset" and the count keeps climbing.
//
// This is not hypothetical here: the retired tbBroker.cpp zeroed the daily
// counters from Task1 with no lock at all, against Task2's increments. (It was
// never actually called, so the bug stayed dormant — and the daily counters
// simply never reset.) Routing the reset through this queue removes the race by
// construction rather than by locking.
//
// Transport is core/domain_cmd.h, which is product-agnostic; only the ids and
// the apply logic below are specific to this device.

#include <Arduino.h>

// `arg` carries the new value for SET_PRODUCTION and is ignored otherwise.
enum {
    CUT_CMD_SET_PRODUCTION = 1,  // arg = new productionCounter (device-swap only)
    CUT_CMD_PUBLISH_NOW,         // force a telemetry frame on the next tick
    CUT_CMD_SAVE_AND_RESTART,    // persist counters to flash, then reboot
    CUT_CMD_DAY_RESET,           // zero the daily counters now (normally automatic)
};

// Drain and apply everything pending. Call from Task2 only — draining from two
// tasks would defeat the single-writer guarantee this exists to provide.
void cutter_cmd_tick();

// Midnight rollover check: zeroes the D* counters when the date changes. Task2
// only. Deliberately NOT a cross-task command — Task2 can read the clock itself,
// so keeping it here means no other task ever touches the counters.
void cutter_day_rollover_tick();

#endif // _CUTTER_CMD_H
