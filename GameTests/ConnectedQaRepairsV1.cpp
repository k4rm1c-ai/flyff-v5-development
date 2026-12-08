#include "../Source/Program/_Common/SkillCastRecoveryV1.h"
#include "../Source/Program/_Common/GameNamePolicyV1.h"
#include "../Source/Program/_Common/PlayerRenameCacheV1.h"
#include "../Source/Program/_Interface/NativeUiLayoutV1.h"
#include "../Source/Program/_Common/DurationCancelV1.h"
#include <cassert>
#include <cstdio>
#include <initializer_list>
int main(){
 unsigned checks=0;
 for(unsigned active=0;active<2;++active)for(unsigned live=0;live<2;++live)
 for(unsigned support=0;support<2;++support)for(int alignment=-1;alignment<=1;++alignment)
 for(uint32_t p:{0u,20u,99u,100u,UINT32_MAX})for(uint32_t duration:{0u,1u,180000u,UINT32_MAX})
 for(int shots=-1;shots<=3;++shots)for(unsigned hits=0;hits<3;++hits){
  bool expected=active&&live&&support&&alignment>0&&(p==100||p==UINT32_MAX)&&
      duration>0&&duration<=0x7fffffffu&&shots<=1&&!hits;
  assert(SkillCastRecoveryV1::Recover(active,live,support,alignment,p,duration,shots,hits)==expected);++checks;
 }
 using namespace GameNamePolicyV1;
 assert(NameInsert(0,0,"7th Heaven",10)&&Valid("7th Heaven"));
 assert(NameInsert(16,16,"New Guild",9)&&!NameInsert(16,0," ",1));
 assert(NameInsert(3,0," ",1)&&!NameInsert(3,0,"a-b",3));
 assert(!NameInsert(0,1,"abc",3)&&!NameInsert(0,0,"\t",1));
 {
  PlayerRenameCacheV1::Match m(4,"7th Heaven");
  m.Observe(4,"Karmic");m.Observe(5,"Other");
  assert(m.Ready()&&m.oldKey=="Karmic");
  m.Observe(5,"7TH HEAVEN");assert(!m.Ready());
 }
 {
  PlayerRenameCacheV1::Match m(4,"New Name");m.Observe(4,"Old");m.Observe(4,"Old2");
  assert(!m.Ready());
 }
 {
  PlayerRenameCacheV1::Match m(4,"KARMIC");m.Observe(4,"Karmic");assert(!m.Ready());
 }
 {
  using namespace NativeUiLayoutV1;
  Rect label={10,10,62,30};
  assert(FitRight(label,100,240)==110);
  assert(FitRight(label,100,90)==62);
  assert(FitRight(label,40,240)==62);
  assert(NeighborLimit(label,{120,10,190,30},240)==116);
  assert(NeighborLimit(label,{50,12,80,28},240)==62);
  assert(NeighborLimit(label,{80,32,160,52},240)==240);
  assert(NeighborLimit(label,{0,10,9,30},240)==240);
  for(int width=52;width<=250;++width)for(int limit=62;limit<=260;++limit){
   int right=FitRight(label,width,limit);
   assert(right==62||(right==10+width&&right<=limit));++checks;
  }
 }
 {
  using namespace DurationCancelV1;
  uint32_t value=0;
  assert(ParseUnsigned("10218",value)&&value==10218);
  assert(ParseUnsigned("4294967295",value)&&value==UINT32_MAX);
  assert(!ParseUnsigned("4294967296",value)&&!ParseUnsigned("-1",value)&&!ParseUnsigned("1x",value));
  assert(Remaining(100,false,900)==100&&Remaining(100,true,90)==10&&Remaining(100,true,101)==0);
  for(unsigned a=0;a<=120;++a)for(unsigned b=0;b<=120;++b){
   assert(Matches(a,b)==(a&&b&&b<=a+1&&b+5>=a));++checks;
  }
 }
 printf("PASS %u recovery, native layout and duration boundary combinations; name/cache tests\n",checks);
}
