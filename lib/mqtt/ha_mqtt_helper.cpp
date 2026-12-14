#include <ha_mqtt_helper.h>
#include "mysysinfo.h"
#include "myhash.h"



#ifdef USINGTHISCODE 
//固定的字符 定义到全局避免内存碎片
const char* MQTT_BUILD_START="{";
const char* MQTT_BUILD_NAME="\"name\":\"";
const char* MQTT_BUILD_UNIID="\"unique_id\":\"";
const char* MQTT_BUILD_TP_STATE="\"state_topic\":\"";
const char* MQTT_BUILD_TP_AVAIL="\"availability_topic\":\"";
const char* MQTT_BUILD_LINETAIL="\",";
const char* MQTT_BUILD_LEFTQUO="\"";
const char* MQTT_BUILD_MIDQUO="\":\"";


//switch binary_sensor
const char* MQTT_BUILD_TP_CMD="\"command_topic\":\"";
const char* MQTT_BUILD_PAYLOAD="\"payload_on\":\"ON\",\"payload_off\":\"OFF\",";

size_t mqtt_public_haconfig_common(PubSubClient* mqttclient,const char* title,const char* unique_id,const char* tp_sta,const char* tp_avail,const char* device_field );


//1.取值 measurement 2. total_increasing 3. total
//const char* MQTT_BUILD_SENSOR_STATECLASS="\"state_class\":\"";

//1.不使用state_class字段 2. 取值 config 3. 取值 diagnostic
//const char* MQTT_BUILD_SENSOR_ENTITY="\"entity_category\":\"";


size_t mqtt_public_haconfig_common(PubSubClient* mqttclient,const char* title,const char* unique_id,const char* tp_sta,const char* tp_avail,const char* device_field){
    size_t ret=0,sendtotallen=0;
    ret=mqttclient->write((const uint8_t*)MQTT_BUILD_NAME,strlen(MQTT_BUILD_NAME));
    if(ret == 0) return false;
    mqtt_printf("%s",MQTT_BUILD_NAME);
    sendtotallen+=ret;

    ret=mqttclient->write((const uint8_t*)title,strlen(title));
    if(ret == 0) return false;
    mqtt_printf("%s",title);
    sendtotallen+=ret;

    ret=mqttclient->write((const uint8_t*)MQTT_BUILD_LINETAIL,strlen(MQTT_BUILD_LINETAIL));
    if(ret == 0) return false;
    mqtt_printf("%s",MQTT_BUILD_LINETAIL);
    sendtotallen+=ret;

    ret=mqttclient->write((const uint8_t*)MQTT_BUILD_UNIID,strlen(MQTT_BUILD_UNIID));
    if(ret == 0) return false;
    mqtt_printf("%s",MQTT_BUILD_UNIID);
    sendtotallen+=ret;

    ret=mqttclient->write((const uint8_t*)unique_id,strlen(unique_id));
    if(ret == 0) return false;
    mqtt_printf("%s",unique_id);
    sendtotallen+=ret;

    ret=mqttclient->write((const uint8_t*)MQTT_BUILD_LINETAIL,strlen(MQTT_BUILD_LINETAIL));
    if(ret == 0) return false;
    mqtt_printf("%s",MQTT_BUILD_LINETAIL);
    sendtotallen+=ret;

    ret=mqttclient->write((const uint8_t*)MQTT_BUILD_TP_STATE,strlen(MQTT_BUILD_TP_STATE));
    if(ret == 0) return false;
    mqtt_printf("%s",MQTT_BUILD_TP_STATE);
    sendtotallen+=ret;    

    ret=mqttclient->write((const uint8_t*)tp_sta,strlen(tp_sta));
    if(ret == 0) return false;
    mqtt_printf("%s",tp_sta);
    sendtotallen+=ret;    
    
    ret=mqttclient->write((const uint8_t*)MQTT_BUILD_LINETAIL,strlen(MQTT_BUILD_LINETAIL));
    if(ret == 0) return false;
    mqtt_printf("%s",MQTT_BUILD_LINETAIL);
    sendtotallen+=ret;

    ret=mqttclient->write((const uint8_t*)MQTT_BUILD_TP_AVAIL,strlen(MQTT_BUILD_TP_AVAIL));
    if(ret == 0) return false;
    mqtt_printf("%s",MQTT_BUILD_TP_AVAIL);
    sendtotallen+=ret;

    ret=mqttclient->write((const uint8_t*)tp_avail,strlen(tp_avail));
    if(ret == 0) return false;
    mqtt_printf("%s",tp_avail);
    sendtotallen+=ret;    
    
    ret=mqttclient->write((const uint8_t*)MQTT_BUILD_LINETAIL,strlen(MQTT_BUILD_LINETAIL));
    if(ret == 0) return false;
    mqtt_printf("%s",MQTT_BUILD_LINETAIL);
    sendtotallen+=ret;

    ret=mqttclient->write((const uint8_t*)device_field,strlen(device_field));
    if(ret == 0) return false;
    mqtt_printf("%s\n",device_field);
    sendtotallen+=ret;
    return sendtotallen;    
}

bool mqtt_public_haconfig_switch(
  PubSubClient* mqttclient, 
  ha_mqttconfig * hacfg,
  const char* component,
  const char* title, 
  const char* pathname, 
  const char* unique_id 
  ){
    //用了全局变量 这个函数必须是阻塞式的
    char tp_config[60];
    char tp_state[48];
    char tp_command[48];

    snprintf(tp_config,sizeof(tp_config),"%s/%s/%s_%s/config",hacfg->discover,component,hacfg->nodename,pathname);
    mqtt_printf("%s\n",tp_config);
    snprintf(tp_state,sizeof(tp_state),"%s/%s/state",hacfg->nodename,pathname);
    mqtt_printf("tp_state=%s\n",tp_state);
    snprintf(tp_command,sizeof(tp_command),"%s/%s/set",hacfg->nodename,pathname);
    mqtt_printf("tp_command=%s\n",tp_command);
    
    // { = 1
    // ""name":"  + ", == 10 
    // "unique_id":"  13  + ",== 15
    // "state_topic":" 15 + ", == 17
    // "command_topic":" 17 + ", == 19
    // "payload_on":"ON","payload_off":"OFF", == 38
    // "availability_topic":" 22 + ", == 24
    size_t totallen=1+10+15+17+19+38+24;
    // device 块 + } 
    totallen+=strlen(hacfg->device_field);
     //title
    totallen+=strlen(title);
    //unique_id
    totallen+=strlen(unique_id);
    // state
    totallen+=strlen(tp_state);
    //cmd
    totallen+=strlen(tp_command);
    //pl avali
    totallen+=strlen(hacfg->topic_availability);
    mqtt_printf("budget config payload total length: %d\n",totallen);

    if(!mqttclient->beginPublish(tp_config,totallen,true)) return false;
    mqtt_printf("public config topic: %s\n",tp_config);
    
    mqtt_printf("----start public config payload----\n");
    size_t ret,sendtotallen;

    ret=mqttclient->write((const uint8_t*)MQTT_BUILD_START,strlen(MQTT_BUILD_START));
    if(ret == 0) return false;
    mqtt_printf("%s",MQTT_BUILD_START);
    sendtotallen+=ret;
    

//---  差异的先发送   
    ret=mqttclient->write((const uint8_t*)MQTT_BUILD_TP_CMD,strlen(MQTT_BUILD_TP_CMD));
    if(ret == 0) return false;
    mqtt_printf("%s",MQTT_BUILD_TP_CMD);
    sendtotallen+=ret;    

    ret=mqttclient->write((const uint8_t*)tp_command,strlen(tp_command));
    if(ret == 0) return false;
    mqtt_printf("%s",tp_command);
    sendtotallen+=ret;    
    
    ret=mqttclient->write((const uint8_t*)MQTT_BUILD_LINETAIL,strlen(MQTT_BUILD_LINETAIL));
    if(ret == 0) return false;
    mqtt_printf("%s",MQTT_BUILD_LINETAIL);
    sendtotallen+=ret;


    ret=mqttclient->write((const uint8_t*)MQTT_BUILD_PAYLOAD,strlen(MQTT_BUILD_PAYLOAD));
    if(ret == 0) return false;
    mqtt_printf("%s",MQTT_BUILD_PAYLOAD);
    sendtotallen+=ret;

//----    

//调用共同的部分
    sendtotallen+=mqtt_public_haconfig_common(mqttclient,title,unique_id,tp_state,hacfg->topic_availability,hacfg->device_field);
    
    mqtt_printf("----end public config payload----\n");

    sendtotallen!=totallen? mqtt_printf("pre cacl length %d != sendtotallen %d\n",totallen,sendtotallen):mqtt_printf("precalc==sendtotal %d\n",sendtotallen);

    return mqttclient->endPublish() == 0 ? false:true;
  }

  bool mqtt_public_haconfig_any(
  PubSubClient* mqttclient, 
  ha_mqttconfig * hacfg,
  const char* component,
  const char* title, 
  const char* pathname, 
  const char* unique_id,
  const ha_mqttcfg_pair cfgkv[],
  int cnt
  ){
    char tp_config[60];
    char tp_state[48];
    char tp_command[48];
    snprintf(tp_config,sizeof(tp_config),"%s/%s/%s_%s/config",hacfg->discover,component,hacfg->nodename,pathname);
    mqtt_printf("%s\n",tp_config);
    sniprintf(tp_state,sizeof(tp_state),"%s/%s/state",hacfg->nodename,pathname);

    // { = 1
    // ""name":"  + ", == 10 
    // "unique_id":"  13  + ",== 15
    // "state_topic":" 15 + ", == 17
    // "availability_topic":" 22 + ", == 24

    size_t totallen=1+10+15+17+24;
    totallen+=strlen(hacfg->device_field);
    totallen+=strlen(title);
    totallen+=strlen(unique_id);
    totallen+=strlen(tp_state);
    totallen+=strlen(hacfg->topic_availability);
   
    for(int i=0;i<cnt;i++){
        totallen+=strlen(cfgkv[i].key)+3; //key "xxx": 双引号和冒号
        totallen+=strlen(cfgkv[i].val)+3; // "yyy", 双引号和逗号
    }
    
    mqtt_printf("budget config payload total length: %d\n",totallen);
    
    if(!mqttclient->beginPublish(tp_config,totallen,true)) return false;
    mqtt_printf("public config topic: %s\n",tp_config);

    mqtt_printf("----start public config payload----\n");
    size_t ret,sendtotallen=0;

    ret=mqttclient->write((const uint8_t*)MQTT_BUILD_START,strlen(MQTT_BUILD_START));
    if(ret == 0) return false;
    mqtt_printf("%s",MQTT_BUILD_START);
    sendtotallen+=ret;
    
    for(int i=0;i<cnt;i++){

        ret=mqttclient->write((const uint8_t*)MQTT_BUILD_LEFTQUO,strlen(MQTT_BUILD_LEFTQUO));
        if(ret == 0) return false;
        mqtt_printf("%s",MQTT_BUILD_LEFTQUO);
        sendtotallen+=ret;

        ret=mqttclient->write((const uint8_t*)cfgkv[i].key,strlen(cfgkv[i].key));
        if(ret == 0) return false;
        mqtt_printf("%s",cfgkv[i].key);
        sendtotallen+=ret;

        ret=mqttclient->write((const uint8_t*)MQTT_BUILD_MIDQUO,strlen(MQTT_BUILD_MIDQUO));
        if(ret == 0) return false;
        mqtt_printf("%s",MQTT_BUILD_MIDQUO);
        sendtotallen+=ret;        

        ret=mqttclient->write((const uint8_t*)cfgkv[i].val,strlen(cfgkv[i].val));
        if(ret == 0) return false;
        mqtt_printf("%s",cfgkv[i].val);
        sendtotallen+=ret;

        ret=mqttclient->write((const uint8_t*)MQTT_BUILD_LINETAIL,strlen(MQTT_BUILD_LINETAIL));
        if(ret == 0) return false;
        mqtt_printf("%s",MQTT_BUILD_LINETAIL);
        sendtotallen+=ret;
        }
    

//调用共同的部分
    sendtotallen+=mqtt_public_haconfig_common(mqttclient,title,unique_id,tp_state,hacfg->topic_availability,hacfg->device_field);
    
    mqtt_printf("----end public config payload----\n");

    sendtotallen!=totallen? mqtt_printf("pre cacl length %d != sendtotallen %d\n",totallen,sendtotallen):mqtt_printf("precalc==sendtotal %d\n",sendtotallen);

    return mqttclient->endPublish() == 0 ? false:true;

  }
#endif //USINGTHISCODE

bool is_json_value_symbol(char ch);
bool is_json_value_keyword(const char* str);
 bool _ha_mqtt_basestart(ha_mqttconfig* hacfg,PubSubClient* mqttclient,
    const char* mqttbrk,uint16_t mqttport,uint16_t buffsize,int keepalived,pfn_HA_mqttcallback callback,
    const char* mqttid,const char* mqttuser,const char* mqttpsk,
    const char* title,const char* manufacturer);


bool is_json_value_symbol(char ch){
    return  (ch >= '0' && ch <= '9')
                || ch == '-' /*考虑到负数的情况*/
                || ch == '['
                || ch == ']'
                || ch == '{'
                || ch == '}';
}
  

bool is_json_value_keyword(const char* str){
if(strcmp(str,"true")==0 || strcmp(str,"false")==0|| strcmp(str,"null")==0)
    return true;
return false;
}

void ha_mqtt_json_format_value(char* buff,const char* jsonstr){
    /*
    不加引号的情况 
    1. 数组 []
    2. 对象 {}
    3. 数字 number  整数、小数、负数、科学计数法 `123`, `-45.6`, `1e5`
    4. 布尔 true /false（必须全小写，大写`True`非法）
    5. null（小写，不是`NULL`/`Nil`）
    */

    if(!jsonstr) return;

    if(is_json_value_keyword(jsonstr)==true){
        sprintf(buff,"%s",jsonstr); //原文输出 不加 "" 引号
        return;
    }

    char beginchar= jsonstr[0];
    //char endchar= jsonstr[strlen(jsonstr)];
  
    //beginchar == endchar 只有一个char的情况 匹配 两边都加 因此不需要判断尾部 bool t=is_json_value_symbol(endchar);
    bool h=is_json_value_symbol(beginchar);
    
    
    if(h==true){
        sprintf(buff,"%s",jsonstr);
        return;
    }

    sprintf(buff,"\"%s\"",jsonstr);
  
}




//内置预调用 -> 再调用 用户代码 独特的回调 
void mqttcallback_precall(char* topic, uint8_t * payload, unsigned int payloadlen);

typedef struct {
ha_mqttconfig* hacfg;
PubSubClient* mqttclient;
pfn_HA_mqttcallback pfn_userMqttCallback;    
}ha_mqtt_cb_s;

//全局独一份 用户回调函数 保存到全局变量 先处理  mqttcallback_precall 再调用 g_pfn_userMqttCallback 
ha_mqtt_cb_s g_hamqttcb;


uint32_t topic_caclhash(char* topic);


bool init_ha_mqttconfig(
    OUT ha_mqttconfig * hacfg,
    const char* discover, 
    const char* nodename,
    const char* titlename,
    const char* identifiers,
    const char* model,
    const char* manufacturer,
    const char* sw_version
){
    if(!hacfg || !nodename  ) return false;

    if(!discover){
        strcpy(hacfg->discover,"homeassistant"); // 默认为 homeassistant
    }else{
        strncpy(hacfg->discover,discover,min<size_t>(16,strlen(discover)));
    }

    strcpy(hacfg->nodename,nodename);
    if(titlename==NULL)
        strncpy(hacfg->titlename,nodename,min<size_t>(24,strlen(nodename)));
    else
        strncpy(hacfg->titlename,titlename,min<size_t>(24,strlen(titlename)));
     
    //末尾特定增加 }  
/*
    snprintf(
    hacfg->device_field,
    sizeof(hacfg->device_field),
    "\"device\":{\"identifiers\":[\"%s\"],\"name\":\"%s\",\"model\":\"%s\",\"manufacturer\":\"%s\",\"sw_version\":\"%s\"}}\0",
    identifiers,
    hacfg->nodename,
    model==(char*)NULL?"ESP Model":model,
    manufacturer==(char*)NULL?"Arduino":manufacturer,
    sw_version==(char*)NULL?"0.1.1":sw_version);
*/

//去掉 sw_version
    snprintf(
    hacfg->device_field,
    sizeof(hacfg->device_field),
    "\"device\":{\"identifiers\":[\"%s\"],\"name\":\"%s\",\"model\":\"%s\",\"manufacturer\":\"%s\"}}",
    identifiers,
    hacfg->titlename,
    model==(char*)NULL?"ESP Model":model,
    manufacturer==(char*)NULL?"Arduino":manufacturer);

    mqtt_printf("len= %lu,%s\n",strlen(hacfg->device_field),hacfg->device_field);

    sprintf(hacfg->topic_availability,"%s/status/availability",hacfg->nodename);

    mqtt_printf("%s\n",hacfg->topic_availability);
    return true;
}




bool mqtt_ha_public_config(PubSubClient* mqttclient, ha_mqttconfig * hacfg,const char* component,const char* title, const char* pathname, const char* unique_id,const ha_mqttcfg_pair cfgkv[],int cnt,uint32_t delayms){
    
    if(mqttclient==NULL) return false;
    if(mqttclient->connected()==false) return false;
    
    char plbuff[512];
    char tp_config[64];
    char tp_state[64];

    char* poffset;
    size_t offset,totallen;
    int remain;
     
    snprintf(tp_config,sizeof(tp_config),"%s/%s/%s_%s/config",hacfg->discover,component,hacfg->nodename,pathname);
    mqtt_printf("%s\n",tp_config);

    /*if(memcmp(component,"switch",strlen("switch"))==0)
    sniprintf(tp_state,sizeof(tp_state),"%s/%s/set",hacfg->nodename,pathname);
    else
    sniprintf(tp_state,sizeof(tp_state),"%s/%s/state",hacfg->nodename,pathname);*/
    //统一为 state
    sniprintf(tp_state,sizeof(tp_state),"%s/%s/state",hacfg->nodename,pathname);

//unique_id为null时 根据pathname自动产生
    char tmp_unique_id[32];
    if(unique_id==(const char*)NULL){
        sniprintf(tmp_unique_id,sizeof(tmp_unique_id),"%s_%s",hacfg->nodename,pathname);
        unique_id=tmp_unique_id;
    }
   

    offset=snprintf(plbuff,sizeof(plbuff),
    "{\"name\":\"%s\",\"unique_id\":\"%s\",\"state_topic\":\"%s\",\"availability_topic\":\"%s\",",
    title,
    unique_id,
    tp_state,
    hacfg->topic_availability
    );
    
    if(offset>=sizeof(plbuff)) return false;
    totallen=offset;
   
    remain=sizeof(plbuff)-offset;
    poffset=plbuff+offset;

    char jsonval[128];

    for(int i=0;i<cnt;i++){
       //旧的 不检查  offset=sniprintf(poffset,remain,"\"%s\":\"%s\",",cfgkv[i].key,cfgkv[i].val);

       //只处理 val 不处理key
        ha_mqtt_json_format_value(jsonval,cfgkv[i].val);
        offset=snprintf(poffset,remain,"\"%s\":%s,",cfgkv[i].key,jsonval);

        remain-=offset;
        poffset+=offset;
        totallen+=offset;
        if(remain<=0) return false;
    }
    
    size_t t=strlen(hacfg->device_field);
    totallen+=t;

    mqtt_printf("payload total length: %d\n",totallen);
    mqtt_printf("%s%s\n",plbuff,hacfg->device_field);

    if(!mqttclient->beginPublish(tp_config,totallen,true)) return false;

    //分片大小
    size_t fraglen=256;
    offset=0;
    totallen-=t;
    while(offset<totallen){
        size_t chunklen=fraglen>=totallen-offset?totallen-offset:fraglen;
        if(mqttclient->write((const uint8_t*)plbuff+offset,chunklen)==0) return false;
        offset+=chunklen;
    }   
    if(mqttclient->write((const uint8_t*)hacfg->device_field,t)==0) return false;
    bool ret= mqttclient->endPublish();

    if(delayms>0 && delayms<100) //如果不在范围就不延迟 
        delay(delayms); //每个发布延迟一下
 
    return ret;

}

void mqtt_ha_baseconfig_public(PubSubClient* mqttclient, ha_mqttconfig * hacfg){

    char tp_cmd[52];
    ha_mqttcfg_pair cfgtbl[5];

 
    mqtt_ha_public_config(mqttclient,hacfg,HA_MQTT_COMPONENT_SENSOR,"heap空闲","freeheap",NULL,
    ( const ha_mqttcfg_pair[]){
    {"icon","mdi:memory"},    
    {"unit_of_measurement","KB"},
    {"entity_category","diagnostic"}
    },3);    

    mqtt_ha_public_config(mqttclient,hacfg,HA_MQTT_COMPONENT_SENSOR,"IP","ipaddr",NULL,
        (const ha_mqttcfg_pair[]){
        {"icon","mdi:ip"},   
        {"entity_category","diagnostic"}},2);

    mqtt_ha_public_config(mqttclient,hacfg,HA_MQTT_COMPONENT_SENSOR,"MAC","macaddr",NULL,
        (const ha_mqttcfg_pair[]){
        {"icon","mdi:dev-to"},    
        {"entity_category","diagnostic"}},2);        

    mqtt_ha_public_config(mqttclient,hacfg,HA_MQTT_COMPONENT_SENSOR,"主机","hostname",NULL,
        (const ha_mqttcfg_pair[]){
        {"icon","mdi:developer-board"},
        {"entity_category","diagnostic"}},2);        


    mqtt_ha_public_config(mqttclient,hacfg,HA_MQTT_COMPONENT_SENSOR,"SSID","wifissid",NULL,
        (const ha_mqttcfg_pair[]){
        {"icon","mdi:wifi"},
        {"entity_category","diagnostic"}},2);

    mqtt_ha_public_config(mqttclient,hacfg,HA_MQTT_COMPONENT_SENSOR,"信号","wifirssi",NULL,
        (const ha_mqttcfg_pair[]){
        {"icon","mdi:signal"},
        {"unit_of_measurement","dBm"},
        {"device_class","signal_strength"},
        {"entity_category","diagnostic"}},4);


   //uptime     
    mqtt_ha_public_config(mqttclient,hacfg,HA_MQTT_COMPONENT_SENSOR,"运行时长","uptime",NULL,        
        (const ha_mqttcfg_pair[]){
        {"icon","mdi:timer-outline"},
        {"device_class","duration"},
        {"unit_of_measurement","s",},
        {"state_class","measurement"}},4);

    //chip temperature
    #if defined(CONFIG_IDF_TARGET_ESP32S2) || defined(CONFIG_IDF_TARGET_ESP32S3) || defined(CONFIG_IDF_TARGET_ESP32C3) || defined(CONFIG_IDF_TARGET_ESP32C6)
        mqtt_ha_public_config(mqttclient,hacfg,HA_MQTT_COMPONENT_SENSOR,"芯片温度","chiptempe",NULL,        
        (const ha_mqttcfg_pair[]){
        {"icon","mdi:chip"},
        {"unit_of_measurement","°C",},
        {"state_class","measurement"},
        {"entity_category","diagnostic"}},4);
    #endif 
//get_chiptemperature

//重启esp 命令
    snprintf(tp_cmd, sizeof(tp_cmd), "%s/restartESP/press",hacfg->nodename);
    cfgtbl[0].key="command_topic";
    cfgtbl[0].val=tp_cmd;
    cfgtbl[1].key="payload_press";
    cfgtbl[1].val="restart";
    cfgtbl[2].key="icon";
    cfgtbl[2].val="mdi:power";
    cfgtbl[3].key="entity_category";
    cfgtbl[3].val="config";
    mqtt_ha_public_config(mqttclient,hacfg,HA_MQTT_COMPONENT_BUTTON,"重启ESP","restartESP",NULL,
     cfgtbl ,4);
}


bool mqtt_ha_public_state(PubSubClient* mqttclient, ha_mqttconfig * hacfg,const char* pathname,const uint8_t* payload,unsigned int len,bool retain,uint32_t delayms){
    if(mqttclient==NULL) return false;
    if(mqttclient->connected()==false) return false;
    
    char tp_state[48];
    sniprintf(tp_state,sizeof(tp_state),"%s/%s/state",hacfg->nodename,pathname);
    mqtt_printf("publish state topic: %s payload: %s\n",tp_state,payload);
    bool ret=mqttclient->publish(tp_state,payload,len,retain);
   
    if(delayms>0 && delayms<100) //如果不在范围就不延迟 
        delay(delayms); //每个发布延迟一下
 
    return ret;
}


void mqtt_ha_basestate_public(PubSubClient* mqttclient, ha_mqttconfig * hacfg,bool isinit){
    String strmqttval;    
    char strbuff[16];

    if(isinit){

    //wifi ssid
    strmqttval= WiFi.SSID();
    mqtt_ha_public_state(mqttclient,hacfg,"wifissid",(const uint8_t*)strmqttval.c_str(),strlen(strmqttval.c_str()));
    

    //IPADDR
    IPAddress ipmqttval= WiFi.localIP();
    strmqttval=ipmqttval.toString();
    mqtt_ha_public_state(mqttclient,hacfg,"ipaddr",(const uint8_t*)strmqttval.c_str(),strlen(strmqttval.c_str()));

    //mac addr
    strmqttval=WiFi.macAddress();
    mqtt_ha_public_state(mqttclient,hacfg,"macaddr",(const uint8_t*)strmqttval.c_str(),strlen(strmqttval.c_str()));

    //hostname
    mqtt_ha_public_state(mqttclient,hacfg,"hostname",(const uint8_t*)hacfg->nodename,strlen(hacfg->nodename));
    }

    //freeheap
    uint32_t freeHeap = ESP.getFreeHeap();
    freeHeap /=1024;
    snprintf(strbuff, sizeof(strbuff), "%u", freeHeap);
    mqtt_ha_public_state(mqttclient,hacfg,"freeheap",(const uint8_t*)strbuff,strlen(strbuff));


    //wifi rssi
    int32_t rssi = WiFi.RSSI();
    snprintf(strbuff, sizeof(strbuff),"%" PRId32, rssi);
    mqtt_ha_public_state(mqttclient,hacfg,"wifirssi",(const uint8_t*)strbuff,strlen(strbuff));

    //uptime
    mymills s= myuptime1();
    s.u64/=1000;
    sniprintf(strbuff,sizeof(strbuff),"%" PRIu64 ,s.u64);
    mqtt_ha_public_state(mqttclient,hacfg,"uptime",(const uint8_t*)strbuff,strlen(strbuff));


    //chip temperature
    #if defined(CONFIG_IDF_TARGET_ESP32S2) || defined(CONFIG_IDF_TARGET_ESP32S3) || defined(CONFIG_IDF_TARGET_ESP32C3) || defined(CONFIG_IDF_TARGET_ESP32C6)
    float t=get_chiptemperature();
    snprintf(strbuff, sizeof(strbuff), "%.1f", t);
    mqtt_ha_public_state(mqttclient,hacfg,"chiptempe",(const uint8_t*)strbuff,strlen(strbuff));
    #endif

}  


 bool ha_mqtt_basestart(ha_mqttconfig* hacfg,WiFiClient* tcpclient,PubSubClient* mqttclient,
    const char* mqttbrk,uint16_t mqttport,uint16_t buffsize,int keepalived,pfn_HA_mqttcallback callback,
    const char* mqttid,const char* mqttuser,const char* mqttpsk,
    const char* title,const char* manufacturer){

    mqtt_init(tcpclient,mqttclient,mqttbrk,mqttport,buffsize,keepalived,mqttcallback_precall);
    return _ha_mqtt_basestart(hacfg,mqttclient,mqttbrk,mqttport,buffsize,keepalived,callback,mqttid,mqttuser,mqttpsk,title,manufacturer);
    }

#ifdef ENABLE_MQTT_TLS
 bool ha_mqtt_basestart_tls(ha_mqttconfig* hacfg,WiFiClient* tcpclient,PubSubClient* mqttclient,
    const char* mqttbrk,uint16_t mqttport,uint16_t buffsize,int keepalived,pfn_HA_mqttcallback callback,
    const char* mqttid,const char* mqttuser,const char* mqttpsk,
    const char* title,const char* manufacturer,bool setInsecure){

    mqtt_init_tls(tcpclient,mqttclient,mqttbrk,mqttport,buffsize,keepalived,mqttcallback_precall,setInsecure);
    return _ha_mqtt_basestart(hacfg,mqttclient,mqttbrk,mqttport,buffsize,keepalived,callback,mqttid,mqttuser,mqttpsk,title,manufacturer);
    }
#endif



 bool _ha_mqtt_basestart(ha_mqttconfig* hacfg,PubSubClient* mqttclient,
    const char* mqttbrk,uint16_t mqttport,uint16_t buffsize,int keepalived,pfn_HA_mqttcallback callback,
    const char* mqttid,const char* mqttuser,const char* mqttpsk,
    const char* title,const char* manufacturer)
{


  //全局唯一的 用户回调 如果存在多个mqtt实例 将不可预测行为,这个仅适配运行单一一个mqttclient实例的情况 
  g_hamqttcb.mqttclient=mqttclient;
  g_hamqttcb.hacfg=hacfg;
  g_hamqttcb.pfn_userMqttCallback=callback;

  init_ha_mqttconfig(hacfg,"homeassistant",WiFi.getHostname(),
  (title == NULL) ? WiFi.getHostname() : title,
  get_selfdef_espID(WiFi.getHostname(),WiFi.macAddress().c_str()).c_str(),getChipModel().c_str(),manufacturer);
  
  //调用阻塞版的 mqtt_connect
  bool ok= mqtt_connect(mqttclient,
    (mqttid==NULL) ? hacfg->nodename: mqttid,
    mqttuser,mqttpsk,hacfg->topic_availability,NULL);

    if(!ok) return false;

  char tp_cmd[52]; //处理cmd主题
  snprintf(tp_cmd,sizeof(tp_cmd),"%s/restartESP/press",WiFi.getHostname());
  mqttclient->subscribe(tp_cmd);

  //发布内置config
  mqtt_ha_baseconfig_public(mqttclient,hacfg);
  //发布内置state
  mqtt_ha_basestate_public(mqttclient,hacfg,true);
  
  return true;
}

uint32_t topic_caclhash(char* topic){
    if(!topic) return 0;
    char* sub=strchr(topic,'/');
    if(!sub) return 0;
    ++sub;
    uint32_t ret1=fnv1a_hash((const uint8_t*)sub,strlen(sub));
    //printf("topic %s ,fnv1a_hash= 0x%x\n",topic,ret1);
    //uint32_t ret2=djb2_hash(sub);
    //printf("topic %s ,djb2_hash= 0x%x\n",topic,ret2);
    return ret1;
}


void set_pfn_HA_mqttcallback(pfn_HA_mqttcallback callback){
    g_hamqttcb.pfn_userMqttCallback=callback;
}



void mqttcallback_precall(char* topic, uint8_t * payload, unsigned int payloadlen){

/*
所有格式固定  aaaa/bbbb/cccc  截取 bbbb/cccc 计算为hash值    
topic xxxxxxx/restartESP/press ,fnv1a_hash= 0x6ac352d4 

这样写 要求格式固定 使用   mqtt_ha_ 系列函数 主题格式都是固定样式的 因此这个函数仅 这个场合内使用
aaaa/bbbb/cccc   aaaa是主机名 不同的板子不同名字  而后面的 /bbbb/cccc  是固定的
*/

//防抖
   if(mqtt_debounce() == false) return;

   uint32_t tphash=topic_caclhash(topic);
   if(tphash==0) return;

    switch(tphash){

    case 0x6ac352d4: /* restartESP/press */
        if(memcmp((const byte*)payload,"restart",strlen("restart"))==0){
            mqtt_public_availability(g_hamqttcb.mqttclient,g_hamqttcb.hacfg->topic_availability,false);
            delay(1000);
            ESP.restart();
        }
    break;

    }
   //如果不想继续调用 直接return
   if(g_hamqttcb.pfn_userMqttCallback) g_hamqttcb.pfn_userMqttCallback(tphash,topic,payload,payloadlen);

}
