#include "NVS.h"
bool checkNVS(const char* key)
{
  bool result = false;
  Preferences prefs;
  prefs.begin(NVS_NAME,false);
  result = prefs.isKey(key);
  prefs.end();  
  return result;
} 
String readNVS(const char* key,const String value)
{
  Preferences prefs;
  prefs.begin(NVS_NAME,false);  
  //Serial.println(prefs.freeEntries());
  if(prefs.isKey(key)) // Check if key already exists
  {
    return prefs.getString(key);
  }  
  prefs.end();
  return value;
}
void writeNVS(const char* key,const String value)
{
  Preferences prefs;
  prefs.begin(NVS_NAME,false);
  if(prefs.isKey(key)) // Check if key already exists
  {
    // Check if values are the same
    if(strcmp(value.c_str(),prefs.getString(key).c_str()) != 0)
    {
      // Remove then write
      if(prefs.remove(key)){
        prefs.putString(key, value);        
      }else{
        prefs.putString(key, value);
      }      
    }        
  } 
  else {
    prefs.putString(key, value); // Write directly
  }  
  //Serial.println(prefs.freeEntries());
  prefs.end();
}
/*
void setup() {   
  Serial.begin(115200);
  if(checkNVS("ssid")){
    Serial.printf("ssid: %s \n",readNVS("ssid",FAILED_STR).c_str());   
  }
  else{
    writeNVS("ssid","MLrap");
  }
  if(checkNVS("password")){
    Serial.printf("password: %s \n",readNVS("password",FAILED_STR).c_str());
  }
  else{
    writeNVS("password","mlb54647104");
  }
  if(checkNVS("mqtt_server")){
    Serial.printf("mqtt_server: %s \n",readNVS("mqtt_server",FAILED_STR).c_str());
  }
  else{
    writeNVS("mqtt_server","192.168.13.119");
  }
  if(checkNVS("mqtt_port")){
    Serial.printf("mqtt_port: %s \n",readNVS("mqtt_port",FAILED_STR).c_str());
  }
  else{
    writeNVS("mqtt_port","2345");
  }
  if(checkNVS("mqtt_topic")){
    Serial.printf("mqtt_topic: %s \n",readNVS("mqtt_topic",FAILED_STR).c_str());
  }
  else{
    writeNVS("mqtt_topic","aibe/sensor/03");
  }
  if(checkNVS("staticIP")){
    Serial.printf("staticIP: %s \n",readNVS("staticIP",FAILED_STR).c_str());
  }        
}*/
