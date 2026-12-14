#ifndef _WIFIWEBMGR_H
#define _WIFIWEBMGR_H

//web 控制 wiif 切换 ap sta模式

#include "mybase.h"


void wifiwebmgr_start();

void wifiwebmgr_stop();

enum wifiwebmgr_trigger{
    undef = 0,
    reset = 1,
    apmode = 2,
    stamode = 3,
    restart_esp= 4,
};

wifiwebmgr_trigger wifiwebmgr_status_loop();



#endif //_WIFIWEBMGR_H 