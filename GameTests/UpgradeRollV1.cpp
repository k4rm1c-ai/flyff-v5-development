#include "../Source/Program/WorldServer/UpgradeRollV1.h"
#include "../Source/Program/_Common/UpgradeRecipeV1.h"
#include <assert.h>
#include <stdio.h>

int main() {
    using namespace UpgradeRollV1;
    for(int chance=0;chance<=100;++chance){
        int hits=0;
        for(unsigned int roll=0;roll<100;++roll)if(Succeeds(roll,chance))++hits;
        assert(hits==chance);
    }
    assert(!Succeeds(100,100)&&!Succeeds(0,-1)&&!Succeeds(0,101));
    unsigned int mapped=777;
    assert(!MapUniform(0,0,mapped));
    assert(MapUniform(4294967199u,100,mapped)&&mapped==99);
    assert(!MapUniform(4294967200u,100,mapped));
    assert(!MapUniform(4294967295u,100,mapped));
    assert(MapUniform(4294967295u,1,mapped)&&mapped==0);
    assert(MapUniform(4294967295u,2,mapped)&&mapped==1);
    assert(MapUniform(4294967289u,10,mapped)&&mapped==9);
    assert(!MapUniform(4294967290u,10,mapped));
    int dice6[]={20,10,20,10,5};
    int dice12[]={60,40,50,25,5};
    for(int level=5;level<10;++level){
        UpgradeRecipeV1::Recipe recipe;
        assert(UpgradeRecipeV1::Resolve(UpgradeRecipeV1::NORMAL,II_GEN_MAT_DIE_SIX,level,0,recipe));
        assert(recipe.chance==dice6[level-5]);
        assert(UpgradeRecipeV1::Resolve(UpgradeRecipeV1::NORMAL,II_GEN_MAT_DIE_TWELVE,level,0,recipe));
        assert(recipe.chance==dice12[level-5]);
    }
    const unsigned int n=200000;
    unsigned int buckets[100]={}, successes[5]={};
    for(unsigned int i=0;i<n;++i){
        unsigned int roll=100;
        assert(Uniform(100,roll)&&roll<100);
        ++buckets[roll];
        for(unsigned int j=0;j<5;++j)if(Succeeds(roll,dice6[j]))++successes[j];
    }
    // Broad smoke bounds, not a substitute for exhaustive threshold tests.
    for(unsigned int j=0;j<100;++j)assert(buckets[j]>=1600&&buckets[j]<=2400);
    for(unsigned int j=0;j<5;++j){
        unsigned int expected=n*dice6[j]/100;
        assert(successes[j]>=expected-1500&&successes[j]<=expected+1500);
        printf("Dice 6 +%u: expected %d%%, observed %.3f%% (%u/%u)\n",
               j+6,dice6[j],100.0*successes[j]/n,successes[j],n);
    }
    assert(!Uniform(0,mapped));
    puts("UPGRADE_EXACT_ROLL_AND_SYSTEM_RNG_TEST_PASS");
    return 0;
}
