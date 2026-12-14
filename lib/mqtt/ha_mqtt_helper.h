#ifndef _HA_MQTT_HELPER_H
#define _HA_MQTT_HELPER_H
#include <mqtt_helper.h>


/*
调用流程 

wifi_connect ->  mqtt_init(_tls) -> init_ha_mqttconfig -> mqtt_connect -> 多个 mqtt_ha_public_config -> 每个config发布state mqtt_ha_public_state


mqtt_init(&tcpclient,&mqttclient,MQTTBRK,MQTTPORT,256,60,mqttCallback);

init_ha_mqttconfig(&hacfg,(const char*)nullptr,"esp01s_8caa","esp01s_8caa123456","ESP01S","espressif");

mqtt_connect(&mqttclient,MQTTID,MQTTUSER,MQTTPSK,hacfg.topic_availability);

mqtt_ha_public_config(mqttclient,hacfg,HA_MQTT_COMPONENT_SENSOR,"运行时长","uptime",NULL,        
(const ha_mqttcfg_pair[]){
{"icon","mdi:timer-outline"},
{"device_class","duration"},
{"unit_of_measurement","s",},
{"state_class","measurement"}},4);

//uptime
mymills s= myuptime1();
s.u64/=1000;
sniprintf(strbuff,sizeof(strbuff),"%" PRIu64 ,s.u64);
mqtt_ha_public_state(mqttclient,hacfg,"uptime",(const uint8_t*)strbuff,strlen(strbuff));

*/


static const char* HA_MQTT_COMPONENT_SENSOR="sensor";
static const char* HA_MQTT_COMPONENT_SWITCH="switch";    //HA 前端可以点击开关下发指令到 MQTT，同时设备上报状态 "payload_on":"1",    "payload_off":"0" 也可 on off
static const char* HA_MQTT_COMPONENT_TEXT="text";
static const char* HA_MQTT_COMPONENT_BINARYSENSOR="bianry_sensor";  // "payload_on":"1",    "payload_off":"0", 只能上报状态，HA 不能下发指令控制设备
static const char* HA_MQTT_COMPONENT_BUTTON="button";
static const char* HA_MQTT_COMPONENT_NUMBER="number";
static const char* HA_MQTT_COMPONENT_SELECT="select";
static const char* HA_MQTT_COMPONENT_LIGTH="ligth";
static const char* HA_MQTT_COMPONENT_FAN="fan";
static const char* HA_MQTT_COMPONENT_COVER="cover";
static const char* HA_MQTT_COMPONENT_LOCK="lock";
static const char* HA_MQTT_COMPONENT_CLIMATE="climate";
static const char* HA_MQTT_COMPONENT_UPDATE="update";
static const char* HA_MQTT_COMPONENT_EVENT="event";



typedef struct {
    char discover[16]; //发现前缀 homeassistant
    char nodename[24]; // 如esp01s 
    char titlename[24]; //标题 如房间继电器
    char topic_availability[64]; //在线主题
    char device_field[160];
} ha_mqttconfig;


typedef struct {
const char* key;
const char* val;
} ha_mqttcfg_pair;


bool init_ha_mqttconfig(
    OUT ha_mqttconfig * hacfg,
    const char* discover, /*前缀 */
    const char* nodename, /*路径名如esp01s_xxxx , bedroom*/
    const char* titlename=NULL, /*显示标题*/
    const char* identifiers=NULL, /*统一标识符,可以与nodename一样*/
    const char* model=NULL,
    const char* manufacturer=NULL, 
    const char* sw_version=NULL
  );







#ifdef USINGTHISCODE 
/*

    mqtt_public_haconfig_any(&mqttclient,&hacfg,"sensor","WiFi RSSI","wifi_rssi","wifi_rssi",
    (const ha_mqttcfg_pair[]){
    {"unit_of_measurement", "dBm"},
    {"device_class", "signal_strength"},
    {"state_class", "measurement"},
    {"entity_category","diagnostic"}
    },
    4
    );

*/

bool mqtt_public_haconfig_switch(    
  PubSubClient* mqttclient,
  ha_mqttconfig * hacfg,
  const char* component, /*ha定义的传感器名称只有 switch binary_sensor*/
  const char* title, /*传感器显示名*/
  const char* pathname, /*传感器路径名 $node_$pathname组合 如 esp01sxxx_relay1234*/
  const char* unique_id /*传感器唯一id 填入 dht20_hum 产生 eps01sxxx_dht20_hum*/
  );


#define mqtt_public_haconfig_binarysensor mqtt_public_haconfig_switch  


bool mqtt_public_haconfig_any(PubSubClient* mqttclient, ha_mqttconfig * hacfg,const char* component,const char* title, const char* pathname, const char* unique_id,const ha_mqttcfg_pair cfgkv[],int cnt);
#endif //USINGTHISCODE



//考虑到上面的 mqtt_public_haconfig_switch mqtt_public_haconfig_any 内存分片太小  发送一个config需要十几次write 效率太低 
//unique_id 在整个ha唯一 
//delayms 每发一个包就delay一下 避免发包太快导致失败 范围1-100ms 不在范围内 不做延迟 
bool mqtt_ha_public_config(PubSubClient* mqttclient, ha_mqttconfig * hacfg,const char* component,const char* title, const char* pathname, const char* unique_id,const ha_mqttcfg_pair cfgkv[],int cnt,uint32_t delayms=10);

//传感器发布状态
//delayms 每发一个包就delay一下 避免发包太快导致失败 范围1-100ms 不在范围内 不做延迟 
bool mqtt_ha_public_state(PubSubClient* mqttclient, ha_mqttconfig * hacfg,const char* pathname,const uint8_t* payload,unsigned int len, bool retain=false,uint32_t delayms=10);

//封装 发布常规 ha config 每个设备内置
void mqtt_ha_baseconfig_public(PubSubClient* mqttclient, ha_mqttconfig * hacfg);

//封装 常规 state发布 isinit true时 全部state发布 ,false 用于定时器发布 
void mqtt_ha_basestate_public(PubSubClient* mqttclient, ha_mqttconfig * hacfg,bool isinit);

/*
不同与 mqtt_help.h 定义的 *pfnmqttcallback ,此回调使用hash 将topic hash化 
用于 ha_mqtt_start 函数的封装调用 
参数 uint32_t:  topic的hash 
char*: topic 原文
uint8_t* payload
uint payloadlen
*/
typedef void(*pfn_HA_mqttcallback) (uint32_t, char * ,uint8_t *, unsigned int);

//重设全局pfn_HA_mqttcallback回调
void set_pfn_HA_mqttcallback(pfn_HA_mqttcallback callback);


/*
不加引号的情况 
1. 数组 []
2. 对象 {}
3. 数字 number  整数、小数、负数、科学计数法 `123`, `-45.6`, `1e5`
4. 布尔 true /false（必须全小写，大写`True`非法）
5. null（小写，不是`NULL`/`Nil`）
*/
void ha_mqtt_json_format_value(char* buff,const char* jsonstr);



/*
高度封装的内置 ha mqtt 连接+config 发布 
先调用 mqtt_init 或 mqtt_init_tls 然后再调用  ha_mqtt_basestart  由外部决定明文mqtt还是加密mqtt
*/
bool ha_mqtt_basestart(ha_mqttconfig* hacfg,WiFiClient* tcpclient,PubSubClient* mqttclient,
    const char* mqttbrk,uint16_t mqttport,uint16_t buffsize,int keepalived,pfn_HA_mqttcallback callback,
    const char* mqttid, const char* mqttuser,const char* mqttpsk,
    const char* title=NULL,const char* manufacturer="espressif");

#ifdef ENABLE_MQTT_TLS
bool ha_mqtt_basestart_tls(ha_mqttconfig* hacfg,NetworkClientSecure* tcpclient,PubSubClient* mqttclient,
    const char* mqttbrk,uint16_t mqttport,uint16_t buffsize,int keepalived,pfn_HA_mqttcallback callback,
    const char* mqttid, const char* mqttuser,const char* mqttpsk,
    const char* title=NULL,const char* manufacturer="espressif",bool setInsecure=true);    
#endif

#endif //_HA_MQTT_HELPER_H
