// input0_functions.h

#ifndef _TASK_FUNCTIONS_h
#define _TASK_FUNCTIONS_h

#if defined(ARDUINO) && ARDUINO >= 100
	#include "arduino.h"
#else
	#include "WProgram.h"
#endif
#include "typex.h"
#include "TimerSW.h"
#include "statments.h"
#include "pinsx.h"
extern uint8_t pulseCount;
extern bool long_spegathi_mode;
// high CONT
void fn_production_idle_detect();

// Falling EDGE
void fn_productionCounter();

// rising EDGE
void fn_productionCounter_idle_detect_timer_reset();

bool fn_asider();

void fn_asider_step2();

void logic_function();

void LONG_collector_fn();

void SHORT_collector_fn();

void detect_long_short_spegathi_mode();

#endif

