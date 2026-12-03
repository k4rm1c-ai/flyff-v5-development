#ifndef V5_PK_REVISION_CUTOVER_158_H
#define V5_PK_REVISION_CUTOVER_158_H
namespace PkRevisionCutover158 {
struct Gate {
 bool dbImmutableWorkerReady;
 bool legacyJournalDrained;
 bool noLegacyInFlight;
 bool joinRevisionKnown;
 bool pairedProtocol;
 Gate():dbImmutableWorkerReady(false),legacyJournalDrained(false),noLegacyInFlight(false),joinRevisionKnown(false),pairedProtocol(false){}
 bool CanActivate() const {
  return dbImmutableWorkerReady && legacyJournalDrained && noLegacyInFlight && joinRevisionKnown && pairedProtocol;
 }
};
}
#endif
