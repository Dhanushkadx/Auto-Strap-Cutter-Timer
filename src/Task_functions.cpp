

#include "Task_functions.h"
// Declare buttons by page ID and component ID
NexButton b1 = NexButton(0, 1, "b1");  // Page 0, Component 1, name "b1"
NexButton b2 = NexButton(0, 2, "b2");  // Page 0, Component 2, name "b2"
NexText t0 = NexText(0, 1, "t0"); // Example: a text object

NexTouch *nex_listen_array[] = {
    &b1,
    &b2
};



TimerSW Timer_asiderStart_delay;
TimerSW Timer_air_flow_delay;
bool signalx = false;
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
	if(digitalRead(PIN_INPUT1)==HIGH){ // if input1 is LOW		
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

void collector_fn(){
	while(signalx==false){
		vTaskDelay(1/ portTICK_RATE_MS);
	};
	signalx=false;
	delay(500);
	digitalWrite(RELAY2,LOW);
	digitalWrite(RELAY3,HIGH);
	delay(1000);
	digitalWrite(RELAY3,LOW);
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
			if(digitalRead(PIN_INPUT1)==LOW){ // if input1 is LOW		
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
			
			// if(digitalRead(PIN_INPUT1)==LOW){ // if input1 is LOW		
			// 	now_state=2; // go to state 2
			// }
			break;
		case 2: //state 2
			if(prev_state!=now_state){
				prev_state=now_state;						
			}
			Serial.println("stage 2");
			if(digitalRead(PIN_INPUT3)==LOW){// wait for cylinder goes down
				now_state=3; // go to state 3
			}
			break;
		case 3: //state 2
			if(prev_state!=now_state){
				prev_state=now_state;		
				digitalWrite(RELAY2, HIGH); // Turn on RELAY2 Air flow on
			}
			Serial.println("stage 3");
			if(digitalRead(PIN_INPUT2)==LOW){// wait for cutter
				now_state=4; // go to state 3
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



void setup_nextion() {

  // Start Serial2 for Nextion
  Serial2.begin(9600,SERIAL_8N1,32,33);//fonaSerial->begin(9600, SERIAL_8N1, ESP_RXD, ESP_TXD);

  Serial.println("Nextion Init...");
  
  // Initialize Nextion
  nexInit();  
  b1.attachPop(b1PopCallback);
	b2.attachPop(b2PopCallback);
}

void loop_nextion() {
  // Example: set text on the Nextion screen
  // Library handles touch polling automatically
    nexLoop(nex_listen_array);
  delay(100);
  //erial.println("Nextion Loop running...");
}


void b1PopCallback(void *ptr) {
    // Action when B1 pressed
}

void b2PopCallback(void *ptr) {
    // Action when B2 pressed
}
