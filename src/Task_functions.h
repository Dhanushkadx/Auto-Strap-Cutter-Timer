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
#include <Nextion.h>

// Nextion object: (Serial port, baud rate)
#define nexSerial Serial2

extern void setup_nextion();
extern void loop_nextion();
extern void b1PopCallback(void *ptr);
extern void b2PopCallback(void *ptr);

extern uint8_t pulseCount;
// high CONT
void fn_production_idle_detect();

// Falling EDGE
void fn_productionCounter();

// rising EDGE
void fn_productionCounter_idle_detect_timer_reset();

bool fn_asider();

void fn_asider_step2();

void logic_function();

void collector_fn();

#endif

