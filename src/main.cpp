#include "ble_advscan2.h"
#include "ble_adv_print2.h"
#include "mytimer.h"


#ifdef ENABLE_MQTT
#include "ha_mqtt_helper.h"
#include "myhash.h"
#endif

#ifdef ENABLEWIFIMANAGER
#include "mywifimgr.h"
#include "wifi_ap_helper.h"
#include "wifiwebmgr.h"

#else

#include "wifi_helper.h"

#endif 

#ifdef ENABLEWIFIMANAGER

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

WiFiManager * pwm=NULL;

const char* pmqttuser=nullptr;
const char* pmqttpass=nullptr;

void wifimgr_webtrigger_handle(){
    wifiwebmgr_trigger webtrigger= wifiwebmgr_status_loop();
    switch (webtrigger)
    {
    case wifiwebmgr_trigger::reset:
        wifimgr_eraseparams();
        break;
    case wifiwebmgr_trigger::apmode:
    // 不考虑 AP+STA 混合模式
        if(WiFi.getMode() != WIFI_MODE_AP)
            apmode_start();
        break;
    case wifiwebmgr_trigger::stamode:
        if(WiFi.getMode() != WIFI_MODE_STA) {
            if(pwm){
            WiFi.disconnect(true);
            WiFi.mode(WIFI_OFF);
            delay(200);
            pwm->autoConnect();
            }
        }
        break;
    case  wifiwebmgr_trigger::restart_esp:
        ESP.restart();
        break;
    default:
        break;
    }

}


#else 


#define EAP_USERNAME "user1"           
#define EAP_PASSWORD "password"      
//#define EAP_IDENTITY "anonymous"
#define EAP_IDENTITY EAP_USERNAME
#define EAP_SSID "yourssid"

#define NTPSERVER "ntp.test.com"

#ifdef ENABLE_MQTT
const char* MQTTBRK="mqtt.test.com";
const int MQTTPORT=1883;
const char* MQTTUSER="mqttuser";
const char* MQTTPSK="passoword";
#endif

#define MCAST_ADDR "239.254.253.252"
#define MCAST_PORT 2323U

#endif 

// mqtt 
#ifdef ENABLE_MQTT 

bool is_mqtt_vaild=false;  //通过 mqtt地址和端口 是否被填写判断mqtt是否有效

#define MQTTTITLE "BLE_PASSTHROUTH"  // mqtt显示的标题
#define NAME_BLESCANING  "ble_scaning"  //蓝牙扫描开关
#define NAME_BLEOUTPUT "ble_output"  //蓝牙透传输出方式 
#define NAME_BLEOUTPUT_PRINT "print" 
#define NAME_BLEOUTPUT_PROXY "proxy" 


WiFiClient tcpclient;
PubSubClient mqttclient;
ha_mqttconfig hacfg;
MyTimer timer_mqttpubstate=180*1000;
void mqttCallback(uint32_t topic_phash, char* topic ,byte* payload, unsigned int length);
void ha_mqtt_additional_config(NimBLEScan* pscan,ha_mqttconfig* hacfg,PubSubClient* mqttclient);

char tp_cmd[52];
ha_mqttcfg_pair cfgtbl[5];

volatile bool vlt_mqtt_newmsg=false;
volatile int vlt_mqtt_newmsgvalue=0;

void mqtt_handle_loop();

#ifdef ENABLEWIFIMANAGER
void wm_mqtt_connnect();
#endif


#endif



void mcastsender_start(){
#ifdef ENABLEWIFIMANAGER
    uint16_t mcast_port = atoi(wm_mcast_port.getValue());
    //mylog("mcastsender_start: mcast= %s port=%u\n",wm_mcast_addr.getValue(),mcast_port);
    mylogmcast_start(wm_mcast_addr.getValue(),mcast_port);    
#else
    mylogmcast_start(MCAST_ADDR,MCAST_PORT);
#endif     
}


MyRingQueue<ble_scan_pk_info_t> bleadv_que;
BleAdvScanDedupCallback blecb(&bleadv_que);
NimBLEScan* pscan=NULL;
bool passthrough_popque =false;

typedef void(*callback_popque)(MyRingQueue<ble_scan_pk_info_t> *pque,bool pop);
callback_popque cbque;

void failed2do();



void setup(){
    serial_begin();

    //设置回调 队列输出方式 print 或 组播  通过mqtt设置 
    cbque=quepop_mcast;
    //cbque=quepop_print;

#ifdef ENABLEWIFIMANAGER


    pwm=wifimgr_setup(mgrparms, mgrparms_cnt);
    
    for(size_t i=0;i<mgrparms_cnt;i++){
        mylog("wifimgr getID=%s getValue=%s\n" ,mgrparms[i]->getID(),mgrparms[i]->getValue());
    }

    apmode_setup(wm_ap_mode_ssid.getValue(),wm_ap_mode_pass.getValue(),wm_ap_mode_ip.getValue());

    wifiwebmgr_start();


    mcastsender_start();
    pscan=ble_advscan_init2();
    blecb.init_table();
    ble_advscan_setcallback2(pscan,&blecb,true);
    ble_advscan_start2(pscan,0);

        //sta模式 启动ntp  mqtt
    if(WiFi.getMode() == WIFI_MODE_STA){

        if(wm_ntp_server.getValueLength()>6)
            time_init(wm_ntp_server.getValue());

        #ifdef ENABLE_MQTT   
        //mqtt 判断方法 如果没有指定mqtt地址和端口 就表示不使用 (空置)
            wm_mqtt_connnect();
        #endif 
    }
    
    
#else
        if(wifi_connect_block(EAP_SSID,EAP_USERNAME,EAP_PASSWORD) == false){
            failed2do();
        }

        time_init(NTPSERVER,8*3600,0);
      
        mcastsender_start();
        pscan=ble_advscan_init2();
        blecb.init_table();
        ble_advscan_setcallback2(pscan,&blecb,true);
        ble_advscan_start2(pscan,0);

        // mqtt config
        #ifdef ENABLE_MQTT
            is_mqtt_vaild=ha_mqtt_basestart(&hacfg,&tcpclient,&mqttclient,MQTTBRK,MQTTPORT,256,60,mqttCallback,NULL,MQTTUSER,MQTTPSK,MQTTTITLE);
            if(is_mqtt_vaild) {
                ha_mqtt_additional_config(pscan,&hacfg,&mqttclient);
                
            }

        #endif 

#endif 

}

wifi_mode_t wifimode;
 
void loop(){

#ifdef ENABLEWIFIMANAGER 

    wifimgr_webtrigger_handle();

    if(getwifimode_loop(&wifimode)){

        switch (wifimode)
        {
        case wifi_mode_t::WIFI_MODE_AP:
            time_sntpstop();
            // mqtt 停止 ap模式不使用mqtt
            mqttclient.disconnect();
            break;
        case wifi_mode_t::WIFI_MODE_STA:
            time_init(wm_ntp_server.getValue());
            //mqtt start
            if(mqttclient.connected()==false)
                wm_mqtt_connnect();
            break;
        default:
            break;
        }
        //mcast 重启
        mylogmcast_stop();
        delay(20);
        mcastsender_start();
        //重启web 
        wifiwebmgr_stop();
        delay(20);
        wifiwebmgr_start();
    }

#endif // ENABLEWIFIMANAGER

#ifdef ENABLE_MQTT

if(is_mqtt_vaild){

    #ifdef ENABLEWIFIMANAGER
    bool ret;
    if(wifi_mode_t::WIFI_MODE_STA == WiFi.getMode())
        ret=mqtt_connect_loop(&mqttclient,hacfg.nodename,pmqttuser,pmqttpass,hacfg.topic_availability,NULL);

    #else

    bool ret=mqtt_connect_loop(&mqttclient,hacfg.nodename,MQTTUSER,MQTTPSK,hacfg.topic_availability,NULL);

    #endif //ENABLEWIFIMANAGER

   if( ret==true) {
        mqtt_handle_loop();

        if(timer_mqttpubstate){
            mqtt_ha_basestate_public(&mqttclient,&hacfg,false);
        }
    }

}

#endif //ENABLE_MQTT

    if(cbque){
        if(passthrough_popque==true){
            cbque(&bleadv_que,true);
            passthrough_popque=false;
        }else{
            cbque(&bleadv_que,false);
            passthrough_popque=true;
        }
    }

    loop_idle();
}


void failed2do(){
  mylog("go deepsleep 30s\n");
  esp32_deepsleep(30);
}

#ifdef ENABLE_MQTT

const uint8_t CB_MQTT_STATE_ON[]={'O','N'};
const uint8_t CB_MQTT_STATE_OFF[]={'O','F','F'};

void mqttCallback(uint32_t topic_phash, char* topic ,byte* payload, unsigned int length){

  #ifdef MYPRINT  
  char pl[32];
  memcpy(pl,payload,length);
  mylog("hash: 0x%08x \ntopic: %s\npayload: %s\n",topic_phash,topic,pl);
  #endif 

  switch (topic_phash){

  case 0xb094b555: /*ble_scaning/set*/
    if(memcmp((const byte*)payload,CB_MQTT_STATE_ON,length) == 0){
      vlt_mqtt_newmsgvalue=0x00000001;
    }else 
      if(memcmp((const byte*)payload,CB_MQTT_STATE_OFF,length) == 0){
        vlt_mqtt_newmsgvalue=0x00000002;
      }
    vlt_mqtt_newmsg=true;  
    break;  

    case 0x8de3b90d: /*ble_output/set*/   
    {
    
      uint32_t mode_hash=fnv1a_hash(payload,length);
      mylog("ble_output/set hash=  0x%08x \n",mode_hash);
        switch (mode_hash)
        {
        case 0x16378a88 : /*print*/
            vlt_mqtt_newmsgvalue=0x00000003;
            break;
        case 0x7da2065b: /*proxy*/
            vlt_mqtt_newmsgvalue=0x00000004;
        break;
        
        default:
            break;
        }
    vlt_mqtt_newmsg=true;
    }
    break;


    default: break;
  }

}

void ha_mqtt_bledav_bleoutput_state_public(ha_mqttconfig* hacfg,PubSubClient* mqttclient,uint state){
    
    switch (state)
    {
    case 0x03:
        
        mqtt_ha_public_state(mqttclient,hacfg,NAME_BLEOUTPUT,(const uint8_t*)NAME_BLEOUTPUT_PRINT,strlen(NAME_BLEOUTPUT_PRINT));
        break;
    case 0x04:    
  
        mqtt_ha_public_state(mqttclient,hacfg,NAME_BLEOUTPUT,(const uint8_t*)NAME_BLEOUTPUT_PROXY,strlen(NAME_BLEOUTPUT_PROXY));
        break;
    default:
        break;
    } 
}

void ha_mqtt_additional_config(NimBLEScan* pscan,ha_mqttconfig* hacfg,PubSubClient* mqttclient){

  //二元传感器 开关蓝牙 
  snprintf(tp_cmd, sizeof(tp_cmd), "%s/%s/set",hacfg->nodename,NAME_BLESCANING);
  cfgtbl[0].key="command_topic";
  cfgtbl[0].val=tp_cmd;
  cfgtbl[1].key="payload_on";
  cfgtbl[1].val="ON";
  cfgtbl[2].key="payload_off";
  cfgtbl[2].val="OFF";
  cfgtbl[3].key="icon";
  cfgtbl[3].val="mdi:bluetooth";
  mqtt_ha_public_config(mqttclient, hacfg, HA_MQTT_COMPONENT_SWITCH, "蓝牙扫描", NAME_BLESCANING, NULL, cfgtbl, 4);
  mqtt_subscribe(mqttclient,tp_cmd);      

  
  //组播地址 
  mqtt_ha_public_config(mqttclient,hacfg,HA_MQTT_COMPONENT_SENSOR,"组播地址","mcast",NULL,        
      (const ha_mqttcfg_pair[]){
      {"icon","mdi:ip"},
      {"entity_category","diagnostic"},},2);

  //输出方式 output  print proxy 
  snprintf(tp_cmd, sizeof(tp_cmd), "%s/%s/set",hacfg->nodename,NAME_BLEOUTPUT);
  cfgtbl[0].key="command_topic";
  cfgtbl[0].val=tp_cmd;
  cfgtbl[1].key="options";
  cfgtbl[1].val="[\"proxy\",\"print\"]";
  cfgtbl[2].key="icon";
  cfgtbl[2].val="mdi:bluetooth-settings";
  cfgtbl[3].key="entity_category";
  cfgtbl[3].val="config";
  mqtt_ha_public_config(mqttclient, hacfg, HA_MQTT_COMPONENT_SELECT, "输出方式", NAME_BLEOUTPUT, NULL, cfgtbl, 4);
  mqtt_subscribe(mqttclient,tp_cmd);      

  //发布 ble_output当前状态 
  ha_mqtt_bledav_bleoutput_state_public(hacfg,mqttclient,4);   //默认输出 passthrough

    //发布初始状态 ble  是否在扫描 
  const uint8_t *pl=CB_MQTT_STATE_OFF;
  size_t l =3;
  if(pscan->isScanning()){
    pl=CB_MQTT_STATE_ON;
    l=2;
  }
  mqtt_ha_public_state(mqttclient,hacfg,NAME_BLESCANING,pl,l);
  mylog_mcast_getaddrstr(tp_cmd,sizeof(tp_cmd));
  mqtt_ha_public_state(mqttclient,hacfg,"mcast",(const uint8_t*)tp_cmd,strlen(tp_cmd));

}


void mqtt_handle_loop(){
    if(vlt_mqtt_newmsg){
        vlt_mqtt_newmsg=false;
        mylog("vlt_mqtt_newmsg=%u  vlt_mqtt_newmsgvalue=%u\n",vlt_mqtt_newmsg,vlt_mqtt_newmsgvalue);
        switch (vlt_mqtt_newmsgvalue){
            case 0x00000001:
                if(pscan->isScanning()== false) ble_advscan_start2(pscan,0);
                  mqtt_ha_public_state(&mqttclient,&hacfg,NAME_BLESCANING,CB_MQTT_STATE_ON,sizeof(CB_MQTT_STATE_ON));
            break;
            case 0x00000002:
                if(pscan->isScanning() ==true ) ble_advscan_stop2(pscan);
                mqtt_ha_public_state(&mqttclient,&hacfg,NAME_BLESCANING,CB_MQTT_STATE_OFF,sizeof(CB_MQTT_STATE_OFF));
            break;

            case 0x00000003:
                cbque=quepop_print;
                ha_mqtt_bledav_bleoutput_state_public(&hacfg,&mqttclient,0x00000003);  
            break;

            case 0x00000004:
                cbque=quepop_mcast;
                ha_mqtt_bledav_bleoutput_state_public(&hacfg,&mqttclient,0x00000004);  
            break;
            default: break;
        }
        vlt_mqtt_newmsgvalue=0;
    }
}

#ifdef ENABLEWIFIMANAGER
void wm_mqtt_connnect(){
    if(wm_mqtt_host.getValueLength() > 6 && wm_mqtt_port.getValueLength() > 1){
        pmqttuser=wm_mqtt_user.getValue();
        pmqttpass=wm_mqtt_pass.getValue();
        bool anon = (strcmp(pmqttuser, "") == 0) || (strcmp(pmqttpass, "") == 0);
        if(anon){
            pmqttuser=nullptr; pmqttpass=nullptr;
        }
         //这个版本不加密

        is_mqtt_vaild=ha_mqtt_basestart(&hacfg,&tcpclient,&mqttclient,wm_mqtt_host.getValue(),(uint16_t)atoi(wm_mqtt_port.getValue()),
        256,60,mqttCallback,NULL,pmqttuser,pmqttpass,MQTTTITLE);
        if(is_mqtt_vaild) {
            ha_mqtt_additional_config(pscan,&hacfg,&mqttclient);
        }
    }
}
#endif //ENABLEWIFIMANAGER

#endif //ENABLE_MQTT
