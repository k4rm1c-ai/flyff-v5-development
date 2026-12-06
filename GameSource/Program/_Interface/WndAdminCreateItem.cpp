#include "stdafx.h"
#include "AppDefine.h"
#include "WndAdminCreateItem.h"
#include "ModelObject.h"
#include "defineObj.h"
#include "defineNeuz.h"
#include <float.h>
#include <stdlib.h>
#include "defineItem.h"
#include <vector>
#include <algorithm>

// Display ordering only: verified Original monster-family roster,
// monster-pet-collection-eligible-worlds-2026-12-04.json.
// No changes to IDs, eligibility, legacy cages, loot or stats.
static const DWORD s_verifiedBabyOrder[][2] = {
    {II_PET_AIBATT1, MI_PET_AIBATT}, // family level 1
    {II_PET_LOOT_MUSHPANG, MI_PET_LOOT_MUSHPANG}, // family level 3
    {II_PET_LOOT_BURUDENG, MI_PET_LOOT_BURUDENG}, // family level 5
    {II_PET_LOOT_PUKEPUKE, MI_PET_LOOT_PUKEPUKE}, // family level 7
    {II_PET_LOOT_PEAKYTURTLE, MI_PET_LOOT_PEAKYTURTLE}, // family level 8
    {II_PET_LOOT_DEMIAN, MI_PET_LOOT_DEMIAN}, // family level 9
    {II_PET_LOOT_DORIDOMA, MI_PET_LOOT_DORIDOMA}, // family level 11
    {II_PET_LAWOLF1, MI_PET_LAWOLF}, // family level 13
    {II_PET_LOOT_FEFERN, MI_PET_LOOT_FEFERN}, // family level 15
    {II_PET_LOOT_MINECATCHER, MI_PET_LOOT_MINECATCHER}, // family level 15
    {II_PET_LOOT_ERONSCATCHER, MI_PET_LOOT_ERONSCATCHER}, // family level 15
    {II_PET_LOOT_KRASECCATCHER, MI_PET_LOOT_KRASECCATCHER}, // family level 15
    {II_PET_LOOT_GURUCATCHER, MI_PET_LOOT_GURUCATCHER}, // family level 15
    {II_PET_LOOT_NYANGNYANG, MI_PET_LOOT_NYANGNYANG}, // family level 17
    {II_PET_LOOT_BANG, MI_PET_LOOT_BANG}, // family level 19
    {II_PET_LOOT_MOTHBEE, MI_PET_LOOT_MOTHBEE}, // family level 20
    {II_PET_LOOT_FLYBAT, MI_PET_LOOT_FLYBAT}, // family level 21
    {II_PET_LOOT_WAGSAAC, MI_PET_LOOT_WAGSAAC}, // family level 21
    {II_PET_LOOT_DUFEFERN, MI_PET_LOOT_DUFEFERN}, // family level 21
    {II_PET_LOOT_MIA, MI_PET_LOOT_MIA}, // family level 23
    {II_PET_LOOT_DUNYANGNYANG, MI_PET_LOOT_DUNYANGNYANG}, // family level 23
    {II_PET_LOOT_MRPUMPKIN, MI_PET_LOOT_MRPUMPKIN}, // family level 25
    {II_PET_LOOT_DUBANG, MI_PET_LOOT_DUBANG}, // family level 25
    {II_PET_LOOT_REDMANTIS, MI_PET_LOOT_REDMANTIS}, // family level 27
    {II_PET_LOOT_JACKTHEHAMMER, MI_PET_LOOT_JACKTHEHAMMER}, // family level 29
    {II_PET_LOOT_VICEVEDUQUE, MI_PET_LOOT_VICEVEDUQUE}, // family level 30
    {II_PET_LOOT_GIGGLEBOX, MI_PET_LOOT_GIGGLEBOX}, // family level 31
    {II_PET_LOOT_WORMVEDUQUE, MI_PET_LOOT_WORMVEDUQUE}, // family level 32
    {II_PET_LOOT_BUCROW, MI_PET_LOOT_BUCROW}, // family level 33
    {II_PET_LOOT_ROCKMUSCLE, MI_PET_LOOT_ROCKMUSCLE}, // family level 33
    {II_PET_LOOT_HOBO, MI_PET_LOOT_HOBO}, // family level 35
    {II_PET_LOOT_SERUSURIEL, MI_PET_LOOT_SERUSURIEL}, // family level 35
    {II_PET_LOOT_DUMBBULL, MI_PET_LOOT_DUMBBULL}, // family level 37
    {II_PET_LOOT_TOTEMIA, MI_PET_LOOT_TOTEMIA}, // family level 39
    {II_PET_LOOT_CARDPUPPET, MI_PET_LOOT_CARDPUPPET}, // family level 41
    {II_PET_LOOT_FLBYRIGEN, MI_PET_LOOT_FLBYRIGEN}, // family level 42
    {II_PET_LOOT_SCOPICON, MI_PET_LOOT_SCOPICON}, // family level 43
    {II_PET_LOOT_TOMBSTONEBEARER, MI_PET_LOOT_TOMBSTONEBEARER}, // family level 43
    {II_PET_LOOT_BASQUE, MI_PET_LOOT_BASQUE}, // family level 45
    {II_PET_LOOT_PRANKSTER, MI_PET_LOOT_PRANKSTER}, // family level 47
    {II_PET_LOOT_ROCKEPELLER, MI_PET_LOOT_ROCKEPELLER}, // family level 49
    {II_PET_LOOT_WHEELEM, MI_PET_LOOT_WHEELEM}, // family level 49
    {II_PET_LEYENA1, MI_PET_LEYENA}, // family level 51
    {II_PET_LOOT_TRANGFOMA, MI_PET_LOOT_TRANGFOMA}, // family level 51
    {II_PET_LOOT_STEAMWALKER, MI_PET_LOOT_STEAMWALKER}, // family level 53
    {II_PET_LOOT_STEELKNIGHT, MI_PET_LOOT_STEELKNIGHT}, // family level 55
    {II_PET_LOOT_ZOMBIGER, MI_PET_LOOT_ZOMBIGER}, // family level 55
    {II_PET_LOOT_NUCTUVEHICLE, MI_PET_LOOT_NUCTUVEHICLE}, // family level 57
    {II_PET_LOOT_NUTTYWHEEL, MI_PET_LOOT_NUTTYWHEEL}, // family level 57
    {II_PET_LOOT_DRILLER, MI_PET_LOOT_DRILLER}, // family level 59
    {II_PET_LOOT_RISEM, MI_PET_LOOT_RISEM}, // family level 59
    {II_PET_LOOT_GRRR, MI_PET_LOOT_GRRR}, // family level 60
    {II_PET_LOOT_VENELGUARDIAN, MI_PET_LOOT_VENELGUARDIAN}, // family level 60
    {II_PET_LOOT_VOLT, MI_PET_LOOT_VOLT}, // family level 61
    {II_PET_LOOT_ELDERGUARD, MI_PET_LOOT_ELDERGUARD}, // family level 63
    {II_PET_LOOT_DUMP, MI_PET_LOOT_DUMP}, // family level 64
    {II_PET_LOOT_GARBAGEPIDER, MI_PET_LOOT_GARBAGEPIDER}, // family level 65
    {II_PET_LOOT_CRANEMACHINERY, MI_PET_LOOT_CRANEMACHINERY}, // family level 67
    {II_PET_LOOT_NAUTREPY, MI_PET_LOOT_NAUTREPY}, // family level 68
    {II_PET_LOOT_SYLIACA, MI_PET_LOOT_SYLIACA}, // family level 69
    {II_PET_LOOT_GREEMONG, MI_PET_LOOT_GREEMONG}, // family level 71
    {II_PET_LOOT_BOO, MI_PET_LOOT_BOO}, // family level 72
    {II_PET_LOOT_CARRIERBOMB, MI_PET_LOOT_CARRIERBOMB}, // family level 73
    {II_PET_LOOT_HOPPRE, MI_PET_LOOT_HOPPRE}, // family level 75
    {II_PET_LOOT_MUSHPOIE, MI_PET_LOOT_MUSHPOIE}, // family level 78
    {II_PET_LOOT_IREN, MI_PET_LOOT_IREN}, // family level 81
    {II_PET_LOOT_WATANGKA, MI_PET_LOOT_WATANGKA}, // family level 84
    {II_PET_LOOT_DU_DKKEAKOON, MI_PET_LOOT_DU_DKKEAKOON}, // family level 85
    {II_PET_LOOT_DU_DKROACHFL, MI_PET_LOOT_DU_DKROACHFL}, // family level 85
    {II_PET_LOOT_ANTIQUERY, MI_PET_LOOT_ANTIQUERY}, // family level 87
    {II_PET_LOOT_DU_DKTRILLIPY, MI_PET_LOOT_DU_DKTRILLIPY}, // family level 88
    {II_PET_LUIA1, MI_PET_LUIA}, // family level 90
    {II_PET_LOOT_GONGURY, MI_PET_LOOT_GONGURY}, // family level 93
    {II_PET_LOOT_SHUHAMMA, MI_PET_LOOT_SHUHAMMA}, // family level 96
    {II_PET_LOOT_KERN, MI_PET_LOOT_KERN}, // family level 99
    {II_PET_LOOT_GLAPHAN, MI_PET_LOOT_GLAPHAN}, // family level 102
    {II_PET_LOOT_CLOCKWORKS, MI_PET_LOOT_CLOCKWORKS}, // family level 80
    {II_PET_LOOT_CLOCKWORKSALPHA, MI_PET_LOOT_CLOCKWORKSALPHA}, // family level 90
};
static int VerifiedBabyOrder(BOOL npc,DWORD id)
{
    for(int i=0;i<(int)(sizeof(s_verifiedBabyOrder)/sizeof(s_verifiedBabyOrder[0]));++i)
        if(s_verifiedBabyOrder[i][npc?1:0]==id)return i;
    return -1;
}
struct AdminBabyListRow
{
    CString text;
    DWORD id;
    int order;
    AdminBabyListRow(const CString& t,DWORD i,int o):text(t),id(i),order(o){}
};
static bool AdminBabyListOrder(const AdminBabyListRow& a,const AdminBabyListRow& b)
{
    return a.order<b.order;
}

CWndAdminCreateItem::CWndAdminCreateItem(BOOL npc)
: m_pPreviewItem(NULL),m_pPreviewTexture(NULL),m_previewModel(NULL),
  m_createNpc(npc),m_previewDragging(FALSE),m_selectedId(NULL_ID),
  m_previewAngle(0.0f),m_previewZoom(1.0f) {}
CWndAdminCreateItem::~CWndAdminCreateItem(){ClearPreview();}
CRect CWndAdminCreateItem::PreviewRect() const {return CRect(240,34,382,174);}
void CWndAdminCreateItem::ClearPreview(){
    SAFE_DELETE(m_previewModel);
    m_pPreviewTexture=NULL;
}
void CWndAdminCreateItem::LoadPreviewModel(DWORD type,DWORD id,ItemProp* item)
{
    LPDIRECT3DDEVICE9 device=g_Neuz.m_pd3dDevice;
    if(!device || device->TestCooperativeLevel()!=D3D_OK)return;
    LPMODELELEM elem=prj.m_modelMng.GetModelElem(type,id);
    if(!elem || (elem->m_dwModelType!=MODELTYPE_MESH && elem->m_dwModelType!=MODELTYPE_ANIMATED_MESH))return;
    // Wearable armor and fashion are previewed on an independent native
    // human model, not the generic dropped-item box. Never mutate a player.
    if(item && item->bPartsFile && item->dwParts<MAX_HUMAN_PARTS &&
       (item->dwItemSex==SEX_MALE || item->dwItemSex==SEX_FEMALE || item->dwItemSex==SEX_SEXLESS)) {
        const int sex=item->dwItemSex==SEX_FEMALE?SEX_FEMALE:SEX_MALE;
        const DWORD human=sex==SEX_FEMALE?MI_FEMALE:MI_MALE;
        CModelObject* model=(CModelObject*)prj.m_modelMng.LoadModel(device,OT_MOVER,human,TRUE);
        if(model){
            DWORD parts[MAX_HUMAN_PARTS];
            for(int i=0;i<MAX_HUMAN_PARTS;++i)parts[i]=NULL_ID;
            parts[item->dwParts]=id;
#ifdef __V050322_CACHEQUEST
            CMover::UpdateParts(sex,0,0,0,0,parts,model,NULL,TRUE,NULL);
#else
            CMover::UpdateParts(sex,0,0,0,0,parts,model,NULL,TRUE);
#endif
            if(model->GetObject3D(item->dwParts)){
                model->RestoreDeviceObjects();
                prj.m_modelMng.LoadMotion(model,OT_MOVER,human,0);
                m_previewModel=model;return;
            }
            delete model;
        }
    }
    // Load an owned model, never delete the model manager's shared meshes.
    TCHAR file[128]={0};
    prj.m_modelMng.MakeModelName(file,type,id);
    if(!file[0])return;
    CModelObject* model=new CModelObject;
    model->SetModelType(elem->m_dwModelType);
    model->m_pModelElem=elem;
    model->InitDeviceObjects(device);
    if(elem->m_dwModelType==MODELTYPE_ANIMATED_MESH){
        CString bone=file;int dot=bone.ReverseFind('.');
        if(dot<0){delete model;return;}
        bone=bone.Left(dot)+".chr";
        if(model->LoadBone(bone)!=SUCCESS){delete model;return;}
    }
    if(model->LoadModel(file)!=SUCCESS || !model->GetObject3D()){delete model;return;}
    model->RestoreDeviceObjects();
    if(type==OT_MOVER && elem->m_dwModelType==MODELTYPE_ANIMATED_MESH)
        prj.m_modelMng.LoadMotion(model,type,id,0);
    m_previewModel=model;
}
void CWndAdminCreateItem::OnDraw(C2DRender* render)
{
    CRect area=PreviewRect();
    render->RenderFillRect(area,0x30404040);
    if(m_previewModel && render && render->m_pd3dDevice){
        LPDIRECT3DDEVICE9 device=render->m_pd3dDevice;
        CRect screen=area;screen.OffsetRect(render->m_ptOrigin);
        CRect deviceRect=g_Neuz.GetDeviceRect();
        CRect visible;
        if(visible.IntersectRect(screen,deviceRect) && visible==screen){
            IDirect3DStateBlock9* state=NULL;
            if(SUCCEEDED(device->CreateStateBlock(D3DSBT_ALL,&state)) && state){
                D3DVIEWPORT9 oldView;device->GetViewport(&oldView);
                D3DXMATRIX oldV,oldP;device->GetTransform(D3DTS_VIEW,&oldV);device->GetTransform(D3DTS_PROJECTION,&oldP);
                D3DVIEWPORT9 vp={(DWORD)screen.left,(DWORD)screen.top,(DWORD)screen.Width(),(DWORD)screen.Height(),0.0f,1.0f};
                if(SUCCEEDED(device->SetViewport(&vp))){
                    device->Clear(0,NULL,D3DCLEAR_ZBUFFER,0,1.0f,0);
                    D3DXVECTOR3 lo=m_previewModel->m_vMin,hi=m_previewModel->m_vMax;
                    D3DXVECTOR3 center=(lo+hi)*0.5f;
                    float extent=max(max(hi.x-lo.x,hi.y-lo.y),hi.z-lo.z);
                    if(!_finite(extent)||extent<=0.001f||extent>10000.0f){extent=2.0f;center=D3DXVECTOR3(0,1,0);}
                    const float scale=1.6f*m_previewZoom/extent;
                    D3DXMATRIX trans,rot,size,world,view,projection;
                    D3DXMatrixTranslation(&trans,-center.x,-center.y,-center.z);
                    D3DXMatrixRotationY(&rot,m_previewAngle);
                    D3DXMatrixScaling(&size,scale,scale,scale);
                    world=trans*rot*size;
                    D3DXVECTOR3 eye(0,0.25f,-4.0f),at(0,0,0),up(0,1,0);
                    D3DXMatrixLookAtLH(&view,&eye,&at,&up);
                    D3DXMatrixPerspectiveFovLH(&projection,D3DX_PI/4.0f,(FLOAT)vp.Width/vp.Height,0.1f,50.0f);
                    device->SetTransform(D3DTS_VIEW,&view);device->SetTransform(D3DTS_PROJECTION,&projection);
                    device->SetRenderState(D3DRS_ZENABLE,TRUE);device->SetRenderState(D3DRS_ZWRITEENABLE,TRUE);
                    device->SetRenderState(D3DRS_LIGHTING,FALSE);device->SetRenderState(D3DRS_FOGENABLE,FALSE);
                    device->SetRenderState(D3DRS_AMBIENT,0xffffffff);
                    ::SetLight(FALSE);::SetFog(FALSE);
                    ::SetTransformView(view);::SetTransformProj(projection);
                    m_previewModel->FrameMove(NULL,0.5f);
                    m_previewModel->Render(device,&world);
                }
                state->Apply();state->Release();device->SetViewport(&oldView);
                ::SetTransformView(oldV);::SetTransformProj(oldP);
            }
        }
    }else if(m_pPreviewTexture){
        m_pPreviewTexture->RenderScal(render,CPoint(area.CenterPoint().x-32,area.CenterPoint().y-32),255,2.0f,2.0f);
    }
    render->TextOut(240,14,m_previewModel?"Drag to rotate / wheel to zoom":"Item preview",0xff205080);
}
void CWndAdminCreateItem::RefreshPreview()
{
    CWndListBox* list=(CWndListBox*)GetDlgItem(WIDC_CONTROL1);
    CWndStatic* name=(CWndStatic*)GetDlgItem(WIDC_ADMIN_ITEM_PREVIEW_NAME);
    CWndStatic* details=(CWndStatic*)GetDlgItem(WIDC_ADMIN_ITEM_PREVIEW_DETAILS);
    if(!list || !name || !details)return;
    int index=list->GetCurSel();
    if(index<0){ClearPreview();m_selectedId=NULL_ID;m_pPreviewItem=NULL;name->SetTitle("Select an entry");details->SetTitle("Search by name or ID");return;}
    const DWORD id=list->GetItemData(index);
    if(id==m_selectedId && (m_previewModel || m_pPreviewTexture))return;
    ClearPreview();m_selectedId=id;m_pPreviewItem=NULL;m_previewAngle=0;m_previewZoom=1;
    CString info;
    if(m_createNpc){
        MoverProp* prop=prj.GetMoverPropEx(id);
        if(!prop || !prop->dwID){m_selectedId=NULL_ID;return;}
        name->SetTitle(prop->szName);
        info.Format("ID: %u  Lv: %u",id,prop->dwLevel);
        LoadPreviewModel(OT_MOVER,id,NULL);
    }else{
        m_pPreviewItem=prj.GetItemProp(id);
        if(!m_pPreviewItem){m_selectedId=NULL_ID;return;}
        name->SetTitle(m_pPreviewItem->szName);
        info.Format("ID: %u",id);
        m_pPreviewTexture=m_textureMng.AddTexture(g_Neuz.m_pd3dDevice,MakePath(DIR_ITEM,m_pPreviewItem->szIcon),0xffff00ff);
        LoadPreviewModel(OT_ITEM,id,m_pPreviewItem);
    }
    details->SetTitle(info);
}
void CWndAdminCreateItem::RefreshItemList()
{
    CWndListBox* list=(CWndListBox*)GetDlgItem(WIDC_CONTROL1);
    CWndEdit* searchCtrl=(CWndEdit*)GetDlgItem(WIDC_ADMIN_ITEM_SEARCH);
    if(!list || !searchCtrl)return;
    CString search=searchCtrl->GetString();search.TrimLeft();search.TrimRight();search.MakeLower();
    list->ResetContent();
    std::vector<AdminBabyListRow> rows,babies;
    const int count=m_createNpc?prj.m_nMoverPropSize:prj.m_aPropItem.GetSize();
    for(int i=0;i<count;++i){
        DWORD id=0;LPCTSTR label=NULL;
        if(m_createNpc){MoverProp* prop=prj.GetMoverPropEx(i);if(!prop || !prop->dwID)continue;id=prop->dwID;label=prop->szName;}
        else {ItemProp* prop=prj.GetItemProp(i);if(!prop || !prop->dwID)continue;id=prop->dwID;label=prop->szName;}
        if(!label || !label[0])continue;
        CString lower=label,number;lower.MakeLower();number.Format("%u",id);
        if(!search.IsEmpty() && lower.Find(search)<0 && number.Find(search)<0)continue;
        CString row;row.Format("%u  %s",id,label);
        const int order=VerifiedBabyOrder(m_createNpc,id);
        rows.push_back(AdminBabyListRow(row,id,order));
        if(order>=0)babies.push_back(AdminBabyListRow(row,id,order));
    }
    std::stable_sort(babies.begin(),babies.end(),AdminBabyListOrder);
    // Keep the relative order of all other items/NPCs. Group only the
    // verified baby pets at their first original matching list position.
    bool inserted=false;
    for(size_t i=0;i<rows.size();++i)
    {
        if(rows[i].order>=0)
        {
            if(!inserted)
            {
                for(size_t j=0;j<babies.size();++j)
                {
                    const int index=list->AddString(babies[j].text);
                    if(index>=0)list->SetItemData(index,babies[j].id);
                }
                inserted=true;
            }
            continue;
        }
        const int index=list->AddString(rows[i].text);
        if(index>=0)list->SetItemData(index,rows[i].id);
    }
    m_selectedId=NULL_ID;ClearPreview();RefreshPreview();
}
void CWndAdminCreateItem::OnInitialUpdate(){
    CWndNeuz::OnInitialUpdate();
    SetTitle(m_createNpc?"Create NPC":"Create Item");
    CWndEdit* qty=(CWndEdit*)GetDlgItem(WIDC_ITEM_NUM);
    if(qty)qty->SetString("1");
    RefreshItemList();MoveParentCenter();
}
BOOL CWndAdminCreateItem::Initialize(CWndBase* parent,DWORD){
    return CWndNeuz::InitDialog(g_Neuz.GetSafeHwnd(),m_createNpc?APP_ADMIN_CREATEMONSTER:APP_ADMIN_CREATEITEM,0,CPoint(0,0),parent);
}
BOOL CWndAdminCreateItem::OnCommand(UINT id,DWORD message,CWndBase* wnd){return CWndNeuz::OnCommand(id,message,wnd);}
void CWndAdminCreateItem::OnSize(UINT type,int cx,int cy){CWndNeuz::OnSize(type,cx,cy);}
void CWndAdminCreateItem::OnLButtonDown(UINT,CPoint point){
    if(m_previewModel && PreviewRect().PtInRect(point)){m_previewDragging=TRUE;m_lastPreviewPoint=point;SetCapture();}
}
void CWndAdminCreateItem::OnLButtonUp(UINT,CPoint){
    if(m_previewDragging){m_previewDragging=FALSE;if(m_pWndCapture==this)ReleaseCapture();}
}
void CWndAdminCreateItem::OnMouseMove(UINT flags,CPoint point){
    if(m_previewDragging && m_pWndCapture==this && (flags&MK_LBUTTON)){
        m_previewAngle+=(point.x-m_lastPreviewPoint.x)*0.025f;
        m_lastPreviewPoint=point;
    }else m_previewDragging=FALSE;
}
BOOL CWndAdminCreateItem::OnMouseWheel(UINT flags,short delta,CPoint point){
    if(m_previewModel && PreviewRect().PtInRect(GetMousePoint())){
        m_previewZoom=max(0.55f,min(1.7f,m_previewZoom+(delta>0?0.1f:-0.1f)));return TRUE;
    }
    return CWndNeuz::OnMouseWheel(flags,delta,point);
}
HRESULT CWndAdminCreateItem::InvalidateDeviceObjects(){
    if(m_previewModel)m_previewModel->InvalidateDeviceObjects();
    return CWndNeuz::InvalidateDeviceObjects();
}
HRESULT CWndAdminCreateItem::RestoreDeviceObjects(){
    HRESULT hr=CWndNeuz::RestoreDeviceObjects();
    if(m_previewModel)m_previewModel->RestoreDeviceObjects();
    return hr;
}
BOOL CWndAdminCreateItem::OnChildNotify(UINT message,UINT id,LRESULT* result)
{
    if(id==WIDC_ADMIN_ITEM_SEARCH && (message==EN_CHANGE || message==WNM_SELCHANGE))RefreshItemList();
    else if(id==WIDC_CONTROL1 && (message==WNM_SELCHANGE || message==WNM_DBLCLK)){
        RefreshPreview();return TRUE;
    }
    else if(id==WIDC_OK && message==WNM_CLICKED){
        CWndListBox* list=(CWndListBox*)GetDlgItem(WIDC_CONTROL1);
        CWndEdit* qty=(CWndEdit*)GetDlgItem(WIDC_ITEM_NUM);
        if(!g_pPlayer || !list || !qty || list->GetCurSel()<0)return TRUE;
        CString number=qty->GetString();number.TrimLeft();number.TrimRight();
        if(number.IsEmpty())number="1";
        for(int i=0;i<number.GetLength();++i)if(number[i]<'0'||number[i]>'9'){g_WndMng.PutString("Enter a positive quantity.");return TRUE;}
        const unsigned long quantity=strtoul(number,NULL,10);
        if(quantity<1 || quantity>(m_createNpc?100ul:32767ul)){g_WndMng.PutString(m_createNpc?"Quantity must be 1 to 100.":"Quantity must be 1 to 32767.");return TRUE;}
        const DWORD itemId=list->GetItemData(list->GetCurSel());
        CString command;
        if(m_createNpc)command.Format("/cn %u %lu 0",itemId,quantity);
        else command.Format("/ci %u %lu",itemId,quantity);
        ParsingCommand(command.LockBuffer(),g_pPlayer);command.UnlockBuffer();
        return TRUE;
    }else if(id==WIDC_CANCEL || id==WTBID_CLOSE){Destroy(TRUE);return TRUE;}
    return CWndNeuz::OnChildNotify(message,id,result);
}
