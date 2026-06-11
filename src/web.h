String serverIndex0 =
//"<script src='https://ajax.googleapis.com/ajax/libs/jquery/3.2.1/jquery.min.js'></script>"
"<p>Current: ";
String serverIndex =
"<body>"
    "<br><br><a href=\"../marap\" class=\"button\"><button>setting</button></a><br><br>" 
    "<input type='file' name='update' id='file_to_upload'>"
    "<input type='button' value='Upload' id='btn_to_upload'>"  
    "<br><br><progress id='progressBar' value='0' max='100'></progress>"
    "<p id='loaded_n_total'></p>" 
"</body>"   
 "<script nonce=\"uploadFW\">"
    "document.getElementById('btn_to_upload').addEventListener('click', uploadFile);"
    "document.getElementById('file_to_upload').addEventListener('change', (event) => {"
      "let file = document.getElementById('file_to_upload').files[0];"
      "if(!file.name.includes('bin')) {alert(\"Invalid file extension!\");window.location.replace(window.location.href);}"
    "});"
    "function uploadFile() {"
      "let file = document.getElementById('file_to_upload').files[0];"
      "var formdata = new FormData();"
      "formdata.append('data', file);"
      "formdata.append('contentType', false);"
      "formdata.append('processData', false);"
      "var ajax = new XMLHttpRequest();"        
      "ajax.upload.addEventListener('progress', progressHandler);"
      "ajax.open('POST', '/update');"
      "ajax.send(formdata);"   
      "ajax.onload =function(){"
        "if(ajax.status == 200) {alert('Upload FW Success, Reboot!');window.location.replace(window.location.href);}"
        "else {alert('Upload FW failed!');window.location.replace(window.location.href);}"
        "}"
    "}"
    "function progressHandler(ev) {"   
      "let totalSize = ev.total;" // total size of the file in bytes
      "let loadedSize = ev.loaded;" // loaded size of the file in bytes
      "document.getElementById(\"loaded_n_total\").innerHTML = \"Uploaded \" + loadedSize + \" bytes of \" + totalSize + \" bytes.\";"
      "var percent = (ev.loaded / ev.total) * 100;"
      "document.getElementById(\"progressBar\").value = Math.round(percent);"
      "}"
 "</script>";
String syncForm1 = 
"<!DOCTYPE HTML>"
"<html>"
"<head>"
"<meta name = \"viewport\" content = \"width = device-width, initial-scale = 1.0, maximum-scale = 1.0, user-scalable=0\">"
"<meta http-equiv=\"content-type\" content=\"text/html; charset=utf-8\">"
"<title>Thermal Web Config</title>"
"</head>"
"<body>"
"<h1 align='center'>Thermal Web Config</h1>"
"<table width='20%' bgcolor='FFFFFF' align='center'>"
"<tr>"
     "<td><a href=\"../marap\" class=\"button\"><button>setting</button></a></td>"
     "<td></td>"
"</tr>"
"</table>"
"<FORM action='maintenance' method=\"post\">"
"<input type=\"hidden\" name=\"_csrf\" value=\"5k4g4njo6rua8token\" />"
"<table width='20%' bgcolor='FFFFFF' align='center'>"
    "<tr>"
        "<td colspan=2>"
            "<center><font size=4><b>Maintenance Setting</b></font></center>"
            "<br>"
        "</td>"
    "</tr>"
    "<tr>"
      "<td>Auto Update:</td>";
String sync_t =
      "<td><input type=\"radio\" id=\"true\" name=\"syncEnabled\" value=\"true\"checked>Yes<input type=\"radio\" id=\"false\" name=\"syncEnabled\" value=\"false\">No</td>";
String sync_f =      
      "<td><input type=\"radio\" id=\"true\" name=\"syncEnabled\" value=\"true\">Yes<input type=\"radio\" id=\"false\" name=\"syncEnabled\" value=\"false\"checked>No</td>";
String syncForm3 =
    "</tr>"
    "<tr>"
        "<td>URL:</td>"
        "<td><input type='text' size=25 name='syncServer' value='";
String syncForm4 =
    "'></tr>"
    "<tr>"
        "<td>Interval(Second):</td>"
        "<td><input type='text' size=25 name='syncInterval' value='";
String syncForm5 =
    "'></tr>"
    "<tr>"
        "<td> </td>"
        "<td><input type='submit' name='set' value='save'></td>"        
    "</tr>"    
"</table>"
"</FORM>"
"</body>"
"</html>";        
String testForm = 
"<!DOCTYPE HTML>"
"<html>"
"<head>"
"<meta name = \"viewport\" content = \"width = device-width, initial-scale = 1.0, maximum-scale = 1.0, user-scalable=0\">"
"<meta http-equiv=\"content-type\" content=\"text/html; charset=utf-8\">"
"<title>Thermal Web Config</title>"
"</head>"
"<body>"
"<h1 align='center'>Thermal Web Config</h1>"
"<table width='20%' bgcolor='FFFFFF' align='center'>"
"<tr>"
     "<td><a href=\"../fwupload\" class=\"button\"><button>fwupload</button></a><a href=\"../handleFS\" class=\"button\"><button>file</button></a></td>"
     "<td><a href=\"../maintenance\" class=\"button\"><button>maintenance</button></a></td>"
"</tr>"
"</table>"
"<FORM action='marap' method=\"post\">"
"<input type=\"hidden\" name=\"_csrf\" value=\"5k4g4njo6rua8token\" />"
"<table width='20%' bgcolor='FFFFFF' align='center'>"
    "<tr>"
        "<td colspan=2>"
            "<center><font size=4><b>Wifi Setting</b></font></center>"
            "<br>"
        "</td>"
    "</tr>"
    "<tr>"
      "<td>SSID: </td>"
      "<td><input type='text' size=25 name='ssid' value='";
String testForm1 =
"'></td>"
    "</tr>"
    "<tr>"
        "<td>Password:</td>"
        "<td><input type='text' size=25 name='pwd' value='";
String testForm2 =
"'></td>"
    "</tr>"
    "<tr>"
      "<td>Use the static IP :</td>";
String testForm3_t =
      "<td><input type=\"radio\" id=\"true\" name=\"staticIPset\" value=\"true\"checked>Yes<input type=\"radio\" id=\"false\" name=\"staticIPset\" value=\"false\">No</td>";
String testForm3_f =      
      "<td><input type=\"radio\" id=\"true\" name=\"staticIPset\" value=\"true\">Yes<input type=\"radio\" id=\"false\" name=\"staticIPset\" value=\"false\"checked>No</td>";
String testForm4 =    
    "</tr>"
    "<tr>"
        "<td>staticIP:</td>"
        "<td><input type='text' size=25 name='staticIP' value='";  
String testForm5 =
"'></td>"
    "</tr>"
    "<tr>"
        "<td>subnet:</td>"
        "<td><input type='text' size=25 name='subnet' value='";
String testForm6 =
"'></td>"
    "</tr>"
    "<tr>"
        "<td>gateway:</td>"
        "<td><input type='text' size=25 name='gateway' value='";                    
String testForm7 =
"'></td>"
    "</tr>"      
    "<tr>"
        "<td> </td>"
        "<td><input type='submit' name='set' value='setWifi'></td>"        
    "</tr>"
"</table><br>"
"<table width='20%' bgcolor='FFFFFF' align='center'>"
    "<tr>"
        "<td colspan=2>"
            "<center><font size=4><b>MQTT Setting</b></font></center>"
            "<br>"
        "</td>"
    "</tr>"
    "<tr>"
        "<td>Broker:</td>"
        "<td><input type='text' size=25 name='broker' id ='broker' value='";      
String testForm8 =
"'></td>"
    "</tr>"
    "<tr>"
        "<td>Topic:</td>"
        "<td><input type='text' size=25 name='topic' value='";
String testForm9 =
"'></td>"
    "</tr>"
    "<tr>"
        "<td>Station:</td>"
        "<td><input type='text' size=25 name='Station' value='";
String testForm10 =
"'></td>"
    "</tr>"
    "<tr>"
        "<td>Area:</td>"
        "<td><input type='text' size=25 name='Area' value='";
String testForm11 =
"'></td>"
    "</tr>"
    "<tr>"
        "<td>Unit:</td>"
        "<td><input type='text' size=25 name='Unit' value='";
String testForm12 =
"'></td>"
    "</tr>"
    "<tr>"
        "<td>displayName:</td>"
        "<td><input type='text' size=25 name='displayName' id ='displayName' value='";
String testForm13 =
"'></td>"
    "</tr>"
    "<tr>"
        "<td> </td>"
        "<td><input type='submit' name='set' value='setMQTT'></td>"        
    "</tr>"
"</table><br>"
"<table width='20%' bgcolor='FFFFFF' align='center'>"
    "<tr>"
        "<td colspan=2>"
            "<center><font size=4><b>NTP Setting</b></font></center>"
            "<br>"
        "</td>"
    "</tr>"
    "<tr>"
        "<td>NTP Server:</td>"
        "<td><input type='text' size=25 name='ntpServer' id ='ntpServer' value='";  
String testForm14 =
"'></td>"
    "</tr>"
    "<tr>"
        "<td>device time:</td>"
        "<td>";
String testForm15 =
"</td>"
    "</tr>"
    "<tr>"     
        "<td><input type='submit' name='set' value='SyncTime'></td>"   
        "<td><input type='submit' name='set' value='SetNTP'></td>"        
    "</tr>"
"</table><br>"
"<table width='20%' bgcolor='FFFFFF' align='center'>"
"<tr>"
    "<td></td>"
    "<td><input type='submit' name='set' value='restart'></td>"
"</tr>"
"</table>"
"</FORM>"
"</body>"
"<script nonce=\"maraphandle\">"
"let ntpServer = window.atob(document.getElementById('ntpServer').value);"
"document.getElementById('ntpServer').value = ntpServer;"
"let displayName = window.atob(document.getElementById('displayName').value);"
"document.getElementById('displayName').value = decodeURIComponent(escape(displayName));"
"let broker = window.atob(document.getElementById('broker').value);"
"document.getElementById('broker').value = broker;"
"</script>"
"</html>";

String serverIndex_FS = 
"<body>"
    "<input type='file' name='update' id='file_to_upload'>"
    "<input type='button' value='Upload' id='btn_to_upload'>"  
    "<br><br><progress id='progressBar' value='0' max='100'></progress>"
    "<p id='loaded_n_total'></p>" 
"</body>"
"<script nonce=\"uploadFS\">"
    "document.getElementById('btn_to_upload').addEventListener('click', uploadFile);"
    "document.getElementById('file_to_upload').addEventListener('change', (event) => {"
      "let file = document.getElementById('file_to_upload').files[0];"
      "if(!file.name.includes('der')) {alert(\"Invalid file extension!\");window.location.replace(window.location.href);}"
    "});"
    "function uploadFile() {"
      "let file = document.getElementById('file_to_upload').files[0];"
      "var formdata = new FormData();"
      "formdata.append('data', file);"
      "formdata.append('contentType', false);"
      "formdata.append('processData', false);"
      "var ajax = new XMLHttpRequest();"        
      "ajax.upload.addEventListener('progress', progressHandler);"
      "ajax.open('POST', '/updateFS');"
      "ajax.send(formdata);"   
      "ajax.onload =function(){window.location.replace(window.location.href);}"
    "}"
    "function progressHandler(ev) {"   
      "let totalSize = ev.total;" // total size of the file in bytes
      "let loadedSize = ev.loaded;" // loaded size of the file in bytes
      "document.getElementById(\"loaded_n_total\").innerHTML = \"Uploaded \" + loadedSize + \" bytes of \" + totalSize + \" bytes.\";"
      "var percent = (ev.loaded / ev.total) * 100;"
      "document.getElementById(\"progressBar\").value = Math.round(percent);"
    "}"
"</script>";
