
#include "Arduino.h"
#include "typex.h"
#include "web_server.h"
#include "ConfigManager.h"
#include "statments.h"
#include "esp_task_wdt.h"
#include "pinsx.h"
#include "oled_display.h"
#include "web_server.h"
#include "tbBroker.h"
#include "pixelx.h"
#include "Task_functions.h"
//create handle for the mutex. It will be used to reference mutex
SemaphoreHandle_t  xMutex_dataTB;

systemConfigTypedef_struct structSysConfig;
systemDataTypedef_struct structSysData;

TimerSW Timer_idle_detect;

TaskHandle_t Task1;
TaskHandle_t Task2;
TaskHandle_t Task3;

//Task1code: TB com loop
void Task1code( void * pvParameters ){
  Serial.print("Task1 running on core ");
  Serial.println(xPortGetCoreID());
  //reconnect();
  esp_task_wdt_init(10, true);
  while(1){
	   vTaskDelay(10 / portTICK_RATE_MS);
	  if (ConfigManager::configMode_enable == false)
	  {
		   com_loop();   
	  }
  //
  } 
}
//Task1code: TB com loop
void Task2code( void * pvParameters ){
  Serial.print("Task2 running on core ");
  Serial.println(xPortGetCoreID());
 // esp_task_wdt_init(1, true);
  while(1){
	  vTaskDelay(1 / portTICK_RATE_MS);
	  logic_function();  
  } 
}
//Task1code: TB com loop
void Task3code( void * pvParameters ){
  Serial.print("Task3 running on core ");
  Serial.println(xPortGetCoreID());
  //esp_task_wdt_init(10, true);
  while(1){
	   vTaskDelay(1 / portTICK_RATE_MS);
	  collector_fn();
  //
  } 
}


void testCollectorCyl() {
  for (uint8_t i = 0; i < 30; i++) {
    digitalWrite(COLLECT_CYLINDER, HIGH);
    delay(500);
    digitalWrite(COLLECT_CYLINDER, LOW);
    delay(500);
  }
}

void relayStartupTest() {
  const uint8_t relays[] = { HOLD_CYLINDER, AIR_FLOW, COLLECT_CYLINDER, RELAY4, RELAY5, RELAY6 };
  for (uint8_t i = 0; i < 6; i++) {
    digitalWrite(relays[i], HIGH);
    delay(200);
    digitalWrite(relays[i], LOW);
  }
}

void setup() {

  initPixelBright();

  Serial.begin(115200);
  
  Serial.println("Starting up...");
  //setup_lcd();

  pinMode(START_SENSOR, INPUT);
  pinMode(CUTTER_CONFIRM, INPUT);
  pinMode(CYL_END_STROKE, INPUT);
  pinMode(PIN_INPUT4, INPUT);

  pinMode(HOLD_CYLINDER, OUTPUT);
  digitalWrite(HOLD_CYLINDER, LOW);
  pinMode(AIR_FLOW, OUTPUT);
  digitalWrite(AIR_FLOW, LOW);
  pinMode(COLLECT_CYLINDER, OUTPUT);
  digitalWrite(COLLECT_CYLINDER, LOW);
  pinMode(RELAY4, OUTPUT);
  digitalWrite(RELAY4, LOW);
  pinMode(RELAY5, OUTPUT);
  digitalWrite(RELAY5, LOW);
  pinMode(RELAY6, OUTPUT);
  digitalWrite(RELAY6, LOW);

  //relayStartupTest();
  //testCollectorCyl();

// init SPIFFS
  if(!SPIFFS.begin(true)){
    Serial.println(F("An Error has occurred while mounting SPIFFS"));
    return;
  }
  Serial.println(F("SPIFFS mounted successfully"));

  xMutex_dataTB = xSemaphoreCreateMutex();
		if( xMutex_dataTB == NULL )
		{
			Serial.println(F("Tbdata Mutex create faild."));
		}
		else{
			Serial.println(("Tbdata Mutex created."));
		}
  


Timer_idle_detect.interval = 10000;
Timer_idle_detect.previousMillis = millis();


// load config from SPIFFS
	ConfigManager :: configMode_enable = false;
	ConfigManager ::loadSystemConfig(structSysConfig);
  ConfigManager :: loadSystemData(structSysData);
	initWiFi_STA();
  
  uint8_t mac[6];
  WiFi.macAddress(mac);
	sprintf(macStr, "%02X:%02X:%02X:%02X:%02X:%02X", mac[0], mac[1], mac[2], mac[3], mac[4], mac[5]);
// Format the MAC address without colons and with underscores
  sprintf(device_id_macStr, "%02X%02X%02X%02X%02X%02X", mac[0], mac[1], mac[2], mac[3], mac[4], mac[5]);

  initWebServerTimers();
	initTimers();  
  
  initWebServices();


  xTaskCreatePinnedToCore(
            Task1code,  /* Task function. */
            "Task1",    /* name of task. */
            20000,      /* Stack size of task */
            NULL,       /* parameter of the task */
            5,          /* priority of the task */
            &Task1,     /* Task handle to keep track of created task */
            0);             

  // Stack sizes are in BYTES here, not words: ESP-IDF's xTaskCreate differs from
  // vanilla FreeRTOS on this. Task2 was 2000 B while logic_function() calls
  // Serial.printf_P, whose vsnprintf can take 300-600 B on its own — over the
  // edge once the state machine's own frames and the interrupt allowance are
  // added. Task3 was 1000 B, barely above configMINIMAL_STACK_SIZE (~768 B).
  // A FreeRTOS stack overflow aborts the CPU immediately, which is what the
  // unexplained stops look like.
  xTaskCreatePinnedToCore(
            Task2code,   /* Task function. */
            "Task2",     /* name of task. */
            10000,      /* Stack size of task (bytes) */
            NULL,        /* parameter of the task */
            1,           /* priority of the task */
            &Task2,      /* Task handle to keep track of created task */
            1);          /* pin task to core 1 */

  xTaskCreatePinnedToCore(
            Task3code,   /* Task function. */
            "Task3",     /* name of task. */
            4096,       /* Stack size of task (bytes) */
            NULL,        /* parameter of the task */
            1,           /* priority of the task */
            &Task3,      /* Task handle to keep track of created task */
            1);          /* pin task to core 1 */
}

void loop(){
  vTaskDelay(10 / portTICK_RATE_MS);
	 cleanClients();

    if(ConfigManager :: configMode_enable){
      pixel_configEn();
    }
    else{
            if(wifiStarted){

              if(wifiIPgot){

                if(tbConnected){
                    rainbow(5);
                }
                
                else{
                    pixel_server_unreacheble();
                }

              }
              else{
                Serial.println("no ip");
                    pixel_no_ip();
              }          
          }
          else{
                
                pixel_noWifi();
          }
    }
   

}
