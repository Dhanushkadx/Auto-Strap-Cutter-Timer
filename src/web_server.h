// web_server.h

#ifndef _WEB_SERVER_h
#define _WEB_SERVER_h

#include "typex.h"
#include "config.h"
#include "web_socket.h"
#include <Arduino.h>
#include <LittleFS.h>
#include <WiFi.h>
#include <ESPAsyncWebServer.h>
#include "ConfigManager.h"

#include <ArduinoJson.h>
#include "TimerSW.h"
#include "clockConfig.h"
#include <esp_wifi.h>

#define JSON_DOC_SIZE_DEVICE_DATA 15000
#define JSON_DOC_SIZE_USER_DATA 2048
extern int status_wifi;
// wifiStarted/wifiIPgot are declared in statments.h and defined in
// core/wifi_com.cpp; macStr/device_id_macStr likewise in main.cpp. espClient is
// gone with tbBroker — wifi_mqtt.cpp owns its own TLS client.
extern long previousMillis;
extern long interval;
extern const int HTTP_PORT;
extern StaticJsonDocument<JSON_DOC_SIZE_DEVICE_DATA> docz;
extern AsyncWebServer server;
extern AsyncWebSocket ws;

extern systemConfigTypedef_struct structSysConfig;
extern systemDataTypedef_struct structSysData;

void initWebServices();
void cleanClients();
void initWebSocket();
void initWebServer();
void initWiFi_AP();
// initWiFi_STA() and the three WiFi event handlers now live in core/wifi_com.h.

void initLittleFS();
void initWebServerTimers();
void onRootRequest(AsyncWebServerRequest *request);
void onGetRequest(AsyncWebServerRequest *request);
void onEvent(AsyncWebSocket *server, AsyncWebSocketClient *client, AwsEventType type, void *arg, uint8_t *data, size_t len);

#endif

