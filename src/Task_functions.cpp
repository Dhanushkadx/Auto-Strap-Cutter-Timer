

#include "Task_functions.h"
bool long_spegathi_mode = true; // default long spegathi mode
TimerSW Timer_asiderStart_delay;
TimerSW Timer_air_flow_delay;
TimerSW Timer_cutter_waiting_timeout;
bool signalx = false;
uint8_t pulseCount = 0;
#define PIN_MODE_SELECT 17
// high CONT

void detect_long_short_spegathi_mode(){
	// read the mode selection pin
	pinMode(PIN_MODE_SELECT, INPUT);
	//write interlock relays according to mode

	if(digitalRead(PIN_MODE_SELECT)==HIGH){
		//Serial.println("Long spegathi mode selected");
		long_spegathi_mode = true;// long spegathi mode
		digitalWrite(RELAY5, LOW);  // set the drag cylinder to not ready position	
		digitalWrite(RELAY6, LOW); // set the hook cylinder to up position
	}
	else{
		//Serial.println("Short spegathi mode selected");
		long_spegathi_mode = false;// short spegathi mode
		digitalWrite(RELAY6, LOW); // set the hook cylinder to up position
		digitalWrite(RELAY5, HIGH);  // set the drag cylinder to ready position
	}
}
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
  int32_t asider_delay = map(analogRead(33), 0, 4095, 0, 3000);
  Serial.printf_P(PSTR("Asider ON:%d \n"),asider_delay);
  //delay(asider_delay); // Wait for aside delay
  while(1){
	//Serial.printf_P(PSTR("Asider Delay:%d \n"),asider_delay);
	vTaskDelay(1/ portTICK_RATE_MS);
	asider_delay = asider_delay -1;
	if(asider_delay<=0){
		digitalWrite(RELAY1, HIGH); // Turn on RELAY
		Serial.println("relay 1 done");
		return 1;
  	}
	if(digitalRead(PIN_INPUT1)==HIGH){ // if input1 is LOW means feeding stop suddenly		
		return 0; // exit aside function
	}
  }
  
  
}

void fn_asider_step2() {  // This is an aside function
  Serial.println("release the garment");

  delay(1000);
  //vTaskDelay(500/ portTICK_RATE_MS);
  digitalWrite(RELAY1, LOW); // Turn on RELAY1  
  //digitalWrite(RELAY2, LOW); // Turn on RELAY2
  signalx = true;
  
}

void LONG_collector_fn(){
	while(signalx==false){
		vTaskDelay(1/ portTICK_RATE_MS);
	};
	signalx=false;
	delay(500);// wait for come back 1st cylinder
	digitalWrite(RELAY2,LOW);// turn off air flow
	digitalWrite(RELAY3,HIGH);// activate second cylinder
	delay(1000);
	digitalWrite(RELAY3,LOW);
}

void SHORT_collector_fn(){
	while(signalx==false){
		vTaskDelay(1/ portTICK_RATE_MS);
	};
	signalx=false;
	delay(300);// wait for come back 1st cylinder
	digitalWrite(RELAY2,LOW);// turn off air flow
	// this is where we change the logic for short spegathi
	digitalWrite(RELAY6,HIGH);// activate second cylinder means down hook cylinder
	delay(500);
	digitalWrite(RELAY5,LOW);
	delay(500);
	digitalWrite(RELAY6,LOW);
	digitalWrite(RELAY5,HIGH);// activate third cylinder means ready to catch the next spegathi
}


void logic_function(){
//read potentio meter and print it
//Serial.println(map(analogRead(33), 0, 4095, 0, 3000));
fn_production_idle_detect();
static uint8_t now_state, prev_state=0;
//switch for state controll
	switch(now_state){
		case 0: //idle state
			if(prev_state!=now_state){
				prev_state=now_state;
			}
			if(digitalRead(PIN_INPUT1)==LOW){ // if input1 is low means feeding started		
				fn_productionCounter_idle_detect_timer_reset();	
				now_state=1; // go to state 1
			}
			break;
		case 1: //state 1
			// activate asider function
			if(prev_state!=now_state){
				prev_state=now_state;
				if(!fn_asider()){
					now_state=0; 
					Serial.println("signal lost");
				}
				else{
					now_state=2; // go to state 2
					Serial.println("asider done");
				}
			}
			
			break;
		case 2: //state 2
			if(prev_state!=now_state){
				prev_state=now_state;						
			}
			Serial.println("stage 2");
			if(digitalRead(PIN_INPUT3)==LOW){// wait for cylinder tightend the spegathi
				now_state=3; // go to state 3
			}
			break;
		case 3: //state 2
			if(prev_state!=now_state){
				prev_state=now_state;		
				Timer_cutter_waiting_timeout.interval = 15000;
				Timer_cutter_waiting_timeout.previousMillis = millis();
				digitalWrite(RELAY2, HIGH); // Turn on RELAY2 Air flow on
			}
			Serial.println("stage 3");
			if(digitalRead(PIN_INPUT2)==LOW){// wait for cutter
				now_state=4; // go to state 3
			}
			if(Timer_cutter_waiting_timeout.Timer_run()){// if timeout occuered
				Serial.println("cutter timeout");
				now_state=4; // go to idle state
			}
			break;
		case 4: //state 2
			if(prev_state!=now_state){
				prev_state=now_state;				
			}
			fn_asider_step2();
			now_state=5; // go to state 3
			break;
		case 5: //state 3		
			if(prev_state!=now_state){
				prev_state=now_state;	
				now_state=0; // go to state 0
				fn_productionCounter(); // call production counter function
			}
			break;
		default:
			now_state=0;
			break;
	}

}