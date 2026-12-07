#ifndef FV5_GM_KARMA_V1_H
#define FV5_GM_KARMA_V1_H
#include <stdint.h>
#include <limits.h>
namespace GMKarmaV1 {
constexpr int Limit=50000;
enum Mode {Add,Decrease,Set,Show};
inline bool Parse(const char* text,int& value){
 if(!text||!*text)return false;
 bool neg=*text=='-';if(neg||*text=='+')++text;
 if(!*text)return false;
 int n=0;
 for(;*text;++text){
  if(*text<'0'||*text>'9')return false;
  int digit=*text-'0';if(n>(Limit-digit)/10)return false;n=n*10+digit;
 }
 value=neg?-n:n;return true;
}
inline bool Adjust(Mode mode,int current,int value,int& result){
 if(value < -Limit||value>Limit||mode==Show||mode<Add||mode>Show)return false;
 if(mode!=Set&&value<=0)return false;
 int64_t next=mode==Set?value:mode==Add?(int64_t)current+value:(int64_t)current-value;
 if(next < -Limit||next>Limit||next-current<INT_MIN||next-current>INT_MAX)return false;
 result=(int)next;return true;
}
}
#endif
