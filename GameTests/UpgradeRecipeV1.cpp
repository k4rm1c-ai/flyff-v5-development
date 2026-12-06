#include "../Source/Program/_Common/UpgradeRecipeV1.h"
#include <assert.h>
#include <stdio.h>
int main(){
 using namespace UpgradeRecipeV1;Recipe r;
 const int nq[10]={10,20,40,70,110,160,220,290,370,460};
 const int eq[10]={10,14,20,27,38,54,75,105,148,207};
 const unsigned long low[]={II_GEN_MAT_ELE_TOUCH,II_GEN_MAT_ELE_LAKE,II_GEN_MAT_ELE_VOLTAGE,II_GEN_MAT_ELE_GALE,II_GEN_MAT_ELE_STONE};
 const unsigned long high[]={II_GEN_MAT_ELE_FLAME,II_GEN_MAT_ELE_RIVER,II_GEN_MAT_ELE_GENERATOR,II_GEN_MAT_ELE_CYCLON,II_GEN_MAT_ELE_DESERT};
 const unsigned long s0[]={II_GEN_MAT_SUP_GURU,II_GEN_MAT_SUP_GURU,II_GEN_MAT_SUP_GURU,II_GEN_MAT_SUP_GURU,II_GEN_MAT_SUP_GURU};
 const unsigned long s1[]={II_GEN_MAT_SUP_KRASEC,II_GEN_MAT_SUP_KRASEC,II_GEN_MAT_SUP_KRASEC,II_GEN_MAT_SUP_KRASEC,II_GEN_MAT_SUP_KRASEC};
 for(int i=0;i<10;++i){
  assert(Resolve(NORMAL,i<5?II_GEN_MAT_DIE_FOUR:II_GEN_MAT_DIE_SIX,i,0,r));
  assert(r.quantity==nq[i]&&r.penya==2000*(i+1)&&r.chance>0&&r.target==i+1);
  assert(r.support[0]==II_GEN_MAT_SUP_MINERAL&&r.support[1]==II_GEN_MAT_SUP_ERONS);
  assert(!Resolve(NORMAL,i<5?II_GEN_MAT_DIE_SIX:II_GEN_MAT_DIE_FOUR,i,0,r));
  assert(Resolve(NORMAL,II_GEN_MAT_DIE_TWELVE,i,0,r));
  for(int e=0;e<5;++e){
   const unsigned long card=i<5?low[e]:high[e];
   assert(MaterialKind(ELEMENT,card,IK3_ELECARD));
   assert(Resolve(ELEMENT,card,i,e+1,r));
   assert(r.quantity==eq[i]&&r.penya==2000*(i+1)&&r.element==e+1);
   assert(r.support[0]==s0[e]&&r.support[1]==s1[e]);
   assert(!Resolve(ELEMENT,card,i,(e+1)%5+1,r));
   assert(!Resolve(ELEMENT,i<5?high[e]:low[e],i,e+1,r));
  }
 }
 assert(Resolve(ELEMENT,II_GEN_MAT_ELE_TOUCH,0,NONE,r));
 assert(!Resolve(ELEMENT,II_GEN_MAT_ELE_CANDLE,0,NONE,r));
 assert(!Resolve(ELEMENT,II_GEN_MAT_ELE_CANDLED,0,NONE,r));
 assert(!Resolve(NORMAL,II_GEN_MAT_DIE_EIGHT,0,0,r));
 assert(!Resolve(NORMAL,II_GEN_MAT_DIE_FOUR,-1,0,r));
 assert(!Resolve(NORMAL,II_GEN_MAT_DIE_SIX,10,0,r));
 assert(Resolve(NORMAL,II_GEN_MAT_DIE_TWELVE,9,0,r));
 std::vector<Stack> stacks;
 for(unsigned long i=0;i<10;++i){Stack a={i,i<5?r.support[0]:r.support[1],100};stacks.push_back(a);}
 std::vector<Allocation> plan;assert(BuildPlan(stacks,r,plan));assert(plan.size()==10);
 int a=0,b=0;for(size_t i=0;i<plan.size();++i){if(plan[i].objectId<5)a+=plan[i].count;else b+=plan[i].count;}
 assert(a==460&&b==460);stacks.pop_back();assert(!BuildPlan(stacks,r,plan)&&plan.empty());
 int fee=0;assert(PiercingFee(50,1,0,fee)&&fee==20000);assert(PiercingFee(50,1,1,fee)&&fee==30000);
 assert(PiercingFee(50,1,7,fee)&&fee==90000);assert(!PiercingFee(50,1,8,fee));
 assert(PiercingFee(0xfffffffful,53,0,fee)&&fee==21200);
 assert(PiercingFee(0xfffffffful,54,1,fee)&&fee==32400);
 assert(!PiercingFee(0xfffffffful,0xfffffffful,1,fee));
 assert(!PiercingFee(0xfffffffeul,1,0,fee));
 puts("UPGRADE_RECIPE_AND_PENYA_TEST_PASS");
}
