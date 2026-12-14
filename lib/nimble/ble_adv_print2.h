#ifndef _BLE_ADV_PRINT2_H
#define _BLE_ADV_PRINT2_H

#include "mylogweb.h"
#include "ble_advscan2.h"

void quepop_mcast(MyRingQueue<ble_scan_pk_info_t> *pque,bool pop=true);

void quepop_print(MyRingQueue<ble_scan_pk_info_t> *pque,bool pop=true);



#endif //_BLE_ADV_PRINT2_H