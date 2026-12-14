#include <myhash.h>

uint32_t djb2_hash(const uint8_t* str,uint32_t len) {
    uint32_t hash = 5381;  // 初始魔术值 5381：经验值，可减少碰撞
    uint32_t c; 
    for(uint32_t i=0;i<len;i++){
      c=(uint8_t)str[i];
      hash= ((hash << 5) + hash) + c;  // hash * 33 + c
    }
    return hash;
}


uint32_t djb2_hash_next(uint32_t hash, const uint8_t* str,uint32_t len) {
    uint32_t c; 
    for(uint32_t i=0;i<len;i++){
      c=str[i];
      hash= ((hash << 5) + hash) + c;  // hash * 33 + c
    }
    return hash;
}

uint32_t fnv1a_hash(const uint8_t *str,uint32_t len)
{
    uint32_t h = 2166136261UL; //经验值
    for(uint32_t i=0;i<len;i++){
        h ^= str[i];
        h *= 16777619UL; // 经验值
    }
    return h;
}

//分段计算 h 作为上次的结果导入本次计算,如果初次调用可以直接调用fnv1a_hash,或者h设置为2166136261UL 等同于直接调用fnv1a_hash    
uint32_t fnv1a_hash_next(uint32_t h,const uint8_t *str,uint32_t len)
{
    for(uint32_t i=0;i<len;i++){
        h ^= str[i];
        h *= 16777619UL; // 经验值
    }
    return h;
}
