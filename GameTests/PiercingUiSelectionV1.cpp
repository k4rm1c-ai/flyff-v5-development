#include "../Source/Program/_Interface/PiercingUiSelectionV1.h"
#include <assert.h>
int main()
{
 using namespace PiercingUiSelectionV1;
 assert(Classify(true,false,false,0)==MATERIAL);
 assert(Classify(false,true,false,0)==MATERIAL);
 assert(Classify(false,false,true,0)==PROTECTION);
 assert(Classify(false,false,false,4)==ITEM);
 assert(Classify(false,false,false,8)==ITEM);
 assert(Classify(false,false,false,0)==INVALID);
 assert(ReserveCount(ITEM,1)==1);
 assert(ReserveCount(MATERIAL,10)==10);
 assert(ReserveCount(PROTECTION,99)==99);
 assert(ReserveCount(PROTECTION,999)==999);
 assert(ReserveCount(MATERIAL,1)==1);
 assert(ReserveCount(MATERIAL,0)==0);
 assert(ReserveCount(INVALID,10)==0);
}
