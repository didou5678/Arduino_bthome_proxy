#ifdef ENABLEWIFIMANAGER  //使用宏开关 

#ifndef _MYWIFIMANAGER_H
#define _MYWIFIMANAGER_H



#include "mybase.h"
#include <WiFi.h>
#include <WiFiManager.h>
#include <Preferences.h>


#define WIFIMGR_CONFIG_SSID  NULL /*"ESP-Config"*/
#define WIFIMGR_CONFIG_PASS  NULL /*"12345678"*/




/*
WiFiManagerParameter* params[] 在调用方必须是全局有效的变量 如果是临时引用 params将指向无效地址 引发crash 
cnt  params 数组的个数 
 */
WiFiManager* wifimgr_setup(WiFiManagerParameter* params[]=NULL,size_t cnt=0);

void wifimgr_eraseparams();


/*
用法
#include "mybase.h"
#include "mywifimgr.h"

wifimgr_runmode_t runmode;

WiFiManagerParameter wm_mqtt_host("mqtt_host", "mqtt地址", "", 64);
WiFiManagerParameter wm_mqtt_port("mqtt_port", "mqtt端口", "1883", 6);
WiFiManagerParameter wm_mqtt_user("mqtt_user", "mqtt用户名", "", 32);
WiFiManagerParameter wm_mqtt_pass("mqtt_pass", "mqtt密码", "", 32);
WiFiManagerParameter wm_ntp_server("ntp_server","ntp server","0.cn.pool.ntp.org",64);
WiFiManagerParameter wm_ap_mode_ssid("ap_mode_ssid","ap ssid","bladvscan",16);
WiFiManagerParameter wm_ap_mode_pass("ap_mode_pass","ap pass","12345678",32);
WiFiManagerParameter wm_ap_mode_ip("ap_mode_ip","ap ip","192.168.8.1",16);
WiFiManagerParameter wm_mcast_addr("mcast_addr","mcast addr","239.254.253.252",16);
WiFiManagerParameter wm_mcast_port("mcast_port","mcast port","2323",5);

WiFiManagerParameter * mgrparms[]={
    &wm_mqtt_host,&wm_mqtt_port,&wm_mqtt_user,&wm_mqtt_pass,&wm_ntp_server,
    &wm_ap_mode_ssid,&wm_ap_mode_pass,&wm_ap_mode_ip,&wm_mcast_addr,&wm_mcast_port};

size_t mgrparms_cnt = sizeof(mgrparms)/sizeof(mgrparms[0]);

void setup(){
    serial_begin();
    wifimgr_setup(mgrparms, mgrparms_cnt);

    for(size_t i=0;i<mgrparms_cnt;i++){
        mylog("wifimgr getID=%s getValue=%s\n" ,mgrparms[i]->getID(),mgrparms[i]->getValue());
    }
}


*/

#endif //ENABLEWIFIMANAGER
#endif