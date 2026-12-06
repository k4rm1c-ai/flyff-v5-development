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
// Order-independent, exact paired identity. Bind both complete existing FVS2
// snapshots to one operation; ordinary saves only. The caller must separately
// verify two authenticated, distinct accounts and freeze their mutations.
inline bool EncodeTradePair(const BYTE tradeId[16],const PLAYER_SAVE_JOB& a,const PLAYER_SAVE_JOB& b,
                            const PLAYER_SAVE_JOB*& low,const PLAYER_SAVE_JOB*& high,
                            std::vector<uint8_t>& framed) {
    low=high=NULL;
    if(!tradeId || !UnifiedJournal176::Has(tradeId,16) ||
       !a.hasSaveFence || !b.hasSaveFence || a.fvs2Kind!=UnifiedJournal176::EXP_ORDINARY ||
       b.fvs2Kind!=UnifiedJournal176::EXP_ORDINARY || a.hasExpBoxTag || b.hasExpBoxTag ||
       !a.playerId || !b.playerId || a.playerId==b.playerId || a.serverId!=b.serverId ||
       !a.sessionId || !b.sessionId || a.sessionId==b.sessionId ||
       a.expectedRevision>=INT64_MAX || b.expectedRevision>=INT64_MAX ||
       !memcmp(a.saveId,b.saveId,16) || !memcmp(a.saveId,tradeId,16) || !memcmp(b.saveId,tradeId,16))
        return false;
    const PLAYER_SAVE_JOB* first=a.playerId<b.playerId?&a:&b;
    const PLAYER_SAVE_JOB* second=first==&a?&b:&a;
    std::vector<uint8_t> x,y;
    framed.clear();
    if(!EncodeJob(*first,x) || !EncodeJob(*second,y))return false;
    // Domain-separated, length-delimited canonical pair bytes.
    const char tag[]="FV5-TRADE-PAIR-V1";
    framed.insert(framed.end(),tag,tag+sizeof(tag)-1);
    framed.insert(framed.end(),tradeId,tradeId+16);
    UnifiedJournal176::Put32(framed,(uint32_t)x.size());
    framed.insert(framed.end(),x.begin(),x.end());
    UnifiedJournal176::Put32(framed,(uint32_t)y.size());
    framed.insert(framed.end(),y.begin(),y.end());
    low=first;high=second;return true;
}
inline bool TradePairSql(const BYTE tradeId[16],const PLAYER_SAVE_JOB& a,const PLAYER_SAVE_JOB& b,
                         const PLAYER_SAVE_JOB*& low,const PLAYER_SAVE_JOB*& high,
                         char* sql,size_t capacity) {
    std::vector<uint8_t> framed;
    if(!sql || capacity<512 || !EncodeTradePair(tradeId,a,b,low,high,framed))return false;
    unsigned char digest[32];
    if(!HashBytes(framed,digest))return false;
    char idHex[33],hashHex[65],lowId[33],highId[33];
    for(unsigned i=0;i<16;++i){
        sprintf_s(idHex+2*i,sizeof(idHex)-2*i,"%02x",tradeId[i]);
        sprintf_s(lowId+2*i,sizeof(lowId)-2*i,"%02x",low->saveId[i]);
        sprintf_s(highId+2*i,sizeof(highId)-2*i,"%02x",high->saveId[i]);
    }
    for(unsigned i=0;i<32;++i)sprintf_s(hashHex+2*i,sizeof(hashHex)-2*i,"%02x",digest[i]);
    const int n=sprintf_s(sql,capacity,
        "EXEC dbo.TRADE_SAVE_PAIR_BEGIN_V1 0x%s,0x%s,%u,%I64u,0x%s,%u,%I64u,0x%s",
        idHex,hashHex,low->playerId,(unsigned long long)low->expectedRevision,lowId,
        high->playerId,(unsigned long long)high->expectedRevision,highId);
    if(n<=0 || (size_t)n>=capacity)return false;
    return true;
}

enum ReceiptInspection { ReceiptUnknown=0, ReplayCandidate=1, CommittedCurrent=2,
                         ReceiptConflict=3, CommittedHistorical=4 };
inline bool InspectReceiptSql(const PLAYER_SAVE_JOB& job,char* text,size_t capacity) {
    std::vector<uint8_t> bytes;unsigned char hash[32];
    if(!text || capacity<2048 || job.expectedRevision>=INT64_MAX ||
       !EncodeJob(job,bytes) || !HashBytes(bytes,hash))return false;
    char id[33],digest[65];
    for(unsigned i=0;i<16;++i)sprintf_s(id+2*i,sizeof(id)-2*i,"%02x",job.saveId[i]);
    for(unsigned i=0;i<32;++i)sprintf_s(digest+2*i,sizeof(digest)-2*i,"%02x",hash[i]);
    const int n=sprintf_s(text,capacity,
        "SET NOCOUNT ON; DECLARE @owner int=%u,@rev bigint=%I64u,@before bigint=%I64u,@after bigint=%I64u; "
        "DECLARE @id binary(16)=0x%s,@hash binary(32)=0x%s; "
        "DECLARE @actual bigint,@exp bigint,@character bigint; "
        "SELECT @actual=revision,@exp=exp_value FROM dbo.EXP_BOX_STATE_V1 WHERE owner_player_id=@owner; "
        "SELECT @character=m_nExp1 FROM dbo.CHARACTER_TBL WHERE m_idPlayer=@owner; "
        "SELECT CASE WHEN @actual IS NULL OR @exp IS NULL OR @character IS NULL OR @exp<>@character THEN 3 "
        "WHEN EXISTS(SELECT 1 FROM dbo.SAVE_IDEMPOTENCY_V2 WHERE save_id=@id AND owner_player_id=@owner "
        "AND revision=@rev AND payload_sha256=@hash) THEN CASE WHEN @actual=@rev+1 AND @exp=@after THEN 2 "
        "WHEN @actual>@rev+1 THEN 4 ELSE 3 END "
        "WHEN EXISTS(SELECT 1 FROM dbo.SAVE_IDEMPOTENCY_V2 WHERE save_id=@id OR (owner_player_id=@owner AND revision=@rev)) THEN 3 "
        "WHEN @actual=@rev AND @exp=@before THEN 1 ELSE 3 END AS ReceiptInspection;",
        job.playerId,(unsigned long long)job.expectedRevision,(unsigned long long)job.expBefore,
        (unsigned long long)job.expAfter,id,digest);
    return n>0 && (size_t)n<capacity;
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
