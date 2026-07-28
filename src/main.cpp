
#include "Arduino.h"
#include "typex.h"
#include "web_server.h"
#include "ConfigManager.h"
#include "statments.h"
#include "esp_task_wdt.h"
#include "pinsx.h"
#include "web_server.h"
#include "pixelx.h"
#include "Task_functions.h"

// PrimeHive connectivity core — MQTT transport, chunked OTA, cfgIndex, portal.
#include "core/wifi_mqtt.h"
#include "core/wifi_com.h"
#include "core/wifi_creds.h"
#include "core/wifi_portal.h"
#include "core/cfgindex.h"
#include "core/led_status.h"
#include "core/OTA.h"
#include "core/aquasew_topics.h"
#include "core/domain_cmd.h"
#include "cutter_cmd.h"
#include "cutter_tele.h"

systemConfigTypedef_struct structSysConfig;
systemDataTypedef_struct structSysData;

char macStr[18];
char device_id_macStr[18];

TimerSW Timer_idle_detect;

// Machine-state globals. These lived in tbBroker.cpp, which was the transport
// AND the domain state holder; the transport moved to core/wifi_mqtt (which must
// stay domain-agnostic), so the state lands here with the rest of the globals.
//
// SINGLE-WRITER: Task2 is the only task that touches these — logic_function()
// and its handlers write them, cutter_tele_tick() reads them to build the frame.
// No lock is needed and none exists (the old xMutex_dataTB is gone: it was only
// ever taken on the reader side, so it protected nothing anyway). Do NOT write
// them from Task1; post a domain_cmd instead, or a read-modify-write on a
// counter can be silently lost.
//
// Task3 (the collector) drives relays only and touches none of this.
bool Prev_faulty_alarm_status = false;
bool Current_faulty_alarm_status = false;
bool prev_actRun = false, actRun = false;
bool data_updated_timeSeries = true;
bool data_updated_critical = true;
eMC_state prevMCstate = UNK;      // edge detector for the transition publish
eMC_state curruntMCstate = IDLE;

TaskHandle_t Task1;
TaskHandle_t Task2;
TaskHandle_t Task3;

//Task1code: MQTT / OTA / cfgIndex loop
void Task1code( void * pvParameters ){
  Serial.print("Task1 running on core ");
  Serial.println(xPortGetCoreID());
  esp_task_wdt_init(10, true);
  while(1){
	   vTaskDelay(10 / portTICK_RATE_MS);
	  if (ConfigManager::configMode_enable == false)
	  {
		   com_loop();
	  }
  }
}

//Task2code: cut-cycle state machine + the counters it owns
void Task2code( void * pvParameters ){
  Serial.print("Task2 running on core ");
  Serial.println(xPortGetCoreID());
  while(1){
	  vTaskDelay(1 / portTICK_RATE_MS);

	  // Inbound first, so a counter set or reset lands before the frame that
	  // reports it. Drains the queue fed by Task1 and by the WiFi event task.
	  cutter_cmd_tick();
	  cutter_day_rollover_tick();

	  logic_function();

	  // Task2 owns every counter and machine-state flag, so it is also what
	  // publishes them. Nothing crosses tasks except the finished JSON.
	  cutter_tele_tick();
  }
}

//Task3code: collector cylinder — parallel to the cut cycle, drives relays only
void Task3code( void * pvParameters ){
  Serial.print("Task3 running on core ");
  Serial.println(xPortGetCoreID());
  while(1){
	   vTaskDelay(1 / portTICK_RATE_MS);
	  collector_fn();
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

  pinMode(START_SENSOR, INPUT);
  pinMode(CUTTER_CONFIRM, INPUT);
  pinMode(CYL_END_STROKE, INPUT);
  // GPIO36 has no internal pull-up (input-only pin), so INPUT_PULLUP here is a
  // no-op — the config/portal button needs an external pull-up to 3V3.
  pinMode(PIN_PROGRAM, INPUT_PULLUP);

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

  config_init();      // mounts LittleFS (format on failure) + loads cfgIndex versions
  wifi_creds_init();  // /wifi.json, or the compile-time defaults on first boot

  // WiFi enrollment portal — PIN_PROGRAM held LOW for 3s, or the pending flag
  // set by the enter_portal RPC. NEVER RETURNS: it reboots on save or timeout.
  // Must run before any task is created, while nothing else touches the radio.
  if (portal_should_enter()) portal_run();

  ota_boot_check();   // latch the NVS marker from a prior OTA (success/aborted)
  led_status_begin();

Timer_idle_detect.interval = 10000;
Timer_idle_detect.previousMillis = millis();

  // A SHORT press (not held long enough for the portal above) enters the legacy
  // device-config AP, which serves the richer system_config.json editor that the
  // credential portal deliberately does not duplicate.
  if (!digitalRead(PIN_PROGRAM))
  {
	ConfigManager :: loadSystemConfig(structSysConfig);
	initWiFi_AP();
	ConfigManager :: configMode_enable = true;
  }
  else{
	ConfigManager :: configMode_enable = false;
	ConfigManager :: loadSystemConfig(structSysConfig);
	initWiFi_STA();   // core/wifi_com.cpp — reads creds from wifi_creds
  }

  uint8_t mac[6];
  WiFi.macAddress(mac);
	sprintf(macStr, "%02X:%02X:%02X:%02X:%02X:%02X", mac[0], mac[1], mac[2], mac[3], mac[4], mac[5]);
// Format the MAC address without colons and with underscores
  sprintf(device_id_macStr, "%02X%02X%02X%02X%02X%02X", mac[0], mac[1], mac[2], mac[3], mac[4], mac[5]);

  ConfigManager :: loadSystemData(structSysData);
  initWebServerTimers();

  domain_cmd_init();   // MQTT/event tasks -> Task2 command channel
  cutter_tele_init();  // publish timer + state-transition baseline
  initWebServices();

  // Transport last: topics_init() needs the MAC, and mqtt_setup() registers the
  // WiFi events + creates the TX/RX queues that Task1's com_loop() drains.
  topics_init();
  mqtt_setup();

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
	 // The whole connectivity state machine (connecting / WiFi up / cloud up /
	 // OTA) is one pixel driven by core/led_status. It replaces the pixelx
	 // block that used to live here, which polled WiFi/MQTT state directly.
	 led_status_tick();   // renders the status pixel; reads cached flags only
}
