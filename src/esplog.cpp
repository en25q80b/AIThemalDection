#include "esplog.h"
#include "NVS.h"

void appendFile(fs::FS &fs, const char * path, const char * message){

    File file = fs.open(path, FILE_APPEND);
    if(!file){
        Serial.println("- failed to open file for appending");
        return;
    }
    struct tm timeinfo;
    char time_tmp[20];
    getLocalTime(&timeinfo);
    strftime(time_tmp, sizeof(time_tmp), "%m-%d-%Y %H:%M:%S ,", &timeinfo);    
    file.println(String(time_tmp) + String(message));
    //file.print(" ");
    //file.print(message);
    //file.print("\n");
    file.close();
}

bool check_file_size(fs::FS &fs,String path)
{
  File file = fs.open(path.c_str());
  if(file.size() > MAX_FILE_SIZE)
  {
    file.close();
    return true;
  }
  else
  {
    file.close();
    return false;  
  }
}

void esp_log(fs::FS &fs,const char * message)
{
  int path_num = readNVS("logfile","1").toInt();
  //check file size
  switch(path_num){
    case 1:
      appendFile(fs,LOG_FILE_1,message);
      if(check_file_size(fs,LOG_FILE_1))
      {
        writeNVS("logfile","2");
        if(fs.exists(LOG_FILE_2))
          fs.remove(LOG_FILE_2);        
      }
      break;
    case 2:
      appendFile(fs,LOG_FILE_2,message);
      if(check_file_size(fs,LOG_FILE_2))
      {
        writeNVS("logfile","3");
        if(fs.exists(LOG_FILE_3))
          fs.remove(LOG_FILE_3);        
      }
      break;
    case 3:
      appendFile(fs,LOG_FILE_3,message);
      if(check_file_size(fs,LOG_FILE_3))
      {
        writeNVS("logfile","4");
        if(fs.exists(LOG_FILE_4))
          fs.remove(LOG_FILE_4);        
      }
      break;
    case 4:
      appendFile(fs,LOG_FILE_4,message);
      if(check_file_size(fs,LOG_FILE_4))
      {
        writeNVS("logfile","5");
        if(fs.exists(LOG_FILE_5))
          fs.remove(LOG_FILE_5);        
      }
      break;
    case 5:
      appendFile(fs,LOG_FILE_5,message);
      if(check_file_size(fs,LOG_FILE_5))
      {
        writeNVS("logfile","1");
        if(fs.exists(LOG_FILE_1))
          fs.remove(LOG_FILE_1);        
      }
      
      break;                 
  } 
}

