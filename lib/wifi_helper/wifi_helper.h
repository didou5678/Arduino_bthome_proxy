#ifndef MYWIFIHELPER
#define MYWIFIHELPER
#include <mybase.h>
#include <WiFi.h>


/*
void setup()
{

    Serial.begin(115200);
    delay(1000);

  
//在setup 阻塞调用 
    if(!wifi_connect_block(EAP_SSID,EAP_USERNAME,EAP_PASSWORD)){
      
     mylog("wifi failed,\n");
    esp32_deepsleep(30);
    }
    
  
}

不需要在loop 判断wiif链接  


*/


// WiFi重试配置
#define WIFI_MAX_RETRIES 10          // 最大重试次数
#define WIFI_CONNECT_TIMEOUT 5000  // 单次连接超时时间（毫秒） 
#define WIFI_FAILWAIT 3000
//wl_status_t begin(const char *ssid, const char *passphrase = (const char *)__null, int32_t channel = 0L, const uint8_t *bssid = (const uint8_t *)__null, bool connect = true);
//wl_status_t begin(const char *wpa2_ssid, wpa2_auth_method_t method, const char *wpa2_identity = (const char *)__null, const char *wpa2_username = (const char *)__null, const char *wpa2_password = (const char *)__null, const char *ca_pem = (const char *)__null, const char *client_crt = (const char *)__null, const char *client_key = (const char *)__null, int ttls_phase2_type = -1, int32_t channel = 0L, const uint8_t *bssid = (const uint8_t *)0, bool connect = true)

//阻塞
bool wifi_connect_block(const char *ssid, const char *passphrase);
bool wifi_connect_block(const char *ssid, const char *wpa2_username, const char *wpa2_password,const char *wpa2_identity="anonymous",wpa2_auth_method_t method=WPA2_AUTH_PEAP);

//非阻塞 arduino封装重试 
void wifi_connect(const char *ssid, const char *passphrase);
void wifi_connect(const char *ssid, const char *wpa2_username, const char *wpa2_password,const char *wpa2_identity="anonymous",wpa2_auth_method_t method=WPA2_AUTH_PEAP);

bool is_wificonnected();

void wifi_disconnct();

void wifi_onevent();



#endif 
