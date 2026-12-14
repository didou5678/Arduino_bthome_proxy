#include "wifi_ap_helper.h"
#include <IPAddress.h>
#include "mytimer.h"

wifi_ap_info_t _apinfo;

void wifi_event_cb(arduino_event_id_t event);

static uint32_t ipstr2u32(const char *s)
{
  IPAddress tmp;
  tmp.fromString(s);
  return (uint32_t)tmp;
}

wifi_ap_info_t* apmode_setup(const char* ssid,const char* pass,const char* apip,const char* netmask){
  if(!ssid || !pass || !apip || !netmask) {
  //出现错误 回滚到默认
    mylog("ap config roll back default\n");
    strcpy(_apinfo.apname,WIFIMGR_APMODE_SSID);
    strcpy(_apinfo.appass,WIFIMGR_APMODE_PASS);
    _apinfo.apip=ipstr2u32(WIFIMGR_APMODE_IP);
    _apinfo.gateway=_apinfo.apip;
    _apinfo.netmask=ipstr2u32(WIFIMGR_APMODE_MASK);
    
  }else{
    mylog("ap config set from args");
    strcpy(_apinfo.apname,ssid);
    strcpy(_apinfo.appass,pass);
    _apinfo.apip=ipstr2u32(apip);
    _apinfo.gateway=_apinfo.apip;
    _apinfo.netmask=ipstr2u32(netmask);
  }
  return &_apinfo;
}



void apmode_start() {
    WiFi.disconnect(true);
    WiFi.mode(WIFI_OFF);
    delay(200);
    WiFi.mode(WIFI_AP);
    WiFi.softAPConfig( IPAddress(_apinfo.apip) ,IPAddress(_apinfo.gateway),IPAddress(_apinfo.netmask));
    WiFi.softAP(_apinfo.apname, _apinfo.appass);
    mylog("AP mode Started, SSID: %s pass: %s ipaddr: %s\n", _apinfo.apname,_apinfo.appass,IPAddress(_apinfo.apip).toString().c_str());
}


MyTimer tmr_wifimode=500U;
volatile wifi_mode_t curwifimode=wifi_mode_t::WIFI_MODE_NULL;
bool getwifimode_loop(wifi_mode_t* newwifimode){
  if(tmr_wifimode){
    wifi_mode_t newmode=WiFi.getMode();
    if(curwifimode!=newmode){
      curwifimode=newmode;
      if(newwifimode) *newwifimode=newmode;
      return true;
    }
  }
  return false;
}
