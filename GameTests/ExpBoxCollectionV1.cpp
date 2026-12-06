#include "../Source/Program/_Common/ExpBoxCollectionV1.h"
#include <assert.h>
int main()
{
    using namespace ExpBoxCollectionV1;
    State s;
    assert(!s.Ready(10000));
    assert(!s.Begin(0,10,0)); assert(!s.Begin(0xffffffffu,10,0));
    assert(!s.Begin(10,0,0));
    assert(s.Begin(123,456,100));
    assert(!s.Begin(123,456,500));
    assert(!s.Matches(124,456)); assert(!s.Matches(123,457));
    assert(s.Matches(123,456));
    assert(s.Elapsed(100)==0); assert(!s.Ready(10099)); assert(s.Ready(10100));
    assert(s.Elapsed(20000)==10000);
    s.submitted=true; assert(!s.Ready(20000));
    s.Reset(); assert(!s.active && !s.submitted && !s.Ready(20000));
    assert(s.Begin(124,457,0xfffffff0u));
    assert(s.Elapsed(0x10u)==32u);
    assert(!s.Ready(0xfffffff0u+9999u)); assert(s.Ready(0xfffffff0u+10000u));
    s.Reset(); assert(!s.Matches(124,457));
}
