#ifndef FV5_WND_MONSTER_COLLECTION_V1_H
#define FV5_WND_MONSTER_COLLECTION_V1_H
#include "WndNeuz.h"
#include "DPClient.h"
#include "MonsterCollectionViewV1.h"
#include "MonsterCollectionCatalogV1.h"
#include "UpgradeUiPreviewV1.h"
extern CDPClient g_DPlay;
class CWndMonsterCollectionV1 : public CWndNeuz
{
    unsigned m_stage;
    DWORD m_lastAction;
    CTexture* m_slotTexture;
    enum { PrevPage=0x7f20,NextPage=0x7f21 };
    void AddPageButton(UINT id,const char* title,const CRect& rect)
    {
        if(GetDlgItem(id))return;
        CWndButton* button=new CWndButton;
        if(!button->Create(title,0x220011,rect,this,id)){delete button;return;}
        button->SetTexture(g_Neuz.m_pd3dDevice,MakePath(DIR_THEME,"ButtEmpty.tga"),TRUE);
    }
    bool Ready() const {
        return g_DPlay.m_fConn && IsValidObj(g_pPlayer) && g_pPlayer->GetWorld();
    }
    MonsterCollectionV1::View Current() const {
        const bool ready=Ready();
        return MonsterCollectionV1::Project(g_DPlay.m_collectionStatus,
            ready?g_pPlayer->m_idPlayer:0,m_stage,ready);
    }
    void Enable(UINT id,bool enabled) {
        CWndBase* button=GetDlgItem(id);if(button)button->EnableWindow(enabled?TRUE:FALSE);
    }
    static CString RankText(unsigned mask) {
        CString text;
        for(unsigned rank=0;rank<=4;++rank) {
            if(!(mask&MonsterCollectionV1::RankBit(rank)))continue;
            if(!text.IsEmpty())text+=", ";
            text+=MonsterCollectionV1::RankLabel(rank);
        }
        return text.IsEmpty()?CString("Not cataloged"):text;
    }
    static void FitText(C2DRender* render,int x,int y,const CString& line,DWORD color,int width=358) {
        CString text=line;
        if(render->m_pFont->GetTextExtent(text).cx>width) {
            while(text.GetLength()>1 && render->m_pFont->GetTextExtent(text+"...").cx>width)
                text=text.Left(text.GetLength()-1);
            text+="...";
        }
        render->TextOut(x,y,text,color);
    }
    void SetButtons(const MonsterCollectionV1::View& v) {
        Enable(WIDC_COLLECTION_PREV,m_stage>1);
        Enable(WIDC_COLLECTION_NEXT,m_stage<MonsterCollectionV1::TotalStages);
        Enable(PrevPage,MonsterCollectionV1::PageFirst(m_stage)>1);
        Enable(NextPage,MonsterCollectionV1::PageFirst(m_stage)+24<=MonsterCollectionV1::TotalStages);
        const DWORD now=GetTickCount();
        const bool allowed=Ready() && (!m_lastAction || DWORD(now-m_lastAction)>=500);
        Enable(WIDC_COLLECTION_SUMMON,allowed&&v.canSummon&&!g_pPlayer->IsDie()&&!g_pPlayer->IsFly());
        Enable(WIDC_COLLECTION_DISMISS,Ready()&&v.canDismiss);
    }
public:
    CWndMonsterCollectionV1():m_stage(1),m_lastAction(0),m_slotTexture(NULL){SetPutRegInfo(FALSE);}
    virtual BOOL Initialize(CWndBase* parent=NULL,DWORD type=0) {
        return CWndNeuz::InitDialog(g_Neuz.GetSafeHwnd(),APP_MONSTER_COLLECTION,0,CPoint(0,0),parent);
    }
    virtual void OnInitialUpdate() {
        CWndNeuz::OnInitialUpdate();MoveParentCenter();
        AddPageButton(PrevPage,"Prev page",CRect(409,263,493,283));
        AddPageButton(NextPage,"Next page",CRect(498,263,582,283));
        SetButtons(Current());
        m_slotTexture=CWndBase::m_textureMng.AddTexture(g_Neuz.m_pd3dDevice,MakePath(DIR_THEME,"WndChgElemItem.bmp"),0xffff00ff);
#ifdef __ONLINE
        if(g_pPlayer && g_pPlayer->GetWorld())g_DPlay.SendChat("/collection refresh");
#endif
    }
    virtual void OnDraw(C2DRender* render) {
        CWndNeuz::OnDraw(render);
        using namespace MonsterCollectionV1;
        const View v=Current();SetButtons(v);
        // Native-model catalog: selectable pages of 24 cages. Entitlements remain server-owned.
        const unsigned first=MonsterCollectionV1::PageFirst(m_stage);
        CString page;page.Format("Catalog %u / %u",(m_stage-1)/24+1,(TotalStages+23)/24);
        render->TextOut(411,5,page,0xff594329);
        if(Ready()&&ValidStatus(g_DPlay.m_collectionStatus,g_pPlayer->m_idPlayer))
        {
            CString progress;progress.Format("Unlocked: %u / %u",g_DPlay.m_collectionStatus.committed.unlocked,TotalStages);
            render->TextOut(409,248,progress,0xff594329);
        }
        for(unsigned i=0;i<24;++i){
            const unsigned stage=first+i;
            if(stage>TotalStages)break;
            const Family* entry=GetFamily(stage);if(!entry)continue;
            const int x=409+(i%4)*43,y=25+(i/4)*40;
            CRect slot(x,y,x+32,y+32);
            if(m_slotTexture)m_slotTexture->Render(render,slot.TopLeft());
            UpgradeUiPreviewV1::Draw(render,entry->cage,slot,stage!=1);
            if(stage==1&&Ready()&&ValidStatus(g_DPlay.m_collectionStatus,g_pPlayer->m_idPlayer)&&g_DPlay.m_collectionStatus.bonus==1)
            {CRect active=slot;active.InflateRect(2,2);render->RenderRect(active,0xff52956b);}
            if(stage==m_stage){CRect border=slot;border.InflateRect(1,1);render->RenderRect(border,0xff96754a);}
            CString number;number.Format("%u",stage);
            render->TextOut(x+1,y+20,number,0xffffffff,0xff000000);
        }
        const Family* f=GetFamily(m_stage);
        if(!f)return;
        CString text;
        render->RenderFillRect(CRect(10,4,394,64),0xffe5dcc8);
        render->RenderRect(CRect(10,4,394,64),0xff867456);
        render->RenderFillRect(CRect(10,4,394,7),0xff96754a);
        render->RenderRect(CRect(18,13,60,55),0xff867456);
        UpgradeUiPreviewV1::Draw(render,f->cage,CRect(21,16,57,52),false);
        const ItemProp* prop=prj.GetItemProp(f->cage);
        CString name=prop?prop->szName:f->symbol;
        while(name.GetLength()>1 && render->m_pFont->GetTextExtent(name).cx>316)
            name=name.Left(name.GetLength()-1);
        render->TextOut(70,13,name,0xff292018);
        text.Format("Stage %u / %u    |    Monster level %u",m_stage,TotalStages,(unsigned)f->level);
        render->TextOut(70,35,text,0xff66513a);
        if(v.state==Waiting) {
            render->TextOut(14,78,"Waiting for saved character progress.",0xff404040);return;
        }
        if(v.state==RulePending || v.state==EncounterPending) {
            render->RenderFillRect(CRect(10,76,394,220),0xffe8e2d7);
            render->RenderRect(CRect(10,76,394,220),0xff9c907e);
            render->TextOut(20,86,"LOCKED  |  Future collection stage",0xff76562e);
            if(v.state==EncounterPending) {
                render->TextOut(20,108,"Boss encounter not yet verified.",0xff404040);
                render->TextOut(20,130,"No hunt quota or unlock is enabled.",0xff404040);
            } else {
                const CatalogEvidence e=Evidence(m_stage);
                text.Format("Natural ranks: %s",(LPCTSTR)RankText(e.naturalMask));
                FitText(render,20,108,text,0xff404040);
                if(e.dungeonEntries) {
                    text.Format("Dungeon control: %s",(LPCTSTR)RankText(e.dungeonMask));
                    FitText(render,20,130,text,0xff404040);
                } else render->TextOut(20,130,"Dungeon control: Not cataloged",0xff404040);
                if(e.placedEntries) {
                    text.Format("Placed encounter: %s",(LPCTSTR)RankText(e.placedMask));
                    FitText(render,20,152,text,0xff404040);
                } else render->TextOut(20,152,"Placed encounter: Not cataloged",0xff404040);
                render->TextOut(20,174,"Verified catalog only; no kill credit yet.",0xff66513a);
            }
            render->TextOut(20,198,"Hunt requirements await approval.",0xff76562e);
            return;
        }
        render->TextOut(14,70,v.state==Summoned?"ACTIVE  |  Collection pet summoned":
            v.state==UnlockedStage?"UNLOCKED  |  Ready to summon":"HUNT ROUTE A  |  Complete all three",0xff285c39);
        const char* labels[]={"Small Aibatt","Aibatt","Captain Aibatt","Giant Aibatt"};
        const unsigned goals[]={Aibatt.smallCount,Aibatt.normalCount,Aibatt.captainCount,Aibatt.giantCount};
        for(unsigned i=0;i<4;++i) {
            const int y=i<3?90+20*i:169;
            if(i==3)
            {
                render->RenderFillRect(CRect(10,149,394,166),0xffe5dcc8);
                render->TextOut(14,150,"OR  |  HUNT ROUTE B",0xff76562e);
            }
            render->RenderRect(CRect(14,y+3,25,y+14),0xff867456);
            if(v.count[i]>=goals[i])render->RenderFillRect(CRect(17,y+6,22,y+11),0xff52956b);
            render->TextOut(30,y,labels[i],0xff202020);
            render->RenderFillRect(CRect(158,y+3,322,y+14),0xffc3b6a0);
            const unsigned width=Fill(v.count[i],goals[i],164);
            if(width)render->RenderFillRect(CRect(158,y+3,158+(int)width,y+14),0xff52956b);
            render->RenderRect(CRect(158,y+3,322,y+14),0xff8c7960);
            text.Format("%u / %u",v.count[i],goals[i]);
            render->TextOut(330,y,text,0xff202020);
        }
        render->RenderFillRect(CRect(10,190,394,220),0xffdbe8d7);
        render->TextOut(14,192,v.state==Summoned?"Active bonus: +1 STR / STA / DEX / INT":"Summon bonus: +1 STR / STA / DEX / INT",0xff285c39);
        render->TextOut(14,205,"Saved kills only. Ordinary cage pets are separate.",0xff404040);
    }
    virtual void OnLButtonUp(UINT flags,CPoint point) {
        const unsigned first=MonsterCollectionV1::PageFirst(m_stage);
        for(unsigned i=0;i<24;++i){
            const int x=409+(i%4)*43,y=25+(i/4)*40;
            if(CRect(x,y,x+32,y+32).PtInRect(point)&&first+i<=MonsterCollectionV1::TotalStages){
                m_stage=first+i;SetButtons(Current());return;
            }
        }
        CWndNeuz::OnLButtonUp(flags,point);
    }
    virtual BOOL OnChildNotify(UINT message,UINT id,LRESULT* result) {
        if(message!=WNM_CLICKED)return CWndNeuz::OnChildNotify(message,id,result);
        using namespace MonsterCollectionV1;
        if(id==WIDC_COLLECTION_PREV)m_stage=Step(m_stage,-1);
        else if(id==WIDC_COLLECTION_NEXT)m_stage=Step(m_stage,1);
        else if(id==PrevPage)m_stage=PageStep(m_stage,-1);
        else if(id==NextPage)m_stage=PageStep(m_stage,1);
        else if(id==WIDC_COLLECTION_CLOSE){Destroy();return TRUE;}
        else if(id==WIDC_COLLECTION_SUMMON || id==WIDC_COLLECTION_DISMISS) {
            if(!Ready())return TRUE;
            const View v=Current();const DWORD now=GetTickCount();
            if(id==WIDC_COLLECTION_SUMMON&&m_lastAction&&DWORD(now-m_lastAction)<500)return TRUE;
            if(id==WIDC_COLLECTION_SUMMON && v.canSummon && !g_pPlayer->IsDie() && !g_pPlayer->IsFly()) {
                m_lastAction=now?now:1;
#ifdef __ONLINE
                g_DPlay.SendChat("/collection summon");
#endif
            }
            else if(id==WIDC_COLLECTION_DISMISS && v.canDismiss) {
                m_lastAction=now?now:1;
#ifdef __ONLINE
                g_DPlay.SendChat("/collection dismiss");
#endif
            }
        }
        else return CWndNeuz::OnChildNotify(message,id,result);
        SetButtons(Current());return TRUE;
    }
};
#endif
