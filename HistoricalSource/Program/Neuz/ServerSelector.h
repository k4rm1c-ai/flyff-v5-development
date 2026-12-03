//-----------------------------------------------------------------------------
// Name: class CD3DSettingsDialog
// Desc: Dialog box to allow the user to change the D3D settings
//-----------------------------------------------------------------------------
class CSelectServerSelectorD3DSettingsDialog
{
private:
    HWND m_hDlg;
    CD3DEnumeration* m_pEnumeration;
    CD3DSettings m_d3dSettings;
	
private:
    // ComboBox helper functions
    void ComboBoxAdd( int id, void* pData, TCHAR* pstrDesc );
    void ComboBoxSelect( int id, void* pData );
    void* ComboBoxSelected( int id );
    bool ComboBoxSomethingSelected( int id );
    UINT ComboBoxCount( int id );
    void ComboBoxSelectIndex( int id, int index );
    void ComboBoxClear( int id );
    bool ComboBoxContainsText( int id, TCHAR* pstrText );
	
    void AdapterChanged( void );
    void DeviceChanged( void );
    void WindowedFullscreenChanged( void );
    void AdapterFormatChanged( void );
    void ResolutionChanged( void );
    void RefreshRateChanged( void );
    void BackBufferFormatChanged( void );
    void DepthStencilBufferFormatChanged( void );
    void MultisampleTypeChanged( void );
    void MultisampleQualityChanged( void );
    void VertexProcessingChanged( void );
    void PresentIntervalChanged( void );
	
public:
    CD3DSettingsDialog( CD3DEnumeration* pEnumeration, CD3DSettings* pSettings);
    INT_PTR ShowDialog( HWND hwndParent );
    INT_PTR DialogProc( HWND hDlg, UINT msg, WPARAM wParam, LPARAM lParam );
    void GetFinalSettings( CD3DSettings* pSettings ) { *pSettings = m_d3dSettings; }
};

