#include <mylogweb.h>
#include <lwip/sockets.h>

/*
void mylogweb_begin(){
  
 if(WiFi.isConnected()){
    webserial.begin(&srlsrv);
    webserial.setBuffer(512); 
    //webserial.onMessage([](const std::string& msg){
   // mylogweb("WebRX: %s\n", msg.c_str());
});  
    srlsrv.begin();
 }
 
}


void mylogweb(const char *fmt, ...){
    va_list ap;
    va_start(ap, fmt);
    char buf[512];
    vsnprintf(buf, sizeof(buf), fmt, ap);
    va_end(ap);

    //Serial.print(buf);
    webserial.print(buf);

}
*/



static WiFiServer _tcpprintServer;
static WiFiClient _tcpprintClient;
static uint16_t _tcpprintServer_listenport=0;
static bool _tcpprintclient_occupied = false;   

void setClientKeepAlive();


void mylogtcp_start(uint16_t listenport){
    for(int i =0;i<5;i++){
        if(WiFi.isConnected()==false) delay(10);
        else break;
    }
   // _tcpprintServer.setNoDelay(true);
    _tcpprintServer.begin(listenport,1);
    _tcpprintServer_listenport=listenport;
    Serial.printf("mylogtcp listen port: %hu\n",listenport);
}

void mylogtcp_stop(){
    _tcpprintServer.stop();
}

uint16_t mylogtcp_get_listenport(){
    return _tcpprintServer_listenport;
}


void mylogtcp_loop(){

    // 检查已占用的连接是否失效
    if(!_tcpprintClient.connected())
    {
        _tcpprintClient.stop();
        _tcpprintclient_occupied = false;
    }

    // 消费所有pending连接
    while(_tcpprintServer.hasClient())
    {
        if(!_tcpprintclient_occupied)
        {
            _tcpprintClient = _tcpprintServer.accept();
            setClientKeepAlive();
            _tcpprintclient_occupied = true;
            mylogtcp("new tcp client\n");
        }
        else
        {
            WiFiClient tmp = _tcpprintServer.accept();
            tmp.stop();
        }
    }

    /*
    // 读客户端下发字符
    if(_tcpprintclient_occupied && _tcpprintClient.available())
    {
        char c = _tcpprintClient.read();
        Serial.write(c);
    }*/

}


void mylogtcp(const char* fmt,...){

    va_list ap;
    va_start(ap, fmt);
    char buf[512];
    int len = vsnprintf(buf, sizeof(buf), fmt, ap);
    va_end(ap);

    Serial.print(buf);
    if(_tcpprintClient.connected())
    {
        // 增加判断：vsnprintf返回负数（格式化出错）直接跳过
        if(len > 0)
        {
            _tcpprintClient.write((uint8_t*)buf, len);
        }
    } 
}

void mylograwtcp(const uint8_t* pdata,size_t len){
    if(_tcpprintClient.connected() && len >0)
    {
        _tcpprintClient.write(pdata,len);
    }
}

WiFiClient* mylograw_tcp_getprt(){
    if(_tcpprintClient.connected()) return &_tcpprintClient;
    return NULL;
}


/*
void mylogtcphex(WiFiClient* tcpclient,const uint8_t* pbytes,size_t len){
    for(size_t i=0;i<len;i++){
        Serial.printf("0x%x ",pbytes[i]);
    }
    Serial.print("\n");

    if(tcpclient && tcpclient->connected() && len>0){
        tcpclient->write(pbytes,len);
    }
}*/

void setClientKeepAlive()
{
    int sock = _tcpprintClient.fd();
    if(sock <0) return;
    int enable = 1;
    int idle = 5;
    int intvl = 1;
    int cnt =2;
    setsockopt(sock, SOL_SOCKET, SO_KEEPALIVE, &enable, sizeof(enable));
    setsockopt(sock, IPPROTO_TCP, TCP_KEEPIDLE, &idle, sizeof(idle));
    setsockopt(sock, IPPROTO_TCP, TCP_KEEPINTVL, &intvl, sizeof(intvl));
    setsockopt(sock, IPPROTO_TCP, TCP_KEEPCNT, &cnt, sizeof(cnt));
}

static IPAddress _multicastIP;
static uint16_t _mcport=0;
static WiFiUDP _udpsender;

void mylogmcast_start(const char* mcast,uint16_t port){
    if(!mcast || port ==0) return;
   // Serial.printf("mylogmcast_start: mcast=%s port=%u\n",mcast,port);
    _multicastIP.fromString(mcast);
    _mcport=port;
    _udpsender.begin(_multicastIP,port);
}

void mylogmcast_stop(){
    _udpsender.stop();
}


void mylog_mcast(const char* fmt,...){

    if(_multicastIP == IPAddress(0,0,0,0)) return;

    va_list ap;
    va_start(ap, fmt);
    char buf[512];
    int len = vsnprintf(buf, sizeof(buf), fmt, ap);
    va_end(ap);

    Serial.print(buf);

    if(len > 0)
    {
        if(_udpsender.beginPacket(_multicastIP,_mcport)){
            _udpsender.write((uint8_t*)buf, len);
            _udpsender.endPacket();
        }
    }     
}

void mylograw_mcast(const uint8_t* pdata,size_t len){
    if(len >0 && _multicastIP != IPAddress(0,0,0,0)) 
    {
        if(_udpsender.beginPacket(_multicastIP,_mcport)){
            _udpsender.write((uint8_t*)pdata, len);
            _udpsender.endPacket();
        }
    }    
}

void mylog_mcast_getaddrstr(char *buff,size_t len){
    if(buff&&len>0){
    snprintf(buff, len, "%d.%d.%d.%d:%u",
        _multicastIP[0],
        _multicastIP[1],
        _multicastIP[2],
        _multicastIP[3],
        _mcport);
    }
}

WiFiUDP* mylograw_mcast_getprt(){
    if( _multicastIP != IPAddress(0,0,0,0)){
        _udpsender.beginPacket(_multicastIP,_mcport);
        return &_udpsender;
    }
    return NULL;
}
