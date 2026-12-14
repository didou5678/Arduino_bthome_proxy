#ifndef MY_HASH_ALGORITHM
#define  MY_HASH_ALGORITHM
#include <stdint.h>


uint32_t djb2_hash(const uint8_t* str,uint32_t len);


uint32_t fnv1a_hash(const uint8_t *str,uint32_t len);


//分段计算 如果是初次调用 hash设置为 5381
uint32_t djb2_hash_next(uint32_t hash, const uint8_t* str,uint32_t len);


//分段计算 h 作为上次的结果导入本次计算,如果初次调用可以直接调用fnv1a_hash,或者h设置为2166136261UL 等同于直接调用fnv1a_hash    
uint32_t fnv1a_hash_next(uint32_t h,const uint8_t *str,uint32_t len);




#endif //MY_HASH_ALGORITHM
