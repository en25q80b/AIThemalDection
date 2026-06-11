#include "FS.h"
#include <LittleFS.h>

#define FILE_MAX 5
#define MAX_FILE_SIZE 20000  //25kb
#define LOG_FILE_1  "/esplog1"  
#define LOG_FILE_2  "/esplog2"  
#define LOG_FILE_3  "/esplog3"  
#define LOG_FILE_4  "/esplog4"  
#define LOG_FILE_5  "/esplog5"  
void esp_log(fs::FS &fs,const char * message);
