#ifndef V5_SAVE_PAIR_179_FVS2_H
#define V5_SAVE_PAIR_179_FVS2_H

#include "SaveJournal.h"
#include "UnifiedSaveJournal176.h"
#include <bcrypt.h>
#pragma comment(lib,"bcrypt.lib")

namespace SavePair179 {
// Narrow ordinary-save mapping only. Tagged death/claim and PK kinds require
// the paired worker and SQL replay design before they can use this writer.
inline bool EncodeOrdinary(const PLAYER_SAVE_JOB& job, std::vector<uint8_t>& bytes) {
    if (!job.hasSaveFence || job.hasExpBoxTag || !job.playerId || !job.serverId ||
        !job.sessionId || !UnifiedJournal176::Has(job.saveId,16)) return false;
    UnifiedJournal176::Record record;
    record.kind=UnifiedJournal176::EXP_ORDINARY;
    record.player=job.playerId; record.server=job.serverId;
    record.revision=job.expectedRevision;
    record.expBefore=job.expBefore; record.expAfter=job.expAfter;
    record.session=job.sessionId;
    memcpy(record.saveId,job.saveId,16);
    record.statements=job.statements; record.log=job.expLog;
    return UnifiedJournal176::Encode(record,bytes);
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
    if(!text || capacity<256 || !EncodeOrdinary(job,bytes) || !HashBytes(bytes,hash)) return false;
    char idHex[33],hashHex[65];
    for(unsigned i=0;i<16;++i) sprintf_s(idHex+2*i,sizeof(idHex)-2*i,"%02x",job.saveId[i]);
    for(unsigned i=0;i<32;++i) sprintf_s(hashHex+2*i,sizeof(hashHex)-2*i,"%02x",hash[i]);
    const int n=sprintf_s(text,capacity,"EXEC dbo.SAVE_ID_BEGIN_V2 0x%s,%u,%I64u,0x%s",
        idHex,job.playerId,(unsigned long long)job.expectedRevision,hashHex);
    return n>0 && static_cast<size_t>(n)<capacity;
}
}
#endif
