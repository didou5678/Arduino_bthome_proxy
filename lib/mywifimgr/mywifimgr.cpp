#include "mywifimgr.h"

#ifdef  ENABLEWIFIMANAGER
WiFiManager _wm;
Preferences _wm_prefs;
#define WMNVSNAME "wifimgr_cfg"


WiFiManagerParameter ** _wm_prt_params=NULL;
size_t _wm_params_cnt=0;
// 点一次 Save，回调只跑一次
void wifimgr_cb_nvs_saveparams();

void wifimgr_nvs_eraseparams();

void wifimgr_nvs_readparams(WiFiManagerParameter** params, size_t cnt);


WiFiManager* wifimgr_setup(WiFiManagerParameter* params[],size_t cnt){

    if(params && cnt){
        for(int i =0;i<cnt;i++){
            _wm.addParameter(params[i]);
        }
      _wm_prt_params=params;
      _wm_params_cnt=cnt;  
    }

    _wm.setSaveParamsCallback(wifimgr_cb_nvs_saveparams);
    _wm.setConnectTimeout(15);
    _wm.setConfigPortalTimeout(120);
    _wm.setCaptivePortalEnable(true);

    if(_wm.autoConnect(WIFIMGR_CONFIG_SSID,WIFIMGR_CONFIG_PASS)){
        mylog("WiFiManager started\n");
        if(params && cnt > 0)
          wifimgr_nvs_readparams(params,cnt); 
      }
    else{
      mylog("WiFiManager portal timeout, STA connect failed\n");
    }
    return &_wm;
}


void wifimgr_cb_nvs_saveparams(){
  if(!_wm_prt_params || _wm_params_cnt==0) return;
  if(_wm_prefs.begin(WMNVSNAME,false)==false) { mylog("wifimgr_cb_nvs_saveparams: failed"); return;}
  for(size_t i=0;i<_wm_params_cnt;i++){
    _wm_prefs.putString(_wm_prt_params[i]->getID(),_wm_prt_params[i]->getValue());
  }
  _wm_prefs.end();
  mylog("wifi manager save params to perfs");
}


void wifimgr_nvs_eraseparams(){
  if(_wm_prefs.begin(WMNVSNAME,false)){
  _wm_prefs.clear();
  _wm_prefs.end();
  }
}


void wifimgr_nvs_readparams(WiFiManagerParameter** params, size_t cnt){
  if(!params || cnt ==0) return;
  if(_wm_prefs.begin(WMNVSNAME,true)==false) return;
  for(size_t i=0;i<cnt;i++){
    WiFiManagerParameter* p = params[i];
    String val = _wm_prefs.getString(p->getID(),p->getValue());
    if(val.length() > 0 )
      p->setValue(val.c_str(),min<int>((size_t)p->getValueLength(),val.length()));
  }
  _wm_prefs.end();
}


void wifimgr_eraseparams(){
  _wm.resetSettings();
  wifimgr_nvs_eraseparams();
}

#endif 