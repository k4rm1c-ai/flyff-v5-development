#include "../Source/Program/_Common/PiercingResultCountV1.h"
#include <assert.h>
#include <stdio.h>
#include <string.h>
int main()
{
    using namespace PiercingResultCountV1;
    unsigned long cards[8]={0};
    assert(Filled(cards,1)==0);
    assert(Filled(cards,2)==0);
    char message[100];
    sprintf_s(message,sizeof(message),"Piercing successful (%d/%d)",Filled(cards,2),2);
    assert(strcmp(message,"Piercing successful (0/2)")==0);
    cards[0]=4552;
    assert(Filled(cards,2)==1);
    assert(Filled(cards,3)==1);
    cards[2]=4553;
    assert(Filled(cards,4)==2);
    cards[7]=4554;
    assert(Filled(cards,8)==3);
    assert(Filled(cards,7)==2);
    assert(Filled(cards,9)==0);
    assert(Filled(cards,-1)==0);
    puts("PIERCING_RESULT_COUNT_TEST_PASS");
}
