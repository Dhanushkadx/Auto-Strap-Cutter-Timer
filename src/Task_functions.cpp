

#include "Task_functions.h"

TimerSW Timer_asiderStart_delay;
TimerSW Timer_air_flow_delay;
TimerSW Timer_cutter_timeout;
volatile bool signalx = false;
uint8_t pulseCount = 0;
// high CONT
void fn_production_idle_detect() {
	
	if (Timer_idle_detect.Timer_run()) {
		data_updated_timeSeries = true;
		if(curruntMCstate != MC_FAULT){
			curruntMCstate = IDLE;
		}
	}
}


// Falling EDGE
void fn_productionCounter(){
	//preScale 
	pulseCount++;
	Serial.print(F("pulseCount:"));
	Serial.print(pulseCount);
	if(pulseCount >= structSysConfig.preScale){
		pulseCount = 0;
		
		structSysData.productionCounter++;
		structSysData.TproductionCounter++;
		structSysData.DproductionCounter++;
		data_updated_timeSeries=true;
		Timer_idle_detect.previousMillis = millis();
		Serial.print(F("  ProductionCount:"));
		Serial.print(structSysData.productionCounter);
		Serial.print(F("  DotalProductionCount:"));
		Serial.println(structSysData.DproductionCounter);
		if (curruntMCstate != MC_FAULT)
		{
			/* code */curruntMCstate = MC_BUSY;
		}
		
	}
	
	
}

// rising EDGE
void fn_productionCounter_idle_detect_timer_reset(){
	Timer_idle_detect.previousMillis=millis();
};


bool fn_asider() {
  // This is an aside function
  // map adc value to delay time of 5 second
  int32_t asider_delay = map(analogRead(PIN_POTENTIOMETER), 0, 4095, 0, 3000);
  Serial.printf_P(PSTR("Asider ON:%d \n"),asider_delay);
  //delay(asider_delay); // Wait for aside delay
  while(1){
	//Serial.printf_P(PSTR("Asider Delay:%d \n"),asider_delay);
	vTaskDelay(1/ portTICK_RATE_MS);
	asider_delay = asider_delay -1;
	if(asider_delay<=0){
		digitalWrite(HOLD_CYLINDER, HIGH);
		Serial.println("hold cylinder done");
		return 1;
  	}
	if(digitalRead(START_SENSOR)==HIGH){
		return 0; // exit aside function
	}
  }
  
  
}

void fn_asider_step2() {  // This is an aside function
  Serial.println("release the garment");

  delay(1000);
  //vTaskDelay(500/ portTICK_RATE_MS);
  digitalWrite(HOLD_CYLINDER, LOW);
  //digitalWrite(AIR_FLOW, LOW);
  signalx = true;
  
}

void collector_fn(){
	while(signalx==false){
		vTaskDelay(1/ portTICK_RATE_MS);
	};
	signalx=false;
	delay(500);
	digitalWrite(AIR_FLOW, LOW);
	digitalWrite(COLLECT_CYLINDER, HIGH);
	delay(1000);
	digitalWrite(COLLECT_CYLINDER, LOW);
}


// Main state machine — called repeatedly from Task2 (Core 1)
// Flow: IDLE → HOLD → WAIT_CYL_DOWN → CUT → RELEASE → DONE → IDLE
void logic_function(){
	fn_production_idle_detect();
	static uint8_t now_state, prev_state = 0;

	switch(now_state){

		// ── STATE 0: IDLE ────────────────────────────────────────────────
		// Wait for a strap to be detected on START_SENSOR
		case 0:
			if(prev_state != now_state) prev_state = now_state;

			if(digitalRead(START_SENSOR) == LOW){      // strap detected
				fn_productionCounter_idle_detect_timer_reset();
				now_state = 1;
			}
			break;

		// ── STATE 1: HOLD ─────────────────────────────────────────────────
		// Activate hold cylinder with potentiometer-controlled delay.
		// If START_SENSOR goes HIGH before delay ends, abort back to IDLE.
		case 1:
			if(prev_state != now_state){
				prev_state = now_state;
				if(!fn_asider()){
					now_state = 0;                     // signal lost — abort
					Serial.println("signal lost");
				} else {
					now_state = 2;                     // hold cylinder activated
					Serial.println("asider done");
				}
			}
			break;

		// ── STATE 2: WAIT FOR CYLINDER END-OF-STROKE ─────────────────────
		// Hold cylinder is moving down — wait until it reaches the bottom
		case 2:
			if(prev_state != now_state) prev_state = now_state;

			if(digitalRead(CYL_END_STROKE) == LOW){    // cylinder fully down
				now_state = 3;
			}
			break;

		// ── STATE 3: CUT ──────────────────────────────────────────────────
		// Turn on air flow (cutter), wait for cutter confirmation sensor.
		// If confirmation doesn't arrive within 30s, abort and release hold.
		case 3:
			if(prev_state != now_state){
				prev_state = now_state;
				digitalWrite(AIR_FLOW, HIGH);
				Timer_cutter_timeout.interval = 30000;
				Timer_cutter_timeout.previousMillis = millis();
			}
			if(digitalRead(CUTTER_CONFIRM) == LOW){    // cut complete
				now_state = 4;
			}
			else if(Timer_cutter_timeout.Timer_run()){  // 30s timeout — abort
				Serial.println("cutter timeout — releasing hold");
				digitalWrite(AIR_FLOW, LOW);
				digitalWrite(HOLD_CYLINDER, LOW);
				now_state = 0;
			}
			break;

		// ── STATE 4: RELEASE ──────────────────────────────────────────────
		// Release the hold cylinder, trigger collect cylinder via Task3
		case 4:
			if(prev_state != now_state) prev_state = now_state;

			fn_asider_step2();                         // release hold + signal collector
			now_state = 5;
			break;

		// ── STATE 5: DONE ─────────────────────────────────────────────────
		// Increment production counter and return to IDLE
		case 5:
			if(prev_state != now_state){
				prev_state = now_state;
				fn_productionCounter();
				now_state = 0;
			}
			break;

		default:
			now_state = 0;
			break;
	}

}