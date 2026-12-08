#include "../Source/Program/_Common/GameNamePolicyV1.h"
#include <cassert>
#include <cstdio>
#include <string>
int main(){
    using namespace GameNamePolicyV1;
    for(const char* s:{"123","7th Heaven","2 Fast 2 Furious","0123456789abcdef","Royal Knights","A B","1234567890123456"})assert(Valid(s));
    for(const char* s:{"","ab"," ab","abc ","a  b","a-b","a\tb","a\nb","a'b","a_b","0123456789abcdefg","   "})assert(!Valid(s));
    assert(Equal("7th Heaven","7TH HEAVEN")&&!Equal("A B","AB"));
    unsigned checks=0;
    for(unsigned len=0;len<=18;++len){
        std::string text(len,'a');assert(Valid(text.c_str())==(len>=3&&len<=16));++checks;
        for(unsigned i=0;i<len;++i)for(unsigned c=1;c<256;++c){
            text[i]=(char)c;
            const bool want=len>=3&&len<=16&&(AlphaNumeric(c)||(c==' '&&i>0&&i+1<len));
            assert(Valid(text.c_str())==want);text[i]='a';++checks;
        }
    }
    assert(Pin("0000")&&Pin("1234")&&!Pin("12345")&&!Pin("12")&&!Pin("1 23")&&!Pin("ABCD"));
    for(unsigned len=0;len<=6;++len)for(unsigned sel=0;sel<=6;++sel)for(unsigned c=0;c<256;++c){
        assert(PinInsert(len,sel,c)==(len<=4&&sel<=len&&len-sel<4&&c>='0'&&c<='9'));++checks;
    }
    printf("PASS %u name/PIN boundary checks\n",checks);return 0;
}
