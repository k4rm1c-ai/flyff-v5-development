#ifndef V5_SOCKET_EFFECTS_173_H
#define V5_SOCKET_EFFECTS_173_H
#include <limits.h>
// All-or-nothing accumulation. Destination is untouched for invalid capacity,
// invalid source shape, or signed adjustment overflow.
namespace SocketEffects173 {
inline bool Accumulate(const PIERCINGINFO& sockets,PIERCINGAVAIL& dest) {
 if(sockets.nPiercedSize<0 || sockets.nPiercedSize>MAX_PIERCING ||
    dest.nSize<0 || dest.nSize>MAX_PIERCING_DSTPARAM)return false;
 PIERCINGAVAIL staged=dest;
 for(int i=0;i<sockets.nPiercedSize;++i){
  if(sockets.adwItemId[i]==0)continue;
  PPIERCINGAVAIL effect=CPiercingAvail::GetInstance()->GetPiercingAvail(sockets.adwItemId[i]);
  if(!effect)continue;
  if(effect->nSize<0 || effect->nSize>MAX_PIERCING_DSTPARAM)return false;
  for(int j=0;j<effect->nSize;++j){
   int found=-1;
   for(int k=0;k<staged.nSize;++k)
    if(staged.anDstParam[k]==effect->anDstParam[j]){found=k;break;}
   if(found<0){
    if(staged.nSize>=MAX_PIERCING_DSTPARAM)return false;
    found=staged.nSize++;staged.anDstParam[found]=effect->anDstParam[j];
   }
   const __int64 sum=(__int64)staged.anAdjParam[found]+effect->anAdjParam[j];
   if(sum<INT_MIN || sum>INT_MAX)return false;
   staged.anAdjParam[found]=(int)sum;
  }
 }
 dest=staged;return true;
}
}
#endif
