#ifndef FV5_WORLD_ATTACHMENT_V1_H
#define FV5_WORLD_ATTACHMENT_V1_H
#include <stdint.h>
namespace WorldAttachmentV1 {
struct Identity { uint32_t auth; int64_t generation; uint32_t attachment; };
inline bool Valid(const Identity& i){
 return i.auth!=0&&i.auth!=UINT32_MAX&&i.generation>0&&i.attachment!=0&&i.attachment!=UINT32_MAX;
}
inline bool Matches(const Identity& current,const Identity& incoming,bool sameEndpoint){
 return sameEndpoint&&Valid(current)&&Valid(incoming)&&current.auth==incoming.auth&&
  current.generation==incoming.generation&&current.attachment==incoming.attachment;
}
inline bool ReadyRevision(const Identity& current,uint32_t beforeReady){
 // The ready notification advances the Core-facing route revision, not
 // the immutable attachment identity of the existing World object.
 return Valid(current)&&current.attachment==beforeReady;
}
template<class Archive> inline bool Read(Archive& ar,Identity& identity){
 identity={};ar >> identity.auth >> identity.generation >> identity.attachment;
 return !ar.IsOverrun()&&ar.GetRemaining()==0&&Valid(identity);
}
}
#endif
