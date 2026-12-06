#include "../Source/Program/WorldServer/JobScrollRefund148.h"
#include <cassert>
int main(){
 uint32_t pool=15;
 assert(JobScrollRefund148::Add(pool,3u,4u));assert(pool==27);
 assert(JobScrollRefund148::Add(pool,5u,2u));assert(pool==37);
 assert(JobScrollRefund148::Add(pool,0u,7u));assert(pool==37);
 uint32_t max=INT32_MAX;
 assert(!JobScrollRefund148::Add(max,1u,1u));assert(max==INT32_MAX);
 assert(!JobScrollRefund148::Add(pool,0xffffffffu,0xffffffffu));assert(pool==37);
 return 0;
}
