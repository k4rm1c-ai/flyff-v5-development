#include "stdafx.h"
#include "defineText.h"
#include "AppDefine.h"
#include "WndQuest.h"
#include "QuestNpcNavigationV1.h"
#include "QuestDiaryChromeV1.h"
#include <set>
#include <map>
#include <vector>

#include "dpclient.h"
extern	CDPClient	g_DPlay;

#ifdef _DEBUG
#define new DEBUG_NEW
#undef THIS_FILE
static char THIS_FILE[] = __FILE__;
#endif




BOOL CWndRemoveQuest::Initialize( CWndBase* pWndParent, DWORD dwWndId )
{
	CRect rect = m_pWndRoot->MakeCenterRect( 250, 130 );
	Create( "", MB_OKCANCEL, rect, APP_MESSAGEBOX );//dwWndId );

	m_wndText.SetString( prj.GetText(TID_GAME_QUEST_DELCONFIRM) );
	m_wndText.ResetString();
	if( g_WndMng.m_pWndWorld && g_WndMng.m_pWndWorld->GetMouseMode() == 1 )	// FPS모드일때
	{
		g_WndMng.m_pWndWorld->SetMouseMode( 0 );
	}
	return CWndMessageBox::Initialize( pWndParent, dwWndId );
}
BOOL CWndRemoveQuest::OnChildNotify( UINT message, UINT nID, LRESULT* pLResult )
{
	if( message == WNM_CLICKED  )
	{
		switch(nID)
		{
			case IDCANCEL:   
				Destroy(); 
				break;
			case IDOK:       
			{
				LPQUEST lpQuest = g_pPlayer->FindQuest( m_nRemoveQuestId );
#ifdef __V050322_CACHEQUEST
				if( lpQuest )
					g_DPlay.SendRemoveQuest( m_nRemoveQuestId );
#else // __V050322_CACHEQUEST
//{{AFX
				if( lpQuest )
					g_DPlay.SendQuestCancel( m_nRemoveQuestId );
//}}AFX
#endif // __V050322_CACHEQUEST
				Destroy(); 
			}
			break;
		}
	}
	return CWndNeuz::OnChildNotify( message, nID, pLResult );
}


CWndQuest::CWndQuest() 
{ 
	m_idSelQuest = -1;
}     
CWndQuest::~CWndQuest() 
{ 
} 
BOOL CWndQuest::OnEraseBkgnd(C2DRender* p2DRender)
{
    CWndNeuz::OnEraseBkgnd(p2DRender);
#ifdef __V050322_CACHEQUEST
    using namespace QuestDiaryChromeV1;
    CD3DFont* oldFont=p2DRender->GetFont();
    if(m_Theme.m_pFontText)p2DRender->SetFont(m_Theme.m_pFontText);
    if(!p2DRender->GetFont()){p2DRender->SetFont(oldFont);return TRUE;}
    for(UINT id:{WIDC_TREECTRL1,WIDC_TEXT1,WIDC_TEXT2,WIDC_TEXT3})
    {
        CWndBase* pane=GetDlgItem(id);
        if(pane){CRect rc=pane->GetWindowRect(TRUE);rc.right-=15;Panel(p2DRender,rc);}
    }
    CString count;
    if(g_pPlayer)count.Format("%d / %d",(int)g_pPlayer->m_nQuestSize,(int)MAX_QUEST);
    Header(p2DRender,CRect(14,10,309,30),"Quest List",0,count);
    Header(p2DRender,CRect(329,10,603,30),"Quest Details",1);
    Header(p2DRender,CRect(329,221,603,241),"Job & Objectives",2);
    Header(p2DRender,CRect(14,290,309,310),"Quest Memo",0);
    p2DRender->SetFont(oldFont);
#endif
    return TRUE;
}

void CWndQuest::OnDraw( C2DRender* p2DRender )
{
#ifdef __V050322_CACHEQUEST
    const DWORD now=GetTickCount();
    if(DWORD(now-m_dwGuideRefresh)>=500)
    {m_dwGuideRefresh=now;RefreshGuideAvailability();}
#endif 
	//CWndText* pText4 = (CWndText*)GetDlgItem( WIDC_TEXT4 );
	//CRect rect = pText4->GetWindowRect( TRUE );
	//p2DRender->RenderTexture( rect.TopLeft(), &m_texChar, 255, 0.3, 0.3 );
} 
#ifdef __V050322_CACHEQUEST
extern int __IsBeginQuestCondition(CMover*,int);

// Catalog-only leaves are sourced from real loaded NPC start bindings.
// No new quest state is created and no acceptance packet is sent.
static bool IsQuestGuideLeaf(LPTREEELEM elem)
{
    if(!elem||elem->m_ptrArray.GetSize()!=0||!elem->m_dwData||elem->m_dwData>=0xffffu)return false;
    QuestProp* prop=prj.m_aPropQuest.GetAt(elem->m_dwData);
    return prop&&prop->m_wId==elem->m_dwData;
}
static DWORD QuestGuideColor(CMover* player,int id,DWORD normal)
{
    if(player->IsCompleteQuest(id))return 0xffc0c0c0;
    if(player->GetQuest(id))return normal;
    return __IsBeginQuestCondition(player,id)?normal:0xff909090;
}
static void RefreshQuestGuideTree(CWndTreeCtrl* tree,LPTREEELEM parent,bool& selectionChanged)
{
    int pos=0;
    while(LPTREEELEM elem=tree->GetNextElem(parent,pos))
    {
        if(elem->m_ptrArray.GetSize())RefreshQuestGuideTree(tree,elem,selectionChanged);
        else if(IsQuestGuideLeaf(elem))
        {
            const DWORD color=QuestGuideColor(g_pPlayer,elem->m_dwData,tree->m_nFontColor);
            if(elem->m_dwColor!=color)
            {
                elem->m_dwColor=color;
                if(tree->GetCurSel()==elem)selectionChanged=true;
            }
        }
    }
}
void CWndQuest::RefreshGuideAvailability()
{
    if(!g_pPlayer)return;
    CWndTreeCtrl* tree=(CWndTreeCtrl*)GetDlgItem(WIDC_TREECTRL1);
    if(!tree)return;
    bool changed=false;
    RefreshQuestGuideTree(tree,tree->GetRootElem(),changed);
    if(changed)UpdateText();
}
void CWndQuest::SerializeRegInfo( CAr& ar, DWORD& dwVersion )
{
	CWndNeuz::SerializeRegInfo( ar, dwVersion );
	if( ar.IsLoading() )
	{
		if( dwVersion == 0 )
		{
		}
		else
		{
			int nNum;
			WORD nQuest;
			ar >> m_idSelQuest;
			ar >> nNum;
			int i = 0;
for( i = 0; i < nNum; i++ )
			{
				ar >> nQuest;
				m_aOpenTree.Add( nQuest );
			}
			TreeOpen();
			UpdateText();
		}
	}
	else
	{
		dwVersion = 1;
		ar << m_idSelQuest;
		ar << m_aOpenTree.GetSize();
		int i = 0;
for( i = 0; i < m_aOpenTree.GetSize(); i++ )
			ar << m_aOpenTree.GetAt( i );
	}
}
void CWndQuest::TreeOpen() 
{
	CWndTreeCtrl* pTreeCtrl = (CWndTreeCtrl*)GetDlgItem( WIDC_TREECTRL1 );
	LPTREEELEM lpRoot = pTreeCtrl->GetRootElem();
	int nPos = 0;
	LPTREEELEM lpElem = NULL;
	do {
		lpElem = pTreeCtrl->GetNextElem( lpRoot, nPos );
		if( lpElem )
		{
			int i = 0;
for( i = 0; i < m_aOpenTree.GetSize(); i++ )
			{
				if( m_aOpenTree.GetAt( i ) == lpElem->m_dwData )
				{
					lpElem->m_bOpen = TRUE;
					break;
				}
			}
		}
	} while( lpElem );
	pTreeCtrl->SetCurSel( m_idSelQuest );
}
void CWndQuest::Update( int nNewQuestId )
{
    CWndTreeCtrl* tree=(CWndTreeCtrl*)GetDlgItem(WIDC_TREECTRL1);
    if(!tree||!g_pPlayer)return;
    tree->DeleteAllItems();
    std::vector<int> ids;
    std::set<int> seen;
    auto append=[&](int id)
    {
        if(id>0&&id<0xffff&&prj.m_aPropQuest.GetAt(id)&&seen.insert(id).second)
            ids.push_back(id);
    };
    // Preserve original ordering: completed quests, then accepted quests.
    for(int i=0;g_pPlayer->m_aCompleteQuest&&i<g_pPlayer->m_nCompleteQuestSize;++i)
        append(g_pPlayer->m_aCompleteQuest[i]);
    for(int i=0;g_pPlayer->m_aQuest&&i<g_pPlayer->m_nQuestSize;++i)
        append(g_pPlayer->m_aQuest[i].m_wId);

    // Append the rest of the real quest catalog in stable numeric order.
    // Header-only definitions and blank/test titles are not playable entries.
    std::set<int> bound;
    POSITION pos=prj.m_mapCharacter.GetStartPosition();
    while(pos)
    {
        CString key;LPCHARACTER npc=NULL;
        prj.m_mapCharacter.GetNextAssoc(pos,key,(void*&)npc);
        if(!npc)continue;
        for(int i=0;i<npc->m_awSrcQuest.GetSize();++i)
            bound.insert(npc->m_awSrcQuest.GetAt(i));
    }
    for(int id:bound)
    {
        QuestProp* prop=prj.m_aPropQuest.GetAt(id);
        if(!prop||id<=0||id>=0xffff||prop->m_wId!=id||
           !prop->m_szTitle[0]||!prop->m_questState[0])continue;
        append(id);
    }
    std::map<int,LPTREEELEM> groups;
    for(int id:ids)
    {
        QuestProp* prop=prj.m_aPropQuest.GetAt(id);
        if(!prop)continue;
        const int head=prop->m_nHeadQuest;
        LPTREEELEM parent=NULL;
        QuestProp* heading=prj.m_aPropQuest.GetAt(head);
        if(head!=id&&heading&&heading->m_szTitle[0]&&!heading->m_questState[0])
        {
            auto it=groups.find(head);
            if(it==groups.end())
            {
                parent=tree->InsertItem(NULL,heading->m_szTitle,head);
                groups[head]=parent;
            }
            else parent=it->second;
        }
        LPQUEST active=g_pPlayer->GetQuest(id);
        QUEST completed;
        if(!active&&g_pPlayer->IsCompleteQuest(id))
        {g_pPlayer->MakeCompleteQuest(id,&completed);active=&completed;}
        CString label=prop->m_szTitle;
        if(active&&(g_Option.m_bOperator||g_pPlayer->IsAuthHigher(AUTH_GAMEMASTER)))
        {
            CString state;state.Format("(%d,%d)",active->m_nState,active->m_wId);
            label+=state;
        }
        LPTREEELEM entry=tree->InsertItem(parent,label,id);
        entry->m_dwColor=QuestGuideColor(g_pPlayer,id,tree->m_nFontColor);
        if(parent&&nNewQuestId==id)
        {
            parent->m_bOpen=TRUE;
            m_aOpenTree.Add(head);
        }
    }
    if(nNewQuestId!=-1)m_idSelQuest=nNewQuestId;
    TreeOpen();
    UpdateText();
    m_dwGuideRefresh=GetTickCount();
}

#else
//{{AFX
void CWndQuest::Update() 
{
	CWndListBox* pListBox = &m_listGeneral;//(CWndListBox*)GetDlgItem( WIDC_LIST1 );

	LPQUEST lpQuest = NULL;

	CString strGeneral;
	CString strRequest;
	CString strScenario;

	m_listGeneral.GetText( m_listGeneral.GetCurSel(), strGeneral );
	m_listRequest.GetText( m_listRequest.GetCurSel(), strGeneral );
	m_listScenario.GetText( m_listScenario.GetCurSel(), strGeneral );

	//int i = 0;
for( i = 0; i < 3; i ++ )
	{
		/*
		switch( i )
		{
		case 0: pListBox = &m_listGeneral; break;
		case 1: pListBox = &m_listRequest; break;
		case 2: pListBox = &m_listScenario; break;
		}
		*/
		m_listGeneral.m_dwColor = 0xff000000;
		m_listGeneral.ResetContent();
		m_listRequest.m_dwColor = 0xff000000;
		m_listRequest.ResetContent();
		m_listScenario.m_dwColor = 0xff000000;
		m_listScenario.ResetContent();

		QuestProp * pQuestProp;
		int nHeadQuest;
		CPtrArray* paQuestArray;
		
		CMapPtrToPtr map;
		int i = 0;
for( i = 0; i < g_pPlayer->m_nQuestSize; i++ )
		{
			lpQuest = &g_pPlayer->m_aQuest[ i ];
			if( lpQuest->m_wId != 0xffff && lpQuest->m_wId >= 1000 && lpQuest->m_wId < 2000 )
			{
				pQuestProp = prj.m_aPropQuest.GetAt( lpQuest->m_wId );
				if( map.Lookup( (void*)pQuestProp->m_nHeadQuest, (void*&)paQuestArray ) == FALSE )
				{
					paQuestArray = new CPtrArray;
					map.SetAt( (void*)pQuestProp->m_nHeadQuest, paQuestArray ); 
				}
				paQuestArray->Add( lpQuest );
			}
		}
		POSITION pos = map.GetStartPosition();
		CPtrArray aOrderQuest;
		while( pos )
		{
			map.GetNextAssoc( pos, (void*&)nHeadQuest, (void*&)paQuestArray );
			aOrderQuest.Add( paQuestArray );
		}
		for( i = aOrderQuest.GetSize() - 1; i >= 0; i-- )
		{
			paQuestArray = (CPtrArray*)aOrderQuest.GetAt( i );
			int j = 0;
	for( j = 0; j < paQuestArray->GetSize(); j++ )
			{
				lpQuest = (LPQUEST)paQuestArray->GetAt( j );
				QuestProp * pQuestProp = prj.m_aPropQuest.GetAt( lpQuest->m_wId );
				if( pQuestProp )
				{
					CString string, strState;
					if( g_Option.m_bOperator )
						strState.Format( "(%d)", lpQuest->m_nState );
					if( j == 0 )
						string.Format( "%s%s", pQuestProp->m_szTitle, strState);
					else
						string.Format( "   - %s%s", pQuestProp->m_szTitle, strState );

					int nIndex = m_listScenario.AddString( string );
					m_listScenario.SetItemData( nIndex, lpQuest->m_wId );
				}
			}
			delete paQuestArray;
		}

		//pText1->SetString( "" );
		for( i = 0; i < g_pPlayer->m_nQuestSize; i++ )
		{
			lpQuest = &g_pPlayer->m_aQuest[ i ];
			if( lpQuest->m_wId != 0xffff && lpQuest->m_wId != 0xff )
			{
				//int nQuestState = g_pPlayer->m_aQuest[ i ].m_nState;
				//QuestState* pQuestStep = &g_pPlayer->m_aQuest[ i ].m_wId )->m_questStep[ nQuestState ];
				QuestProp * pQuestProp = prj.m_aPropQuest.GetAt( lpQuest->m_wId );
				if( pQuestProp )
				{
					CString string;
					if( g_Option.m_bOperator )
						string.Format( "%s(%d)", pQuestProp->m_szTitle, lpQuest->m_nState );
					else
						string = pQuestProp->m_szTitle;

					if( lpQuest->m_wId < 1000 )
					{
						int nIndex = m_listGeneral.AddString( string );
						m_listGeneral.SetItemData( nIndex, lpQuest->m_wId );
					}
					else
					if( lpQuest->m_wId < 2000 )
					{
					}
					else
					{
						int nIndex = m_listRequest.AddString( string );
						m_listRequest.SetItemData( nIndex, lpQuest->m_wId );
					}
				}
			}
		}
	}
	int nSelGeneral  = m_listGeneral.FindString ( 0, strGeneral );
	int nSelRequest  = m_listRequest.FindString ( 0, strRequest );
	int nSelScenario = m_listScenario.FindString( 0, strScenario );

	if( nSelGeneral  != -1 ) m_listGeneral.SetCurSel( nSelGeneral );
	if( nSelRequest  != -1 ) m_listGeneral.SetCurSel( nSelRequest );
	if( nSelScenario != -1 ) m_listGeneral.SetCurSel( nSelScenario );

	UpdateText();
}
//}}AFX
#endif // __V050322_CACHEQUEST
CString CWndQuest::MakeQuestString( CString& string, BOOL bCond ) 
{
	CString strResult;
	if( bCond )
		strResult = "#s#cffa0a0a0" + string + "#ns#nc\n";
	else
		strResult = string + "\n";
	return strResult;
}
#ifdef __V050322_CACHEQUEST
static CString QuestGuideNpcNames(const QuestProp& quest,bool finish)
{
    std::set<std::string> names;
    POSITION pos=prj.m_mapCharacter.GetStartPosition();
    while(pos)
    {
        CString key;LPCHARACTER npc=NULL;
        prj.m_mapCharacter.GetNextAssoc(pos,key,(void*&)npc);
        if(!npc)continue;
        CWordArray& ids=finish?npc->m_awDstQuest:npc->m_awSrcQuest;
        for(int i=0;i<ids.GetSize();++i)
            if(ids.GetAt(i)==quest.m_wId)
            {
                CString name=npc->m_strName;
                if(name.IsEmpty())
                {name="NPC key: ";name+=key;}
                if(!name.IsEmpty())names.insert((LPCSTR)name);
                break;
            }
    }
    CString text;
    for(const auto& name:names)
    {
        if(!text.IsEmpty())text+=", ";
        text+=name.c_str();
    }
    if(text.IsEmpty()&&!finish&&quest.m_szNpcName[0])text=quest.m_szNpcName;
    if(text.IsEmpty())text=finish?"See quest instructions.":"Not listed in quest data.";
    return text;
}
struct QuestGuideLocationRow
{
    std::string label,name;
    const QuestNpcNavigationV1::Location* location;
};
static std::vector<QuestGuideLocationRow> QuestGuideLocationRows(const QuestProp& quest,bool finish)
{
    std::map<std::string,std::string> bindings;
    POSITION pos=prj.m_mapCharacter.GetStartPosition();
    while(pos)
    {
        CString key;LPCHARACTER npc=NULL;
        prj.m_mapCharacter.GetNextAssoc(pos,key,(void*&)npc);
        if(!npc)continue;
        CWordArray& ids=finish?npc->m_awDstQuest:npc->m_awSrcQuest;
        for(int i=0;i<ids.GetSize();++i)
            if(ids.GetAt(i)==quest.m_wId)
            {
                const std::string k=(LPCSTR)key;
                bindings[k]=npc->m_strName.IsEmpty()?std::string("NPC key: ")+k:
                    std::string((LPCSTR)npc->m_strName);break;
            }
    }
    std::vector<QuestGuideLocationRow> rows;
    const std::string prefix=finish?"Finish NPC: ":"Start NPC: ";
    for(const auto& binding:bindings)
    {
        const auto found=QuestNpcNavigationV1::Find(binding.first.c_str());
        if(found.empty())rows.push_back({prefix+binding.second+" (location not listed)",binding.second,nullptr});
        else for(size_t i=0;i<found.size();++i)
        {
            const auto* loc=found[i];
            std::string label=prefix+binding.second+" ("+loc->town+")";
            if(found.size()>1)
            {
                label+=" ["+std::to_string(i+1)+"/"+std::to_string(found.size())+"]";
            }
            rows.push_back({label,binding.second,loc});
        }
    }
    if(rows.empty())
    {
        const CString fallback=QuestGuideNpcNames(quest,finish);
        rows.push_back({prefix+std::string((LPCSTR)fallback),std::string((LPCSTR)fallback),nullptr});
    }
    return rows;
}
static const char* QuestGuideComparison(int value,bool strict)
{
    return value==0?"=":value==-1?(strict?"<":"<="):value==1?(strict?">":">="):"?";
}
static CString QuestGuideRequirements(const QuestProp& q,CMover* player)
{
    CString text,line;
    if(q.m_nBeginCondLevelMin)
    {
        line.Format("Level %u-%u (you: %d)\n",(unsigned)q.m_nBeginCondLevelMin,
            (unsigned)q.m_nBeginCondLevelMax,player->GetLevel());text+=line;
    }
    if(q.m_nBeginCondJobNum>0&&q.m_nBeginCondJobNum<=MAX_JOB)
    {
        text+="Job: ";
        for(int i=0;i<q.m_nBeginCondJobNum;++i)
        {
            if(i)text+=", ";
            const int job=q.m_nBeginCondJob[i];
            if(job>=0&&job<MAX_JOB)text+=prj.m_aJob[job].szName;
            else {line.Format("Job #%d",job);text+=line;}
        }
        text+="\n";
    }
    for(int i=0;i<6;++i)
    {
        const WORD id=q.m_anBeginCondPreviousQuest[i];
        if(id)
        {
            const char* label=q.m_nBeginCondPreviousQuestType==1?"Complete: ":
                q.m_nBeginCondPreviousQuestType==2?"Active: ":"Start or complete: ";
            text+=label;
            QuestProp* p=prj.m_aPropQuest.GetAt(id);
            if(p&&p->m_szTitle[0])text+=p->m_szTitle;
            else {line.Format("Quest #%u",(unsigned)id);text+=line;}
            text+="\n";
        }
        const WORD excluded=q.m_anBeginCondExclusiveQuest[i];
        if(excluded)
        {
            text+="Must not start/complete: ";
            QuestProp* p=prj.m_aPropQuest.GetAt(excluded);
            if(p&&p->m_szTitle[0])text+=p->m_szTitle;
            else {line.Format("Quest #%u",(unsigned)excluded);text+=line;}
            text+="\n";
        }
    }
    if(q.m_nBeginCondSex!=-1)
        text+=q.m_nBeginCondSex==SEX_MALE?"Male character required.\n":
              q.m_nBeginCondSex==SEX_FEMALE?"Female character required.\n":"Character sex requirement.\n";
    auto membership=[&](const char* label,int mode,int leader,int count,int comp)
    {
        if(!mode)return;
        if(mode==1){line.Format("No %s membership.\n",label);text+=line;return;}
        line.Format("%s required%s.\n",label,leader==1?" (leader)":leader==0?" (non-leader)":"");text+=line;
        if(count){line.Format("%s members %s %d\n",label,QuestGuideComparison(comp,false),count);text+=line;}
    };
    membership("Party",q.m_nBeginCondParty,q.m_nBeginCondPartyLeader,q.m_nBeginCondPartyNum,q.m_nBeginCondPartyNumComp);
    membership("Guild",q.m_nBeginCondGuild,q.m_nBeginCondGuildLeader,q.m_nBeginCondGuildNum,q.m_nBeginCondGuildNumComp);
    if(q.m_nBeginCondSkillIdx)
    {
        ItemProp* p=prj.GetSkillProp(q.m_nBeginCondSkillIdx);
        LPSKILL skill=player->GetSkill(q.m_nBeginCondSkillIdx);
        line.Format("Skill: %s Lv. %d (you: %u)\n",p?p->szName:"Unknown skill",q.m_nBeginCondSkillLvl,skill?(unsigned)skill->dwLevel:0u);text+=line;
    }
    if(q.m_nBeginCondKarmaPoint)
    {
        line.Format("Karma %s %d (you: %d)\n",QuestGuideComparison(q.m_nBeginCondKarmaComp,true),q.m_nBeginCondKarmaPoint,player->GetKarma());text+=line;
    }
    if(q.m_nBeginCondChaotic)text+=q.m_nBeginCondChaotic==1?"Chaotic status required.\n":"Non-chaotic status required.\n";
    if(q.m_nBeginCondDisguiseMoverIndex==-1)text+="Must not be disguised.\n";
    else if(q.m_nBeginCondDisguiseMoverIndex)
    {
        MoverProp* p=prj.GetMoverProp(q.m_nBeginCondDisguiseMoverIndex);
        line.Format("Disguise: %s\n",p?p->szName:"Required disguise");text+=line;
    }
#ifdef __V050524_QUEST
    if(q.m_paBeginCondItem&&q.m_nBeginCondItemNum>0&&q.m_nBeginCondItemNum<=MAX_QUESTCONDITEM)
    {
        for(int i=0;i<q.m_nBeginCondItemNum;++i)
        {
            const QuestPropItem& item=q.m_paBeginCondItem[i];
            if(!item.m_nItemIdx)continue;
            if(item.m_nType==0&&item.m_nJobOrItem!=-1&&item.m_nJobOrItem!=player->GetJob())continue;
            if(item.m_nType==1&&item.m_nJobOrItem!=-1&&!player->GetItemNum(item.m_nJobOrItem))continue;
            ItemProp* p=prj.GetItemProp(item.m_nItemIdx);
            line.Format("%s: %d/%d\n",p?p->szName:"Required item",player->GetItemNum(item.m_nItemIdx),item.m_nItemNum);text+=line;
            if(item.m_nSex!=-1&&item.m_nSex!=player->GetSex())
                text+="Item requirement has a character sex condition.\n";
        }
    }
#endif
    if(player->m_nQuestSize>=MAX_QUEST)text+="Quest diary full.\n";
    if(player->m_nCompleteQuestSize>=MAX_COMPLETE_QUEST||player->m_nCompleteQuestSize>=255)
        text+="Completed quest storage full.\n";
    if(text.IsEmpty())text="No additional start requirements.\n";
    return text;
}
static CString QuestGuideObjectives(const QuestProp& q,CMover* player)
{
    CString text,line;
    for(int i=0;i<2;++i)
    {
        if(!q.m_nEndCondKillNPCIdx[i])continue;
        MoverProp* p=prj.GetMoverProp(q.m_nEndCondKillNPCIdx[i]);
        line.Format("[ ] Defeat %d %s\n",q.m_nEndCondKillNPCNum[i],p?p->szName:"required monsters");text+=line;
    }
#ifdef __V050524_QUEST
    if(q.m_paEndCondItem&&q.m_nEndCondItemNum>0&&q.m_nEndCondItemNum<=MAX_QUESTCONDITEM)
        for(int i=0;i<q.m_nEndCondItemNum;++i)
        {
            const QuestPropItem& item=q.m_paEndCondItem[i];
            if(!item.m_nItemIdx||(item.m_nSex!=-1&&item.m_nSex!=player->GetSex()))continue;
            if(item.m_nType==0&&item.m_nJobOrItem!=-1&&item.m_nJobOrItem!=player->GetJob())continue;
            if(item.m_nType==1&&item.m_nJobOrItem!=-1&&!player->GetItemNum(item.m_nJobOrItem))continue;
            ItemProp* p=prj.GetItemProp(item.m_nItemIdx);
            line.Format("[ ] Collect %d %s\n",item.m_nItemNum,p?p->szName:"required items");text+=line;
        }
#endif
    if(q.m_dwEndCondPatrolWorld&&q.m_szPatrolZoneName[0])
    {text+="[ ] Visit: ";text+=q.m_szPatrolZoneName;text+="\n";}
    return text;
}
static CString QuestGuideNpcSummary(const QuestProp& q)
{
    CString text;bool hasLocation=false;
    for(bool finish:{false,true})
        for(const auto& row:QuestGuideLocationRows(q,finish))
        {
            if(row.location){text+="#cff245c9c> #u";hasLocation=true;}
            text+=row.label.c_str();
            if(row.location)text+="#nu#nc";
            text+="\n";
        }
    if(hasLocation)text+="\nClick a blue NPC to mark the Navigator.\n";
    return text;
}
#endif

void CWndQuest::UpdateText() 
{
#ifdef __V050322_CACHEQUEST
	QuestProp* pQuestProp; 
	CWndTreeCtrl* pTreeCtrl = (CWndTreeCtrl*)GetDlgItem( WIDC_TREECTRL1 );
	CWndButton* pWndRemove = (CWndButton*)GetDlgItem( WIDC_REMOVE );
	CWndText* pTextDesc   = (CWndText*)GetDlgItem( WIDC_TEXT1 );
	CWndText* pTextCond   = (CWndText*)GetDlgItem( WIDC_TEXT2 );
	CWndText* pTextReward  = (CWndText*)GetDlgItem( WIDC_TEXT3 );
    if(!g_pPlayer||!pTreeCtrl||!pWndRemove||!pTextDesc||!pTextCond||!pTextReward)return;
	LPQUEST lpQuest = NULL;
	LPTREEELEM lpTreeElem = pTreeCtrl->GetCurSel();
	int nQuest = -1;
	if( IsQuestGuideLeaf(lpTreeElem) )
	{
		nQuest = lpTreeElem->m_dwData ;
		lpQuest = g_pPlayer->FindQuest( nQuest );
	}
	BOOL bComplete = nQuest != -1 && g_pPlayer->IsCompleteQuest( nQuest ); 

	if( (lpQuest || bComplete) && prj.m_aPropQuest.GetAt(nQuest) ) 
	{
		pQuestProp = prj.m_aPropQuest.GetAt( nQuest );
		// Existing active/completed quest controls are retained.
		if( g_pPlayer->IsAuthHigher( AUTH_GAMEMASTER ) && g_Option.m_bOperator )
			pWndRemove->EnableWindow( TRUE );
		else
		if( bComplete || lpQuest->m_nState == QS_END )
		{
			pWndRemove->EnableWindow( FALSE );
		}
		else
		{
			if( pQuestProp->m_bNoRemove )
				pWndRemove->EnableWindow( FALSE );
			else
			{
#ifdef __V050322_CACHEQUEST
				pWndRemove->EnableWindow( TRUE );
#else
//{{AFX
				if( lpQuest->m_wId >= 1000 && pQuestProp->m_wId < 2000 ) // 시나리오는 못지운다.
					pWndRemove->EnableWindow( FALSE );
				else

					pWndRemove->EnableWindow( TRUE );
//}}AFX
#endif
			}
		}
		// 디스크립션만 출력
        CString details=bComplete?"#bCompleted.#nb\n":"#bActive.#nb\n";
        details+=QuestGuideNpcSummary(*pQuestProp);
		if( bComplete )
		{
			int i = 0;
for( i = QS_END; i >= 0; i-- )
			{
				QuestState* pQuestState = pQuestProp->m_questState[ i ];
				if( pQuestState )
				{
					details+="\n";details+=pQuestState->m_szDesc;
					break;
				}
			}
		}
		else
		{
			const int state=lpQuest->m_nState;
            QuestState* pQuestState=state>=0&&state<16?pQuestProp->m_questState[state]:NULL;
            if(pQuestState){details+="\n";details+=pQuestState->m_szDesc;}
		}
		//////////////////////////////////////////////////////////////////////////////////
		// 퀘스트 종료 조건 
		//////////////////////////////////////////////////////////////////////////////////
		pTextDesc->SetString(details,0xff000000);
		CString strTemp;
		CString strCond;
		CString strComplete;

        if(bComplete)
        {
            CString complete=GETTEXT(TID_QUEST_COMPLETED);
            complete+="\n\nStart requirements:\n";complete+=QuestGuideRequirements(*pQuestProp,g_pPlayer);
            pTextCond->SetString(complete,0xff404040);
        }
		else
		{
			int i = 0;
for( i = 0; i < 14; i++ )
			{
				if( pQuestProp->m_questState[ i ] == NULL )
					break;
			}
			if( lpQuest->m_nState == ( i - 1 ) || lpQuest->m_nState == 14 )
			{
				int nNum;
				if( pQuestProp->m_nEndCondLimitTime )
				{
					if( lpQuest->m_wTime )
					{
						strTemp.Format( GETTEXT( TID_QUEST_LIMIT_TIME ), lpQuest->m_wTime );
						strCond += strTemp + "\n";
					}
					else
					{
						strTemp.Format( GETTEXT( TID_QUEST_LIMIT_TIMEOUT ) );
						strCond += "#cffff0000" + strTemp + "#ns#nc\n";
					}
				}
				int i = 0;
for( i = 0 ; i < 2; i++ )
				{
					if( pQuestProp->m_nEndCondKillNPCIdx[ i ] )
					{
						MoverProp* pMoverProp = prj.GetMoverProp( pQuestProp->m_nEndCondKillNPCIdx[ i ] );
						nNum = lpQuest->m_nKillNPCNum[ i ];
						if( nNum > pQuestProp->m_nEndCondKillNPCNum[ i ] )
							nNum = pQuestProp->m_nEndCondKillNPCNum[ i ];
						strTemp.Format( GETTEXT( TID_QUEST_KILL_NPC ), pMoverProp->szName, lpQuest->m_nKillNPCNum[ i ], pQuestProp->m_nEndCondKillNPCNum[ i ] );

						if( nNum == pQuestProp->m_nEndCondKillNPCNum[ i ] )
							strCond += "#s#cffa0a0a0" + strTemp + "#ns#nc\n";
						else 
							strCond += strTemp + "\n";
					}
				}
				for( i = 0; i < pQuestProp->m_nEndCondItemNum; i++ )
				{
					QuestPropItem* pEndCondItem = &pQuestProp->m_paEndCondItem[ i ];
#ifdef __V050524_QUEST
					if( pEndCondItem->m_nSex == -1 || pEndCondItem->m_nSex == g_pPlayer->GetSex() )
#endif
					{
						if( pEndCondItem->m_nType == 0 )
						{
							if( pEndCondItem->m_nJobOrItem == -1 || pEndCondItem->m_nJobOrItem == g_pPlayer->GetJob() )
							{
#ifdef __V050524_QUEST
								if( pEndCondItem->m_nItemIdx )
								{
									ItemProp* pItemProp = prj.GetItemProp( pEndCondItem->m_nItemIdx );
									nNum = g_pPlayer->GetItemNum( pEndCondItem->m_nItemIdx );
									strTemp.Format( GETTEXT( TID_QUEST_ITEM ), pItemProp->szName, nNum, pEndCondItem->m_nItemNum );

									if( nNum >= pEndCondItem->m_nItemNum )
										strCond += "#s#cffa0a0a0" + strTemp + "#ns#nc\n";
									else 
										strCond += strTemp + "\n";
								}
#else
//{{AFX
								int j = 0;
	for( j = 0; j < 4; j++ )
								{
									if( pEndCondItem->m_anItemIdx[ j ] )
									{
										ItemProp* pItemProp = prj.GetItemProp( pEndCondItem->m_anItemIdx[ j ] );
										nNum = g_pPlayer->GetItemNum( pEndCondItem->m_anItemIdx[ j ] );
										strTemp.Format( GETTEXT( TID_QUEST_ITEM ), pItemProp->szName, nNum, pEndCondItem->m_anItemNum[ j ] );

										if( nNum >= pEndCondItem->m_anItemNum[ j ] )
											strCond += "#s#cffa0a0a0" + strTemp + "#ns#nc\n";
										else 
											strCond += strTemp + "\n";
									}
								}
//}}AFX
#endif
							}
						}
						else
						if( pEndCondItem->m_nType == 1 )
						{
							if( pEndCondItem->m_nJobOrItem == -1 || g_pPlayer->GetItemNum( pEndCondItem->m_nJobOrItem ) )
							{
#ifdef __V050524_QUEST
								if( pEndCondItem->m_nItemIdx )
								{
									ItemProp* pItemProp = prj.GetItemProp( pEndCondItem->m_nItemIdx );
									nNum = g_pPlayer->GetItemNum( pEndCondItem->m_nItemIdx );
									strTemp.Format( GETTEXT( TID_QUEST_ITEM ), pItemProp->szName, nNum, pEndCondItem->m_nItemNum );

									if( nNum >= pEndCondItem->m_nItemNum )
										strCond += "#s#cffa0a0a0" + strTemp + "#ns#nc\n";
									else 
										strCond += strTemp + "\n";
								}
#else
//{{AFX
								int j = 0;
	for( j = 0; j < 4; j++ )
								{
									if( pEndCondItem->m_anItemIdx[ j ] )
									{
										ItemProp* pItemProp = prj.GetItemProp( pEndCondItem->m_anItemIdx[ j ] );
										nNum = g_pPlayer->GetItemNum( pEndCondItem->m_anItemIdx[ j ] );
										strTemp.Format( GETTEXT( TID_QUEST_ITEM ), pItemProp->szName, nNum, pEndCondItem->m_anItemNum[ j ] );

										if( nNum >= pEndCondItem->m_anItemNum[ j ] )
											strCond += "#s#cffa0a0a0" + strTemp + "#ns#nc\n";
										else 
											strCond += strTemp + "\n";
									}
								}
//}}AFX
#endif
							}
						}
					}
				}
				if( pQuestProp->m_dwEndCondPatrolWorld )
				{
					strTemp.Format( GETTEXT( TID_QUEST_PATROL ), pQuestProp->m_szPatrolZoneName );
					if( lpQuest->m_bPatrol )
						strCond += "#s#cffa0a0a0" + strTemp + "#ns#nc\n";
					else
						strCond += strTemp + "\n";
				}
				if( pQuestProp->m_nEndCondDisguiseMoverIndex )
				{
					if( pQuestProp->m_nEndCondDisguiseMoverIndex == -1 )
					{
						strTemp.Format( GETTEXT( TID_QUEST_NODISQUISE ) );
						if( g_pPlayer->IsDisguise() == FALSE )
							strCond += "#s#cffa0a0a0" + strTemp + "#ns#nc\n";
						else
							strCond += strTemp + "\n";
					}
					else
					{
						MoverProp* pMoverProp = prj.GetMoverProp( pQuestProp->m_nEndCondDisguiseMoverIndex );
						strTemp.Format( GETTEXT( TID_QUEST_DISQUISE ), pMoverProp->szName );
						if( g_pPlayer->IsDisguise() )
							strCond += "#s#cffa0a0a0" + strTemp + "#ns#nc\n";
						else
							strCond += strTemp + "\n";
					}
				}
				if( pQuestProp->m_nEndCondSkillIdx ) 
				{
					ItemProp* pSkillProp = prj.GetSkillProp( pQuestProp->m_nEndCondSkillIdx );
					LPSKILL lpSkill = g_pPlayer->GetSkill( pQuestProp->m_nEndCondSkillIdx );
					if( g_pPlayer->CheckSkill( pQuestProp->m_nEndCondSkillIdx ) )
					{
						strTemp.Format( GETTEXT( TID_QUEST_SKILL_LVL ), pSkillProp->szName, lpSkill->dwLevel, pQuestProp->m_nEndCondSkillLvl );
						if( lpSkill->dwLevel >= pQuestProp->m_nEndCondSkillLvl )
							strCond += "#s#cffa0a0a0" + strTemp + "#ns#nc\n";
						else
							strCond += strTemp + "\n";
					}
					else
					{
						strTemp.Format( GETTEXT( TID_QUEST_SKILL_LVL ), pSkillProp->szName, 0, pQuestProp->m_nEndCondSkillLvl );
						strCond += strTemp + "\n";
					}
				}
				if( pQuestProp->m_nEndCondKarmaPoint ) 
				{
					if( pQuestProp->m_nEndCondKarmaComp == 0 )
					{
						strTemp.Format( GETTEXT( TID_QUEST_KARMA_POINT ), g_pPlayer->GetKarma(),"=",pQuestProp->m_nEndCondKarmaPoint );
						if( g_pPlayer->GetKarma() == pQuestProp->m_nEndCondKarmaPoint )
							strCond += "#s#cffa0a0a0" + strTemp + "#ns#nc\n";
						else
							strCond += strTemp + "\n";
					}
					else
					if( pQuestProp->m_nEndCondKarmaComp == -1 )
					{
						strTemp.Format( GETTEXT( TID_QUEST_KARMA_POINT ), g_pPlayer->GetKarma(),"<=",pQuestProp->m_nEndCondKarmaPoint );
						if( g_pPlayer->GetKarma() <= pQuestProp->m_nEndCondKarmaPoint )
							strCond += "#s#cffa0a0a0" + strTemp + "#ns#nc\n";
						else
							strCond += strTemp + "\n";
					}
					else
					if( pQuestProp->m_nEndCondKarmaComp == 1)
					{
						strTemp.Format( GETTEXT( TID_QUEST_KARMA_POINT ), g_pPlayer->GetKarma(),">=",pQuestProp->m_nEndCondKarmaPoint );
						if( g_pPlayer->GetKarma() >= pQuestProp->m_nEndCondKarmaPoint )
							strCond += "#s#cffa0a0a0" + strTemp + "#ns#nc\n";
						else
							strCond += strTemp + "\n";
					}
				}
				// 파티 체크 
				if( pQuestProp->m_nEndCondParty != 0 ) 
				{
					BOOL bLeader = FALSE;
					BOOL bParty  = g_Party.IsMember( g_pPlayer->m_idPlayer );
					int nSize = g_Party.GetSizeofMember();

					if( pQuestProp->m_nEndCondParty == 1 ) // 싱글이어야함 
					{
						strTemp.Format( GETTEXT( TID_QUEST_PARTY_SOLO ) );
						strCond += MakeQuestString( strTemp, !bParty );
					}
					else
					if( pQuestProp->m_nEndCondParty == 2 ) // 파티여야함
					{
						int nTextId = 0;
						BOOL bResult = FALSE;

						if( pQuestProp->m_nEndCondPartyNum == 0 ) 
						{
							if( pQuestProp->m_nEndCondPartyLeader == 0 ) // 파티 여부 (0 == 0 )
								nTextId = TID_QUEST_PARTY;
							else // 파티, 맴버 여부 (0 == 0 ) 
							if( pQuestProp->m_nEndCondPartyLeader == 1 )
								nTextId = TID_QUEST_PARTY_MEMBER;
							else // 파티, 리더 여부 (0 == 0 ) 
							if( pQuestProp->m_nEndCondPartyLeader == 2 )
								nTextId = TID_QUEST_PARTY_LEADER;

							strTemp.Format( GETTEXT( nTextId ) );

							if( pQuestProp->m_nEndCondPartyLeader == 0 ) // 파티 여부 
								bResult = TRUE;
							else // 파티, 맴버 여부 
							if( ( pQuestProp->m_nEndCondPartyLeader - 1 ) == bLeader )
								bResult = TRUE;
						}
						else
						{
							if( pQuestProp->m_nEndCondPartyLeader == 0 ) // 파티 여부 (0 == 0 )
								nTextId = TID_QUEST_PARTY_NUM;
							else // 파티, 맴버 여부 (0 == 0 ) 
							if( pQuestProp->m_nEndCondPartyLeader == 1 )
								nTextId = TID_QUEST_PARTY_MEMBER_NUM;
							else // 파티, 리더 여부 (0 == 0 ) 
							if( pQuestProp->m_nEndCondPartyLeader == 2 )
								nTextId = TID_QUEST_PARTY_LEADER_NUM;

							if( pQuestProp->m_nEndCondPartyNumComp == 0 ) 
							{
								strTemp.Format( GETTEXT( nTextId ), nSize,"=",pQuestProp->m_nEndCondPartyNum );
								if( nSize == pQuestProp->m_nEndCondPartyNum )
									bResult = TRUE;
							}
							else
							if( pQuestProp->m_nEndCondPartyNumComp == -1 )
							{
								strTemp.Format( GETTEXT( nTextId ), nSize,"<=",pQuestProp->m_nEndCondPartyNum );
								if( nSize <= pQuestProp->m_nEndCondPartyNum )
									bResult = TRUE;
							}
							else
							if( pQuestProp->m_nEndCondPartyNumComp == 1)
							{
								strTemp.Format( GETTEXT( nTextId ), nSize,">=",pQuestProp->m_nEndCondPartyNum );
								if( nSize >= pQuestProp->m_nEndCondPartyNum )
									bResult = TRUE;
							}
						}
						strCond += MakeQuestString( strTemp, bResult && bParty );
					}
				}
				// 길드 체크 
				if( pQuestProp->m_nEndCondGuild != 0 ) 
				{
					BOOL bLeader = FALSE;
					BOOL bGuild  = g_Party.IsMember( g_pPlayer->m_idPlayer );
					int nSize = g_Party.GetSizeofMember();



					if( pQuestProp->m_nEndCondGuild == 1 ) // 길드가 아니어야됨 
					{
						strTemp.Format( GETTEXT( TID_QUEST_GUILD_SOLO ) );
						strCond += MakeQuestString( strTemp, !bGuild );
					}
					else
					if( pQuestProp->m_nEndCondGuild == 2 ) // 길드여야됨 
					{
						int nTextId = 0;
						BOOL bResult = FALSE;

						if( pQuestProp->m_nEndCondGuildNum == 0 ) 
						{
							if( pQuestProp->m_nEndCondGuildLeader == 0 ) // 파티 여부 (0 == 0 )
								nTextId = TID_QUEST_GUILD;
							else // 파티, 맴버 여부 (0 == 0 ) 
							if( pQuestProp->m_nEndCondGuildLeader == 1 )
								nTextId = TID_QUEST_GUILD_MEMBER;
							else // 파티, 리더 여부 (0 == 0 ) 
							if( pQuestProp->m_nEndCondGuildLeader == 2 )
								nTextId = TID_QUEST_GUILD_LEADER;

							strTemp.Format( GETTEXT( nTextId ) );

							if( pQuestProp->m_nEndCondGuildLeader == 0 ) // 길드 여부 
								bResult = TRUE;
							else // 길드, 리더 여부 
							if( ( pQuestProp->m_nEndCondGuildLeader - 1 ) == bLeader )
								bResult = TRUE;
						}
						else
						{
							if( pQuestProp->m_nEndCondGuildLeader == 0 ) // 길드 여부 (0 == 0 )
								nTextId = TID_QUEST_GUILD_NUM;
							else // 길드, 맴버 여부 (0 == 0 ) 
							if( pQuestProp->m_nEndCondGuildLeader == 1 )
								nTextId = TID_QUEST_GUILD_MEMBER_NUM;
							else // 길드, 리더 여부 (0 == 0 ) 
							if( pQuestProp->m_nEndCondGuildLeader == 2 )
								nTextId = TID_QUEST_GUILD_LEADER_NUM;

							if( pQuestProp->m_nEndCondGuildNumComp == 0 ) 
							{
								strTemp.Format( GETTEXT( nTextId ), nSize,"=",pQuestProp->m_nEndCondGuildNum );
								if( nSize == pQuestProp->m_nEndCondGuildNum )
									bResult = TRUE;
							}
							else
							if( pQuestProp->m_nEndCondGuildNumComp == -1 )
							{
								strTemp.Format( GETTEXT( nTextId ), nSize,"<=",pQuestProp->m_nEndCondGuildNum );
								if( nSize <= pQuestProp->m_nEndCondGuildNum )
									bResult = TRUE;
							}
							else
							if( pQuestProp->m_nEndCondGuildNumComp == 1)
							{
								strTemp.Format( GETTEXT( nTextId ), nSize,">=",pQuestProp->m_nEndCondGuildNum );
								if( nSize >= pQuestProp->m_nEndCondGuildNum )
									bResult = TRUE;
							}
						}
						strCond += MakeQuestString( strTemp, bResult && bGuild );
					}
				}
				//////////////////////////////////////////////////////
				if( pQuestProp->m_nEndCondChaotic ) 
				{
					if( pQuestProp->m_nEndCondChaotic == 1 )
					{
						strTemp.Format( GETTEXT( TID_QUEST_CAOTIC1 ) );
						if( g_pPlayer->IsChaotic() )
							strCond += "#s#cffa0a0a0" + strTemp + "#ns#nc\n";
						else
							strCond += strTemp + "\n";
					}
					else
					if( pQuestProp->m_nEndCondChaotic == 2 )
					{
						strTemp.Format( GETTEXT( TID_QUEST_CAOTIC2 ) );
						if( g_pPlayer->IsChaotic() == FALSE )
							strCond += "#s#cffa0a0a0" + strTemp + "#ns#nc\n";
						else
							strCond += strTemp + "\n";
					}
				}
				if( pQuestProp->m_szEndCondDlgCharKey[ 0 ] )
				{
					LPCHARACTER lpCharacter = prj.GetCharacter( pQuestProp->m_szEndCondDlgCharKey );
					strTemp.Format( GETTEXT( TID_QUEST_DIALOG ), lpCharacter->m_strName );
					if( lpQuest->m_bDialog )
						strCond += "#s#cffa0a0a0" + strTemp + "#ns#nc\n";
					else
						strCond += strTemp + "\n";
				}
				if( pQuestProp->m_szEndCondCharacter[ 0 ] ) 
				{
					LPCHARACTER lpCharacter = prj.GetCharacter( pQuestProp->m_szEndCondCharacter );
					strTemp.Format( GETTEXT( TID_QUEST_DESTINATION ), lpCharacter->m_strName );
					strCond += strTemp + "\n";
				}
				else
				if( pQuestProp->m_lpszEndCondMultiCharacter ) 
				{
					int i = 0;
for( i = 0; i < 10; i++ )
					{
						CHAR* lpszChar = &pQuestProp->m_lpszEndCondMultiCharacter[ i * 64 ];
						if( lpszChar[ 0 ] )
						{
							LPCHARACTER lpCharacter = prj.GetCharacter( lpszChar );
							if( lpCharacter )
							{
								int j = 0;
	for( j = 0; j < lpCharacter->m_anDstQuestItem.GetSize(); j++ )
								{
									if( g_pPlayer->GetItemNum( lpCharacter->m_anDstQuestItem.GetAt( j ) ) )
									{
										strTemp.Format( GETTEXT( TID_QUEST_DESTINATION ), lpCharacter->m_strName );
										strCond += strTemp + "\n";
										i = 10;
										break;
									}
								}
							}
						}
					}
				}
			}
			if(!strCond.IsEmpty())strCond+="\n";
            if(!strCond.IsEmpty())strCond="#cff245c9c#bObjectives#nb#nc\n"+strCond;
            strCond+="#cff245c9c#bStart requirements#nb#nc\n";strCond+=QuestGuideRequirements(*pQuestProp,g_pPlayer);
            pTextCond->SetString(strCond,0xff404040);
		}

		//////////////////////////////////////////////////////////////////////////////////
		// 보상 아이템 목록
		//////////////////////////////////////////////////////////////////////////////////
		CString strReward;

		int i = 0;
for( i = 0; i < pQuestProp->m_nEndRewardItemNum; i++ )
		{
			QuestPropItem* pEndRewardItem = &pQuestProp->m_paEndRewardItem[ i ]; 
#ifdef __V050524_QUEST
			if( pEndRewardItem->m_nSex == -1 || pEndRewardItem->m_nSex == g_pPlayer->GetSex() )
#endif
			{
				if( pEndRewardItem->m_nType == 0 )
				{
					if( pEndRewardItem->m_nJobOrItem == -1 || pEndRewardItem->m_nJobOrItem == g_pPlayer->GetJob() )
					{
#ifdef __V050524_QUEST
						if( pEndRewardItem->m_nItemIdx )
						{
							ItemProp* pItemProp = prj.GetItemProp( pEndRewardItem->m_nItemIdx );
							if( pQuestProp->m_bEndRewardHide == FALSE || bComplete == TRUE )
								strTemp.Format( GETTEXT( TID_QUEST_ITEM1 ), pItemProp->szName, pEndRewardItem->m_nItemNum );
							else
								strTemp.Format( GETTEXT( TID_QUEST_ITEM2 ) );
							strReward += strTemp + "\n";
						}
#else
//{{AFX
						int j = 0;
	for( j = 0; j < 4; j++ )
						{
							if( pEndRewardItem->m_anItemIdx[ j ] )
							{
								ItemProp* pItemProp = prj.GetItemProp( pEndRewardItem->m_anItemIdx[ j ] );
								if( pQuestProp->m_bEndRewardHide == FALSE || bComplete == TRUE )
									strTemp.Format( GETTEXT( TID_QUEST_ITEM1 ), pItemProp->szName, pEndRewardItem->m_anItemNum[ j ] );
								else
									strTemp.Format( GETTEXT( TID_QUEST_ITEM2 ) );
								strReward += strTemp + "\n";
							}
						}
//}}AFX
#endif
					}
				}
				else
				if( pEndRewardItem->m_nType == 1 )
				{
					if( pEndRewardItem->m_nJobOrItem == -1 || g_pPlayer->GetItemNum( pEndRewardItem->m_nJobOrItem ) ) 
					{
#ifdef __V050524_QUEST
							if( pEndRewardItem->m_nItemIdx )
							{
								ItemProp* pItemProp = prj.GetItemProp( pEndRewardItem->m_nItemIdx );
								if( pQuestProp->m_bEndRewardHide == FALSE || bComplete == TRUE )
									strTemp.Format( GETTEXT( TID_QUEST_ITEM1 ), pItemProp->szName, pEndRewardItem->m_nItemNum );
								else
									strTemp.Format( GETTEXT( TID_QUEST_ITEM2 ) );
								strReward += strTemp + "\n";
							}
#else
//{{AFX
						int j = 0;
	for( j = 0; j < 4; j++ )
						{
							if( pEndRewardItem->m_anItemIdx[ j ] )
							{
								ItemProp* pItemProp = prj.GetItemProp( pEndRewardItem->m_anItemIdx[ j ] );
								if( pQuestProp->m_bEndRewardHide == FALSE || bComplete == TRUE )
									strTemp.Format( GETTEXT( TID_QUEST_ITEM1 ), pItemProp->szName, pEndRewardItem->m_anItemNum[ j ] );
								else
									strTemp.Format( GETTEXT( TID_QUEST_ITEM2 ) );
								strReward += strTemp + "\n";
							}
						}
//}}AFX
#endif
					}
				}
			}
		}
		if( pQuestProp->m_nEndRewardGoldMin )
		{
			if( pQuestProp->m_bEndRewardHide == FALSE || bComplete == TRUE )
			{
				if( ( pQuestProp->m_nEndRewardGoldMax - pQuestProp->m_nEndRewardGoldMin ) == 0 )
					strTemp.Format( GETTEXT( TID_QUEST_GOLD1 ), pQuestProp->m_nEndRewardGoldMin );
				else
					strTemp.Format( GETTEXT( TID_QUEST_GOLD2 ), pQuestProp->m_nEndRewardGoldMin, pQuestProp->m_nEndRewardGoldMax );
			}
			else
				strTemp.Format( GETTEXT( TID_QUEST_GOLD3 ) );
			strReward += strTemp + "\n";
		}
		if( pQuestProp->m_nEndRewardExpMin )
		{
			strTemp.Format( GETTEXT( TID_QUEST_EXP1 ) );
			/*
			if( pQuestProp->m_bEndRewardHide == FALSE || bComplete == TRUE )
			{
				if( ( pQuestProp->m_nEndRewardExpMax - pQuestProp->m_nEndRewardExpMin ) == 0 )
					strTemp.Format( GETTEXT( TID_QUEST_EXP1 ), pQuestProp->m_nEndRewardExpMin );
				else
					strTemp.Format( GETTEXT( TID_QUEST_EXP2 ), pQuestProp->m_nEndRewardExpMin, pQuestProp->m_nEndRewardExpMax );
			}
			else
				strTemp.Format( GETTEXT( TID_QUEST_EXP3 ) );
				*/
			strReward += strTemp + "\n";
		}
		if( pQuestProp->m_nEndRewardKarmaStyle )
		{
			if( pQuestProp->m_bEndRewardHide == FALSE || bComplete == TRUE )
			{
				if( pQuestProp->m_nEndRewardKarmaStyle == 1 )
					strTemp.Format( GETTEXT( TID_QUEST_MODIFY_KARMA1 ), pQuestProp->m_nEndRewardKarmaPoint );
				else
					strTemp.Format( GETTEXT( TID_QUEST_ADD_KARMA1 ), pQuestProp->m_nEndRewardKarmaPoint );
			}
			else
			{
				if( pQuestProp->m_nEndRewardKarmaStyle == 1 )
					strTemp.Format( GETTEXT( TID_QUEST_MODIFY_KARMA2 ) );
				else
					strTemp.Format( GETTEXT( TID_QUEST_ADD_KARMA2 ) );
			}
			strReward += strTemp + "\n";
		}
        if(!strReward.IsEmpty())strReward="#cff245c9c#bRewards#nb#nc\n"+strReward;
        pTextReward->SetString( strReward );
    }
    else if(nQuest!=-1&&(pQuestProp=prj.m_aPropQuest.GetAt(nQuest))!=NULL)
    {
        pWndRemove->EnableWindow(FALSE);
        const bool available=__IsBeginQuestCondition(g_pPlayer,nQuest)!=0;
        CString desc=available?"#bAvailable.#nb\n":"#bUnavailable.#nb\n";
        desc+=QuestGuideNpcSummary(*pQuestProp);
        if(pQuestProp->m_questState[0]&&pQuestProp->m_questState[0]->m_szDesc[0])
        {desc+="\n";desc+=pQuestProp->m_questState[0]->m_szDesc;}
        CString conditions=QuestGuideRequirements(*pQuestProp,g_pPlayer);
        CString objectives=QuestGuideObjectives(*pQuestProp,g_pPlayer);
        if(!objectives.IsEmpty()){conditions+="\n#cff245c9c#bObjectives#nb#nc\n";conditions+=objectives;}
        pTextDesc->SetString(desc,0xff000000);
        pTextCond->SetString(conditions,0xff404040);
        // Do not expose hidden rewards or synthesize active quest progress.
        pTextReward->SetString("");
    }
    else
    {
		pWndRemove->EnableWindow( FALSE );
		pTextDesc->SetString( "" );
		pTextCond->SetString( "" );
		pTextReward->SetString( "" );
	}
	pTextDesc->ResetString();
	pTextCond->ResetString();
	pTextReward->ResetString();
#else
//{{AFX
	QuestProp* pQuestProp; 
	CWndListBox* pListBox;
	CWndTabCtrl* lpTapCtrl = (CWndTabCtrl*)GetDlgItem( WIDC_TABCTRL1 );	
	switch( lpTapCtrl->GetCurSel() )
	{
	case 0: pListBox = &m_listGeneral; break;
	case 1: pListBox = &m_listRequest; break;
	case 2: pListBox = &m_listScenario; break;
	}
	CWndButton* pWndRemove = (CWndButton*)GetDlgItem( WIDC_REMOVE );
	CWndText* pTextDesc   = (CWndText*)GetDlgItem( WIDC_TEXT1 );
	CWndText* pTextCond   = (CWndText*)GetDlgItem( WIDC_TEXT2 );
	CWndText* pTextName   = (CWndText*)GetDlgItem( WIDC_TEXT3 );
	CWndText* pTextStatus = (CWndText*)GetDlgItem( WIDC_TEXT3 );
	LPQUEST lpQuest = NULL;
	if( pListBox->GetCurSel() >= 0 )
	{
		int nId = pListBox->GetItemData( pListBox->GetCurSel() );
		lpQuest = g_pPlayer->FindQuest( nId );
	}
	if( lpQuest ) 
	{
		pQuestProp = prj.m_aPropQuest.GetAt( lpQuest->m_wId );
		// 영자는 언제나 퀘스트를 지울 수 있다.
		if( g_pPlayer->IsAuthHigher( AUTH_GAMEMASTER ) && g_Option.m_bOperator )
			pWndRemove->EnableWindow( TRUE );
		else
		if( lpQuest->m_nState == QS_END )
		{
			pWndRemove->EnableWindow( FALSE );
		}
		else
		{
			if( pQuestProp->m_bNoRemove )
				pWndRemove->EnableWindow( FALSE );
			else
			{
				if( lpQuest->m_wId >= 1000 && pQuestProp->m_wId < 2000 ) // 시나리오는 못지운다.
					pWndRemove->EnableWindow( FALSE );
				else
					pWndRemove->EnableWindow( TRUE );
			}
		}
		QuestState* pQuestState = pQuestProp->m_questState[ lpQuest->m_nState ];

		//QuestState* pQuestState = &pQuestProp->m_questState[ lpQuest->m_nState ];
		pTextDesc->SetString( pQuestState->m_szDesc, 0xff000000 );

	//	pTextDesc->AddString( "\n", 0xff000000 );

		pTextCond->SetString( pQuestState->m_szCond, prj.GetTextColor(TID_GAME_QUEST_DONE) );//"상태 : 완료", 0xff000000 );
		if( pQuestState->m_szStatus[ 0 ] ) 
		{
			if( lpQuest->m_nState == 14 )
				pTextStatus->SetString( prj.GetText(TID_GAME_QUEST_DONE), prj.GetTextColor(TID_GAME_QUEST_DONE) );//"상태 : 완료", 0xff000000 );
			else
				pTextStatus->SetString( prj.GetText(TID_GAME_QUEST_ING), prj.GetTextColor(TID_GAME_QUEST_ING) );//"상태 : 진행중", 0xff000000 );
		}
		else
		{
//			pTextStatus->SetString( pQuestState->m_szStatus, prj.GetTextColor(TID_GAME_QUEST_DONE) );//"상태 : 완료", 0xff000000 );
			pTextStatus->SetString( prj.GetText(TID_GAME_QUEST_DONE), prj.GetTextColor(TID_GAME_QUEST_DONE) );//"상태 : 완료", 0xff000000 );
		}
		LPCHARACTER lpChar = prj.GetCharacter( pQuestProp->m_szLinkChar );

		if( lpChar )
		{
			pTextName->SetString( lpChar->m_strName );
		}
		else
		{
			pTextName->SetString( pQuestProp->m_szNpcName );
		}
	}
	else
	{
		pWndRemove->EnableWindow( FALSE );
		pTextDesc->SetString( "" );
		pTextCond->SetString( "" );
		pTextName->SetString( "" );
		pTextStatus->SetString( "" );
	}
	pTextDesc->ResetString();
	pTextCond->ResetString();
	pTextName->ResetString();
	pTextStatus->ResetString();
//}}AFX
#endif // __V050322_CACHEQUEST
}
void CWndQuest::OnInitialUpdate() 
{ 
	CWndNeuz::OnInitialUpdate(); 

#ifdef __V050322_CACHEQUEST
    // Section bars are drawn before the child panes; hide old static labels.
    for(UINT id:{WIDC_STATIC2,WIDC_STATIC4,WIDC_STATIC3,WIDC_STATIC6})
        if(CWndBase* label=GetDlgItem(id))label->SetVisible(FALSE);
    for(UINT id:{WIDC_TEXT1,WIDC_TEXT2,WIDC_TEXT3})
        if(CWndText* pane=(CWndText*)GetDlgItem(id)){pane->m_nLineSpace=4;pane->SetWndRect(pane->GetWindowRect(TRUE));}
    if(CWndTreeCtrl* tree=(CWndTreeCtrl*)GetDlgItem(WIDC_TREECTRL1))
    {tree->m_nLineSpace=4;tree->m_nFontColor=0xff30302e;tree->m_nSelectColor=0xff214b9c;}
#else // __V050322_CACHEQUEST
	CWndTabCtrl* lpTapCtrl = (CWndTabCtrl*)GetDlgItem( WIDC_TABCTRL1 );

	//m_listGeneral;
	//m_listScenario;
	//m_listRequest;
	CRect rect = GetClientRect();
//m_wndTabCtrl.Create( WBS_NOFRAME, rect, this, 12 );
	m_listGeneral.Create( WBS_CHILD | WBS_NOFRAME | WBS_NODRAWFRAME, rect, lpTapCtrl, 100000 );
	m_listRequest.Create( WBS_CHILD | WBS_NOFRAME | WBS_NODRAWFRAME , rect, lpTapCtrl, 1000002 );
	m_listScenario.Create( WBS_CHILD | WBS_NOFRAME | WBS_NODRAWFRAME , rect, lpTapCtrl, 1000001 );
	
	WTCITEM tabTabItem;

	tabTabItem.mask = WTCIF_TEXT | WTCIF_PARAM;
	tabTabItem.pszText = prj.GetText(TID_GAME_NORQUEST);//"일반"
	tabTabItem.pWndBase = &m_listGeneral;
	lpTapCtrl->InsertItem( 0, &tabTabItem );
	//lpTapCtrl->InsertTexture( 0 ,MakePath( DIR_THEME, "TabCharacter1.bmp" ) );

	tabTabItem.pszText = prj.GetText(TID_GAME_REQQUEST);//"의뢰소";
	tabTabItem.pWndBase = &m_listRequest;
	lpTapCtrl->InsertItem( 1, &tabTabItem );
	//lpTapCtrl->InsertTexture( 1 ,MakePath( DIR_THEME, "TabCharacter2.bmp" ) );

	
	tabTabItem.pszText = prj.GetText(TID_GAME_SCEQUEST);//"시나리오";
	tabTabItem.pWndBase = &m_listScenario;
	lpTapCtrl->InsertItem( 2, &tabTabItem );
	//lpTapCtrl->InsertTexture( 2 ,MakePath( DIR_THEME, "TabCharacter3.bmp" ) );

	lpTapCtrl->SetCurSel( 0 );
#endif // __V050322_CACHEQUEST

//	lpTapCtrl->SetButtonLength( 55 );
	
	Update();

	CRect rectRoot = m_pWndRoot->GetLayoutRect();
	CRect rectWindow = GetWindowRect();
	CPoint point( rectRoot.right - rectWindow.Width(), 110 );
	Move( point );
	MoveParentCenter();
} 
// 처음 이 함수를 부르면 윈도가 열린다.
BOOL CWndQuest::Initialize( CWndBase* pWndParent, DWORD /*dwWndId*/ ) 
{ 
	// Daisy에서 설정한 리소스로 윈도를 연다.
	return CWndNeuz::InitDialog( g_Neuz.GetSafeHwnd(), APP_QUEST, 0, CPoint( 0, 0 ), pWndParent );
} 
/*
  직접 윈도를 열때 사용 
BOOL CWndQuest::Initialize( CWndBase* pWndParent, DWORD dwWndId ) 
{ 
	CRect rectWindow = m_pWndRoot->GetWindowRect(); 
	CRect rect( 50 ,50, 300, 300 ); 
	SetTitle( _T( "title" ) ); 
	return CWndNeuz::Create( WBS_THICKFRAME | WBS_MOVE | WBS_SOUND | WBS_CAPTION, rect, pWndParent, dwWndId ); 
} 
*/
BOOL CWndQuest::OnCommand( UINT nID, DWORD dwMessage, CWndBase* pWndBase ) 
{ 
	// 여기서 pWndBase가 NULL이거나 쓰레기 값이라서 다운된적이 있음. 추적요망.
	/*
	if( pWndBase->GetWndId() == APP_MESSAGEBOX )
	{
		if( nID == WIDC_OK)
		{
			CWndListBox* pListBox = (CWndListBox*)GetDlgItem( WIDC_LIST1 );
			int nId = pListBox->GetItemData( pListBox->GetCurSel() );
			QuestProp* pQuestProp = prj.m_aPropQuest.GetAt( nId );
			if( pQuestProp )
			{
				LPQUEST pQuest = g_pPlayer->GetQuest( nId );
				// 삭제하는데, 아직 퀘스트가 종료된 것이 아니라면 취소.
				// 15일 경우는 퀘스트가 종료된 것인데, 종료된걸 제거한다고 취소 되었다고 나오면 곤란하다.
				// 따라서 15보다 작을때(진행중일때)만 매시지 출력.
				if( pQuest )
				{
					if( pQuest->m_nState < 14 ) 
					{
						CString string;
						string.Format( GETTEXT( TID_EVE_CANCELQUEST ), pQuestProp->m_szTitle );
						g_WndMng.PutString( string, NULL, GETTEXTCOLOR( TID_EVE_CANCELQUEST ) );
					}
#ifdef __ONLINE
					g_DPlay.SendScriptRemoveQuest( nId );
#else	// __ONLINE
					g_pPlayer->RemoveQuest( nId );
					CWndQuest* pWndQuest = (CWndQuest*)g_WndMng.GetApplet( APP_QUEST );
					if( pWndQuest )
						pWndQuest->Update(); 
#endif	// __ONLINE
				}
				
			}

		}
	}
	*/
	return CWndNeuz::OnCommand( nID, dwMessage, pWndBase ); 
} 
void CWndQuest::OnSize( UINT nType, int cx, int cy ) \
{ 
	CWndNeuz::OnSize( nType, cx, cy ); 
} 
void CWndQuest::OnLButtonUp( UINT nFlags, CPoint point ) 
{ 
} 
void CWndQuest::OnLButtonDown( UINT nFlags, CPoint point ) 
{ 
} 

#ifdef __V050322_CACHEQUEST
// Hit-test the actual parsed text, including its wrapped lines and scroll
// offset. Do not intercept description prose or drag-to-select gestures.
static bool QuestGuideLocateClicked(CWndQuest* diary,CWndText* panel)
{
    if(!diary||!panel||!g_pPlayer||!panel->IsEmptyBlock()||!panel->GetFont())return false;
    CWndTreeCtrl* tree=(CWndTreeCtrl*)diary->GetDlgItem(WIDC_TREECTRL1);
    LPTREEELEM selected=tree?tree->GetCurSel():NULL;
    if(!IsQuestGuideLeaf(selected))return false;
    QuestProp* quest=prj.m_aPropQuest.GetAt(selected->m_dwData);
    if(!quest)return false;
    const CPoint point=panel->GetMousePoint();
    const int height=panel->GetFontHeight();
    if(height<=0||!panel->GetClientRect().PtInRect(point))return false;
    const int line=point.y/height+panel->m_wndScrollBar.GetScrollPos();
    if(line<0||line>=(int)panel->m_string.GetLineCount())return false;
    CString lineText=panel->m_string.GetLine(line);
    lineText.TrimRight("\r\n");
    if(lineText.IsEmpty()||point.x>=panel->GetFont()->GetTextExtent(lineText).cx)return false;
    const int offset=panel->GetOffset(point);
    if(offset<0||offset>=panel->m_string.GetLength())return false;
    const CString parsed=panel->m_string;
    int from=0;
    for(bool finish:{false,true})
        for(const auto& row:QuestGuideLocationRows(*quest,finish))
        {
            const int begin=parsed.Find(row.label.c_str(),from);
            if(begin<0)return false;
            const int length=(int)row.label.size();from=begin+length;
            if(!row.location||!QuestNpcNavigationV1::HitSpan(offset,begin,length))continue;
            auto& marker=QuestNpcNavigationV1::Selected();
            if(!marker.Toggle(g_pPlayer->m_idPlayer,row.location,row.name.c_str()))
            {
                g_WndMng.PutString("Quest NPC marker cleared.",NULL,0xffe6d7a8);
                return true;
            }
            CWndBase* nav=g_WndMng.CreateApplet(APP_NAVIGATOR);
            if(nav)nav->SetVisible(TRUE);
            CString notice;
            notice.Format("Quest NPC: %s - %s (%.0f, %.0f). %s",row.name.c_str(),
                row.location->town,row.location->x,row.location->z,
                g_pPlayer->GetWorld()&&g_pPlayer->GetWorld()->GetID()==row.location->world?
                    "Follow the gold Q marker.":"Travel to this map to see the marker.");
            g_WndMng.PutString(notice,NULL,0xffe6d7a8);
            return true;
        }
    return false;
}
#endif

BOOL CWndQuest::OnChildNotify( UINT message, UINT nID, LRESULT* pLResult ) 
{
#ifdef __V050322_CACHEQUEST
    if(nID==WIDC_TEXT1&&message==STN_CLICKED)
    {
        CWndText* panel=(CWndText*)GetDlgItem(WIDC_TEXT1);
        if(pLResult==(LRESULT*)panel)QuestGuideLocateClicked(this,panel);
        return TRUE;
    }
#endif 
#ifdef __V050322_CACHEQUEST
	int nId = 0;
	CWndTreeCtrl* pTreeCtrl = (CWndTreeCtrl*)GetDlgItem( WIDC_TREECTRL1 );
	LPTREEELEM lpTreeElem = pTreeCtrl->GetCurSel();
	if( IsQuestGuideLeaf(lpTreeElem) )
		nId = lpTreeElem->m_dwData;
	if( lpTreeElem )
		m_idSelQuest = lpTreeElem->m_dwData;

	if( ( message == WNM_CLICKED || message == WNM_SELCANCEL || message == WNM_SELCHANGE || message == WNM_DBLCLK ) ) //&& (nID == 100000 || nID == 1000001 || nID == 1000002 ) )
	{
        UpdateText();
        for(UINT id: {WIDC_TEXT1,WIDC_TEXT2,WIDC_TEXT3})
        {
            CWndText* panel=(CWndText*)GetDlgItem(id);
            if(panel)panel->m_wndScrollBar.SetScrollPos(0);
        }
		LPTREEELEM lpRoot = pTreeCtrl->GetRootElem();
		int nPos = 0;
		LPTREEELEM lpElem = NULL;
		m_aOpenTree.RemoveAll();
		do {
			lpElem = pTreeCtrl->GetNextElem( lpRoot, nPos );
			if( lpElem && lpElem->m_bOpen )
				m_aOpenTree.Add( lpElem->m_dwData );
		} while( lpElem );
	}
#else // __V050322_CACHEQUEST
	CWndTabCtrl* lpTapCtrl = (CWndTabCtrl*)GetDlgItem( WIDC_TABCTRL1 );
	CWndListBox* pListBox = NULL;//&m_listGeneral;//(CWndListBox*)GetDlgItem( WIDC_LIST1 );
	switch( lpTapCtrl->GetCurSel() )
	{
	case 0: pListBox = &m_listGeneral; break;
	case 1: pListBox = &m_listRequest; break;
	case 2: pListBox = &m_listScenario; break;
	}
	int nId = 0;
	if( pListBox->GetCurSel() >= 0 )
		nId = pListBox->GetItemData( pListBox->GetCurSel() );

	if( ( message == WNM_SELCHANGE || message == WNM_SELCANCEL ) ) //&& (nID == 100000 || nID == 1000001 || nID == 1000002 ) )
	{
		UpdateText(); 
	}
#endif // __V050322_CACHEQUEST


	if( message == WNM_CLICKED )
	{
		switch(nID)
		{
		case WIDC_REMOVE: // cancel
            {
#ifdef __V050322_CACHEQUEST
                if(!IsQuestGuideLeaf(lpTreeElem)||!g_pPlayer||
                   !g_pPlayer->FindQuest(nId))break;
#endif
				CWndRemoveQuest* pWndRemoveQuest = new CWndRemoveQuest;
				pWndRemoveQuest->m_nRemoveQuestId = nId;
				g_WndMng.OpenCustomBox( NULL, pWndRemoveQuest );
			}
			break;
		case WIDC_CLOSE:
			nID = WTBID_CLOSE;
			break;
			/*
		case WIDC_DELETE:
			{
				g_WndMng.OpenMessageBox( "Do you want to abandon this quest?", MB_OKCANCEL, this );
			}
			break;
			*/
			
		}
	}
	return CWndNeuz::OnChildNotify( message, nID, pLResult ); 
} 
