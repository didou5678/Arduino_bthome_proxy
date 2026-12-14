#ifndef _MYWIFI_AP_H
#define _MYWIFI_AP_H

#include "mybase.h"
#include "WiFi.h"

/*
启动ap 热点
*/


#define WIFIMGR_APMODE_SSID "myap"
#define WIFIMGR_APMODE_PASS "12345678"
#define WIFIMGR_APMODE_IP "192.168.8.1"
#define WIFIMGR_APMODE_MASK "255.255.255.240"

typedef struct {
  char apname[32];
  char appass[32];
  uint32_t apip;
  uint32_t gateway;
  uint32_t netmask;
} wifi_ap_info_t;


//配置ap信息  不需要释放 wifi_ap_info_t* 返回值是个全局变量 只读不要修改
wifi_ap_info_t* apmode_setup(const char* ssid,const char* pass,const char* apip,const char* netmask=WIFIMGR_APMODE_MASK);

void apmode_start();

//在loop 轮询 获取wifi mode的改变 
bool getwifimode_loop(wifi_mode_t* newwifimode);


#endif //_MYWIFI_AP_H