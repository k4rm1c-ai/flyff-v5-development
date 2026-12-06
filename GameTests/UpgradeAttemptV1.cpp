#include "../Source/Program/_Common/UpgradeAttemptV1.h"
#include <assert.h>
#include <stdio.h>
int main(){
 using namespace UpgradeAttemptV1;
 State first;
 uint32_t a=first.Begin(false);
 assert(a&&first.Pending()&&!first.Begin(false));
 assert(!first.Finish(a+1,RESULT_SUCCESS)&&first.Pending());
 assert(!first.Finish(a,3)&&first.Pending());
 assert(first.Finish(a,RESULT_FAILURE)&&!first.Pending());
 first.SelectProtection();
 assert(!first.Begin(false)); // never silently downgrade after scroll runs out
 uint32_t b=first.Begin(true);
 assert(IsNew(b,a)&&!IsNew(a,b)&&!IsNew(b,b));
 assert(first.Finish(b,RESULT_SUCCESS)&&!first.CanBegin(false));
 assert(first.CanBegin(false,false)); // socket insertion needs no protection
 first.AllowUnprotected();
 uint32_t c=first.Begin(false);
 assert(c&&first.Finish(c,RESULT_REJECTED)&&first.CanBegin(false));
 State reopened;
 uint32_t d=reopened.Begin(false);
 assert(d!=c&&!reopened.Finish(c,RESULT_SUCCESS));
 assert(reopened.Finish(d,RESULT_SUCCESS));
 assert(IsNew(1,0xffffffffu)&&!IsNew(0,1));
 puts("UPGRADE_ATTEMPT_RECEIPT_AND_PROTECTION_TEST_PASS");
}
