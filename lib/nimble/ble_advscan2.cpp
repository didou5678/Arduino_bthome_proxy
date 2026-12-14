#include "ble_advscan2.h"



NimBLEScan* ble_advscan_init2(const char* name,uint16_t interval,uint16_t window,uint16_t maxresults,bool isactive){
    if(NimBLEDevice::isInitialized()==false){
        NimBLEDevice::init(name==NULL?"":name);
    }
    NimBLEScan* pscan= NimBLEDevice::getScan();
    if(pscan->isScanning()==true) return pscan;
    pscan->setActiveScan(isactive);
    pscan->setInterval(interval);
    pscan->setWindow(window);
    pscan->setMaxResults(maxresults);
    return pscan;
}

void ble_advscan_setcallback2(NimBLEScan* pscan,NimBLEScanCallbacks* pscan_callback,bool wantDuplicates){
    if(pscan_callback==NULL || pscan==NULL) return;
    pscan->setScanCallbacks(pscan_callback,wantDuplicates);
}

bool ble_advscan_start2(NimBLEScan* pscan,uint32_t duration){
    if(pscan==NULL) return false;
    if(pscan->isScanning()) return false;
    //if(que!=NULL) que->clear();
    pscan->setDuplicateFilter(0);
    return pscan->start(duration);
}

bool ble_advscan_stop2(NimBLEScan* pscan){
    if(pscan==NULL) return false;
    if(pscan->isScanning()) return pscan->stop();
    return false;
}


uint16_t BleAdvScanDedupCallback::round_up_pow2(uint16_t n){
    if(n == 0) return 1;
    n--;
    n |= n >> 1;
    n |= n >> 2;
    n |= n >> 4;
    n |= n >> 8;
    n++;
    return n;    
}


BleAdvScanDedupCallback::BleAdvScanDedupCallback(uint16_t maxslot,uint32_t ts_expired,MyRingQueue<ble_scan_pk_info_t> * pque){
  this->maxslot=this->round_up_pow2(maxslot);
  this->_hashtable=(bleadv_filter_t*)malloc(this->maxslot*sizeof(bleadv_filter_t));
  this->pque=pque;
  this->_init_table(ts_expired);
}

BleAdvScanDedupCallback::BleAdvScanDedupCallback(MyRingQueue<ble_scan_pk_info_t> * pque){
  this->maxslot=this->round_up_pow2(BLEADVFILTER_MAXSLOT);
  this->_hashtable=(bleadv_filter_t*)malloc(this->maxslot*sizeof(bleadv_filter_t));
  this->_init_table(BLEADVFILTER_EXPIRED);
  this->pque=pque;
}


BleAdvScanDedupCallback::~BleAdvScanDedupCallback(){
  free(this->_hashtable);
}


void BleAdvScanDedupCallback::_init_table(uint32_t ts_expired){
  this->ts_expired=ts_expired;
  memset(this->_hashtable,0,this->maxslot*sizeof(bleadv_filter_t));
}

void BleAdvScanDedupCallback::init_table(uint32_t ts_expired){

  this->_init_table(ts_expired);
  //清空队列  blescanque 全局变量
  if(this->pque) this->pque->clear();
}

uint32_t BleAdvScanDedupCallback::calc_hashindex(uint32_t* out_hash,const uint8_t* macaddr,const uint8_t* data, uint16_t datalen){
  uint32_t crc = 0xFFFFFFFFUL;
  crc= esp_rom_crc32_le(crc,macaddr,6);
  crc = esp_rom_crc32_le(crc,data,datalen);
  // hash扰动，打破CRC线性特征，打散OUI扎堆
  crc ^= 0x9E3779B9UL;
  crc = (crc << 15) | (crc >> 17);  // 位旋转
  if (out_hash) *out_hash=crc;
  return crc & (this->maxslot -1);
}

int BleAdvScanDedupCallback::update_table(const uint8_t* macaddr,const uint8_t* data, uint16_t datalen){
  uint32_t inpk_hash=0;
  uint32_t startidx=this->calc_hashindex(&inpk_hash,macaddr,data,datalen);
  uint32_t idx=startidx;
  uint32_t nowt=millis();
  bool isexpired=false;
  
  do{

    bleadv_filter_t * s=&this->_hashtable[idx];

    isexpired = (nowt - s->ts) > this->ts_expired;

    //匹配到hash 直接刷新ts
    if(s->hash == inpk_hash) {
      if( ! isexpired) return (int)idx; //找到index 但没过期 
      s->ts=nowt;  // 已过期，复活
      return 0;  //找到index 但过期 返回0 让外面添加到队列 
    }
    if( isexpired || s->ts == 0) {   //长时间运行 s-ts不会==0 但是去掉 在最开始的 ts_expired(10s)时间内无法插入
      s->ts=nowt;
      s->hash=inpk_hash;
      return 0; // 新插入返回0 让外面添加到队列
    }

    idx = (idx +1) % this->maxslot;
  }while (idx != startidx);

  //跑完循环找不到 不可插入 表满了 
  return -1; 
}

void BleAdvScanDedupCallback::onResult(const NimBLEAdvertisedDevice* advertisedDevice){
  if(this->pque == NULL) return;
  //mac地址不做反转 保持ble格式    
  const uint8_t *mac = advertisedDevice->getAddress().getVal();
  const uint8_t * pdata=advertisedDevice->getPayload().data();
  uint16_t datalen=(uint16_t)advertisedDevice->getPayload().size();
  int idx = this->update_table(mac,pdata,datalen); 
  if(idx == 0){
    ble_scan_pk_info_t* pk = this->pque->acquire();
    if(pk ==NULL) return;

    memset(pk,0,sizeof(ble_scan_pk_info_t)); //先清空
    for(int i=0;i<6;i++){
      pk->mac[i]=mac[5-i]; //正常mac顺序 与ble顺序相反  
    }

    if(advertisedDevice->getName().length()>0){
        pk->namelen =(uint8_t)min<size_t>(advertisedDevice->getName().length(),BLEADV_NAMELEN);
        strncpy(pk->name,advertisedDevice->getName().c_str(),pk->namelen);
    }

    pk->rawlen=BLEADV_PKLEN < datalen ? BLEADV_PKLEN : datalen;
    memcpy(pk->rawdata,pdata,pk->rawlen);
    pk->rssi=advertisedDevice->getRSSI();
    this->pque->commit();
  }
} 

