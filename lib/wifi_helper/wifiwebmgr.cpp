#include "wifiwebmgr.h"
#include <WebServer.h>

WebServer _wifimgr_server(80);
volatile int _wifimgr_trigger= 0;


void wifimgr_web_handleIndex() {

String html = R"HTML(
<!DOCTYPE html>
<html lang="zh-CN">
<head>
<meta charset="UTF-8">
<meta name="viewport" content="width=device-width, initial-scale=1.0">
<title>ESP WiFi Control</title>
<style>
*{
    box-sizing: border-box;
    margin:0;
    padding:0;
}
body{
    font-family: system-ui, -apple-system, sans-serif;
    background: #f4f7fa;
    color:#222;
    padding:40px 20px;
    max-width:520px;
    margin:0 auto;
}
.card{
    background:#fff;
    padding:32px;
    border-radius:16px;
    box-shadow: 0 4px 20px rgba(0,0,0,0.08);
}
h1{
    font-size:22px;
    text-align:center;
    margin-bottom:28px;
    color:#1f2937;
}
.btn{
    width:100%;
    padding:14px;
    margin:10px 0;
    border:none;
    border-radius:10px;
    font-size:16px;
    cursor:pointer;
    transition: all 0.18s ease;
}
.btn:hover{
    transform: translateY(-2px);
}
.btn:active{
    transform: translateY(0px);
}
.btn-reset{
    background-color: #2f8cbd;
    color:white;
}
.btn-ap{
    background-color: #2f8cbd;
    color:white;
}
.btn-sta{
    background-color: #2f8cbd;
    color:white;
}
.btn-reboot{
    background-color: #2f8cbd;
    color:white;
}
</style>
</head>
<body>
<div class="card">
    <h1>ESP WiFi 控制</h1>
    <button class="btn btn-reset" onclick="doReset()">Reset WiFi</button>
    <button class="btn btn-ap" onclick="doSoftAP()"> AP mode</button>
    <button class="btn btn-sta" onclick="doSTA()">STA mode</button>
    <button class="btn btn-reboot" onclick="doRestartESP()">restart ESP</button>
</div>

<script>
async function doReset(){
  if(!confirm('Confirm reset wifi config')) return;
  let r = await fetch('/reset');
  alert(await r.text());
}
async function doSoftAP(){
  if(!confirm('Confirm set ap mode')) return;
  let r = await fetch('/softap');
  alert(await r.text());
}
async function doSTA(){
  if(!confirm('Confirm set sta mode')) return;
  let r = await fetch('/setsta');
  alert("指令已发送");
}
async function doRestartESP(){
  if(!confirm('Confirm restart ESP')) return;
  let r = await fetch('/restartesp');
  alert(await r.text());
}
</script>
</body>
</html>
)HTML";


  _wifimgr_server.send(200, "text/html; charset=utf-8", html);
}

void wifimgr_web_handleReset() {
  _wifimgr_trigger = 1;
  _wifimgr_server.send(200, "text/plain; charset=utf-8", "config reset...");
}

void wifimgr_web_handleSoftAP() {
  _wifimgr_trigger = 2;
  _wifimgr_server.send(200, "text/plain; charset=utf-8", "turn to ap mode");
}

void wifimgr_web_handleSetsta() {
  _wifimgr_trigger = 3;
  _wifimgr_server.send(200, "text/plain; charset=utf-8", "turn to sta mode");
}

void wifimgr_web_handleRestartESP() {
  _wifimgr_trigger = 4;
  _wifimgr_server.send(200, "text/plain; charset=utf-8", "restart esp");
}

void wifiwebmgr_start(){
  _wifimgr_server.on("/", wifimgr_web_handleIndex);
  _wifimgr_server.on("/reset", wifimgr_web_handleReset);
  _wifimgr_server.on("/softap", wifimgr_web_handleSoftAP);
  _wifimgr_server.on("/setsta", wifimgr_web_handleSetsta);
  _wifimgr_server.on("/restartesp", wifimgr_web_handleRestartESP);

  _wifimgr_server.begin();    
}


void wifiwebmgr_stop(){
  _wifimgr_server.stop();    
}


wifiwebmgr_trigger wifiwebmgr_status_loop(){
    
    _wifimgr_server.handleClient();

    if(_wifimgr_trigger == 1){
        _wifimgr_trigger=0;
      return wifiwebmgr_trigger::reset;  
    }

    if(_wifimgr_trigger == 2){
        _wifimgr_trigger=0;
       return wifiwebmgr_trigger::apmode;
    }

    if(_wifimgr_trigger == 3){
      _wifimgr_trigger=0;

     return wifiwebmgr_trigger::stamode;
    }
    if(_wifimgr_trigger == 4){
      return wifiwebmgr_trigger::restart_esp;
    }
    return wifiwebmgr_trigger::undef;
}
