#ifndef MYMQTTHELPER
#define MYMQTTHELPER
#include <mybase.h>
#include <PubSubClient.h>

#ifdef ENABLE_MQTT_TLS
#include <WiFiClientSecure.h>
#endif

#if defined(ESP32)
#include <WiFi.h>
#elif defined(ESP8266)
#include <ESP8266WiFi.h>
#endif 

/*
导入库 PubSubClient
lib_deps =
 knolleary/PubSubClient  
 */



/*
void setup() {
  Serial.begin(115200);
  //while (!Serial);

  

  if(is_wificonnected()==false){
    if(!wifi_connect()){
      mqtt_printf("failed,restart esp....\n");
      delay(30000);
      ESP.restart();
      return;
    }
    
    time_init();  
    mqtt_init();

    mqtt_connect();
  
  }

}

void loop(){
mqtt_connect();
}

 */



/*
调用顺序
mqtt_init(_tls)  -> mqtt_connect 

*/


#define MQTT_RETRYCOUNT 10U
#define MQTT_RETRYWAIT 3000U
#define MQTT_BUFSIZE 512U
//mqtt callback 防抖 单位毫秒
#define MQTT_DEBOUNCE_PERIOD 800U



#ifdef MQTTPRINT
  // 开启调试：执行Serial.println
  #define mqtt_println(msg) Serial.println(msg)
  #define mqtt_printf(fmt, ...) Serial.printf(fmt, ##__VA_ARGS__)
#else  
  #define mqtt_println(msg)
  #define mqtt_printf(fmt, ...)
#endif 

/*
防抖 避免短时间内被大量消息灌入 返回true继续执行 返回false 触发防抖机制 条件判断代码不要继续执行
如果 period设置为0 则不设置防抖 直接通过
*/

bool mqtt_debounce(unsigned long period=MQTT_DEBOUNCE_PERIOD);

//定义mqtt回调 不用内置的std::function 
typedef void(*pfnmqttcallback) (char *, uint8_t *, unsigned int);


void mqtt_init(WiFiClient* client,PubSubClient* mqttclient,const char* mqttbrk,uint16_t mqttport,uint16_t buffsize=MQTT_BUFSIZE,int keepalived=60,pfnmqttcallback callback=NULL);

//build_flags = -D ENABLE_MQTT_TLS
#ifdef ENABLE_MQTT_TLS
//tls连接有时会断开 socket错误
void mqtt_init_tls(NetworkClientSecure* client, PubSubClient* mqttclient,const char* mqttbrk,uint16_t mqttport,uint16_t buffsize=MQTT_BUFSIZE,int keepalived=60, pfnmqttcallback callback=NULL,bool setInsecure=true);
#endif

//用于setup 阻塞调用 重试次数
bool mqtt_connect(PubSubClient* mqttclient,const char* mqttid,const char* user,const char* psk,const char* willtopic=(const char*)nullptr,const char ** subscribe=NULL,int subscribe_cnt=0,int qos=0,bool willRetain=true,const char* willMessage="offline");

bool mqtt_public_availability(PubSubClient* mqttclient,const char* topic_avail,bool online);

//用于loop 非阻塞调用 依靠定时器 定时判断连接状态
bool mqtt_connect_loop(PubSubClient* mqttclient,const char* mqttid,const char* user,const char* psk,const char* willtopic=(const char*)nullptr,const char ** subscribe=NULL,int subscribe_cnt=0,int qos=0,bool willRetain=true,const char* willMessage="offline");

//安全的订阅
bool mqtt_subscribe(PubSubClient* mqttclient,const char* topic);


/*
-4  MQTT_CONNECTION_TIMEOUT     TCP发了包，没收到回复
-3  MQTT_CONNECTION_LOST        连上之后中途断连
-2  MQTT_CONNECT_FAILED         TCP握手失败 / TLS握手失败 / 底层client connect返回false
-1  MQTT_DISCONNECTED           正常断开、未连接
0   MQTT_CONNECTED              成功
1   MQTT_CONNECT_BAD_PROTOCOL   协议版本不支持
2   MQTT_CONNECT_BAD_CLIENT_ID  clientId非法
3   MQTT_CONNECT_UNAVAILABLE    服务不可用
4   MQTT_CONNECT_BAD_CREDENTIALS用户名密码错
5   MQTT_CONNECT_UNAUTHORIZED   未授权（broker CONNACK返回5）
*/

int mqtt_state(PubSubClient* mqttclient);


/*
//手动定时器 因为ticer不能调用 mqtt 组件 
static uint32_t mqttlastReport=0;
static inline bool mqtt_intimer(uint32_t interval){
  uint32_t nowT=millis();
  if(nowT-mqttlastReport >= interval)
  {
    mqttlastReport=nowT;
    return true;
  }
  return false;
}*/

#endif 
