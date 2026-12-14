#ifndef _MYLOGWEB_H
#define _MYLOGWEB_H

//库 添加 lib_deps = ESP32Async/ESPAsyncWebServer mathieucarbou/MycilaWebSerial
/*
#include <WiFi.h>
#include <AsyncTCP.h>
#include <ESPAsyncWebServer.h>
#include <MycilaWebSerial.h>


static AsyncWebServer srlsrv(80);
static WebSerial webserial;

void mylogweb_begin();

void mylogweb(const char *fmt, ...);

*/


//开启tcp打印 build_flags = -DMYTCPPRINT

 
//无需连接serial 终端通过tcp查看 nc blescan.local 2323  

#include <WiFi.h>
#include <WiFiClient.h>
#include <WiFiUdp.h>  


//默认使用 组播打印 如果需要开启tcp打印 ini文件  build_flags = -DMYTCPPRINT   二选一 ,或者直接调用原始函数

#ifdef MYMCASTPRINT 
#define netlog_start mylogmcast_start
#define netlog_print mylog_mcast
#define netlog_printraw mylograw_mcast 
#else
#define netlog_start mylogtcp_start
#define netlog_print  mylogtcp
#define netlog_printraw mylograwtcp
#endif 


#define MYLOGTCP_PORT 2323U

void mylogtcp_start(uint16_t listenport=MYLOGTCP_PORT);
void mylogtcp_stop();

uint16_t mylogtcp_get_listenport();

void mylogtcp(const char* fmt,...);

void mylograwtcp(const uint8_t* pdata,size_t len);

void mylogtcp_loop();

//只处理一个客户端 
WiFiClient* mylograw_tcp_getprt();

//使用组播
#define MYLOGMCAST_ADDR "239.254.253.252"
#define MYLOGMCAST_PORT 2323U

void mylogmcast_start(const char* mcast=MYLOGMCAST_ADDR,uint16_t port=MYLOGMCAST_PORT);

void mylogmcast_stop();

void mylog_mcast(const char* fmt,...);

void mylograw_mcast(const uint8_t* pdata,size_t len);

void mylog_mcast_getaddrstr(char *buff,size_t len);

//避免外部构造整包需要拷贝一次 外部直接调用 WiFiUDP::write 然后在调用  WiFiUDP::endPacket
WiFiUDP* mylograw_mcast_getprt();


#endif //_MYLOGWEB_H
