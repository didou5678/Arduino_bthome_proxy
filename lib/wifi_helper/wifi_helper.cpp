#include <wifi_helper.h>

//wifi事件
void _WiFiEvent(WiFiEvent_t event, WiFiEventInfo_t info);

void _wifi_print_connectstatus(uint8_t status);

bool wifi_connect_block(const char *ssid, const char *passphrase){
  WiFi.disconnect(false);
  WiFi.enableSTA(true);
  WiFi.setAutoReconnect(true); 
  WiFi.begin(ssid,passphrase);
  for (int i = 0; i < WIFI_MAX_RETRIES; i++)
  {
    my_printf("WiFi [ %s ] try %d/%d\n",ssid, i+1, WIFI_MAX_RETRIES);
    uint8_t status=WiFi.waitForConnectResult(WIFI_CONNECT_TIMEOUT);
     my_printf("wifi connnect status: ");
    _wifi_print_connectstatus(status);
    if (status == WL_CONNECTED)
    {
      my_printf("WiFi OK\n");
      return true;
    }else{
      delay(WIFI_FAILWAIT + WIFI_MAX_RETRIES *1000 );
    }
  }
  my_printf("WIFI connect failed.\n");
  return false;
}

bool wifi_connect_block(const char *ssid, const char *wpa2_username, const char *wpa2_password,const char *wpa2_identity,wpa2_auth_method_t method){
  WiFi.disconnect(false);
  WiFi.enableSTA(true);
  WiFi.setAutoReconnect(true); // 开启底层自动重连
  WiFi.begin(ssid, method, wpa2_identity, wpa2_username, wpa2_password);
  for (int i = 0; i < WIFI_MAX_RETRIES; i++)
  {
    my_printf("WiFi [ %s ] try %d/%d\n",ssid, i+1, WIFI_MAX_RETRIES);
    uint8_t status=WiFi.waitForConnectResult(WIFI_CONNECT_TIMEOUT);
    my_printf("wifi connnect status: ");
    _wifi_print_connectstatus(status);
    if (status == WL_CONNECTED)
    {
      my_printf("WiFi OK\n");
      return true;
    }else{
      delay(WIFI_FAILWAIT + WIFI_MAX_RETRIES *1000 );
     
    }
  }
  my_printf("WIFI connect failed.\n");
  return false;
}

void wifi_disconnct(){
  WiFi.disconnect(true);
  my_printf("WiFi disconnected manually\n");
}

bool is_wificonnected(){
 return WiFi.status() == WL_CONNECTED;
}

void _WiFiEvent(WiFiEvent_t event, WiFiEventInfo_t info)
{
  switch(event)
  {
    case ARDUINO_EVENT_WIFI_STA_DISCONNECTED:
      my_printf("WiFi Disconnect Reason: %d\n", info.wifi_sta_disconnected.reason);
      break;
    case ARDUINO_EVENT_WIFI_STA_CONNECTED:
      my_printf("WiFi STA connected\n");
      break;
    case ARDUINO_EVENT_WIFI_STA_GOT_IP:
      my_printf("WiFi got ip\n");
      break;
    default:
      break;
  }
}

void wifi_onevent(){
  WiFi.onEvent(_WiFiEvent);
}



void _wifi_print_connectstatus(uint8_t status){
  switch(status) {
  case 0:
    my_printf("WL_IDLE_STATUS\n");
    break;
  case 1:
    my_printf("WL_NO_SSID_AVAIL\n");
    break;
  case 2:
    my_printf("WL_SCAN_COMPLETED\n");
    break;
  case 3:
    my_printf("WL_CONNECTED\n");
    break;
  case 4:
    my_printf("WL_CONNECT_FAILED\n");
    break;
  case 5:
    my_printf("WL_CONNECTION_LOST\n");
    break;
  case 6:
    my_printf("WL_DISCONNECTED\n");
    break;
  case 255:
    my_printf("WL_NO_SHIELD\n");
    break;
  case 254:
    my_printf("WL_STOPPED\n");
    break;
  default:
    my_printf("unknown status: %d\n",status);
    break;
  }
}

void wifi_connect(const char *ssid, const char *passphrase){
  WiFi.disconnect(false);
  WiFi.enableSTA(true);
  WiFi.setAutoReconnect(true); 
  WiFi.begin(ssid,passphrase);  
}

void wifi_connect(const char *ssid, const char *wpa2_username, const char *wpa2_password,const char *wpa2_identity,wpa2_auth_method_t method){
  WiFi.disconnect(false);
  WiFi.enableSTA(true);
  WiFi.setAutoReconnect(true); 
  WiFi.begin(ssid, method, wpa2_identity, wpa2_username, wpa2_password);
}
