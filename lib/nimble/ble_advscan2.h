#ifndef _MY_BLESCAN2_H
#define _MY_BLESCAN2_H

#include <mybase.h>
#include <NimBLEDevice.h>
#include <esp_rom_crc.h>
#include <myringqueue.h>


typedef struct {
  #define BLEADV_NAMELEN 23U
  #define BLEADV_LEGACYLEN 31U
  #define BLEADV_EXTLEN 251U
  #define BLEADV_EXTMAXLEN 1650U
  #if defined(CONFIG_BT_NIMBLE_EXT_ADV)
  #define BLEADV_PKLEN BLEADV_EXTLEN
  #else
  #define  BLEADV_PKLEN BLEADV_LEGACYLEN
  #endif 
  char name[BLEADV_NAMELEN];
  uint8_t namelen;
  uint8_t mac[6];
  uint8_t rawdata[BLEADV_PKLEN];
  uint16_t rawlen;
  int8_t rssi;
}ble_scan_pk_info_t;



/*
1. window 越大
接收机开启时间越长，抓到广播包概率越高、丢包变少；功耗上升
2. interval 越大
扫描轮次变稀疏，平均功耗更低；但容易错过广播包、扫描延迟变大

- 高速抓包：window=96, interval=96 → 60ms 连续扫描
- 均衡：window=48 (30ms), interval=160 (100ms)
- 低功耗慢扫：window=16 (10ms), interval=800 (500ms)
*/

NimBLEScan* ble_advscan_init2(const char* name="",uint16_t interval=160,uint16_t window=48,uint16_t maxresults=0,bool isactive=false);

bool ble_advscan_start2(NimBLEScan* pscan,uint32_t duration=0);

bool ble_advscan_stop2(NimBLEScan* pscan);

void ble_advscan_setcallback2(NimBLEScan* pscan,NimBLEScanCallbacks* pscan_callback,bool wantDuplicates=true);

//////////////////////////////////////////////////////////////////////////////////////////////////

/*
Open Addressing 开放寻址哈希
用于扫描 bleadv 去重 hash( mac + payload )  % MAX_SLOT

BLESCANITEM_INTERVAL 
参数  init_table(uint32_t ts_expired)
内部执行的是 crc32 + hash扰动 

1.对于相同的ble设备 总是重复发送相同的ble adv包  ts_expired值越大越好 
2. 对于像bthome这样的设备 尤其是 aesccm加密后 数据总是变化 越小的ts_expired 越好 意味着更快的释放占用和更少的查询次数
测试脚本 hashfind_esp32_test.py


BLEADVFILTER_MAXSLOT 
 值越大 hash值在数组的落点越平均 但也越占用内存
如果设备周围的ble蓝牙广播并不多 可以改小的值 比如 64 以避免过多的内存占用,hash索引落点可能有重复 平均查询次数会变多
比如 周围ble设备少的环境 可取64 128 , 较多的环境取值 256 512 
*/


typedef struct{
/*
BLEADVFILTER_MAXSLOT
必须是 2 的幂,如果不是 2 的幂，&(n-1)写法失效，不能得到正确索引，要用取模 %
*/
#define  BLEADVFILTER_MAXSLOT 64U
#define  BLEADVFILTER_EXPIRED 5000U  
  uint32_t hash;
  uint32_t ts; // 0=empty, >0 be used
}bleadv_filter_t;




class BleAdvScanDedupCallback : public NimBLEScanCallbacks {
protected:
    MyRingQueue<ble_scan_pk_info_t> * pque;
    bleadv_filter_t* _hashtable;
    uint32_t ts_expired;
    uint16_t maxslot;
    uint32_t calc_hashindex(uint32_t* out_hash,const uint8_t* macaddr,const uint8_t* data, uint16_t datalen);
    uint16_t round_up_pow2(uint16_t n);
    void _init_table(uint32_t ts_expired);
public:
    BleAdvScanDedupCallback(uint16_t maxslot,uint32_t ts_expired,MyRingQueue<ble_scan_pk_info_t> * pque);
    BleAdvScanDedupCallback(MyRingQueue<ble_scan_pk_info_t> * pque);
    ~BleAdvScanDedupCallback();
    void init_table(uint32_t ts_expired=BLEADVFILTER_EXPIRED);
    int update_table(const uint8_t* macaddr,const uint8_t* data, uint16_t datalen);
    void onResult(const NimBLEAdvertisedDevice* advertisedDevice) override;
};



#endif //_MY_BLESCAN2_H