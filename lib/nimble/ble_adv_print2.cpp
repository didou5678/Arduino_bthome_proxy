#include "ble_adv_print2.h"

uint16_t crc16_modbus_next(const uint8_t *data, size_t len,uint16_t lastcrc=0xFFFF);



uint16_t crc16_modbus_next(const uint8_t *data, size_t len,uint16_t lastcrc)
{
    //uint16_t crc = 0xFFFF;   // MODBUS初始值 
    
    for(size_t i=0; i<len; i++)
    {
        lastcrc ^= data[i];
        for(int j=0;j<8;j++){
            if(lastcrc & 1) lastcrc = (lastcrc >>1) ^ 0xA001;
            else lastcrc >>=1;
        }
    }
    return lastcrc;
}

void quepop_mcast(MyRingQueue<ble_scan_pk_info_t> *pque,bool pop){
    if(!pque) return;
    ble_scan_pk_info_t * pk = NULL;
    if(pop==true) pk= pque->pop();
    else pk=pque->gettail();
    if(pk==NULL) return;

    WiFiUDP* sender=mylograw_mcast_getprt();
    if(sender==NULL) return;

    uint16_t rawlen = htons(pk->rawlen); //big-endian

    uint16_t crc16=crc16_modbus_next((const uint8_t*)"BLAD",4,0xFFFF);
    crc16=crc16_modbus_next((uint8_t*)&pk->rssi,1,crc16);
    crc16=crc16_modbus_next(pk->mac,6,crc16); 
    crc16=crc16_modbus_next((const uint8_t*)&rawlen,2,crc16);
    crc16=crc16_modbus_next(pk->rawdata,pk->rawlen,crc16);
    //重复发送几次 间隔 ,在loop()函数
    sender->write((const uint8_t*)"BLAD",4);
    sender->write((uint8_t)pk->rssi);  
    for(int i=0;i<6;i++)  sender->write(pk->mac[i]);
    sender->write((const uint8_t*)&rawlen,2);
    sender->write(pk->rawdata,pk->rawlen);
    sender->write( (crc16 >> 8) & 0xFF );
    sender->write( crc16 & 0xFF );
    sender->endPacket();    

}


void quepop_print(MyRingQueue<ble_scan_pk_info_t> *pque,bool pop){
//pop 不使用 用于回调原型

if(!pque) return;
ble_scan_pk_info_t * pk = pque->pop();
if(pk==NULL) return;

WiFiUDP* sender=mylograw_mcast_getprt();
if(sender==NULL) return;

char txtbuf[512];
int totallen = snprintf(txtbuf, sizeof(txtbuf),
    "[new ble adv pk]\nmac=%02x:%02x:%02x:%02x:%02x:%02x \nname= %s \nrssi= %d dbm\ndatalen=%u\n",
    pk->mac[0],pk->mac[1],pk->mac[2],pk->mac[3],pk->mac[4],pk->mac[5],
    pk->name, pk->rssi, pk->rawlen);

char* poffset = txtbuf + totallen;
size_t remain = sizeof(txtbuf) - totallen;

for(int i = 0; i < pk->rawlen; i++)
{
  
    int add = snprintf(poffset, remain, "%02x ", pk->rawdata[i]);
    if(add <= 0 || (size_t)add >= remain)
        break;
    totallen += add;
    poffset += add;
    remain -= add;
}
 txtbuf[totallen++]='\n';
 sender->write((const uint8_t*)txtbuf,totallen);
 sender->endPacket();

}

