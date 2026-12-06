#ifndef FV5_UPGRADE_UI_PREVIEW_V1_H
#define FV5_UPGRADE_UI_PREVIEW_V1_H
namespace UpgradeUiPreviewV1 {
inline void Draw(C2DRender* render,DWORD id,const CRect& rect,bool faded=true){
 if(!id||!render)return;
 ItemProp* prop=prj.GetItemProp(id);if(!prop||!prop->szIcon[0])return;
 CTexture* icon=CWndBase::m_textureMng.AddTexture(g_Neuz.m_pd3dDevice,MakePath(DIR_ITEM,prop->szIcon),0xffff00ff);
 if(!icon||!icon->GetTexture()||icon->m_size.cx<=0||icon->m_size.cy<=0)return;
 render->RenderTexture2(rect.TopLeft(),icon,(float)rect.Width()/icon->m_size.cx,
    (float)rect.Height()/icon->m_size.cy,faded?0x709f9f9f:0xffffffff);
}
}
#endif
