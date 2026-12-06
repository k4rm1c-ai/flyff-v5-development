#ifndef FV5_LEGACY_LOGIN_INGRESS_V1_H
#define FV5_LEGACY_LOGIN_INGRESS_V1_H
#include <stdint.h>
#include <stddef.h>
#include <cstring>
#include <atomic>
namespace LegacyLoginIngressV1 {
static const size_t SqlAccountBytes=32,SqlPasswordBytes=32,VersionBytes=31;
static const long QueueCapacity=512;
struct Field {const unsigned char* data;size_t size;};
class Reader {
 const unsigned char* p_;size_t n_;
public:
 Reader(const void* p,size_t n):p_(static_cast<const unsigned char*>(p)),n_(p?n:0){}
 bool Take(size_t n,const unsigned char*& p) {
  p=0;if(!p_||n>n_)return false;
  p=p_;p_+=n;n_-=n;return true;
 }
 bool U32(uint32_t& value) {
  value=0;const unsigned char* p=0;if(!Take(4,p))return false;
  value=uint32_t(p[0])|(uint32_t(p[1])<<8)|(uint32_t(p[2])<<16)|(uint32_t(p[3])<<24);
  return true;
 }
 bool Text(Field& out,size_t limit,bool nonempty=true) {
  out={0,0};uint32_t n=0;const unsigned char* p=0;
  if(!U32(n)||n>limit||(nonempty&&!n)||!Take(n,p)||std::memchr(p,0,n))return false;
  out={p,n};return true;
 }
 bool End()const{return n_==0;}
};
struct Request {Field version,account,password;};
inline bool Equal(Field field,const char* text) {
 return text&&field.data&&std::strlen(text)==field.size&&!std::memcmp(field.data,text,field.size);
}
inline bool Quoted(Field f){return f.data&&std::memchr(f.data,39,f.size)!=0;}
inline bool Parse(const void* data,size_t bytes,bool versioned,bool rejectQuote,Request& out) {
 out={};Reader r(data,bytes);Request request={};
 if(!data||bytes>512||(versioned&&!r.Text(request.version,VersionBytes))||
    !r.Text(request.account,SqlAccountBytes)||!r.Text(request.password,SqlPasswordBytes)||
    !r.End()||(rejectQuote&&(Quoted(request.account)||Quoted(request.password))))return false;
 out=request;return true;
}
template<size_t N> inline bool Copy(Field f,char (&out)[N]){
 if(!f.data||f.size>=N)return false;
 std::memcpy(out,f.data,f.size);out[f.size]=0;return true;
}
template<class Archive,size_t N> inline bool ReadField(Archive& ar,char (&out)[N],size_t max,bool nonempty=true){
 const size_t before=ar.GetRemaining();
 if(!ar.ReadString(out,(int)N)||ar.IsOverrun())return false;
 const size_t after=ar.GetRemaining(),n=std::strlen(out);
 return before>=after&&before-after==4+n&&n<=max&&(!nonempty||n);
}
inline bool ValidKey(uint32_t k){return k&&k!=UINT32_MAX;}
inline bool SameSession(bool ready,uint32_t expected,uint32_t supplied,Field account,const char* identity){
 return ready&&ValidKey(expected)&&expected==supplied&&Equal(account,identity);
}
inline bool Mutation(const void* data,size_t n,bool create,const char* identity,uint32_t key,bool ready){
 if(!ready||!ValidKey(key)||!data||n>512)return false;
 Reader r(data,n);Field account={},password={},value={};const unsigned char* fields=0;uint32_t supplied=0;
 if(!r.Text(account,SqlAccountBytes)||!r.Text(password,SqlPasswordBytes))return false;
 if(create){
  if(!r.Take(1,fields)||!r.Text(value,16)||!r.Take(11,fields))return false;
 }else{
  if(!r.Text(value,254,false)||!r.Take(4,fields))return false;
 }
 return r.U32(supplied)&&r.End()&&SameSession(ready,key,supplied,account,identity);
}
class QueueGate {
 std::atomic<long> used_{0};
public:
 bool Acquire(){
  long n=used_.load(std::memory_order_relaxed);
  while(n<QueueCapacity)
   if(used_.compare_exchange_weak(n,n+1,std::memory_order_acq_rel))return true;
  return false;
 }
 bool Release(){
  long n=used_.load(std::memory_order_relaxed);
  while(n>0)
   if(used_.compare_exchange_weak(n,n-1,std::memory_order_acq_rel))return true;
  return false;
 }
 long Used()const{return used_.load(std::memory_order_acquire);}
};
}
#endif
