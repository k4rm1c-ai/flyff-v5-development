#include "../Source/Program/_Common/UpgradeVisualV1.h"
#include <cassert>
int main(){
 using namespace UpgradeVisualV1;
 const int expected[11]={0,0,0,0,1,1,1,2,3,4,5};
 for(int i=0;i<=10;++i)assert(Tier(i)==expected[i]);
 for(int i=0;i<6;++i)for(int j=0;j<3;++j)assert(LightningIndex(i,j)==3*i+j);
 assert(LightningIndex(-1,-1)==0 && LightningIndex(100,100)==17);
 int levels[4]={10,10,10,10};assert(FullSet10(levels));
 for(int i=0;i<4;++i){levels[i]=9;assert(!FullSet10(levels));levels[i]=10;}
 levels[0]=0;assert(!FullSet10(levels));
 return 0;
}
