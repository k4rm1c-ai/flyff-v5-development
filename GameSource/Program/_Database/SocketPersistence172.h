#ifndef V5_SOCKET_PERSISTENCE_172_H
#define V5_SOCKET_PERSISTENCE_172_H
#include "SaveJournal.h"
#include "Query.h"
#include <string>

namespace SocketPersistence129 {
// One lock covers the legacy S8 row and its socket side rows. All writers use
// the same resource inside their SQL transaction, before either row is changed.
static const char* const kSnapshotLock = "FlyffV5SocketSnapshotV2";
inline BOOL AcquireLock(CQuery& query, const char* owner)
{
#ifdef __PIERCING_SM_TIME
    char sql[384];
    sprintf_s(sql, sizeof(sql),
        "SET NOCOUNT ON; DECLARE @lockResult int; EXEC @lockResult = sys.sp_getapplock "
        "@Resource=N'%s', @LockMode='Exclusive', @LockOwner='%s', @LockTimeout=30000; "
        "SELECT @lockResult AS lock_result", kSnapshotLock, owner);
    if (!query.Exec(sql) || !query.Fetch()) return FALSE;
    const int result = query.GetInt("lock_result");
    return query.DrainResults() && result >= 0;
#else
    return TRUE;
#endif
}
class JoinSnapshotLock
{
    CQuery m_query;
    BOOL m_held;
public:
    JoinSnapshotLock() : m_held(FALSE)
    {
#ifdef __PIERCING_SM_TIME
        if (m_query.Connect(3, DSN_NAME_CHARACTER01, DB_ADMIN_ID_CHARACTER01, DB_ADMIN_PASS_CHARACTER01))
            m_held = AcquireLock(m_query, "Session");
#else
        m_held = TRUE;
#endif
    }
    ~JoinSnapshotLock()
    {
#ifdef __PIERCING_SM_TIME
        if (m_held)
        {
            char sql[192];
            sprintf_s(sql, sizeof(sql),
                "EXEC sys.sp_releaseapplock @Resource=N'%s', @LockOwner='Session'", kSnapshotLock);
            m_query.Exec(sql);
        }
#endif
    }
    BOOL IsHeld() const { return m_held; }
private:
    JoinSnapshotLock(const JoinSnapshotLock&);
    JoinSnapshotLock& operator=(const JoinSnapshotLock&);
};
inline BOOL Append(PLAYER_SAVE_JOB& job,CItemContainer<CItemElem>& items,
                   DWORD owner,BYTE kind,BYTE bankSlot)
{
#ifdef __PIERCING_SM_TIME
    if(!owner || kind>1 || bankSlot>2) return FALSE;
    char sql[256];
    sprintf_s(sql,sizeof(sql),"DELETE FROM dbo.ITEM_SOCKET_V2_TBL WHERE owner_player_id=%u AND container_kind=%u AND bank_slot=%u",
        owner,(unsigned)kind,(unsigned)bankSlot);
    job.statements.push_back(sql);
    const char* prefix="INSERT INTO dbo.ITEM_SOCKET_V2_TBL (owner_player_id,container_kind,bank_slot,item_slot,item_id,item_serial,socket_count,card0,card1,card2,card3,card4,card5,card6,card7,schema_version) VALUES ";
    std::string batch;
    int nBatch=0;
    for(int slot=0;slot<(int)items.m_dwItemMax;++slot)
    {
        CItemElem& item=items.m_apItem[slot];
        if(item.IsEmpty()) continue;
        const int count=item.m_piercingInfo.nPiercedSize;
        if(count<0 || count>MAX_PIERCING) return FALSE;
        if(!count) continue;
        for(int c=0;c<count;++c) if(item.m_piercingInfo.adwItemId[c]>65535) return FALSE;
        char row[256];
        sprintf_s(row,sizeof(row),"%s(%u,%u,%u,%d,%u,%u,%d,%u,%u,%u,%u,%u,%u,%u,%u,2)",
            nBatch ? "," : "",owner,(unsigned)kind,(unsigned)bankSlot,slot,
            item.m_dwItemId,item.m_dwSerialNumber,count,
            count>0 ? item.m_piercingInfo.adwItemId[0] : 0,count>1 ? item.m_piercingInfo.adwItemId[1] : 0,
            count>2 ? item.m_piercingInfo.adwItemId[2] : 0,count>3 ? item.m_piercingInfo.adwItemId[3] : 0,
            count>4 ? item.m_piercingInfo.adwItemId[4] : 0,count>5 ? item.m_piercingInfo.adwItemId[5] : 0,
            count>6 ? item.m_piercingInfo.adwItemId[6] : 0,count>7 ? item.m_piercingInfo.adwItemId[7] : 0);
        if(!nBatch) batch=prefix;
        batch+=row;
        if(++nBatch==64)
        {
            if(batch.size()>SaveJournal::MAX_STATEMENT_BYTES) return FALSE;
            job.statements.push_back(batch);batch.clear();nBatch=0;
        }
    }
    if(nBatch)
    {
        if(batch.size()>SaveJournal::MAX_STATEMENT_BYTES) return FALSE;
        job.statements.push_back(batch);
    }
    return job.statements.size()<=SaveJournal::MAX_STATEMENTS;
#else
    return TRUE;
#endif
}

inline BOOL Load(CItemContainer<CItemElem>& items,DWORD owner,BYTE kind,BYTE bankSlot)
{
#ifdef __PIERCING_SM_TIME
    if(!owner || kind>1 || bankSlot>2) return FALSE;
    CQuery query;
    if(!query.Connect(3,DSN_NAME_CHARACTER01,DB_ADMIN_ID_CHARACTER01,DB_ADMIN_PASS_CHARACTER01)) return FALSE;
    char sql[256];
    sprintf_s(sql,sizeof(sql),"SELECT item_slot,item_id,item_serial,socket_count,card0,card1,card2,card3,card4,card5,card6,card7,schema_version FROM dbo.ITEM_SOCKET_V2_TBL WHERE owner_player_id=%u AND container_kind=%u AND bank_slot=%u",
        owner,(unsigned)kind,(unsigned)bankSlot);
    if(!query.Exec(sql)) return FALSE;
    while(query.Fetch())
    {
        const int slot=query.GetInt("item_slot"),count=query.GetInt("socket_count");
        const __int64 id=query.GetInt64("item_id"),serial=query.GetInt64("item_serial");
        if(query.GetInt("schema_version")!=2 || slot<0 || slot>=(int)items.m_dwItemMax ||
           count<1 || count>MAX_PIERCING || id<0 || id>0xffffffffLL ||
           serial<0 || serial>0xffffffffLL) return FALSE;
        CItemElem& item=items.m_apItem[slot];
        if(item.IsEmpty() || item.m_dwItemId!=(DWORD)id || item.m_dwSerialNumber!=(DWORD)serial) return FALSE;
        DWORD cards[8];
        for(int c=0;c<8;++c)
        {
            const int card=query.GetInt(5+c);
            if(card<0 || card>65535 || (c>=count && card!=0)) return FALSE;
            cards[c]=(DWORD)card;
        }
        item.m_piercingInfo.nPiercedSize=count;
        for(int c=0;c<8;++c) item.m_piercingInfo.adwItemId[c]=cards[c];
    }
    return query.FetchReachedEnd() && query.DrainResults();
#else
    return TRUE;
#endif
}
}
#endif
