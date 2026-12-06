#ifndef __WNDADMINCREATEITEM__H
#define __WNDADMINCREATEITEM__H
class CModelObject;
class CWndAdminCreateItem : public CWndNeuz
{
public:
    ItemProp* m_pPreviewItem;
    CTexture* m_pPreviewTexture;
    CModelObject* m_previewModel;
    BOOL m_createNpc,m_previewDragging;
    DWORD m_selectedId;
    float m_previewAngle,m_previewZoom;
    CPoint m_lastPreviewPoint;
    void RefreshItemList();
    void RefreshPreview();
    void ClearPreview();
    void LoadPreviewModel(DWORD type,DWORD id,ItemProp* item);
    CRect PreviewRect() const;
    CWndAdminCreateItem(BOOL createNpc=FALSE);
    virtual ~CWndAdminCreateItem();
    virtual BOOL Initialize(CWndBase* parent=NULL,DWORD type=MB_OK);
    virtual BOOL OnChildNotify(UINT message,UINT id,LRESULT* result);
    virtual void OnDraw(C2DRender* render);
    virtual void OnInitialUpdate();
    virtual BOOL OnCommand(UINT id,DWORD message,CWndBase* wnd);
    virtual void OnSize(UINT type,int cx,int cy);
    virtual void OnLButtonUp(UINT flags,CPoint point);
    virtual void OnLButtonDown(UINT flags,CPoint point);
    virtual void OnMouseMove(UINT flags,CPoint point);
    virtual BOOL OnMouseWheel(UINT flags,short delta,CPoint point);
    virtual HRESULT InvalidateDeviceObjects();
    virtual HRESULT RestoreDeviceObjects();
};
#endif
