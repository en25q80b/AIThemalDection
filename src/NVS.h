#include <Preferences.h>
#define NVS_NAME "setting"
#define DEFAULT_NAME "DEFAULT_NAME"
#define FAILED_STR "FAILED_STR"
/*
checkNVS("key");
return 1--> exist 
*/
bool checkNVS(const char* key);
/*
readNVS("key", "999")
return if exist return exist value , if not exist return value
*/
String readNVS(const char* key,const String value);
/*
writeNVS("key", "999")
write 999 to key
*/
void writeNVS(const char* key,const String value);
