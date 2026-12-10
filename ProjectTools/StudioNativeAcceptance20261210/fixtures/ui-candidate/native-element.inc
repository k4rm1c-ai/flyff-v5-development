    virtual void OnInitialUpdate(){
        CWndNeuz::OnInitialUpdate();SetTitle("Element Change");MoveParentCenter();
        m_slotTexture=CWndBase::m_textureMng.AddTexture(g_Neuz.m_pd3dDevice,MakePath(DIR_THEME,"WndChgElemItem.bmp"),0xffff00ff);
        m_text.Create(WBS_NODRAWFRAME,CRect(10,76,292,174),this,Text);
        m_text.SetAutoFree(FALSE);
        m_text.SetString("Scroll of Element Change\n\nPlace an unequipped elemental item in the slot above. Select one of the five elements, then click OK.",0xff202020);
        m_text.ResetString();
        m_ok.Create("OK",0,CRect(114,228,186,248),this,Confirm);
        m_ok.SetAutoFree(FALSE);
        m_ok.SetTexture(g_Neuz.m_pd3dDevice,MakePath(DIR_THEME,"ButOk2.bmp"));
        m_ok.EnableWindow(FALSE);
    }
