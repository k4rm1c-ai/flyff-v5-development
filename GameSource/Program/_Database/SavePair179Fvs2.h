#ifndef V5_SAVE_PAIR_179_FVS2_H
#define V5_SAVE_PAIR_179_FVS2_H

#include "SaveJournal.h"
#include "UnifiedSaveJournal176.h"
#include <bcrypt.h>
#pragma comment(lib,"bcrypt.lib")

namespace SavePair179 {
// Same numeric outcomes as CDbManager::SAVE_RESULT. The initial identity
// guard alone can prove an exact FVS2 duplicate. Once it admits a new ID,
// a downstream duplicate is an unresolved conflict, not a full save receipt.
inline int DownstreamOutcome(int outcome,bool exactIdentityRequired) {
    if(outcome<1 || outcome>3)return 0;
    return exactIdentityRequired && outcome==2 ? 3 : outcome;
}
inline bool HoldStartupReplay(bool startupReplay,bool fenced,int outcome) {
    return startupReplay && fenced && outcome==3;
}

inline bool EncodeJob(const PLAYER_SAVE_JOB& job, std::vector<uint8_t>& bytes) {
    if (!job.hasSaveFence || !job.playerId || !job.serverId ||
        !UnifiedJournal176::Has(job.saveId,16) ||
        (job.fvs2Kind!=UnifiedJournal176::EXP_ORDINARY &&
         job.fvs2Kind!=UnifiedJournal176::EXP_DEATH &&
         job.fvs2Kind!=UnifiedJournal176::EXP_CLAIM &&
         job.fvs2Kind!=UnifiedJournal176::PK_DROP && job.fvs2Kind!=UnifiedJournal176::PK_CLAIM)) return false;
    UnifiedJournal176::Record record;
    record.kind=job.fvs2Kind;
    record.player=job.playerId; record.server=job.serverId;
    record.revision=job.expectedRevision;
    if(record.kind==UnifiedJournal176::EXP_ORDINARY) {
        if(job.hasExpBoxTag || !job.sessionId || UnifiedJournal176::Has(job.pkEventId,16) ||
           UnifiedJournal176::Has(job.pkClaimId,16))return false;
        record.expBefore=job.expBefore;record.expAfter=job.expAfter;record.session=job.sessionId;
    } else if(record.kind==UnifiedJournal176::EXP_DEATH || record.kind==UnifiedJournal176::EXP_CLAIM) {
        if(!job.hasExpBoxTag || !job.sessionId ||
           UnifiedJournal176::Has(job.pkEventId,16) || UnifiedJournal176::Has(job.pkClaimId,16))return false;
        const ExpBox125::Tag& tag=job.expBoxTag;
        if(!ExpBox125::Valid(tag) || tag.owner!=job.playerId ||
           tag.revision!=job.expectedRevision || tag.expBefore!=job.expBefore ||
           tag.expAfter!=job.expAfter ||
           (record.kind==UnifiedJournal176::EXP_DEATH && tag.kind!=ExpBox125::DEATH_LOSS) ||
           (record.kind==UnifiedJournal176::EXP_CLAIM && tag.kind!=ExpBox125::CLAIM))return false;
        record.expBefore=job.expBefore;record.expAfter=job.expAfter;record.session=job.sessionId;
        record.expEvent=tag.event;record.amount=tag.amount;
        record.world=tag.world;record.layer=tag.layer;
        record.x=tag.x;record.y=tag.y;record.z=tag.z;
        record.levelBefore=tag.levelBefore;record.levelAfter=tag.levelAfter;
        record.boundary=tag.boundary;record.loss=tag.loss;
    } else {
        if(!UnifiedJournal176::Has(job.pkEventId,16) ||
           (record.kind==UnifiedJournal176::PK_DROP && UnifiedJournal176::Has(job.pkClaimId,16)) ||
           (record.kind==UnifiedJournal176::PK_CLAIM && !UnifiedJournal176::Has(job.pkClaimId,16)))return false;
        record.expBefore=job.expBefore;record.expAfter=job.expAfter;
        if(job.hasExpBoxTag) {
            const ExpBox125::Tag& tag=job.expBoxTag;
            if(record.kind!=UnifiedJournal176::PK_DROP || !ExpBox125::Valid(tag) ||
               tag.kind!=ExpBox125::DEATH_LOSS || tag.owner!=job.playerId ||
               tag.revision!=job.expectedRevision || tag.expBefore!=job.expBefore ||
               tag.expAfter!=job.expAfter || !job.sessionId)return false;
            record.session=job.sessionId;record.expEvent=tag.event;record.amount=tag.amount;
            record.world=tag.world;record.layer=tag.layer;
            record.x=tag.x;record.y=tag.y;record.z=tag.z;
            record.levelBefore=tag.levelBefore;record.levelAfter=tag.levelAfter;
            record.boundary=tag.boundary;record.loss=tag.loss;
        } else {
            if((record.kind==UnifiedJournal176::PK_DROP && job.expAfter<job.expBefore) ||
               (record.kind==UnifiedJournal176::PK_CLAIM && job.expBefore!=job.expAfter))
                return false;
            record.session=job.sessionId;
        }
        memcpy(record.eventId,job.pkEventId,16);
        memcpy(record.claimId,job.pkClaimId,16);
    }
    memcpy(record.saveId,job.saveId,16);
    record.statements=job.statements; record.log=job.expLog;
    return UnifiedJournal176::Encode(record,bytes);
}
inline bool EncodeOrdinary(const PLAYER_SAVE_JOB& job, std::vector<uint8_t>& bytes) {
    return job.fvs2Kind==UnifiedJournal176::EXP_ORDINARY && EncodeJob(job,bytes);
}
inline bool HashBytes(const std::vector<uint8_t>& bytes,unsigned char hash[32]) {
    if(bytes.empty() || bytes.size()>0xffffffffu || !hash) return false;
    BCRYPT_ALG_HANDLE algorithm=NULL;
    if(!BCRYPT_SUCCESS(BCryptOpenAlgorithmProvider(&algorithm,BCRYPT_SHA256_ALGORITHM,NULL,0))) return false;
    const NTSTATUS status=BCryptHash(algorithm,NULL,0,
        const_cast<PUCHAR>(&bytes[0]),static_cast<ULONG>(bytes.size()),hash,32);
    BCryptCloseAlgorithmProvider(algorithm,0);
    return BCRYPT_SUCCESS(status);
}
inline bool BeginSql(const PLAYER_SAVE_JOB& job,char* text,size_t capacity) {
    std::vector<uint8_t> bytes;unsigned char hash[32];
    if(!text || capacity<256 || !EncodeJob(job,bytes) || !HashBytes(bytes,hash)) return false;
    char idHex[33],hashHex[65];
    for(unsigned i=0;i<16;++i) sprintf_s(idHex+2*i,sizeof(idHex)-2*i,"%02x",job.saveId[i]);
    for(unsigned i=0;i<32;++i) sprintf_s(hashHex+2*i,sizeof(hashHex)-2*i,"%02x",hash[i]);
    const int n=sprintf_s(text,capacity,"EXEC dbo.SAVE_ID_BEGIN_V2 0x%s,%u,%I64u,0x%s",
        idHex,job.playerId,(unsigned long long)job.expectedRevision,hashHex);
    return n>0 && static_cast<size_t>(n)<capacity;
}
}
#endif
