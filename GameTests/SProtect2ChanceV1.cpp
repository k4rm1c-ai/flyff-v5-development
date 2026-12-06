#include "../Source/Program/WorldServer/UpgradeRollV1.h"
#include "../Source/Program/_Common/UpgradeRecipeV1.h"
#include <assert.h>
#include <stdio.h>
int main(){
 using namespace UpgradeRecipeV1;
 using namespace UpgradeRollV1;
 assert(PiercingProtection(II_SYS_SYS_SCR_PIEPROT)&&PiercingProtection(II_SYS_SYS_SCR_PIEPROT2));
 assert(!PiercingProtection(II_SYS_SYS_SCR_SMELPROT2)&&!Protection(II_SYS_SYS_SCR_PIEPROT2));
 for(int base=0;base<=100;++base){
  const unsigned long ids[]={0,II_SYS_SYS_SCR_SMELPROT,II_SYS_SYS_SCR_PIEPROT,II_SYS_SYS_SCR_SMELPROT2,II_SYS_SYS_SCR_PIEPROT2};
  for(int i=0;i<5;++i){
   int q=ChanceQuarterUnits(base,ids[i]),expected=base*(i>=3?5:4);
   if(expected>400)expected=400;
   assert(q==expected);
   int hits=0;
   for(unsigned int roll=0;roll<400;++roll)if(SucceedsQuarter(roll,q))++hits;
   assert(hits==expected);
  }
 }
 assert(ChanceQuarterUnits(5,II_SYS_SYS_SCR_SMELPROT2)==25);
 assert(ChanceQuarterUnits(5,II_SYS_SYS_SCR_PIEPROT2)==25);
 assert(SucceedsQuarter(24,25)&&!SucceedsQuarter(25,25));
 assert(!SucceedsQuarter(400,400)&&!SucceedsQuarter(0,-1)&&!SucceedsQuarter(0,401));
 assert(ChanceQuarterUnits(-1,0)==-1&&ChanceQuarterUnits(101,0)==-1);
 unsigned int mapped=0;
 assert(MapUniform(4294967199u,400,mapped)&&mapped==399);
 assert(!MapUniform(4294967200u,400,mapped));
 puts("PREMIUM_PROTECTION_25_PERCENT_EXACT_QUARTER_UNITS_PASS");
 return 0;
}
