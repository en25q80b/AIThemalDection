/********************************************************************
 * V0.0.1: From Thermal V136
 *******************************************************************/
#include <Wire.h>
#include <WiFi.h>
#include <WiFiClient.h>
#include <ESPWebServerSecure.hpp>
// #include <WebServer.h>
#include <Update.h>
#include <PubSubClient.h>
#include <ArduinoJson.h>
#include <TaskScheduler.h>
#include <HTTPUpdate.h>

#include "MLX90640_API.h"
#include "MLX90640_I2C_Driver.h"
#include "esp_system.h"
#include "NVS.h"
#include "web.h"
#include "cert.h"
#include "private_key.h"
#include "FS.h"
#include <LittleFS.h>
#include "esplog.h"
#include "base64.h"
#include "mySNTP.h"
#define FORMAT_LITTLEFS_IF_FAILED true
#define HW_TEST 1
// GPIO Set
int LED_GREEN = 47;
int LED_DOOR = 5;
int S3_SDA = 42;
int S3_SCL = 2;
int led_door_cnt = 0;
int led_door_status = 0;
// define default
#define DEF_SSID "b26"
#define DEF_PASSWORD "90507057"
#define DEF_MQTT_SERVER "192.168.0.100"
#define DEF_MQTT_PORT "1883"
#define DEF_MQTT_TOPIC "aibe/sensor/99"
#define DEF_CHN_NUM "aibe_99"
#define DEF_STATION "default"
#define DEF_AREA "01"
#define DEF_UNIT "01"
#define DEF_DISPLAYNAME "default"
#define NVS_NAME "setting"
#define DEFAULT_NAME "DEFAULT_NAME"
#define FAILED_STR "FAILED_STR"
#define DEF_SYNC_SERVER "192.168.0.100"
#define DEF_SYNC_INTERVAL 3600 // 1 hour

const char *www_username = "admin";
const char *www_password = "admin";
uint8_t status_getframe = 0;
uint8_t status_getframe_cnt = 0;
char *ssid;
char *password;
char *empty_password = "empty";
char *mqtt_server;
int mqtt_port;
char *mqtt_topic;
char *mqtt_Message_topic;
char *hardwareTest_topic = "Thermal/HW_TEST/light";
char *Station;
char *Area;
char *Unit;
char *displayName;
char *chnlNum = "16";
char *UpdateURL = "http://192.168.0.1:8000/download";
char *verCode = "V2.0.3";
char *Sync_server;
int Sync_interval;
char *syncEnabled;
uint8_t flag_default_crt = 0;
uint8_t flag_valid_crt = 0;
uint8_t flag_live_send = 0;

uint8_t setting_reboot = 0;     // https set & wait reboot flag
uint8_t setting_reboot_cnt = 0; // https set & wait reboot flag
uint8_t upload_crt = 0;         // https set & wait reboot flag

String staticIP, gateway, subnet, ntpServer, staticIPset;
char mqtt_sync_topic[50];
char mqtt_FirmwareUpdate_topic[50];
// for setting
String wifi_setting;
String mqtt_setting;
String Network_setting;
String NTP_setting;

const long wdtTimeout = 120000; // time in ms to trigger the watchdog
hw_timer_t *timer = NULL;

const byte MLX90640_address = 0x33;

#define TA_SHIFT 8

static float mlx90640To[768];
paramsMLX90640 mlx90640;
int idx = 0, tmpcalc, tmpcnt, hbidx = 0, id1, id2, idc, id3, id4, rty = 0;
char outoutB[1542];
String networkSetup;
uint16_t mlx90640Frame[834];
unsigned long eend, heartBeat, ConnectGap, checkCrt, checkSync;
boolean wifiCon = false, mqttCon = false, wifi_firstCon = false, HoldMQTT;

ESPWebServerSecure serverr(443);
// WebServer serverr(80);
WiFiClient espClient;
PubSubClient client(espClient);

TaskHandle_t Core0Task;
void Task_0(void *params);

File root;
bool opened = false;

char WiFi_status = 'I';
char LastWiFi_status = 'I';
char MQTT_status = 'i';
char LastMQTT_status = 'i';

typedef enum
{
  LOG_STORAGE,
  LOG_PRINT
} LOG_SWITCH;

LOG_SWITCH log_switch;

// state report
typedef enum
{
  WiFi_MQTT_DISCONNECT,
  WiFi_RECONNCETING,
  MQTT_RECONNCETING,
  MQTT_CONNECT
} ESP32_STATE;

ESP32_STATE ESP32_state;

// status log storage parameter
#define LOG_INDEX_ADDRESS 100
#define LOG_START_ADDRESS 102
#define LOG_END_ADDRESS 165

uint16_t StatusLogIndex = 0;
char TMPchar = 'i';
char *WillMessage;
String LocalIP;
String MAC;

StaticJsonDocument<600> doc;

void sync_check_update(String data)
{
  // Deserialize the JSON document
  DeserializationError error = deserializeJson(doc, data);
  // Test if parsing succeeds.
  if (error)
  {
    Serial.print(F("deserializeJson() failed: "));
    Serial.println(error.c_str());
    return;
  }
  uint8_t is_update = false;
  const char *ws = doc["wifi_setting"];
  const char *ms = doc["mqtt_setting"];
  const char *ns = doc["Network_setting"];
  const char *ntps = doc["NTP_setting"];
  if (count_characters(ws, '%') == 2 && count_characters(ws, '^') == 1)
  {
    wifi_setting = String(ws);
    String tmp, tmptmp;
    int tmp_idx_h, tmp_idx_r;
    tmp_idx_h = wifi_setting.indexOf('%', 1);
    tmp_idx_r = wifi_setting.indexOf('^', 1);
    tmp = wifi_setting.substring(1, tmp_idx_h);
    // ssid
    if (tmp != "" && strcmp(ssid, tmp.c_str()) != 0)
    {
      is_update = true;
      writeNVS("ssid", tmp);
    }
    // password
    tmp = wifi_setting.substring(tmp_idx_h + 1, tmp_idx_r);
    if (tmp == "")
    {
      if (strcmp(password, "empty") != 0)
      {
        is_update = true;
        writeNVS("password", "empty");
      }
    }
    else
    {
      if (strcmp(password, tmp.c_str()) != 0)
      {
        is_update = true;
        writeNVS("password", tmp);
      }
    }
  }
  if (count_characters(ms, '%') == 6 && count_characters(ms, '^') == 1)
  {
    mqtt_setting = String(ms);
    String tmp, tmptmp;
    int tmp_idx_h, tmp_idx_r, idx;
    tmp_idx_h = mqtt_setting.indexOf('%', 1);
    tmp_idx_r = mqtt_setting.indexOf('%', tmp_idx_h + 1);
    tmp = mqtt_setting.substring(1, tmp_idx_h);
    // broker
    idx = tmp.indexOf(':', 0);
    tmptmp = tmp.substring(0, idx);
    tmp = tmp.substring(idx + 1, tmp.length());
    if (tmptmp != "" && strcmp(mqtt_server, tmptmp.c_str()) != 0)
    {
      is_update = true;
      writeNVS("mqtt_server", tmptmp);
    }
    if (tmp != "" && (mqtt_port != tmp.toInt()))
    {
      is_update = true;
      writeNVS("mqtt_port", tmp);
    }
    // topic
    tmp = mqtt_setting.substring(tmp_idx_h + 1, tmp_idx_r);
    if (tmp != "" && strcmp(mqtt_topic, tmp.c_str()) != 0)
    {
      is_update = true;
      writeNVS("mqtt_topic", tmp);
    }
    tmp_idx_h = mqtt_setting.indexOf('%', tmp_idx_r + 1);
    // Station
    tmp = mqtt_setting.substring(tmp_idx_r + 1, tmp_idx_h);
    if (tmp != "" && strcmp(Station, tmp.c_str()) != 0)
    {
      is_update = true;
      writeNVS("Station", tmp);
    }
    tmp_idx_r = mqtt_setting.indexOf('%', tmp_idx_h + 1);
    // Area
    tmp = mqtt_setting.substring(tmp_idx_h + 1, tmp_idx_r);
    if (tmp != "" && strcmp(Area, tmp.c_str()) != 0)
    {
      is_update = true;
      writeNVS("Area", tmp);
    }
    tmp_idx_h = mqtt_setting.indexOf('%', tmp_idx_r + 1);
    // Unit
    tmp = mqtt_setting.substring(tmp_idx_r + 1, tmp_idx_h);
    if (tmp != "" && strcmp(Unit, tmp.c_str()) != 0)
    {
      is_update = true;
      writeNVS("Unit", tmp);
    }
    tmp_idx_r = mqtt_setting.indexOf('^', tmp_idx_h + 1);
    // displayname
    tmp = mqtt_setting.substring(tmp_idx_h + 1, tmp_idx_r);
    int tmp_len;
    unsigned char *encoded = base64_encode((unsigned char *)tmp.c_str(), strlen(tmp.c_str()), &tmp_len);
    if (tmp != "" && strcmp(displayName, (char *)encoded) != 0)
    {
      is_update = true;
      writeNVS("displayName", String((char *)encoded));
    }
  }
  if (count_characters(ns, '%') == 4 && count_characters(ns, '^') == 1)
  {
    Network_setting = String(ns);
    IPAddress check;
    String tmp, tmptmp;
    int tmp_idx_h, tmp_idx_r;
    tmp_idx_h = Network_setting.indexOf('%', 1);
    tmp_idx_r = Network_setting.indexOf('%', tmp_idx_h + 1);
    tmp = Network_setting.substring(1, tmp_idx_h);
    if (tmp != "" && staticIPset != tmp)
    {
      is_update = true;
      writeNVS("staticIPset", tmp);
    }
    tmp = Network_setting.substring(tmp_idx_h + 1, tmp_idx_r);
    if (check.fromString(tmp) && staticIP != tmp)
    {
      is_update = true;
      writeNVS("staticIP", tmp);
    }
    tmp_idx_h = Network_setting.indexOf('%', tmp_idx_r + 1);
    tmp = Network_setting.substring(tmp_idx_r + 1, tmp_idx_h);
    if (check.fromString(tmp) && subnet != tmp)
    {
      is_update = true;
      writeNVS("subnet", tmp);
    }
    tmp_idx_r = Network_setting.indexOf('^', tmp_idx_h + 1);
    tmp = Network_setting.substring(tmp_idx_h + 1, tmp_idx_r);
    if (check.fromString(tmp) && gateway != tmp)
    {
      is_update = true;
      writeNVS("gateway", tmp);
    }
  }
  if (count_characters(ntps, '%') == 1 && count_characters(ntps, '^') == 1)
  {
    NTP_setting = String(ntps);
    String tmp;
    int tmp_idx_h = NTP_setting.indexOf('^', 1);
    tmp = NTP_setting.substring(1, tmp_idx_h);
    if (tmp != "" && ntpServer != tmp)
    {
      is_update = true;
      writeNVS("ntpServer", tmp);
    }
  }
  if (is_update)
  {
    esp_log(LittleFS, "Server Sync,config update. restart.");
    ESP.restart();
  }
  else
  {
    esp_log(LittleFS, "Server Sync,config no update required.");
  }
}
// Server http sync data
void fw_update_post(int status)
{
  String payload;
  HTTPClient http;
  char sync_url[100];
  uint8_t macAddr[6];
  WiFi.macAddress(macAddr);
  sprintf(sync_url, "http://%s/server/api/thermal/%02X%02X%02X%02X%02X%02X/upgradeStatus", Sync_server, macAddr[0], macAddr[1], macAddr[2], macAddr[3], macAddr[4], macAddr[5]);
  http.begin(sync_url);
  http.addHeader("Content-Type", "application/json"); // Specify content-type header
  payload = "{\"status\":" + String(status) + "}";
  int httpCode = http.POST(payload);
  http.end();
  Serial.println(httpCode);
}
// Server http sync data
void Sync_Config()
{
  HTTPClient http;
  char sync_url[100];
  uint8_t macAddr[6];
  WiFi.macAddress(macAddr);
  sprintf(sync_url, "http://%s/server/api/thermal/%02X%02X%02X%02X%02X%02X", Sync_server, macAddr[0], macAddr[1], macAddr[2], macAddr[3], macAddr[4], macAddr[5]);
  http.begin(sync_url);
  int httpCode = http.GET();
  if (httpCode != 404)
  {
    String payload = http.getString();
    sync_check_update(payload);
  }
  http.end();
}

// HTTP handle
void handleMainPage()
{
  if (!serverr.authenticate(www_username, www_password))
  {
    esp_log(LittleFS, "handleMainPage() Authentication Failed.");
    return serverr.requestAuthentication(BASIC_AUTH, "Custom Auth Realm", "Authentication Failed");
  }
  serverr.sendHeader("Strict-Transport-Security", "max-age=604800; includeSubDomains; preload;");
  serverr.sendHeader("X-Content-Type-Options", "nosniff;");
  serverr.sendHeader("Cache-Control", "no-cache;no-store;must-revalidate");
  serverr.sendHeader("content-security-policy", "default-src 'none';form-action 'none'; script-src 'none';frame-ancestors 'none';connect-src 'self';");
  String serverMainPage_1 = "<p>Current: ";
  String serverMainPage_2 = "<br><a href=\"../marap\" class=\"button\"><button>setting</button></a><br>";
  serverr.send(200, "text/html", serverMainPage_1 + String(verCode) + serverMainPage_2);
  esp_log(LittleFS, "handleMainPage() Someone visited.");
}

void handleMaintenancePage()
{
  if (!serverr.authenticate(www_username, www_password))
  {
    esp_log(LittleFS, "handleMainPage() Authentication Failed.");
    return serverr.requestAuthentication(BASIC_AUTH, "Custom Auth Realm", "Authentication Failed");
  }
  serverr.sendHeader("Strict-Transport-Security", "max-age=604800; includeSubDomains; preload;");
  serverr.sendHeader("X-Content-Type-Options", "nosniff;");
  serverr.sendHeader("Cache-Control", "no-cache;no-store;must-revalidate");
  serverr.sendHeader("content-security-policy", "default-src 'none';form-action 'self'; script-src 'self' 'nonce-maraphandle'; base-uri 'none'; frame-ancestors 'none';connect-src 'self';");
  // POST set Action
  if (serverr.arg("set") == "save")
  {
    if (serverr.hasArg("syncEnabled") && serverr.hasArg("syncServer") && serverr.hasArg("syncInterval"))
    {
      IPAddress check;      
      if (check.fromString(serverr.arg("syncServer")))
      {
        writeNVS("syncEnabled", serverr.arg("syncEnabled"));
        writeNVS("syncServer", serverr.arg("syncServer"));
        if (serverr.arg("syncInterval").toInt() > 0)
        {
          writeNVS("syncInterval", serverr.arg("syncInterval"));
        }
      }
      serverr.send(200, "text/html", "Parameters set. Reboot.");
      setting_reboot = 1;
      esp_log(LittleFS, "handleMaintenancePage() Maintenance setting changed.");
    }
  }
  if (strcmp(syncEnabled, "true") == 0)
  {
    serverr.send(200, "text/html", syncForm1 + sync_t + syncForm3 + String(Sync_server) + syncForm4 + String(Sync_interval) + syncForm5);
    esp_log(LittleFS, "handleMaintenancePage() Someone visited.");
  }
  else
  {
    serverr.send(200, "text/html", syncForm1 + sync_f + syncForm3 + String(Sync_server) + syncForm4 + String(Sync_interval) + syncForm5);
    esp_log(LittleFS, "handleMaintenancePage() Someone visited.");
  }
}

void handleParam()
{
  int returnCode = 200;
  if (!serverr.authenticate(www_username, www_password))
  {
    esp_log(LittleFS, "handleParam() Authentication Failed.");
    return serverr.requestAuthentication(BASIC_AUTH, "Custom Auth Realm", "Authentication Failed");
  }
  serverr.sendHeader("Strict-Transport-Security", "max-age=604800; includeSubDomains; preload;");
  serverr.sendHeader("X-Content-Type-Options", "nosniff;");
  serverr.sendHeader("Cache-Control", "no-cache;no-store;must-revalidate");
  serverr.sendHeader("content-security-policy", "default-src 'none';form-action 'self'; script-src 'self' 'nonce-maraphandle'; base-uri 'none'; frame-ancestors 'none';connect-src 'self';");
  // POST set Action
  if (serverr.arg("set") == "setWifi")
  {
    if (serverr.hasArg("ssid") && serverr.hasArg("pwd") && serverr.arg("ssid") != "")
    {
      esp_log(LittleFS, "handleParam() Wifi or IP setting changed.");
      writeNVS("ssid", serverr.arg("ssid"));
      if (serverr.arg("pwd") == "")
        writeNVS("password", "empty");
      else
        writeNVS("password", serverr.arg("pwd"));
      if (serverr.arg("staticIPset") == "false")
      {
        writeNVS("staticIPset", serverr.arg("staticIPset"));
      }
      else if (serverr.hasArg("staticIP") && serverr.hasArg("subnet") && serverr.hasArg("gateway") && serverr.arg("staticIPset") == "true")
      {
        IPAddress check;
        if (check.fromString(serverr.arg("staticIP")) && check.fromString(serverr.arg("subnet")) && check.fromString(serverr.arg("gateway")))
        {
          writeNVS("staticIPset", serverr.arg("staticIPset"));
          writeNVS("staticIP", serverr.arg("staticIP"));
          writeNVS("subnet", serverr.arg("subnet"));
          writeNVS("gateway", serverr.arg("gateway"));
        }
        else
        {          
          serverr.send(400, "text/html", "Bad Request...");
          esp_log(LittleFS, "handleParam() IP setting error.");
        }
      }
      else
      {        
        serverr.send(400, "text/html", "Bad Request...");
        esp_log(LittleFS, "handleParam() Wifi setting error.");
      }
      serverr.send(200, "text/html", "Parameters set. Reboot.");
      setting_reboot = 1;
    }
  }
  else if (serverr.arg("set") == "setMQTT")
  {
    if (serverr.hasArg("broker") && serverr.hasArg("topic") && serverr.arg("broker") != "" && serverr.arg("topic") != "" &&
        serverr.hasArg("Station") && serverr.hasArg("Area") && serverr.arg("Station") != "" && serverr.arg("Area") != "" &&
        serverr.hasArg("Unit") && serverr.hasArg("displayName") && serverr.arg("Unit") != "" && serverr.arg("displayName") != "")
    {      
      String tmpbroker = serverr.arg("broker");
      int idc = 0;
      idc = tmpbroker.indexOf(':', 1);
      writeNVS("mqtt_server", tmpbroker.substring(0, idc));
      writeNVS("mqtt_port", tmpbroker.substring(idc + 1, tmpbroker.length()));
      writeNVS("mqtt_topic", serverr.arg("topic"));
      writeNVS("Station", serverr.arg("Station"));
      writeNVS("Area", serverr.arg("Area"));
      writeNVS("Unit", serverr.arg("Unit"));
      int tmp_len;
      unsigned char *encoded = base64_encode((unsigned char *)serverr.arg("displayName").c_str(), strlen(serverr.arg("displayName").c_str()), &tmp_len);
      writeNVS("displayName", String((char *)encoded));
      free(encoded);
      serverr.send(200, "text/html", "Parameters set. Reboot.");
      setting_reboot = 1;
      esp_log(LittleFS, "handleParam() MQTT setting changed.");
    }
    else
    {
      esp_log(LittleFS, "handleParam() MQTT setting error.");
      returnCode = 400;
    }
  }
  else if (serverr.arg("set") == "SetNTP")
  {
    if (serverr.hasArg("ntpServer") && serverr.arg("ntpServer") != "")
    {
      esp_log(LittleFS, "handleParam() NTP setting changed.");
      ntpServer = serverr.arg("ntpServer");
      writeNVS("ntpServer", ntpServer);
      configMySNTP(ntpServer.c_str());
      returnCode = 200;
    }
    else
    {
      esp_log(LittleFS, "handleParam() NTP setting error.");
      returnCode = 400;
    }
  }
  else if (serverr.arg("set") == "SyncTime")
  {
    esp_log(LittleFS, "handleParam() NTP SyncTime.");
    configMySNTP(ntpServer.c_str());
  }
  else if (serverr.arg("set") == "restart")
  {    
    serverr.send(200, "text/html", "Reboot.");
    setting_reboot = 1;
    esp_log(LittleFS, "handleParam() Reboot.");
  }

  if (returnCode == 400)
    serverr.send(400, "text/html", "Bad Request...");
  if (staticIPset == "true")
  {
    int tmp_len;
    unsigned char *displayName_decode = base64_decode((unsigned char *)displayName, strlen(displayName), &tmp_len);
    char server_tmp[30];
    struct tm timeinfo;
    getLocalTime(&timeinfo);
    char time_tmp[20];
    strftime(time_tmp, sizeof(time_tmp), "%m-%d-%Y %H:%M:%S", &timeinfo);
    sprintf(server_tmp, "%s:%d", mqtt_server, mqtt_port);
    unsigned char *server_tmp_encode = base64_encode((unsigned char *)server_tmp, strlen(server_tmp), &tmp_len);
    char ntpServer_tmp[30];
    strcpy(ntpServer_tmp, ntpServer.c_str());
    unsigned char *ntpServer_tmp_encode = base64_encode((unsigned char *)ntpServer_tmp, ntpServer.length(), &tmp_len);
    String response = testForm + String(ssid) + testForm1 + String(password) + testForm2 + testForm3_t + testForm4 + String(staticIP) + testForm5 + String(subnet) + testForm6 + String(gateway) + testForm7 +
                      String((char *)server_tmp_encode) + testForm8 + String(mqtt_topic) + testForm9 + String(Station) + testForm10 + String(Area) + testForm11 + String(Unit) + testForm12 + String((char *)displayName) +
                      testForm13 + String((char *)ntpServer_tmp_encode) + testForm14 + String(time_tmp) + testForm15;
    free(server_tmp_encode);
    free(ntpServer_tmp_encode);
    free(displayName_decode);
    serverr.send(200, "text/html", response);
  }
  else
  {
    int tmp_len;
    unsigned char *displayName_decode = base64_decode((unsigned char *)displayName, strlen(displayName), &tmp_len);
    char server_tmp[30];
    struct tm timeinfo;
    getLocalTime(&timeinfo);
    char time_tmp[20];
    strftime(time_tmp, sizeof(time_tmp), "%m-%d-%Y %H:%M:%S", &timeinfo);
    sprintf(server_tmp, "%s:%d", mqtt_server, mqtt_port);
    unsigned char *server_tmp_encode = base64_encode((unsigned char *)server_tmp, strlen(server_tmp), &tmp_len);
    char ntpServer_tmp[30];
    strcpy(ntpServer_tmp, ntpServer.c_str());
    unsigned char *ntpServer_tmp_encode = base64_encode((unsigned char *)ntpServer_tmp, ntpServer.length(), &tmp_len);
    String response = testForm + String(ssid) + testForm1 + String(password) + testForm2 + testForm3_f + testForm4 + String(staticIP) + testForm5 + String(subnet) + testForm6 + String(gateway) + testForm7 +
                      String((char *)server_tmp_encode) + testForm8 + String(mqtt_topic) + testForm9 + String(Station) + testForm10 + String(Area) + testForm11 + String(Unit) + testForm12 + String((char *)displayName) +
                      testForm13 + String((char *)ntpServer_tmp_encode) + testForm14 + String(time_tmp) + testForm15;
    free(server_tmp_encode);
    free(ntpServer_tmp_encode);
    free(displayName_decode);
    serverr.send(200, "text/html", response);
  }
}

String printDirectory(File dir, int numTabs)
{
  String response = "";
  dir.rewindDirectory();
  while (true)
  {
    File entry = dir.openNextFile();
    if (!entry)
    {
      // no more files
      break;
    }
    for (uint8_t i = 0; i < numTabs; i++)
    {
      Serial.print('\t'); // we'll have a nice indentation
    }
    // Recurse for directories, otherwise print the file size
    if (entry.isDirectory())
    {
      printDirectory(entry, numTabs + 1);
    }
    else
    {
      if (String(entry.name()).indexOf("key") == -1)
      {
        response += String("<a href='") + String(entry.name()) + String("'>") + String(entry.name()) + String("</a>") + String("</br>");
      }
    }
    entry.close();
  }
  int path_num = readNVS("logfile", "1").toInt();

  return String("Now logfile:") + String(path_num) + String("</br>List files:</br>") + response + String("</br></br> Upload file:") + serverIndex_FS;
}

void handleFS()
{
  if (!serverr.authenticate(www_username, www_password))
  {
    esp_log(LittleFS, "handleFS() Authentication Failed.");
    return serverr.requestAuthentication(BASIC_AUTH, "Custom Auth Realm", "Authentication Failed");
  }  
  serverr.sendHeader("Strict-Transport-Security", "max-age=604800; includeSubDomains; preload;");
  serverr.sendHeader("X-Content-Type-Options", "nosniff;");
  serverr.sendHeader("Cache-Control", "no-cache;no-store;must-revalidate");
  serverr.sendHeader("content-security-policy", "default-src 'none';form-action 'self'; script-src 'self' 'nonce-uploadFS';base-uri 'none';frame-ancestors 'none';connect-src 'self';");
  root = LittleFS.open("/");
  String res = printDirectory(root, 0);
  serverr.send(200, "text/html", res);
  esp_log(LittleFS, "handleFS() Someone visited.");
}

void handleFSUpload()
{  
  serverr.send(200);
  esp_log(LittleFS, "handleFSUpload() Upload has been started.");
}
void handleFSUploadFile()
{
  HTTPUpload &upload = serverr.upload();
  if (upload.status == UPLOAD_FILE_START)
  {
    if (opened == false)
    {
      opened = true;
      root = LittleFS.open((String("/") + upload.filename).c_str(), FILE_WRITE);
      if (!root)
      {
        Serial.println("- failed to open file for writing");
      }
    }
  }
  else if (upload.status == UPLOAD_FILE_WRITE)
  {
    if (root.write(upload.buf, upload.currentSize) != upload.currentSize)
    {
      Serial.println("- failed to write");
    }
  }
  else if (upload.status == UPLOAD_FILE_END)
  {
    Serial.printf("upload total %d bytes\n", upload.totalSize);
    if (root) // If the file was successfully created
    {
      root.close(); // Close the file again     
      serverr.sendHeader("Strict-Transport-Security", "max-age=604800; includeSubDomains; preload;");
      serverr.sendHeader("X-Content-Type-Options", "nosniff;");
      serverr.sendHeader("Cache-Control", "no-cache;no-store;must-revalidate");
      serverr.sendHeader("content-security-policy", "default-src 'none';form-action 'self';script-src 'self' 'nonce-uploadFS';base-uri 'none';frame-ancestors 'none';connect-src 'self';");
      serverr.sendHeader("Location", "/handleFS"); // Redirect the client to the success page
      serverr.send(303);
      opened = false;
       esp_log(LittleFS, "handleFSUploadFile() UPLOAD_FILE_END.");
    }
    else
    {
      serverr.send(500, "text/plain", "500: couldn't create file");
    }
    opened = false;
  }
}

void loadFromFS(String path)
{
  path.toLowerCase();
  if (!LittleFS.exists(path.c_str()))
  {
    serverr.sendHeader("Strict-Transport-Security", "max-age=604800; includeSubDomains; preload;");
    serverr.sendHeader("X-Content-Type-Options", "nosniff;");
    serverr.sendHeader("Cache-Control", "no-cache;no-store;must-revalidate");
    serverr.sendHeader("content-security-policy", "default-src 'none';form-action 'none'; script-src 'none';frame-ancestors 'none';connect-src 'self';");
    serverr.sendHeader("Location", "/"); // Redirect the client to the success page
    String serverMainPage_1 = "<p>Current: ";
    String serverMainPage_2 = "<br><a href=\"../marap\" class=\"button\"><button>setting</button></a><br>";
    serverr.send(200, "text/html", serverMainPage_1 + String(verCode) + serverMainPage_2);
  }
  else if (path.endsWith("/"))
  {
    serverr.send(400, "text/html", "Bad Request");
  }
  else
  {
    String crt_CN = "", crt_C = "", crt_ST = "", crt_O = "", crt_L = "", crt_OU = "", response = "", expiration_date = "", generation_date = "";
    File file = LittleFS.open(path.c_str());
    int idx = 0, idx_end = 0;
    int file_length = file.size();
    uint8_t *crtkey;
    Serial.printf("\r\nReading file: %s , size: %d\r\n", path.c_str(), file_length);
    crtkey = (uint8_t *)malloc(file_length);
    if (crtkey == NULL) // Failed to allocate memory
    {
      serverr.send(404, "text/html", "Error: unable to open file.\n");
    }
    else if (!file || file.isDirectory() || (path.indexOf("key") != -1))
    {
      serverr.send(404, "text/html", "Error: unable to open file.\n");
    }
    else if (file && !(file.isDirectory()) && (path.indexOf("crt") != -1))
    {
      while (file.available())
      {
        crtkey[idx] = file.read();
        idx++;
      }
      file.close();
      idx = 0;
      idx_end = 0;
      // CN
      for (int i = 0; i < file_length; i++)
      {
        if (crtkey[i] == 0x06 && crtkey[i + 1] == 0x03 && crtkey[i + 2] == 0x55 && crtkey[i + 3] == 0x04 && crtkey[i + 4] == 0x03 && crtkey[i + 5] == 0x0c)
        {
          idx = i + 7;
          idx_end = idx + int(crtkey[i + 6]);
          i = file_length;
        }
      }
      if (idx != 0 && idx_end != 0)
      {
        for (int i = idx; i < idx_end; i++)
        {
          crt_CN += String(char(crtkey[i]));
        }
      }
      else
      {
        crt_CN = "Read failed!";
      }
      idx = 0;
      idx_end = 0;
      // TW
      for (int i = 0; i < file_length; i++)
      {
        if (crtkey[i] == 0x06 && crtkey[i + 1] == 0x03 && crtkey[i + 2] == 0x55 && crtkey[i + 3] == 0x04 && crtkey[i + 4] == 0x06 && crtkey[i + 5] == 0x13)
        {
          idx = i + 7;
          idx_end = idx + int(crtkey[i + 6]);
          i = file_length;
        }
      }
      if (idx != 0 && idx_end != 0)
      {
        for (int i = idx; i < idx_end; i++)
        {
          crt_C += String(char(crtkey[i]));
        }
      }
      else
      {
        crt_C = "Read failed!";
      }
      idx = 0;
      idx_end = 0;
      // Taiwan
      for (int i = 0; i < file_length; i++)
      {
        if (crtkey[i] == 0x06 && crtkey[i + 1] == 0x03 && crtkey[i + 2] == 0x55 && crtkey[i + 3] == 0x04 && crtkey[i + 4] == 0x08 && crtkey[i + 5] == 0x0c)
        {
          idx = i + 7;
          idx_end = idx + int(crtkey[i + 6]);
          i = file_length;
        }
      }
      if (idx != 0 && idx_end != 0)
      {
        for (int i = idx; i < idx_end; i++)
        {
          crt_ST += String(char(crtkey[i]));
        }
      }
      else
      {
        crt_ST = "Read failed!";
      }
      idx = 0;
      idx_end = 0;
      // Taipei
      for (int i = 0; i < file_length; i++)
      {
        if (crtkey[i] == 0x06 && crtkey[i + 1] == 0x03 && crtkey[i + 2] == 0x55 && crtkey[i + 3] == 0x04 && crtkey[i + 4] == 0x07 && crtkey[i + 5] == 0x0c)
        {
          idx = i + 7;
          idx_end = idx + int(crtkey[i + 6]);
          i = file_length;
        }
      }
      if (idx != 0 && idx_end != 0)
      {
        for (int i = idx; i < idx_end; i++)
        {
          crt_L += String(char(crtkey[i]));
        }
      }
      else
      {
        crt_L = "Read failed!";
      }
      idx = 0;
      idx_end = 0;
      // Organization (O)
      for (int i = 0; i < file_length; i++)
      {
        if (crtkey[i] == 0x06 && crtkey[i + 1] == 0x03 && crtkey[i + 2] == 0x55 && crtkey[i + 3] == 0x04 && crtkey[i + 4] == 0x0a && crtkey[i + 5] == 0x0c)
        {
          idx = i + 7;
          idx_end = idx + int(crtkey[i + 6]);
          i = file_length;
        }
      }
      if (idx != 0 && idx_end != 0)
      {
        for (int i = idx; i < idx_end; i++)
        {
          crt_O += String(char(crtkey[i]));
        }
      }
      else
      {
        crt_O = "Read failed!";
      }
      idx = 0;
      idx_end = 0;
      // MLB Software
      for (int i = 0; i < file_length; i++)
      {
        if (crtkey[i] == 0x06 && crtkey[i + 1] == 0x03 && crtkey[i + 2] == 0x55 && crtkey[i + 3] == 0x04 && crtkey[i + 4] == 0x0b && crtkey[i + 5] == 0x0c)
        {
          idx = i + 7;
          idx_end = idx + int(crtkey[i + 6]);
          i = file_length;
        }
      }
      if (idx != 0 && idx_end != 0)
      {
        for (int i = idx; i < idx_end; i++)
        {
          crt_OU += String(char(crtkey[i]));
        }
      }
      else
      {
        crt_OU = "Read failed!";
      }
      idx = 0;
      idx_end = 0;
      // expiration_date
      for (int i = 0; i < file_length; i++)
      {
        if (crtkey[i] == 0x30 && crtkey[i + 1] == 0x1e && crtkey[i + 2] == 0x17)
        {
          idx = i + 4;
          idx_end = idx + 6;
          i = file_length;
        }
      }
      if (idx != 0 && idx_end != 0)
      {
        generation_date += "20";
        for (int i = idx; i < idx_end; i++)
        {
          generation_date += String(char(crtkey[i]));
        }
      }
      else
      {
        generation_date = "Read failed!";
      }
      idx = 0;
      idx_end = 0;
      // generation_date
      for (int i = 0; i < file_length; i++)
      {
        if (crtkey[i] == 0x5a && crtkey[i + 1] == 0x17)
        {
          idx = i + 3;
          idx_end = idx + 6;
          i = file_length;
        }
      }
      if (idx != 0 && idx_end != 0)
      {
        expiration_date += "20";
        for (int i = idx; i < idx_end; i++)
        {
          expiration_date += String(char(crtkey[i]));
        }
      }
      else
      {
        expiration_date = "Read failed!";
      }
      free(crtkey);
      response = "<p>Certification information</p><p>CN:" + crt_CN + "</p><p>C:" + crt_C + "</p><p>ST:" + crt_ST + "</p><p>L:" + crt_L + "</p><p>O:" + crt_O + "</p><p>OU:" + crt_OU + "</p><p>generation date:" + generation_date + "</p><p>expiration date:" + expiration_date + "</p><p><a href=\"../handleFS\" class=\"button\"><button>back</button></a></p>";

      serverr.sendHeader("Strict-Transport-Security", "max-age=604800; includeSubDomains; preload;");
      serverr.sendHeader("X-Content-Type-Options", "nosniff;");
      serverr.sendHeader("Cache-Control", "no-cache;no-store;must-revalidate");
      serverr.sendHeader("content-security-policy", "default-src 'none';form-action 'self'; script-src 'none' ;base-uri 'none';frame-ancestors 'none';connect-src 'self';");
      serverr.send(200, "text/html", response);
    }
    // esplog
    else if (file && !(file.isDirectory()) && (path.indexOf("esplog") != -1))
    {
      while (file.available())
      {
        crtkey[idx] = file.read();
        if (crtkey[idx] == '\n')
          response += "<br>";
        else
          response += String(char(crtkey[idx]));
        idx++;
      }
      file.close();
      free(crtkey);
      serverr.send(200, "text/html", response);
    }
  }
}

void handleNotFound()
{
  if (!serverr.authenticate(www_username, www_password))
  {
    esp_log(LittleFS, "handleNotFound() Someone visited.");
    return serverr.requestAuthentication(BASIC_AUTH, "Custom Auth Realm", "Authentication Failed");
  }  
  loadFromFS(serverr.uri());
  esp_log(LittleFS, "handleNotFound() Open loadFromFS.");
}

// HTTP handle end

// 20230301 Ziv check cert timeout in runtime
uint8_t check_cert_is_timeout(unsigned char *tmp, unsigned int len)
{
  int year = 0, month = 0, day = 0;
  timeval currentTime;
  gettimeofday(&currentTime, NULL);
  tm *local_tm = localtime(&currentTime.tv_sec);

  for (int i = 0; i < len; i++)
  {
    // find 0x1e 17 0d 230210093033 0x5a 17 0d 230211093033 0x5a
    if (tmp[i] == 0x5a && tmp[i + 1] == 0x17 && tmp[i + 2] == 0x0d)
    {
      year = (tmp[i + 3] - '0') * 10 + (tmp[i + 4] - '0') + 2000;
      month = (tmp[i + 5] - '0') * 10 + (tmp[i + 6] - '0');
      day = (tmp[i + 7] - '0') * 10 + (tmp[i + 8] - '0');
    }
  }
  if (((local_tm->tm_year + 1900) >= year))
  {
    esp_log(LittleFS, "check_cert certificate expired.");
    return true;
  }
  else if (((local_tm->tm_year + 1900) == year) && ((local_tm->tm_mon + 1) >= month))
  {
    esp_log(LittleFS, "check_cert certificate expired.");
    return true;
  }
  else if (((local_tm->tm_year + 1900) == year) && ((local_tm->tm_mon + 1) == month) && ((local_tm->tm_mday) >= day))
  {
    esp_log(LittleFS, "check_cert certificate expired.");
    return true;
  }
  return false;
}

void IRAM_ATTR resetModule()
{
  esp_log(LittleFS, "resetModule() reboot.");
  ets_printf("reboot\n");
  esp_restart();
}

void loadNVSConfig()
{
  String tmp;
  // logfile select
  if (!checkNVS("logfile"))
  {
    writeNVS("logfile", "1");
  }
  if (checkNVS("ssid"))
  {
    tmp = readNVS("ssid", FAILED_STR);
    ssid = new char[tmp.length() + 1];
    strcpy(ssid, tmp.c_str());
  }
  else
  {
    writeNVS("ssid", DEF_SSID);
    tmp = readNVS("ssid", FAILED_STR);
    ssid = new char[tmp.length() + 1];
    strcpy(ssid, tmp.c_str());
  }

  if (checkNVS("password"))
  {
    tmp = readNVS("password", FAILED_STR);
    password = new char[tmp.length() + 1];
    strcpy(password, tmp.c_str());
  }
  else
  {
    writeNVS("password", DEF_PASSWORD);
    tmp = readNVS("password", FAILED_STR);
    password = new char[tmp.length() + 1];
    strcpy(password, tmp.c_str());
  }
  if (checkNVS("mqtt_server"))
  {
    tmp = readNVS("mqtt_server", FAILED_STR);
    mqtt_server = new char[tmp.length() + 1];
    strcpy(mqtt_server, tmp.c_str());
  }
  else
  {
    writeNVS("mqtt_server", DEF_MQTT_SERVER);
    tmp = readNVS("mqtt_server", FAILED_STR);
    mqtt_server = new char[tmp.length() + 1];
    strcpy(mqtt_server, tmp.c_str());
  }
  if (checkNVS("mqtt_port"))
  {
    mqtt_port = readNVS("mqtt_port", FAILED_STR).toInt();
  }
  else
  {
    writeNVS("mqtt_port", DEF_MQTT_PORT);
    mqtt_port = readNVS("mqtt_port", DEF_MQTT_PORT).toInt();
  }
  if (checkNVS("mqtt_topic"))
  {
    tmp = readNVS("mqtt_topic", FAILED_STR);
    mqtt_topic = new char[tmp.length() + 1];
    strcpy(mqtt_topic, tmp.c_str());
    String tmptmp = readNVS("mqtt_topic", FAILED_STR);
    int tmpchnl = tmptmp.lastIndexOf('/');
    String chnum = tmptmp.substring(tmpchnl + 1);
    tmptmp = "aibe_" + chnum;
    chnlNum = new char[tmptmp.length() + 1];
    strcpy(chnlNum, tmptmp.c_str());
  }
  else
  {
    writeNVS("mqtt_topic", DEF_MQTT_TOPIC);
    strcpy(mqtt_topic, readNVS("mqtt_topic", FAILED_STR).c_str());
    strcpy(chnlNum, DEF_CHN_NUM);
  }
  if (checkNVS("Station") && checkNVS("Area") && checkNVS("Unit") && checkNVS("displayName"))
  {
    tmp = readNVS("Station", DEF_STATION);
    Station = new char[tmp.length() + 1];
    strcpy(Station, tmp.c_str());
    tmp = readNVS("Area", DEF_AREA);
    Area = new char[tmp.length() + 1];
    strcpy(Area, tmp.c_str());
    tmp = readNVS("Unit", DEF_UNIT);
    Unit = new char[tmp.length() + 1];
    strcpy(Unit, tmp.c_str());
    tmp = readNVS("displayName", DEF_DISPLAYNAME);
    displayName = new char[tmp.length() + 1];
    strcpy(displayName, tmp.c_str());
  }
  else
  {
    // Station
    writeNVS("Station", DEF_STATION);
    tmp = readNVS("Station", DEF_STATION);
    Station = new char[tmp.length() + 1];
    strcpy(Station, tmp.c_str());
    // Area
    writeNVS("Area", DEF_AREA);
    tmp = readNVS("Area", DEF_AREA);
    Area = new char[tmp.length() + 1];
    strcpy(Area, tmp.c_str());
    // Unit
    writeNVS("Unit", DEF_UNIT);
    tmp = readNVS("Unit", DEF_UNIT);
    Unit = new char[tmp.length() + 1];
    strcpy(Unit, tmp.c_str());
    // displayName
    writeNVS("displayName", DEF_DISPLAYNAME);
    tmp = readNVS("displayName", DEF_DISPLAYNAME);
    displayName = new char[tmp.length() + 1];
    strcpy(displayName, tmp.c_str());
  }
  // Combine Topic
  tmp = "Thermal/Status/Station/\"" + String(Station) + "\"/Area/\"" + String(Area) + "\"/Unit/\"" + String(Unit) + "\"/";
  mqtt_Message_topic = new char[tmp.length() + 1];
  strcpy(mqtt_Message_topic, tmp.c_str());
  // Network setting
  if (checkNVS("staticIP") && checkNVS("gateway") && checkNVS("subnet") && checkNVS("staticIPset"))
  {
    IPAddress ip_tmp;
    IPAddress gateway_tmp;
    IPAddress subnet_tmp;
    staticIPset = readNVS("staticIPset", FAILED_STR);
    staticIP = readNVS("staticIP", FAILED_STR);
    gateway = readNVS("gateway", FAILED_STR);
    subnet = readNVS("subnet", FAILED_STR);
    // Static IP configured
    if (staticIPset == "true")
    {
      if (ip_tmp.fromString(staticIP) && gateway_tmp.fromString(gateway) && subnet_tmp.fromString(subnet))
      {
        if (WiFi.config(ip_tmp, gateway_tmp, subnet_tmp))
        {
          Serial.println("STA Success to configure");
        }
      }
      else
      {
        // Revert to dynamic IP
        writeNVS("staticIPset", "false");
        Serial.println("Wrong IP Setting");
      }
    }
  }
  // NTP Server
  if (checkNVS("ntpServer"))
  {
    ntpServer = readNVS("ntpServer", FAILED_STR);
  }
  // Sync Server
  if (checkNVS("syncServer"))
  {
    tmp = readNVS("syncServer", DEF_SYNC_SERVER);
    Sync_server = new char[tmp.length() + 1];
    strcpy(Sync_server, tmp.c_str());
  }
  else
  {
    Sync_server = new char[strlen(DEF_SYNC_SERVER) + 1];
    strcpy(Sync_server, DEF_SYNC_SERVER);
    writeNVS("syncServer", DEF_SYNC_SERVER);
  }
  if (checkNVS("syncInterval"))
  {
    tmp = readNVS("syncInterval", String(DEF_SYNC_INTERVAL));
    Sync_interval = tmp.toInt();
  }
  else
  {
    Sync_interval = DEF_SYNC_INTERVAL;
    writeNVS("syncInterval", String(DEF_SYNC_INTERVAL));
  }
  if (checkNVS("syncEnabled"))
  {
    tmp = readNVS("syncEnabled", "true");
    syncEnabled = new char[tmp.length() + 1];
    strcpy(syncEnabled, tmp.c_str());
  }
  else
  {
    syncEnabled = new char[strlen("true") + 1];
    strcpy(syncEnabled, "true");
    writeNVS("syncEnabled", "true");
  }
  // CRT
  if (checkNVS("default_crt"))
  {
    String tmp;
    tmp = readNVS("default_crt", "0");
    flag_default_crt = tmp.toInt();
    if (flag_default_crt)
    {
      writeNVS("default_crt", "0");
    }
  }
  else
  {
    writeNVS("default_crt", "0");
    flag_default_crt = 0;
  }
}

void setup()
{
  pinMode(LED_GREEN, OUTPUT);
  pinMode(LED_DOOR, OUTPUT);
  digitalWrite(LED_GREEN, LOW);
  digitalWrite(LED_DOOR, LOW);
  Wire.begin(S3_SDA, S3_SCL);
  Wire.setClock(400000);

  Serial.begin(230400);

  timer = timerBegin(0, 80, true);                  // timer 0, div 80
  timerAttachInterrupt(timer, &resetModule, true);  // attach callback
  timerAlarmWrite(timer, wdtTimeout * 1000, false); // set time in us
  timerAlarmEnable(timer);                          // enable interrupt

  while (!Serial);
  // Read NVS
  loadNVSConfig();
  if (!LittleFS.begin(FORMAT_LITTLEFS_IF_FAILED))
  {
    ESP.restart();
  }
  esp_log(LittleFS, "Start up ,loadNVSConfig() OK.");

  // Set Core 0
  xTaskCreatePinnedToCore(Task_0, "Core 0 task", 10000, NULL, 1, &Core0Task, 0);

  // Server Set
  if (LittleFS.exists("/server.crt.der") && LittleFS.exists("/server.key.der") && !(flag_default_crt)) // flag_default_crt is normally 0 unless manually set
  {
    File crtfile = LittleFS.open("/server.crt.der");
    File keyfile = LittleFS.open("/server.key.der");
    int idx = 0;
    int server_crt_DER_len = crtfile.size();
    int server_key_DER_len = keyfile.size();
    if (!crtfile || !keyfile)
    {
      Serial.println("Setup crt & key from file not OK!!\n");
      esp_log(LittleFS, "Setup crt & key from .h file OK!!");
      // TLS: Before configuring the server, you need to set the certificate
      serverr.setServerKeyAndCert(
          server_key_DER,     // Raw DER key data as byte array
          server_key_DER_len, // Length of the key array
          server_crt_DER,     // Raw DER certificate (no certificate chain!) as byte array
          server_crt_DER_len  // Length of the certificate array
      );
    }
    else
    {
      while (crtfile.available())
      {
        server_crt_DER[idx] = crtfile.read();
        idx++;
      }
      idx = 0;
      crtfile.close();
      while (keyfile.available())
      {
        server_key_DER[idx] = keyfile.read();
        idx++;
      }
      keyfile.close();
      serverr.setServerKeyAndCert(
          server_key_DER,     // Raw DER key data as byte array
          server_key_DER_len, // Length of the key array
          server_crt_DER,     // Raw DER certificate (no certificate chain!) as byte array
          server_crt_DER_len  // Length of the certificate array
      );
    }
    Serial.println("Setup crt & key from file OK!!\n");
    esp_log(LittleFS, "Setup crt & key from file OK!!");
  }
  else
  {
    Serial.println("Setup crt & key from .h file OK!!\n");
    esp_log(LittleFS, "Setup crt & key from .h file OK!!");
    // TLS: Before configuring the server, you need to set the certificate
    serverr.setServerKeyAndCert(
        server_key_DER,     // Raw DER key data as byte array
        server_key_DER_len, // Length of the key array
        server_crt_DER,     // Raw DER certificate (no certificate chain!) as byte array
        server_crt_DER_len  // Length of the certificate array
    );
  }

  serverr.on("/", HTTP_GET, handleMainPage);
  serverr.on("/fwupload", HTTP_GET, []()
             {
    if (!serverr.authenticate(www_username, www_password))
    {
      return serverr.requestAuthentication(BASIC_AUTH, "Custom Auth Realm", "Authentication Failed");
    }
    serverr.sendHeader("Strict-Transport-Security", "max-age=604800; includeSubDomains; preload;");
    serverr.sendHeader("X-Content-Type-Options", "nosniff;");
    serverr.sendHeader("Cache-Control", "no-cache;no-store;must-revalidate");
    serverr.sendHeader("content-security-policy", "default-src 'none';form-action 'self'; script-src https://*.googleapis.com 'nonce-uploadFW';base-uri 'none';frame-ancestors 'none';connect-src 'self';");
    serverr.sendHeader("Connection", "close");
    serverr.send(200, "text/html", serverIndex0+String(verCode)+serverIndex); });
  serverr.on("/version", HTTP_GET, []()
             { serverr.send(200, "text/html", String(verCode)); });
  serverr.on("/marap", HTTP_GET, handleParam);
  serverr.on("/marap", HTTP_POST, handleParam);
  serverr.on("/maintenance", HTTP_GET, handleMaintenancePage);
  serverr.on("/maintenance", HTTP_POST, handleMaintenancePage);
  serverr.on(
      "/update", HTTP_POST,
      []()
      {
        serverr.sendHeader("Strict-Transport-Security", "max-age=604800; includeSubDomains; preload;");
        serverr.sendHeader("X-Content-Type-Options", "nosniff;");
        serverr.sendHeader("Cache-Control", "no-cache;no-store;must-revalidate");
        serverr.sendHeader("content-security-policy", "default-src 'none';form-action 'self'; script-src https://*.googleapis.com ;base-uri 'none';frame-ancestors 'none';connect-src 'self';");
        serverr.sendHeader("Connection", "close");
        if (Update.hasError())
        {
          esp_log(LittleFS, "Fireware Uplpad Failed !");
          serverr.send(400, "text/plain", "OK");
        }
        else
        {
          esp_log(LittleFS, "Fireware Upload OK !");
          serverr.send(200, "text/plain", "OK");
        }
        setting_reboot = 1;
      },
      []()
      {
        HTTPUpload &upload = serverr.upload();
        if (upload.status == UPLOAD_FILE_START)
        {
          Serial.printf("Update: %s\n", upload.filename.c_str());
          esp_log(LittleFS, "Update:");
          esp_log(LittleFS, upload.filename.c_str());
          if (!Update.begin(UPDATE_SIZE_UNKNOWN))
          {
            Update.printError(Serial);
          }
        }
        else if (upload.status == UPLOAD_FILE_WRITE)
        {
          if (Update.write(upload.buf, upload.currentSize) != upload.currentSize)
          {
            Update.printError(Serial);
          }
        }
        else if (upload.status == UPLOAD_FILE_END)
        {
          if (Update.end(true))
          {
            Serial.printf("Update Success: %u\nRebooting...\n", upload.totalSize);
          }
          else
          {
            Update.printError(Serial);
          }
        }
      });
  serverr.on("/handleFS", handleFS);
  serverr.on("/updateFS", HTTP_POST, handleFSUpload, handleFSUploadFile);
  serverr.onNotFound(handleNotFound);
}

void Task_0(void *params)
{
  int retryIdx = 0;
  while (isConnected() == false)
  {
    Serial.println("MLX90640 not detected. Retrying");
    esp_log(LittleFS, "MLX90640 not detected. Retrying.");
    delay(10);
    retryIdx++;
    if (retryIdx > 5)
      ESP.restart();
  }
  MLX90640_SetRefreshRate(MLX90640_address, 5);
  MLX90640_I2CFreqSet(900);
  delay(5);
  // state initial
  ESP32_state = WiFi_MQTT_DISCONNECT;
  WiFi.mode(WIFI_STA);
  WiFi.setAutoConnect(true);
  WiFi.setAutoReconnect(true);
  int status;
  status = MLX90640_DumpEE(MLX90640_address, mlx90640Frame);
  if (status != 0)
  {
    Serial.println("Failed to load MLX90640 parameters");
    esp_log(LittleFS, "Failed to load MLX90640 parameters.");
  }

  status = MLX90640_ExtractParameters(mlx90640Frame, &mlx90640);
  if (status != 0)
  {
    Serial.println("MLX90640 Parameter extraction failed.");
    esp_log(LittleFS, "MLX90640 Parameter extraction failed.");
  }

  client.setServer(mqtt_server, mqtt_port);
  client.setCallback(callback);
  client.setBufferSize(16384);
  client.setKeepAlive(60);
  // flame 1
  outoutB[0] = -1;
  outoutB[1] = -16;
  outoutB[770] = 10;
  // flame 2
  outoutB[771] = -1;
  outoutB[772] = -16;
  outoutB[1541] = 10;
  eend = millis();
  heartBeat = millis() - 1000;
  ConnectGap = millis();
  checkCrt = millis();
  checkSync = millis();
  Serial.print('%');
  Serial.print('c');
  Serial.print(chnlNum);
  Serial.print('^');  
  digitalWrite(LED_GREEN, HIGH);  
  while (true)
  {
    timerWrite(timer, 0); // reset timer (feed watchdog)
    if ((millis() - heartBeat) > 999)
    {
      heartBeat = millis();
      Serial.write(hbidx + 40);
      hbidx = (++hbidx) % 50;
      if (WiFi.status() != WL_CONNECTED || !wifiCon)
      {
        esp_log(LittleFS, "WiFi reconnecting...");
        ESP32_state = WiFi_RECONNCETING;
        digitalWrite(LED_GREEN, HIGH);
        wifiCon = setup_wifi();
        if (rty > 200)
          ESP.restart();
        mqttCon = false;
        if (wifiCon)
        {
          rty = 0;          
          mqtt_will_message_prepare();
          Serial.println(WiFi.localIP().toString());
          wifi_firstCon = true;
        }
      }
      if (wifiCon)
      {
        if ((!client.connected() || !mqttCon) && (HoldMQTT == false))
        {
          esp_log(LittleFS, "MQTT reconnecting...");
          ESP32_state = MQTT_RECONNCETING;
          digitalWrite(LED_GREEN, HIGH);
          mqttCon = reconnect();
          if (mqttCon)
          {
            digitalWrite(LED_GREEN, LOW);
            esp_log(LittleFS, "MQTT is connected...");
          }
        }
        if (mqttCon)
          client.loop();
        if (mqttCon && (millis() > 10000) && (flag_live_send == 0))
        {
          flag_live_send = 1;
          mqtt_live_message_publish();
        }
      }
      // Reboot when set
      if (setting_reboot)
      {
        setting_reboot = 0;
        setting_reboot_cnt = 3;
      }
      if (setting_reboot_cnt)
      {
        setting_reboot_cnt--;
        if (setting_reboot_cnt == 1)
          ESP.restart();
      }
    }    
    if ((millis() - eend) > 100)
    {
      eend = millis();
      int status = 0;
      if (mqttCon && wifiCon)
      {
        client.loop();
        do
        {
          status = 0;
          status = MLX90640_GetFrameData(MLX90640_address, mlx90640Frame);
          float Ta = MLX90640_GetTa(mlx90640Frame, &mlx90640);
          uint16_t Ta_16 = (uint16_t)(Ta * 100.0f);
          if (Ta > 61.0)
            outoutB[770] = 255;
          else if (Ta < 10.0)
            outoutB[770] = 0;
          else
            outoutB[770] = (byte)((Ta - 10.0f) * 5.0f);
          // int Ta_tmp = Ta + 0.5; // Rounding
          // if (Ta_tmp > 255) Ta_tmp = 255;
          // if (Ta_tmp < 0) Ta_tmp = 0;
          // outoutB[770] = (byte)Ta_tmp;
          float tr = Ta - TA_SHIFT; // Reflected temperature based on the sensor ambient temperature
          float emissivity = 0.95;
          MLX90640_CalculateTo(mlx90640Frame, &mlx90640, emissivity, tr, mlx90640To);
        } while (status < 0);
        if (status > 0)
        {
          for (int x = 0; x < 768; x++)
          {
            float mlx90640To_tmp = mlx90640To[x];
            if (mlx90640To[x] > 35.5)
              mlx90640To_tmp = 35.5;
            if (mlx90640To[x] < 10.0)
              mlx90640To_tmp = 10.0;
            outoutB[x + 2] = (byte)((mlx90640To_tmp - 10.0f) * 10.0f);
            mlx90640To_tmp = mlx90640To[x];
            if (mlx90640To[x] > 255)
              mlx90640To_tmp = 255;
            else if (mlx90640To[x] < 0)
              mlx90640To_tmp = 0;
            else
              mlx90640To_tmp = (byte)(mlx90640To[x] + 0.5f);
            outoutB[x + 2 + 771] = (byte)mlx90640To_tmp;
          }
          client.publish(mqtt_topic, outoutB);
          ESP32_state = MQTT_CONNECT;
          digitalWrite(15, LOW);
        }
        else
        {
          eend = eend - 100;
        }
      }
    }
    if (Serial.available() > 1)
    {
      char tmpR1 = Serial.read();
      if (tmpR1 == '%')
      {
        char tmpR2 = Serial.read();
        if (tmpR2 == '%')
        {
          char tmpR3 = Serial.read();
          if (tmpR3 == 'Q')
          {
            Serial.print('%');
            Serial.print('Q');
            Serial.print(ssid);
            Serial.print('%');
            Serial.print(password);
            Serial.print('%');
            Serial.print(mqtt_server);
            Serial.print(':');
            Serial.print(String(mqtt_port));
            Serial.print('%');
            Serial.print(mqtt_topic);
            Serial.print('^');            
          }
          else if (tmpR3 == 'I')
          {
            Serial.print('%');
            Serial.print(tmpR3);
            Serial.print(WiFi.localIP().toString());
            Serial.print('^');            
          }
          else if (tmpR3 == 'M')
          {
            Serial.print('%');
            Serial.print('M');
            Serial.print(WiFi.macAddress());
            Serial.print('^');            
          }
          else if (tmpR3 == 'V')
          {
            Serial.print('%');
            Serial.print(verCode);
            Serial.print('^');
          }
          else if (tmpR3 == 'C')
          {
            Serial.print('%');
            Serial.print('C');
            Serial.print(chnlNum);
            Serial.print('^');
          }
          else if (tmpR3 == 'S')
          {
            Serial.print('%');
            Serial.print('S');
            log_switch = LOG_PRINT;
            switch (ESP32_state)
            {
            case WiFi_MQTT_DISCONNECT:
              Serial.print("WiFi-MQTT_disconnect");
              break;
            case WiFi_RECONNCETING:
              Serial.print("WiFi-reconnecting");
              wifi_state_report();
              break;
            case MQTT_RECONNCETING:
              Serial.print("MQTT-ing");
              MQTT_state_report();
              break;
            case MQTT_CONNECT:
              Serial.print("MQTT-connect");
              break;
            default:
              Serial.print("state-flow");
              break;
            }
            Serial.print('^');
          }
          else if (tmpR3 == 'L')
          {
            Serial.print('%');
            Serial.print('L');
            Serial.print(WiFi_status);
            Serial.print(MQTT_status);
            Serial.print('^');
          }
          else if (tmpR3 == 'D')
          {
            char tmpR4 = Serial.read();
            char tmpR5 = Serial.read();
            char tmpR6 = Serial.read();
            // Revert to dynamic IP
            if (tmpR4 == 'S' && tmpR5 == 'I' && tmpR6 == 'P')
            {
              esp_log(LittleFS, "UART Setting staticIP set false.");
              writeNVS("staticIPset", "false");
              delay(100);
              ESP.restart();
            }
            // Revert to default certificate
            else if (tmpR4 == 'c' && tmpR5 == 'r' && tmpR6 == 't')
            {
              esp_log(LittleFS, "UART Setting default_crt.");
              writeNVS("default_crt", "1");
              delay(100);
              ESP.restart();
            }
          }
        }
        else if (tmpR2 == 's' || tmpR2 == 'S')
        {
          // networkSetup
          // %sMLrap%mlb54647104%192.168.13.119:2345%aibe/sensor/03^
          esp_log(LittleFS, "UART Setting networkSetup.");
          String getSetup = "%";
          while (getSetup.indexOf("^") <= 0)
          {
            delay(1500);
            getSetup += Serial.readString();
          }
          esp_log(LittleFS, getSetup.c_str());
          id1 = getSetup.indexOf('%', 1);
          id2 = getSetup.indexOf('%', id1 + 1);
          idc = getSetup.indexOf(':', 1);
          id3 = getSetup.indexOf('%', id2 + 1);
          id4 = getSetup.indexOf('^', id3 + 1);
          String tmptmp = getSetup.substring(1, id1);
          writeNVS("ssid", tmptmp);
          tmptmp = getSetup.substring(id1 + 1, id2);
          if (tmptmp == "")
            writeNVS("password", "empty");
          else
            writeNVS("password", tmptmp);
          tmptmp = getSetup.substring(id2 + 1, idc);
          writeNVS("mqtt_server", tmptmp);
          writeNVS("syncServer", tmptmp);
          tmptmp = getSetup.substring(idc + 1, id3);
          writeNVS("mqtt_port", tmptmp);
          tmptmp = getSetup.substring(id3 + 1, id4);
          writeNVS("mqtt_topic", tmptmp);
          ESP.restart();
        }
        else if (tmpR2 == 'g' || tmpR2 == 'G')
        {
          // sync Server Setup
          // %GMLrap%mlb54647104%192.168.13.119^
          esp_log(LittleFS, "UART Setting networkSetup.");
          String getSetup = "%";
          while (getSetup.indexOf("^") <= 0)
          {
            delay(1500);
            getSetup += Serial.readString();
          }
          esp_log(LittleFS, getSetup.c_str());
          id1 = getSetup.indexOf('%', 1);
          id2 = getSetup.indexOf('%', id1 + 1);
          idc = getSetup.indexOf('^', 1);
          String tmptmp = getSetup.substring(1, id1);
          writeNVS("ssid", tmptmp);
          tmptmp = getSetup.substring(id1 + 1, id2);
          if (tmptmp == "")
            writeNVS("password", "empty");
          else
            writeNVS("password", tmptmp);
          tmptmp = getSetup.substring(id2 + 1, idc);
          writeNVS("syncServer", tmptmp);
          delay(1);
          ESP.restart();
        }
      }
      while (Serial.available() > 0)
        Serial.read();
    }
    delay(1);
  }
}

boolean setup_wifi()
{
  uint8_t retry_cnt = 0;
  while (WiFi.status() != WL_CONNECTED && (retry_cnt < 20))
  {
    Serial.print("\nConnecting to ");
    Serial.println(ssid);
    (strcmp(password, empty_password) == 0) ? WiFi.begin(ssid) : WiFi.begin(ssid, password);
    delay(99);
    retry_cnt++;
  }
  if (WiFi.status() == WL_CONNECTED)
  {
    return true;
  }
  else
  {
    rty++;
    return false;
  }
}

int count_characters(const char *str, char character)
{
  const char *p = str;
  int count = 0;
  do
  {
    if (*p == character)
      count++;
  } while (*(p++));
  return count;
}

void callback(char *topic, byte *message, unsigned int length)
{
  Serial.print("Message arrived on topic: ");
  Serial.println(topic);
  String messageTemp;
  for (int i = 0; i < length; i++)
  {
    messageTemp += (char)message[i];
  }
  if (strcmp(mqtt_sync_topic, topic) == 0)
  {
    sync_check_update(messageTemp);
  }
  else if (strcmp(mqtt_FirmwareUpdate_topic, topic) == 0)
  {
    DeserializationError error = deserializeJson(doc, messageTemp);
    if (error)
    {
      Serial.print(F("deserializeJson() failed: "));
      Serial.println(error.c_str());
      return;
    }
    const char *mac = doc["mac"];
    const char *FW_UpdateURL = doc["updateURL"];
    uint8_t macAddr[6];
    WiFi.macAddress(macAddr);
    char mac_tmp[15];
    sprintf(mac_tmp, "%02X%02X%02X%02X%02X%02X", macAddr[0], macAddr[1], macAddr[2], macAddr[3], macAddr[4], macAddr[5]);
    if (strcmp(mac, mac_tmp) == 0)
    {
      Serial.println("update message format correct");
      esp_log(LittleFS, "MQTT Get fw update msg.");
      UpdateURL = new char[strlen(FW_UpdateURL) + 1];
      strcpy(UpdateURL, FW_UpdateURL);
      // 10: Downloading
      fw_update_post(10);
      FirmwareUpdate();
    }
    else
    {
      Serial.println("update message format incorrect");
    }
  }
  else if (strcmp(hardwareTest_topic, topic) == 0)
  {
#ifdef HW_TEST
    if (messageTemp == "ON" || messageTemp == "on")
    {
      Serial.println("LED ON");
      digitalWrite(LED_DOOR, 1);
    }
    else if (messageTemp == "OFF" || messageTemp == "off")
    {
      Serial.println("LED OFF");
      digitalWrite(LED_DOOR, 0);
    }
#endif
  }
}

boolean reconnect()
{
  if (!client.connected() && wifiCon && ((millis() - ConnectGap) > 500))
  {
    esp_log(LittleFS, "Attempting MQTT connection...");
    Serial.print("Attempting MQTT connection...");
    if (client.connect(mqtt_topic, NULL, NULL, mqtt_Message_topic, 0, false, WillMessage, true))
    {
      ConnectGap = millis();
      esp_log(LittleFS, "MQTT connected.");
      Serial.println("connected");
      uint8_t macAddr[6];
      WiFi.macAddress(macAddr);
      sprintf(mqtt_sync_topic, "Server/Command/Thermal/MAC/%02X%02X%02X%02X%02X%02X/sync", macAddr[0], macAddr[1], macAddr[2], macAddr[3], macAddr[4], macAddr[5]);
      sprintf(mqtt_FirmwareUpdate_topic, "Server/Command/Thermal/MAC/%02X%02X%02X%02X%02X%02X/upgrade", macAddr[0], macAddr[1], macAddr[2], macAddr[3], macAddr[4], macAddr[5]);
      client.subscribe(mqtt_sync_topic);
      client.subscribe(mqtt_FirmwareUpdate_topic);
      client.subscribe(hardwareTest_topic);
      return true;
    }
    else
    {
      ConnectGap = millis();
      Serial.print("\nfailed, rc=");
      Serial.println(client.state());
      return false;
    }
  }
  return false;
}

void wifi_state_report()
{
  switch (WiFi.status())
  {
  case WL_CONNECTED:
    (log_switch == LOG_STORAGE) ? WiFi_status = 'A' : Serial.print(" connected to a WiFi network");
    break;
  case WL_NO_SHIELD:
    (log_switch == LOG_STORAGE) ? WiFi_status = 'B' : Serial.print(" :no WiFi shield is present");
    break;
  case WL_IDLE_STATUS:
    (log_switch == LOG_STORAGE) ? WiFi_status = 'C' : Serial.print(" :temporary status");
    break;
  case WL_NO_SSID_AVAIL:
    (log_switch == LOG_STORAGE) ? WiFi_status = 'D' : Serial.print(" :no SSID are available");
    break;
  case WL_SCAN_COMPLETED:
    (log_switch == LOG_STORAGE) ? WiFi_status = 'E' : Serial.print(" :scan networks is completed");
    break;
  case WL_CONNECT_FAILED:
    (log_switch == LOG_STORAGE) ? WiFi_status = 'F' : Serial.print(" :connection fails for all the attempts");
    break;
  case WL_CONNECTION_LOST:
    (log_switch == LOG_STORAGE) ? WiFi_status = 'G' : Serial.print(" :connection is lost");
    break;
  case WL_DISCONNECTED:
    (log_switch == LOG_STORAGE) ? WiFi_status = 'H' : Serial.print(" :disconnected from a network");
    break;
  default:
    break;
  }
}

void MQTT_state_report()
{
  switch (client.state())
  {
  case MQTT_CONNECTION_TIMEOUT:
    (log_switch == LOG_STORAGE) ? MQTT_status = 'a' : Serial.print(" :server didn't respond");
    break;
  case MQTT_CONNECTION_LOST:
    (log_switch == LOG_STORAGE) ? MQTT_status = 'b' : Serial.print(" :network connection was broken");
    break;
  case MQTT_CONNECT_FAILED:
    (log_switch == LOG_STORAGE) ? MQTT_status = 'c' : Serial.print(" :network connection failed");
    break;
  case MQTT_DISCONNECTED:
    (log_switch == LOG_STORAGE) ? MQTT_status = 'd' : Serial.print(" :client is disconnected cleanly");
    break;
  case MQTT_CONNECTED:
    (log_switch == LOG_STORAGE) ? MQTT_status = 'e' : Serial.print(" :client is connected");
    break;
  case MQTT_CONNECT_BAD_PROTOCOL:
    (log_switch == LOG_STORAGE) ? MQTT_status = 'f' : Serial.print(" :server doesn't support the requested version of MQTT");
    break;
  case MQTT_CONNECT_BAD_CLIENT_ID:
    (log_switch == LOG_STORAGE) ? MQTT_status = 'g' : Serial.print(" :server rejected the client identifier");
    break;
  case MQTT_CONNECT_UNAVAILABLE:
    (log_switch == LOG_STORAGE) ? MQTT_status = 'h' : Serial.print(" :server was unable to accept the connection");
    break;
  case MQTT_CONNECT_BAD_CREDENTIALS:
    (log_switch == LOG_STORAGE) ? MQTT_status = 'i' : Serial.print(" :username/password were rejected");
    break;
  case MQTT_CONNECT_UNAUTHORIZED:
    (log_switch == LOG_STORAGE) ? MQTT_status = 'j' : Serial.print(" :client was not authorized to connect");
    break;
  default:
    break;
  }
}

void LogSave()
{
  log_switch = LOG_STORAGE;
  wifi_state_report();
  MQTT_state_report();
  if (WiFi_status != LastWiFi_status)
  {
    StatusLogIndex++;
  }
  if (MQTT_status != LastMQTT_status)
  {
    StatusLogIndex++;
  }
}

void mqtt_will_message_prepare()
{
  LocalIP = WiFi.localIP().toString();
  MAC = WiFi.macAddress();
  timeval currentTime;
  gettimeofday(&currentTime, NULL);
  String tmp =
      "{\"station\":\"" + String(Station) +
      "\",\"area\":\"" + String(Area) +
      "\",\"unit\":\"" + String(Unit) +
      "\",\"ip\":\"" + LocalIP +
      "\",\"mac\":\"" + MAC +
      "\",\"action\":1,\"message\":\"MQTT Offline.\",\"timeStamp\":" + String(currentTime.tv_sec) +
      "\",\"displayName\":\"" + String(displayName) +
      ",\"code\":\"0x1222\"}";
  WillMessage = new char[tmp.length() + 1];
  strcpy(WillMessage, tmp.c_str());
}

void mqtt_live_message_publish()
{
  LocalIP = WiFi.localIP().toString();
  MAC = WiFi.macAddress();
  timeval currentTime;
  gettimeofday(&currentTime, NULL);
  String tmp =
      "{\"station\":\"" + String(Station) +
      "\",\"area\":\"" + String(Area) +
      "\",\"unit\":\"" + String(Unit) +
      "\",\"ip\":\"" + LocalIP +
      "\",\"mac\":\"" + MAC +
      "\",\"action\":0,\"message\":\"MQTT Offline.\",\"timeStamp\":" + String(currentTime.tv_sec) +
      "\",\"displayName\":\"" + String(displayName) +
      ",\"code\":\"0x1222\"}";
  client.publish(mqtt_Message_topic, tmp.c_str());
}

void FirmwareUpdate()
{
  WiFiClient client;
  httpUpdate.rebootOnUpdate(false);
  t_httpUpdate_return ret = httpUpdate.update(client, UpdateURL);
  switch (ret)
  {
  case HTTP_UPDATE_FAILED:
    fw_update_post(-999);
    esp_log(LittleFS, "Firmware update error.");
    break;
  case HTTP_UPDATE_NO_UPDATES:
    fw_update_post(20);
    esp_log(LittleFS, "Firmware no update required.");
    break;
  case HTTP_UPDATE_OK:
    fw_update_post(20);
    esp_log(LittleFS, "Firmware update ok.");
    break;
  }
  ESP.restart();
}

void loop()
{
  if (wifiCon && mqttCon)
  {
    if ((millis() - checkSync) > (Sync_interval * 1000))
    {
      checkSync = millis();
      Sync_Config();
    }
  }
  if (wifiCon){
    if (wifi_firstCon)
    {
      esp_log(LittleFS, "WiFi connected...");
      serverr.stop();
      serverr.begin();
      Sync_Config();
      configMySNTP(ntpServer.c_str());
      wifi_firstCon = false;
    }
    serverr.handleClient();
  }
  delay(10);
}

boolean isConnected()
{
  Wire.beginTransmission((uint8_t)MLX90640_address);
  if (Wire.endTransmission() != 0)
    return (false);
  return (true);
}