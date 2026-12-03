#ifndef __NEUZAPP_H 
#define __NEUZAPP_H

#define WM_LOGOUT ( WM_USER + 10 )

#define CLIENTTYPE_SINGLE 0
#define CLIENTTYPE_ONLINE 1

#define CUR_ATTACK   0
#define CUR_BASE     1
#define CUR_CAMERA   2
#define CUR_CONTROL  3
#define CUR_DELAY    4
#define CUR_EDIT     5
#define CUR_GETITEM  6
#define CUR_HELP     7
#define CUR_NO       8
#define CUR_NPC      9
#define CUR_SELECT       10
#define CUR_RESIZE_HORI  11
#define CUR_RESIZE_VERT  12
#define CUR_RESIZE_HV1   13
#define CUR_RESIZE_HV2   14

#define CUR_DOOR	15
#define CUR_GATE	16
#define CUR_LEVER   17

#include "NeuzEnemy.h"
class CNeuzApp : public CD3DApplication 
{
private:
	BOOL		m_bStart;
	void		DoStart();

public:
#ifdef __LOGIN_DISCONNECT
	DWORD		m_dwTimeOutDis;
#endif
	
#ifdef __DUNGEON_1118
	int			m_nTexAlpha;
	BOOL		m_bTexLoad;
	BOOL		m_bTexLoadAlpha;
	CTexture	m_TexLoading;
#endif //__DUNGEON_1118

#ifdef __S0126_MOTION_AUTORUN
	BOOL		m_bActiveNeuz;
#endif // __S0126_MOTION_AUTORUN

#ifdef __NPP_050308
	CNeuzEnemy	m_NeuzEnemy;
#endif // __NPP_050308
	
#ifdef __YSPECULAR
	//////////////////////////////////////////////////////////////////////////////////////////
	LPD3DXEFFECT			m_pEffect;
	D3DXHANDLE				m_hTechnique;
	D3DXHANDLE				m_hmWVP;
	D3DXHANDLE				m_hvLightDir;

	D3DXHANDLE				m_hTexDiffuse;
	D3DXHANDLE				m_hTexBump;
	D3DXHANDLE				m_hTexSpecular;

	D3DXHANDLE				m_hvEyePos;
	D3DXHANDLE				m_hvFog;
	D3DXHANDLE				m_hvEye;
	D3DXHANDLE				m_hvDiffuse;
	D3DXHANDLE				m_hvAmbient;
	
#ifdef __YENV
	LPDIRECT3DTEXTURE9		m_pEnvTex;
#endif //__YENV
	//////////////////////////////////////////////////////////////////////////////////////////
#endif //__YSPECULAR	
	
#ifdef __11_MONTH_JOB_PRO
	DWORD		m_dwTimeReSkillPoint;
#endif //__11_MONTH_JOB_PRO
	BOOL		m_bQuit;
	CTimer		m_timerQuit;//.Set( SEC( 1 ) );	
#ifdef __V050322_CACHEQUEST
	CTexturePack m_texQuestEmoticon;
#endif
	CTexture	m_texChar;
	C2DRender	m_2DRender;
	HCURSOR		m_ahCursor[ 20 ];
	TCHAR		m_szCaptureFileName[ 64 ];
	BOOL		m_bCapture;
	int			m_nCaptureCnt;
	CTimer		m_timerConnect;
	DWORD		m_dwTempMessage;
	BOOL        m_bLButtonDown;
	BOOL        m_bRButtonDown;
	CBackCamera m_camera;
	BOOL		m_bFrameSkip;			// 프레임 스키핑 플래그
	CTexture	m_TextureGauge[5];
	CTexture	m_TextureHPGauge[2];
	CTexture	m_TextureTurboGauge[2];
	CTexture	m_TextureCastingGauge[2];
#ifdef __NPP_050308
	CTexturePack	m_TexturePackPVP;
	int				m_nPVPCount;
	DWORD			m_dwPVPTime;
#endif // __NPP_050308
	CStringArray m_strArray;
	int			m_nClientType;
	BOOL		m_bAutoJoin;
	TCHAR		m_szProject   [64]; // 프로젝트명 
	TCHAR		m_szWorld     [64]; // 필드명 
	TCHAR		m_lpCertifierAddr[64]; // 서버 IP Address
#if __CURRENT_LANG == LANG_THA && defined(__UNITY1012 )
	TCHAR	m_pszRegistryKey[128];
#endif	// __CURRENT_LANG == LANG_THA//__UNITY1012
	TCHAR		m_lpCacheAddr[16];
	TCHAR		m_szAccount   [36]; // account
	TCHAR		m_szPassword  [MAX_PASSWORD]; // password
	TCHAR		m_szServer    [64]; // Server
	TCHAR		m_szCharacter [64]; // character
	DWORD		m_dwSys;
	OBJID		m_idWorld;
	DWORD		m_dwAuthKey;
	BOOL		m_bDeveloper;
	BOOL		m_bExcite;
	CMover*		m_apPlayer[5];
	DWORD		m_adwWorldID[5];
	int			m_nCharacterBlock[5];
	CMessenger	m_Messenger[5];
	BOOL		m_bHanGame;
	TCHAR		m_szHanAccount   [36]; // account
	TCHAR		m_szHanPassword  [MAX_PASSWORD]; // password

	int			m_nTagCount;
	char		m_strTagName[ 20 ][ 65 ];
	DWORD		m_dwtegDate[ 20 ];
	char		m_strTagMessage[ 20 ][ 256 ];
	
#ifdef __S1011_PING
	DWORD		m_dwPingTime;
	short		m_nPingCount;
#endif // __S1011_PING
	
#ifdef __IBLIS	
	CTexture	m_texCharIblis;
#endif

#ifdef __18
	BYTE		m_cbAccountFlag;	// 18세이상, 학교대항전, 24시간플레이 플래그 
#endif	// __18

#ifdef __MSVR
	u_long		m_uIdofMulti;
	BOOL		m_b18Server;		//
#endif	// __MSVR

#if defined(__THAI24HOUR)

	DWORD		m_dwCurTick;
	DWORD		m_dwTimeLeft;		// 플레이할 수 있게 남은 시간 (태국의 경우)
	UINT		m_nLeftTimeNotifyStatus;
#endif // __THAI24HOUR

	void		SetLeftTime( long lTimeLeft );
	HRESULT		CaptureBitmap();	   
#ifndef __ONLINE
	void		PlayerSetting( LPPLAYER lpPlayer );
#endif

#ifdef __REPLACE1213
	struct	sReplace
	{
		HANDLE	hThread;
		HANDLE	hClose;
		HANDLE	hStartLoading;
		HANDLE	hFinishLoading;
		HANDLE	hWait;
		BOOL	bLoad;
	}	m_lti;
	static	UINT	_LoadThread( LPVOID pParam );
	void	LoadThread( void );
#endif	// __REPLACE1213

protected:
	HRESULT		OneTimeSceneInit();
	HRESULT		InitDeviceObjects();
	HRESULT		RestoreDeviceObjects();
	HRESULT		InvalidateDeviceObjects();
	HRESULT		DeleteDeviceObjects();
	HRESULT		FinalCleanup();
	HRESULT		Render(); 
	HRESULT		FrameMove();
	HRESULT		ConfirmDevice( D3DCAPS9* pCaps, DWORD dwBehavior, 
								D3DFORMAT adapterFormat, D3DFORMAT backBufferFormat );
	void		NotifyLeftTime();
	void		NotifyLeftMinute( UINT type, int nMin );

public:
	BOOL	KillWindow( int wParam );
	LRESULT MsgProc( HWND hWnd, UINT msg, WPARAM wParam, LPARAM lParam );
	CNeuzApp();
};

extern CNeuzApp g_Neuz;
inline void SetMouseCursor( DWORD dwCursor )
{
	g_Neuz.SetDeviceCursor( g_Neuz.m_ahCursor[ dwCursor ] );
}

#endif