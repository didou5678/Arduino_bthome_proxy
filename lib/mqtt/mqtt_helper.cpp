#include <mqtt_helper.h>
#include <mysysinfo.h>
#include <mytimer.h>


static unsigned long mqtt_debounce_prev=0;
bool mqtt_debounce(unsigned long period){
    if(period == 0) return true;
    //差不多50天溢出 
    unsigned long nowT=millis();
    mqtt_printf("nowT=%lu,prevT=%lu\n",nowT,mqtt_debounce_prev);

    if(mqtt_debounce_prev==0){
    mqtt_debounce_prev=nowT;
    return true;
    }else
    if(nowT-mqtt_debounce_prev < period ) {
        //存在边界漏洞..小概率触发
        mqtt_printf("mqtt_debounce triggered\n");
        return false;
    }
    mqtt_debounce_prev=nowT;
    return true;
}



void mqtt_init(WiFiClient* client,PubSubClient* mqttclient,const char* mqttbrk,uint16_t mqttport,uint16_t buffsize,int keepalived,pfnmqttcallback callback){
   if(!mqttclient) return;
    mqtt_printf("config mqtt, broker:%s:%d buffsize=%d\n",mqttbrk,mqttport,buffsize);
    mqttclient->setClient(*client);
    mqttclient->setServer(mqttbrk,mqttport);
    mqttclient->setBufferSize(buffsize);
    mqttclient->setCallback(callback);
    mqttclient->setKeepAlive(keepalived);
}


#ifdef ENABLE_MQTT_TLS
void mqtt_init_tls(NetworkClientSecure* client, PubSubClient* mqttclient,const char* mqttbrk,uint16_t mqttport,uint16_t buffsize,int keepalived,pfnmqttcallback callback,bool setInsecure){
   if(!mqttclient) return;
        mqtt_printf("config tls mqtt, broker:%s:%d buffsize=%d\n",mqttbrk,mqttport,buffsize);
    mqttclient->setClient(*client);
    if(setInsecure)
        client->setInsecure();
    mqttclient->setServer(mqttbrk,mqttport);
    mqttclient->setBufferSize(buffsize);
    mqttclient->setCallback(callback);
    mqttclient->setKeepAlive(keepalived);
    /*
    client 设置ca cert 未实现 需要调用 client实现 
    */
}
#endif

bool mqtt_connect(PubSubClient* mqttclient,const char* mqttid,const char* user,const char* psk,const char* willtopic,const char ** subscribe,int subscribe_cnt,int qos,bool willRetain,const char* willMessage){
    if(!mqttclient) return false;
    if(mqttclient->connected()==true) { mqttclient->loop(); return true;}

    for(uint32_t i=0;i<MQTT_RETRYCOUNT;i++){
        mqtt_printf("mqtt connecting try:%d/%d\n" ,i+1,MQTT_RETRYCOUNT);
        if(mqttclient->connect(mqttid,user,psk,willtopic,qos,willRetain,willMessage)){
          mqtt_printf("mqtt connected sucessed\n");
          if(subscribe_cnt && subscribe){
            for(int i=0;i<subscribe_cnt;i++){
                mqttclient->subscribe(subscribe[i]);
            }
          }  
          mqtt_public_availability(mqttclient,willtopic,true);
          mqttclient->loop();          
          return true;
        }
      mqtt_printf("mqtt connect fail, rc=%d\n",  mqttclient->state());
      
      delay(MQTT_RETRYWAIT);
    }
    return false;
}

bool mqtt_public_availability(PubSubClient* mqttclient,const char* topic_avail,bool online){
    return mqttclient->publish(topic_avail,online?"online":"offline",true);
}

static MyTimer tmr_mqttretry=MQTT_RETRYWAIT;

bool mqtt_connect_loop(PubSubClient* mqttclient,const char* mqttid,const char* user,const char* psk,const char* willtopic,const char ** subscribe,int subscribe_cnt,int qos,bool willRetain,const char* willMessage){
    if(!mqttclient) return false;
    if(mqttclient->connected()==true) { mqttclient->loop(); return true;}
   
    if(tmr_mqttretry){
        bool ret=mqttclient->connect(mqttid,user,psk,willtopic,qos,willRetain,willMessage);
        mqtt_printf("mqtt connect state, rc=%d\n",  mqttclient->state());
        if(ret){
            if(subscribe_cnt && subscribe){
                for(int i=0;i<subscribe_cnt;i++){
                    mqttclient->subscribe(subscribe[i]);
                }
            } 
            mqtt_public_availability(mqttclient,willtopic,true);
            //mqttclient->loop();          
            return true;
        }        
    }
    return false;
}


bool mqtt_subscribe(PubSubClient* mqttclient,const char* topic){
    if(mqttclient==NULL) return false;
    if(mqttclient->connected()==false) return false;
    if(topic==NULL) return false;
    return mqttclient->subscribe(topic);
}

int mqtt_state(PubSubClient* mqttclient){
    if(mqttclient) return mqttclient->state();
    return -1; // 假定 MQTT_DISCONNECTED
}
