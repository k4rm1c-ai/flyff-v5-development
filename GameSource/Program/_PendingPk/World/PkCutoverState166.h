#ifndef V5_PK_CUTOVER_STATE_166_H
#define V5_PK_CUTOVER_STATE_166_H
namespace PkCutoverState166 {
enum Phase { LEGACY=0, QUIESCING=1, PREPARED=2, COMMITTING=3, REVISIONED=4, FAILED=5 };
struct State {
 Phase phase;unsigned long epoch,worldServerId;
 State():phase(LEGACY),epoch(0),worldServerId(0){}
 bool Begin(unsigned long e,unsigned long world,unsigned long activeUsers,bool revisionQueueEmpty){
  if(phase!=LEGACY||!e||!world||activeUsers||!revisionQueueEmpty)return false;
  epoch=e;worldServerId=world;phase=QUIESCING;return true;
 }
 bool BlocksJoinAndActions() const{return phase!=LEGACY;}
 bool AllowsLegacySave() const{return phase==LEGACY;}
 bool AllowsRevisionSave() const{return phase==REVISIONED;}
 bool Prepared(unsigned long e,unsigned long status){
  if(phase!=QUIESCING||e!=epoch)return false;
  if(status!=1){phase=FAILED;return false;}
  phase=PREPARED;return true;
 }
 bool Commit(unsigned long e){if(phase!=PREPARED||e!=epoch)return false;phase=COMMITTING;return true;}
 bool Committed(unsigned long e,unsigned long status){
  if(phase!=COMMITTING||e!=epoch)return false;
  if(status!=1){phase=FAILED;return false;}
  phase=REVISIONED;return true;
 }
 bool RetryPrepare(unsigned long e) const{return phase==QUIESCING&&e==epoch;}
 bool RetryCommit(unsigned long e) const{return phase==COMMITTING&&e==epoch;}
};
}
#endif
