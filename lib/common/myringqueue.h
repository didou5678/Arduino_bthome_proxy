#ifndef _MYRINGQUEUE_H
#define _MYRINGQUEUE_H
#include <cstdint>
#include <cstring>

//使用数组 避免使用动态分配内存 导致内存碎片  

#define RINGQUEUE_CNT  16

template<typename T>
class MyRingQueue{
private:
  T data[RINGQUEUE_CNT];
  volatile uint16_t head = 0;
  volatile uint16_t tail = 0;
  portMUX_TYPE _mux = portMUX_INITIALIZER_UNLOCKED;
public:
  MyRingQueue(){}
  ~MyRingQueue(){} 
  
  bool isfull()const{
    return ((this->head + 1) % RINGQUEUE_CNT) == tail;
  }
 
  bool isempty()const{
    return this->head == this->tail;
  }


  bool push(const T& item){
    taskENTER_CRITICAL(&this->_mux);
    if(this->isfull()) {   
      portEXIT_CRITICAL(&this->_mux);
      return false;
    }
    //memset(this->data[this->head],0,sizeof(T));  在外部执行 看情况 不总是必要
    this->data[this->head]=item;
    this->head=(this->head+1) % RINGQUEUE_CNT;
    portEXIT_CRITICAL(&this->_mux);
    return true;
  }

  // 获取当前队列的 head地址 避免二次拷贝
  T* acquire(){
    taskENTER_CRITICAL(&this->_mux);
    if(this->isfull()) {
        portEXIT_CRITICAL(&this->_mux);
        return NULL;
      }
    portEXIT_CRITICAL(&this->_mux);
    //memset(this->data[this->head],0,sizeof(T));  在外部执行 看情况 不总是必要
    return &this->data[this->head];
  }
  // 调用acquire后 入队
  void commit(){
    taskENTER_CRITICAL(&this->_mux);
    this->head=(this->head+1) % RINGQUEUE_CNT;
    portEXIT_CRITICAL(&this->_mux);
  } 

  //外部调用 不需要释放内存 如果需要写入避免内存越界(通常不要写入最好拷贝) 
  T* pop(){
    if(this->isempty()) return nullptr;
    taskENTER_CRITICAL(&this->_mux);
    T* t=&this->data[this->tail];
    this->tail=(this->tail+1) % RINGQUEUE_CNT;
    portEXIT_CRITICAL(&this->_mux);
    return t;
  }

  T* gettail(){
    if(this->isempty()) return nullptr;
    taskENTER_CRITICAL(&this->_mux);
    T* r= &this->data[this->tail];
    portEXIT_CRITICAL(&this->_mux);
    return r;
  }

  void clear(){
    this->head=this->tail=0;
  }

  uint16_t count() const{
        if (head >= tail)
        {
            return head - tail;
        }
        return RINGQUEUE_CNT - (tail - head);
    }

};




#endif //_MYRINGQUEUE_H