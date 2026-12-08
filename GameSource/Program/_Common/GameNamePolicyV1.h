#pragma once
#include <stddef.h>
namespace GameNamePolicyV1 {
enum {Minimum=3,Maximum=16};
inline bool AlphaNumeric(unsigned char c){
    return (c>='A'&&c<='Z')||(c>='a'&&c<='z')||(c>='0'&&c<='9');
}
inline bool Valid(const char* s){
    if(!s)return false;
    unsigned n=0;bool space=false;
    for(;n<=Maximum;++n){
        const unsigned char c=(unsigned char)s[n];
        if(!c)return n>=Minimum&&!space;
        if(c==' '){if(!n||space)return false;space=true;}
        else {if(!AlphaNumeric(c))return false;space=false;}
    }
    return false;
}
inline unsigned char Fold(unsigned char c){return c>='A'&&c<='Z'?(unsigned char)(c+('a'-'A')):c;}
inline bool Equal(const char* a,const char* b){
    if(!a||!b)return false;
    for(;*a&&*b;++a,++b)if(Fold((unsigned char)*a)!=Fold((unsigned char)*b))return false;
    return *a==*b;
}
// Bank fields use a separate policy; numeric prefixes and spaces in names
// never alter PIN validation.
inline bool NameInput(unsigned c){return c==' '||(c<=127&&AlphaNumeric((unsigned char)c));}
inline bool NameInsert(unsigned len,unsigned selected,const char* input,unsigned n){
    if(!input||!n||len>Maximum||selected>len||n>Maximum-(len-selected))return false;
    for(unsigned i=0;i<n;++i)if(!NameInput((unsigned char)input[i]))return false;
    return true;
}
inline bool PinDigit(unsigned c){return c>='0'&&c<='9';}
inline bool Pin(const char* s){
    if(!s)return false;
    for(unsigned i=0;i<4;++i)if(!PinDigit((unsigned char)s[i]))return false;
    return s[4]==0;
}
inline bool PinInsert(unsigned length,unsigned selected,unsigned c){
    return length<=4&&selected<=length&&length-selected<4&&PinDigit(c);
}
}
