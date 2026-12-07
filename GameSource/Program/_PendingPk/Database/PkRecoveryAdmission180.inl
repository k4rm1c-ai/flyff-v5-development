// Owner-scoped replay of committed, still-active ground rows. No inventory
// grant occurs on this path; it only reconstructs the World object.
void CDPDatabaseSrvr::OnPkGroundRecover180(CAr& ar,DPID dpid,DPID dpidCache,
    DPID dpidUser,LPBYTE,u_long)
{
    DWORD owner=0;BYTE cursor[16]={0};ar>>owner;ar.Read(cursor,16);
    std::vector<PkGroundRecoveryDb180::Row> rows;
    BOOL complete=FALSE;
    CMclAutoLock deliveryLock(g_DbManager.m_csSaveDelivery);
    if(!ar.IsOverrun()&&ar.GetRemaining()==0&&owner&&
       PKDeathDropLedger156Ready()&&
       g_DbManager.m_saveDelivery.HasLivePkRoute(owner,{dpid,dpidCache,dpidUser})) {
        CMclAutoLock cacheLock(g_DbManager.m_AddRemoveLock);
        CMover* cached=FindPkOwner179(owner);
        if(cached&&!g_DbManager.m_retiredPlayerIds.count(owner)) {
            std::ostringstream sql;sql.imbue(std::locale::classic());
            sql<<"SELECT TOP (8) CONVERT(varchar(36),event_id) AS event_id,"
               <<"owner_player_id,owner_revision_before AS source_revision,"
               <<"item_id,item_serial,payload_version,DATALENGTH(item_payload) AS payload_len,"
               <<"CONVERT(varchar(64),payload_sha256,2) AS payload_hash,";
            for(int i=0;i<6;++i)
                sql<<"ISNULL(SUBSTRING(CONVERT(varchar(max),item_payload,2),"
                   <<(i*6000+1)<<",6000),'') AS payload"<<i<<",";
            sql<<"socket_count,card0,card1,card2,card3,card4,card5,card6,card7,card8,card9,"
               <<"world_id,world_layer,pos_x,pos_y,pos_z,0 AS rights_kind,"
               <<"DATEDIFF_BIG(MILLISECOND,CONVERT(datetime2(3),'19700101',112),"
               <<"DATEADD(MINUTE,-5,expires_utc)) AS created_ms,"
               <<"DATEDIFF_BIG(MILLISECOND,CONVERT(datetime2(3),'19700101',112),"
               <<"expires_utc) AS expires_ms FROM dbo.PK_GROUND_FVS2_V1 "
               <<"WHERE owner_player_id="<<owner
               <<" AND state=1 AND expires_utc>SYSUTCDATETIME()";
            if(PkGroundWire161::HasId(cursor,16)) {
                char text[37];
                if(!PkFvs2StageSql179::Guid(cursor,text))return;
                sql<<" AND event_id>'"<<text<<"'";
            }
            sql<<" ORDER BY event_id";
            CQuery query;
            if(query.Connect(3,DSN_NAME_CHARACTER01,DB_ADMIN_ID_CHARACTER01,
                             DB_ADMIN_PASS_CHARACTER01)&&
               query.Exec(sql.str().c_str())) {
                BOOL valid=TRUE;size_t bytes=8;
                while(query.Fetch()) {
                    if(rows.size()>=PkGroundRecoveryDb180::MAX_ROWS) {
                        valid=FALSE;break;
                    }
                    PkGroundRecoveryDb180::Row row={0};
                    if(!PkGroundRecoveryDb180::Read(query,row)||row.ownerId!=owner) {
                        valid=FALSE;break;
                    }
                    bytes+=PkGroundRecoveryDb180::WireSize(row);
                    if(bytes>PkGroundRecoveryDb180::MAX_PACKET-64) {
                        valid=FALSE;break;
                    }
                    rows.push_back(row);
                }
                if(!query.FetchReachedEnd())valid=FALSE;
                if(!query.DrainResults())valid=FALSE;
                complete=valid;
            }
        }
    }
    BEFORESENDDUAL(reply,PACKETTYPE_PK_GROUND_RECOVER_RESULT_V1,dpidCache,dpidUser);
    reply<<owner;
    const DWORD status=complete?1:5,count=complete?(DWORD)rows.size():0;
    reply<<status<<count;
    if(complete)for(size_t i=0;i<rows.size();++i)
        PkGroundRecoveryDb180::Write(reply,rows[i]);
    SEND(reply,this,dpid);
}
