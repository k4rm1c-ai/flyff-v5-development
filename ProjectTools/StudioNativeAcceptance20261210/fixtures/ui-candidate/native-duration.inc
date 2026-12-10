class CWndDurationCancelConfirmV1 : public CWndMessageBox
{
    DWORD m_owner,m_object,m_time,m_opened;
    int m_slot;
    CString m_message;
    DWORD m_item;
public:
    CWndDurationCancelConfirmV1(int slot,DWORD item,LPCTSTR name):
        m_owner(g_pPlayer->m_idPlayer),m_object(g_pPlayer->GetId()),
        m_time(g_pPlayer->m_dwSMTime[slot]),m_opened(GetTickCount()),m_slot(slot),m_item(item)
    {
        m_message.Format("Remove %s now? The remaining duration will be lost.",name);
    }
    virtual BOOL Initialize(CWndBase* parent=NULL,DWORD=0)
    {
        if(!CWndMessageBox::Initialize(m_message,parent,MB_YESNO))return FALSE;
        SetTitle("Remove effect duration");
        CWndBase* yes=GetDlgItem(IDYES);CWndBase* no=GetDlgItem(IDNO);
        if(yes){yes->SetTitle("Yes");yes->SetDefault(FALSE);}
        if(no){no->SetTitle("No");no->SetDefault(TRUE);no->SetFocus();}
        return TRUE;
    }
    virtual BOOL OnChildNotify(UINT message,UINT id,LRESULT* result)
    {
        if(id==IDYES||id==IDNO){
            if(message!=WNM_CLICKED)return TRUE;
            const DWORD elapsed=GetTickCount()-m_opened;
            const bool valid=id==IDYES&&m_time&&elapsed<=30000&&IsValidObj(g_pPlayer)&&
                g_pPlayer->m_idPlayer==m_owner&&g_pPlayer->GetId()==m_object&&
                g_DPlay.m_fConn&&g_pPlayer->m_dwSMTime[m_slot]&&
                g_pPlayer->m_dwSMTime[m_slot]<=m_time&&
                m_time-g_pPlayer->m_dwSMTime[m_slot]<=elapsed/1000+3;
            if(valid&&DurationCancelV1::Cancellable(m_slot)&&g_AddSMMode.dwSMItemID[m_slot]==m_item){
                CString command;command.Format("/cancelduration %d %u %u",m_slot,m_item,g_pPlayer->m_dwSMTime[m_slot]);
                g_DPlay.SendChat(command);
            }
            else if(id==IDYES)g_WndMng.PutString("Duration changed. Please select the effect again.");
            m_time=0;Destroy();return TRUE;
        }
        return CWndMessageBox::OnChildNotify(message,id,result);
    }
};
