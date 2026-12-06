#include "stdafx.h"
#include "MoonVisualRestoreV1.h"
#include "Environment.h"
#include "WeatherAtmosphereV1.h"
extern CEnvironment g_Environment;
extern int g_nMoonVisualKind;
extern float GetMoonVisualBlend();
#include <vector>
#include "defineObj.h"
#include "sfx.h"

#ifdef _DEBUG
#define new DEBUG_NEW
#undef THIS_FILE
static char THIS_FILE[] = __FILE__;
#endif

CSkyBox::CSkyBox()
{
	m_fCloudx=m_fCloudy=0;
	m_fSunAngle=10.0f;
	m_pWorld=NULL;
	if( g_Option.m_nTextureQuality == 0 )
	{
		m_nFall=500;
		//m_nFall=1000;
		//m_nStar=1000;
	}
	else
	if( g_Option.m_nTextureQuality == 1 )
	{
		m_nFall=300;
		//m_nFall=500;
		//m_nStar=500;
	}
	else
	if( g_Option.m_nTextureQuality == 2 )
	{
		m_nFall=300;
		//m_nFall=300;
		//m_nStar=300;
	}
	int i = 0;
for( i = 0; i < m_nFall; i++ )  
	{
		m_vFall[ i ] = D3DXVECTOR3( 0, 0, 0 );
		m_vVelocity[ i ] = D3DXVECTOR3( 0, 0.3f, 0 );
	}
	//for(i=0;i<m_nFall;i++) m_vFall[i]=D3DXVECTOR3(0,0,0);
	//m_bOldSkyBox=TRUE;
	m_bOldSkyBox=FALSE;
	m_nWeather = WEATHER_NONE;
    m_weatherTick=m_weatherSplashTick=GetTickCount();
    m_weatherCounts[0]=m_weatherCounts[1]=m_weatherCounts[2]=0;
    m_weatherRandom=0x24c71b9du; 
//	for(i=0;i<m_nStar;i++) m_vStar[i]=D3DXVECTOR3(0,0,0);
}
CSkyBox::~CSkyBox()
{
	Free();
}
void CSkyBox::Free()
{
}
void CSkyBox::SetWeather( int nWeather, BOOL bOnOff )
{
	if( bOnOff == FALSE )
		m_timerWeather.Set( 0 ); // 내리는 것을 그치게 한다.
	else
		m_timerWeather.Set( MIN( 1 ) ); // 5분간 비나 눈이 내린다.

	if( bOnOff == FALSE )
		m_nWeather = WEATHER_NONE;
	else
	if( m_nWeather != nWeather )
	{
		m_nWeather = nWeather;
		InitFall();
	}
}
void CSkyBox::InitFall()
{
    if(!g_pPlayer)return;
	int i = 0;
for( i = 0; i < m_nFall; i++ ) 
	{
		m_vFall[i].x = g_pPlayer->GetPos().x + ( float( rand() - RAND_MAX / 2 ) / RAND_MAX * 25 );
		m_vFall[i].z = g_pPlayer->GetPos().z + ( float( rand() - RAND_MAX / 2 ) / RAND_MAX * 25 );
		m_vFall[i].y = g_pPlayer->GetPos().y + 10 + ( float( rand() ) / RAND_MAX * 10 );

		if( m_nWeather == WEATHER_RAIN )
		{
			int x = 0;//xRandom( 20 ) - 10;
			int y = -xRandom( 10 ) + -7;
			int z = 0;//xRandom( 20 ) - 10;
			m_vVelocity[ i ] = D3DXVECTOR3( float( x ) / 800, float( y ) / 200 - 0.05f, float( z ) / 800  );
		}
		else
		{
			int x = xRandom( 50 ) - 25;
			int y = -xRandom( 10 );
			int z = xRandom( 50 ) - 25;
			m_vVelocity[ i ] = D3DXVECTOR3( float( x ) / 800, float( y ) / 200 - 0.05f, float( z ) / 800  );
		}
		//m_vVelocity[ i ] = D3DXVECTOR3( 0, float( y ) / 50.0f, 0  );
	}
}
float CSkyBox::WeatherRand()
{
    m_weatherRandom=1664525u*m_weatherRandom+1013904223u;
    return float(m_weatherRandom>>8)/16777216.f;
}
void CSkyBox::ResetNaturalParticle(unsigned i,int type,const D3DXVECTOR3& c)
{
    const float span=type==0?42.f:52.f;
    m_vFall[i]=c+D3DXVECTOR3((WeatherRand()-.5f)*span,3.f+WeatherRand()*22.f,(WeatherRand()-.5f)*span);
    m_vVelocity[i]=D3DXVECTOR3(.5f+WeatherRand()*1.5f,
        type==0?-(10.f+WeatherRand()*8.f):type==1?-(.8f+WeatherRand()*1.8f):(.10f+WeatherRand()*.45f),
        .3f+WeatherRand()*1.1f);
}
void CSkyBox::Process(FLOAT fElapsedTime)
{
    UNUSED_ALWAYS(fElapsedTime);
    const DWORD now=GetTickCount();
    const float dt=WeatherClimateV1::Clamp(float(now-m_weatherTick)*.001f,0.f,.10f);
    m_weatherTick=now;
    CWorld* world=g_pPlayer?g_pPlayer->GetWorld():NULL;
    if(!world
#ifdef __DUNGEON_1118
       ||world->m_bIsIndoor
#endif
       )
    {m_weatherCounts[0]=m_weatherCounts[1]=m_weatherCounts[2]=0;return;}
    m_pWorld=world;
    using namespace WeatherAtmosphereV1;
    const Profile p=MoonPriority(g_Environment.Visual(),GetMoonVisualBlend());
    const unsigned counts[3]={ParticleCount(m_nFall,p.rain,1.5f,800),
        ParticleCount(m_nFall,p.snow,1.25f,800),ParticleCount(m_nFall,p.dust,1.8f,400)};
    const unsigned offsets[3]={0,800,1600};
    const D3DXVECTOR3 center=g_pPlayer->GetPos();
    for(int type=0;type<3;++type)
    {
        for(unsigned j=m_weatherCounts[type];j<counts[type];++j)ResetNaturalParticle(offsets[type]+j,type,center);
        m_weatherCounts[type]=counts[type];
        for(unsigned j=0;j<counts[type];++j)
        {
            const unsigned i=offsets[type]+j;
            D3DXVECTOR3& v=m_vFall[i];
            const float gust=1.f+.22f*sinf(now*.0017f+float(i)*.013f);
            const float wind=(type==0?3.6f:type==1?1.8f:7.5f)*p.wind*gust;
            const D3DXVECTOR3 vel(m_vVelocity[i].x*wind,m_vVelocity[i].y,m_vVelocity[i].z*wind*.45f);
            v+=vel*dt;
            const float dx=v.x-center.x,dz=v.z-center.z;
            if(dx*dx+dz*dz>32.f*32.f || v.y<center.y-8.f||v.y>center.y+32.f||
               !world->VecInWorld(v))
            {ResetNaturalParticle(i,type,center);continue;}
            const float ground=world->GetLandHeight_Fast(v.x,v.z);
            if(v.y<=ground+.06f)
            {
                if(type==0&&now-m_weatherSplashTick>=85u&&dx*dx+dz*dz<180.f)
                {
                    D3DXVECTOR3 splash(v.x,ground+.10f,v.z);
                    CSfx* fx=CreateSfx(g_Neuz.m_pd3dDevice,XI_GEN_RAINCIRCLE01,splash);
                    if(fx){const float size=.11f+WeatherRand()*.16f;fx->SetScale(D3DXVECTOR3(size,size,size));}
                    m_weatherSplashTick=now;
                }
                ResetNaturalParticle(i,type,center);
            }
        }
    }
}
void CSkyBox::Execute()
{
}
#ifdef __CLIENT
extern int g_nMoonVisualKind;
extern DWORD g_dwMoonVisualEpoch;
extern float GetMoonVisualBlend();
#endif
void CSkyBox::Render( CWorld* pWorld, LPDIRECT3DDEVICE9 pd3dDevice )
{
	m_pWorld=pWorld;
	const float moonBlend = GetMoonVisualBlend();
	const int moonVisualKind = g_nMoonVisualKind;
#ifndef __BEAST
	D3DXVECTOR3 vecPos( 0, 0, 0 );
	D3DXVECTOR3 vecLookAt = pWorld->m_pCamera->m_vLookAt;
	D3DXVECTOR3 vecTempLookAt;
	vecLookAt -= pWorld->m_pCamera->GetPos();//m_vPos2;
	float angle1=(float)(atan(vecLookAt.x/vecLookAt.z)*180/3.1415926f);
	if(vecLookAt.z<0) angle1+=180;
	
	// 하늘 출력 
	D3DXMATRIX mat, matWorld;
	float fTemp=-angle1/360.0f;

	D3DXMatrixIdentity( &matWorld );
	pd3dDevice->SetTransform( D3DTS_WORLD, &matWorld );

	D3DXMATRIX  matView;
	
	vecLookAt.z=(float)(sqrt((vecLookAt.x*vecLookAt.x)+(vecLookAt.z*vecLookAt.z)));
	vecLookAt.x=0;
	D3DXMatrixRotationY( &mat,angle1*3.1415926f/180.0f);
	D3DXVec3TransformCoord(  &vecLookAt,  &vecLookAt,  &mat );
	vecLookAt.y+=pWorld->m_pCamera->GetPos().y;//m_vPos2.y;
	vecPos.y+=pWorld->m_pCamera->GetPos().y;//m_vPos2.y;
	vecTempLookAt=vecLookAt;
	D3DXMatrixLookAtLH( &matView, &vecPos, &vecLookAt, &D3DXVECTOR3(0.0f,1.0f,0.0f) );
	matView._41=0;matView._42=0;matView._43=0;
	pd3dDevice->SetTransform( D3DTS_VIEW, &matView );

	pd3dDevice->SetRenderState( D3DRS_CULLMODE, D3DCULL_NONE );

	pd3dDevice->SetRenderState( D3DRS_ZWRITEENABLE, FALSE );
	pd3dDevice->SetRenderState( D3DRS_ZENABLE, FALSE );
	pd3dDevice->SetRenderState( D3DRS_ALPHAFUNC, D3DCMP_ALWAYS );
	pd3dDevice->SetSamplerState( 0, D3DSAMP_MINFILTER, D3DTEXF_LINEAR );		
	pd3dDevice->SetSamplerState( 0, D3DSAMP_MAGFILTER, D3DTEXF_LINEAR );		
	pd3dDevice->SetRenderState( D3DRS_LIGHTING, FALSE );
//	pd3dDevice->SetRenderState( D3DRS_LIGHTING, TRUE );
//	pd3dDevice->SetRenderState( D3DRS_AMBIENT, D3DCOLOR_ARGB( 0,128,128,128) ); //m_dwAmbient );//D3DCOLOR_ARGB( 255,128,128,128) );//D3DCOLOR_ARGB( 255,50,50,70) );
	pd3dDevice->SetFVF( D3DFVF_D3DSKYBOXVERTEX );
	pd3dDevice->SetVertexShader( NULL );

	D3DXMATRIX matProj, matProj2;
	pd3dDevice->GetTransform( D3DTS_PROJECTION, &matProj2 );
	D3DXMatrixPerspectiveFovLH( &matProj, D3DX_PI/4.0f, 1.0f, 0.1f, 300.0f );
	pd3dDevice->SetTransform( D3DTS_PROJECTION, &matProj );
	pd3dDevice->GetTransform( D3DTS_VIEW, &matView );
	mat=matView;

	pd3dDevice->SetRenderState( D3DRS_ALPHABLENDENABLE,   TRUE );
	pd3dDevice->SetTextureStageState( 0, D3DTSS_COLOROP,   D3DTOP_SELECTARG1);
	pd3dDevice->SetTextureStageState( 0, D3DTSS_COLORARG1,   D3DTA_TEXTURE);
	pd3dDevice->SetTextureStageState( 0, D3DTSS_ALPHAARG1,   D3DTA_DIFFUSE);
	pd3dDevice->SetTextureStageState( 0, D3DTSS_ALPHAARG2,   D3DTA_TFACTOR);
	pd3dDevice->SetTextureStageState( 0, D3DTSS_ALPHAOP,   D3DTOP_MODULATE);
	pd3dDevice->SetTextureStageState( 1, D3DTSS_COLOROP,   D3DTOP_DISABLE);
	pd3dDevice->SetTextureStageState( 1, D3DTSS_ALPHAOP,   D3DTOP_DISABLE);
	pd3dDevice->SetRenderState( D3DRS_SRCBLEND,  D3DBLEND_SRCALPHA );
	pd3dDevice->SetRenderState( D3DRS_DESTBLEND, D3DBLEND_INVSRCALPHA );

	pd3dDevice->SetTransform( D3DTS_VIEW, &mat);
	pd3dDevice->SetTransform( D3DTS_PROJECTION, &matProj2 );

	// 병풍 하늘 출력 
/*
	pd3dDevice->SetRenderState( D3DRS_FOGENABLE, FALSE );
	pd3dDevice->SetRenderState( D3DRS_FOGENABLE, TRUE );
	DWORD dwColor = CWorld::GetDiffuseColor();
	pd3dDevice->SetRenderState( D3DRS_FOGCOLOR,  dwColor );//CWorld::m_dwBgColor ) ;//CWorld::m_dwBgColor );
	pd3dDevice->SetRenderState( D3DRS_FOGSTART,   FtoDW(29.0f) );
	pd3dDevice->SetRenderState( D3DRS_FOGEND,     FtoDW(100.0f) );
*/	
	pd3dDevice->SetStreamSource( 0, m_pSideSkyBoxVB, 0, sizeof( D3DSKYBOXVERTEX ) );
	pd3dDevice->SetRenderState( D3DRS_TEXTUREFACTOR, D3DCOLOR_ARGB( 255, 0, 0, 0 ) );
	// 시간에 따라 하늘 텍스쳐를 자연스럽게 바꿔치기한다.
	if(g_GameTimer.m_nHour<6) 
	{
		pd3dDevice->SetTexture( 0, m_pSkyBoxTexture3);
		//pd3dDevice->DrawPrimitive( D3DPT_TRIANGLESTRIP, 0, 85 );//56);
		pd3dDevice->DrawPrimitive( D3DPT_TRIANGLELIST, 0, 348 / 3 );
	}
	else
	if(g_GameTimer.m_nHour == 6) 
	{
		pd3dDevice->SetRenderState( D3DRS_TEXTUREFACTOR, D3DCOLOR_ARGB( 255-(g_GameTimer.m_nMin*255/59), 0, 0, 0 ) );
		pd3dDevice->SetTexture( 0, m_pSkyBoxTexture3);
		//pd3dDevice->DrawPrimitive( D3DPT_TRIANGLESTRIP, 0, 85 );// 56);
		pd3dDevice->DrawPrimitive( D3DPT_TRIANGLELIST, 0, 348 / 3 );

		pd3dDevice->SetRenderState( D3DRS_TEXTUREFACTOR, D3DCOLOR_ARGB( g_GameTimer.m_nMin*255/59, 0, 0, 0 ) );
		pd3dDevice->SetTexture( 0, m_pSkyBoxTexture);
		//pd3dDevice->DrawPrimitive( D3DPT_TRIANGLESTRIP, 0, 85 );//56);
		pd3dDevice->DrawPrimitive( D3DPT_TRIANGLELIST, 0, 348 / 3 );
	}
	else 
	if(g_GameTimer.m_nHour < 17) 
	{
		pd3dDevice->SetTexture( 0, m_pSkyBoxTexture);
		//pd3dDevice->DrawPrimitive( D3DPT_TRIANGLESTRIP, 0, 85 );//56);
		pd3dDevice->DrawPrimitive( D3DPT_TRIANGLELIST, 0, 348 / 3 );
	}
	else 
	if(g_GameTimer.m_nHour == 17 || g_GameTimer.m_nHour == 18 ) 
	{
		int nMin = g_GameTimer.m_nHour == 17 ? g_GameTimer.m_nMin : g_GameTimer.m_nMin + 60;
		pd3dDevice->SetRenderState( D3DRS_TEXTUREFACTOR, D3DCOLOR_ARGB( 255-(nMin*255/119), 0, 0, 0 ) );
		pd3dDevice->SetTexture( 0, m_pSkyBoxTexture);
		//pd3dDevice->DrawPrimitive( D3DPT_TRIANGLESTRIP, 0, 85 );//56);
		pd3dDevice->DrawPrimitive( D3DPT_TRIANGLELIST, 0, 348 / 3 );
		pd3dDevice->SetRenderState( D3DRS_TEXTUREFACTOR, D3DCOLOR_ARGB( nMin*255/119, 0, 0, 0 ) );
		pd3dDevice->SetTexture( 0, m_pSkyBoxTexture2);
		//pd3dDevice->DrawPrimitive( D3DPT_TRIANGLESTRIP, 0, 85 );//56);
		pd3dDevice->DrawPrimitive( D3DPT_TRIANGLELIST, 0, 348 / 3 );
	}
	else 
	if(g_GameTimer.m_nHour == 19) 
	{
		pd3dDevice->SetRenderState( D3DRS_TEXTUREFACTOR, D3DCOLOR_ARGB( 255-(g_GameTimer.m_nMin*255/59), 0, 0, 0 ) );
		pd3dDevice->SetTexture( 0, m_pSkyBoxTexture2);
		//pd3dDevice->DrawPrimitive( D3DPT_TRIANGLESTRIP, 0, 85 );//56);
		pd3dDevice->DrawPrimitive( D3DPT_TRIANGLELIST, 0, 348 / 3 );
		pd3dDevice->SetRenderState( D3DRS_TEXTUREFACTOR, D3DCOLOR_ARGB( g_GameTimer.m_nMin*255/59, 0, 0, 0 ) );
		pd3dDevice->SetTexture( 0, m_pSkyBoxTexture3);
		//pd3dDevice->DrawPrimitive( D3DPT_TRIANGLESTRIP, 0, 85 );//56);
		pd3dDevice->DrawPrimitive( D3DPT_TRIANGLELIST, 0, 348 / 3 );
	}
	else 
	{
		pd3dDevice->SetTexture( 0, m_pSkyBoxTexture3);
		//pd3dDevice->DrawPrimitive( D3DPT_TRIANGLESTRIP, 0, 85 );//56);
		pd3dDevice->DrawPrimitive( D3DPT_TRIANGLELIST, 0, 348 / 3 );
	}
	// 자붕 하늘 출력 
    const WeatherClimateV1::Profile weather=WeatherClimateV1::MoonPriority(g_Environment.Visual(),moonBlend);
    const float stormLight=(g_Environment.Kind()==WeatherClimateV1::Stormy)?
        WeatherAtmosphereV1::StormLight(GetTickCount64())*(1.f-moonBlend):0.f;
    if(weather.cloud>.12f && moonBlend<.999f)
    {
        const BYTE opacity=(BYTE)(WeatherClimateV1::Clamp(weather.cloud*.50f,0.f,.50f)*255.f);
        const float daylight=(g_GameTimer.m_nHour>=7&&g_GameTimer.m_nHour<=17)?1.f:.43f;
        const DWORD tint=D3DCOLOR_ARGB(opacity,
            (BYTE)(255*WeatherClimateV1::Clamp(weather.skyR*daylight+stormLight,0,1)),
            (BYTE)(255*WeatherClimateV1::Clamp(weather.skyG*daylight+stormLight,0,1)),
            (BYTE)(255*WeatherClimateV1::Clamp(weather.skyB*daylight+stormLight,0,1)));
        pd3dDevice->SetRenderState(D3DRS_TEXTUREFACTOR,tint);
        pd3dDevice->SetTextureStageState(0,D3DTSS_COLORARG1,D3DTA_TFACTOR);
        pd3dDevice->DrawPrimitive(D3DPT_TRIANGLELIST,0,348/3);
        pd3dDevice->SetTextureStageState(0,D3DTSS_COLORARG1,D3DTA_TEXTURE);
    }
	if( moonBlend > 0.001f )
	{
		pd3dDevice->SetRenderState( D3DRS_TEXTUREFACTOR,
			D3DCOLOR_ARGB( (BYTE)(255.0f * moonBlend), 0, 0, 0 ) );
		pd3dDevice->SetTexture( 0, m_pSkyBoxTexture3 );
		pd3dDevice->DrawPrimitive( D3DPT_TRIANGLELIST, 0, 348 / 3 );
        // Color wash is restricted to the sky; terrain and HUD retain
        // their existing lighting and compositing paths.
        const DWORD skyTint=moonVisualKind==1
            ? D3DCOLOR_ARGB((BYTE)(108.0f*moonBlend),22,64,162)
            : D3DCOLOR_ARGB((BYTE)(104.0f*moonBlend),74,74,74);
        pd3dDevice->SetRenderState(D3DRS_TEXTUREFACTOR,skyTint);
        pd3dDevice->SetTextureStageState(0,D3DTSS_COLORARG1,D3DTA_TFACTOR);
        pd3dDevice->DrawPrimitive(D3DPT_TRIANGLELIST,0,348/3);
        pd3dDevice->SetTextureStageState(0,D3DTSS_COLORARG1,D3DTA_TEXTURE);
	}
//	pd3dDevice->SetTexture( 0, m_pSkyBoxTexture);
//	pd3dDevice->DrawPrimitive( D3DPT_TRIANGLESTRIP, 0, 56);
///	pd3dDevice->DrawPrimitive( D3DPT_TRIANGLEFAN, 58, 28);
//	pWorld->SetFogEnable(pd3dDevice,FALSE); 
//	pd3dDevice->SetRenderState( D3DRS_FOGSTART,   FtoDW(50.0f) );
//	pd3dDevice->SetRenderState( D3DRS_FOGEND,     FtoDW(100.0f) );
	// 높은 구름 UV 스크롤 
	D3DXMatrixIdentity( &mat );
	static float m_fCloud_u1 = 0;
	static float m_fCloud_v1 = 0;
	mat._31 = m_fCloud_u1;
	mat._32 = m_fCloud_v1;
    static DWORD cloudTick=GetTickCount();
    const DWORD now=GetTickCount();
    const float dt=WeatherClimateV1::Clamp(float(now-cloudTick)*.001f,0.f,.10f);cloudTick=now;
    m_fCloud_u1=fmodf(m_fCloud_u1+dt*(.002f+.018f*weather.wind),1.f);
    m_fCloud_v1=fmodf(m_fCloud_v1+dt*(.001f+.007f*weather.wind),1.f);
	pd3dDevice->SetTransform( D3DTS_TEXTURE0, &mat );
	pd3dDevice->SetTextureStageState( 0, D3DTSS_TEXTURETRANSFORMFLAGS, D3DTTFF_COUNT2 );

	pd3dDevice->SetStreamSource( 0, m_pTopSkyBoxVB, 0, sizeof( D3DSKYBOXVERTEX ) );

	pd3dDevice->SetRenderState( D3DRS_TEXTUREFACTOR, D3DCOLOR_ARGB( 255, 0, 0, 0 ) );
	if( g_GameTimer.m_nHour < 6 ) 
	{
		pd3dDevice->SetTexture( 0, m_pCloudTexture3);
		pd3dDevice->DrawPrimitive( D3DPT_TRIANGLEFAN, 0, 28);
	}
	else 
	if( g_GameTimer.m_nHour == 6 ) 
	{
		pd3dDevice->SetRenderState( D3DRS_TEXTUREFACTOR, D3DCOLOR_ARGB( 255-(g_GameTimer.m_nMin*255/59), 0, 0, 0 ) );
		pd3dDevice->SetTexture( 0, m_pCloudTexture3);
		pd3dDevice->DrawPrimitive( D3DPT_TRIANGLEFAN, 0, 28);
		pd3dDevice->SetRenderState( D3DRS_TEXTUREFACTOR, D3DCOLOR_ARGB( g_GameTimer.m_nMin*255/59, 0, 0, 0 ) );
		pd3dDevice->SetTexture( 0, m_pCloudTexture);
		pd3dDevice->DrawPrimitive( D3DPT_TRIANGLEFAN, 0, 28);
	//	TRACE("%d\n",g_GameTimer.m_nMin*255/59 );
	}
	else 
	if( g_GameTimer.m_nHour < 17 ) 
	{
		pd3dDevice->SetRenderState( D3DRS_TEXTUREFACTOR, D3DCOLOR_ARGB( 255, 0, 0, 0 ) );
		pd3dDevice->SetTexture( 0, m_pCloudTexture);
		pd3dDevice->DrawPrimitive( D3DPT_TRIANGLEFAN, 0, 28);
	}
	else 
	if( g_GameTimer.m_nHour == 17 || g_GameTimer.m_nHour == 18 ) 
	{
		int nMin = g_GameTimer.m_nHour == 17 ? g_GameTimer.m_nMin : g_GameTimer.m_nMin + 60;
		pd3dDevice->SetRenderState( D3DRS_TEXTUREFACTOR, D3DCOLOR_ARGB( 255-(nMin*255/119), 0, 0, 0 ) );
		pd3dDevice->SetTexture( 0, m_pCloudTexture);
		pd3dDevice->DrawPrimitive( D3DPT_TRIANGLEFAN, 0, 28);
		pd3dDevice->SetRenderState( D3DRS_TEXTUREFACTOR, D3DCOLOR_ARGB( nMin*255/119, 0, 0, 0 ) );
		pd3dDevice->SetTexture( 0, m_pCloudTexture2);
		pd3dDevice->DrawPrimitive( D3DPT_TRIANGLEFAN, 0, 28);
	}
	else 
	if( g_GameTimer.m_nHour == 19 ) 
	{
/*		else if(g_GameTimer.m_nHour==17) {
		pd3dDevice->SetRenderState( D3DRS_TEXTUREFACTOR, D3DCOLOR_ARGB( 255-(g_GameTimer.m_nMin*255/59), 0, 0, 0 ) );
		pd3dDevice->SetTexture( 0, m_pCloudTexture);
		pd3dDevice->DrawPrimitive( D3DPT_TRIANGLEFAN, 0, 28);
		pd3dDevice->SetRenderState( D3DRS_TEXTUREFACTOR, D3DCOLOR_ARGB( g_GameTimer.m_nMin*255/59, 0, 0, 0 ) );
		pd3dDevice->SetTexture( 0, m_pCloudTexture2);
		pd3dDevice->DrawPrimitive( D3DPT_TRIANGLEFAN, 0, 28);
	}
	else if(g_GameTimer.m_nHour==18) {
	*/
		pd3dDevice->SetRenderState( D3DRS_TEXTUREFACTOR, D3DCOLOR_ARGB( 255-(g_GameTimer.m_nMin*255/59), 0, 0, 0 ) );
		pd3dDevice->SetTexture( 0, m_pCloudTexture2 );
		pd3dDevice->DrawPrimitive( D3DPT_TRIANGLEFAN, 0, 28 );
		pd3dDevice->SetRenderState( D3DRS_TEXTUREFACTOR, D3DCOLOR_ARGB( g_GameTimer.m_nMin*255/59, 0, 0, 0 ) );
		pd3dDevice->SetTexture( 0, m_pCloudTexture3 );
		pd3dDevice->DrawPrimitive( D3DPT_TRIANGLEFAN, 0, 28 );
	}
	else 
	{
		pd3dDevice->SetTexture( 0, m_pCloudTexture3 );
		pd3dDevice->DrawPrimitive( D3DPT_TRIANGLEFAN, 0, 28);
	}	
	// 높은 구름 
    if(weather.cloud>.20f&&moonBlend<.999f)
    {
        D3DXMATRIX layer;D3DXMatrixIdentity(&layer);
        layer._11=1.45f;layer._22=1.45f;
        layer._31=m_fCloud_u1*1.7f;layer._32=m_fCloud_v1*.65f;
        pd3dDevice->SetTransform(D3DTS_TEXTURE0,&layer);
        pd3dDevice->SetRenderState(D3DRS_TEXTUREFACTOR,D3DCOLOR_ARGB((BYTE)(weather.cloud*154.f),255,255,255));
        pd3dDevice->SetTexture(0,(g_GameTimer.m_nHour>=7&&g_GameTimer.m_nHour<=17)?m_pCloudTexture:m_pCloudTexture3);
        pd3dDevice->DrawPrimitive(D3DPT_TRIANGLEFAN,0,28);
        pd3dDevice->SetTransform(D3DTS_TEXTURE0,&mat);
    }
	if( moonBlend > 0.001f )
	{
		pd3dDevice->SetRenderState( D3DRS_TEXTUREFACTOR,
			D3DCOLOR_ARGB( (BYTE)(255.0f * moonBlend), 0, 0, 0 ) );
		pd3dDevice->SetTexture( 0, m_pCloudTexture3 );
		pd3dDevice->DrawPrimitive( D3DPT_TRIANGLEFAN, 0, 28 );
	}
	pd3dDevice->SetRenderState( D3DRS_TEXTUREFACTOR, D3DCOLOR_ARGB( 255, 255, 255, 255 ) );
//	pd3dDevice->SetTexture( 0, m_pCloudTexture);
//	pd3dDevice->DrawPrimitive( D3DPT_TRIANGLEFAN, 0, 28);
	pd3dDevice->SetTextureStageState( 0, D3DTSS_TEXTURETRANSFORMFLAGS, D3DTTFF_DISABLE );

//	if( g_GameTimer.GetSunPercent() )
	m_fSunAngle = g_GameTimer.m_nHour*60+g_GameTimer.m_nMin-720.0f+((float)g_GameTimer.m_nSec/60.0f);
	m_fSunAngle = -(float)(m_fSunAngle*m_fSunAngle)/2500.0f+45.0f;
//	if(m_fSunAngle>-20.0f)
	{
#ifdef __YMOON_1019
		if( MoonVisualRestoreV1::Visible(g_GameTimer.m_nHour,moonBlend) )
		{
            const int nS=MoonVisualRestoreV1::MoonHour(g_GameTimer.m_nHour);

			CTimeSpan cp( 0, nS, g_GameTimer.m_nMin, g_GameTimer.m_nSec );

			LONG nSec = cp.GetTotalSeconds();

			m_fSunAngle = (nSec*0.00015f)+-90;
            // Preserve the native lunar orbit, including midnight, once
            // the approved event transition finishes.
            m_fSunAngle=MoonVisualRestoreV1::Angle(m_fSunAngle,g_GameTimer.m_nHour,moonBlend);
			D3DXMatrixRotationX( &mat,m_fSunAngle);
			
			pd3dDevice->SetRenderState( D3DRS_ALPHABLENDENABLE, TRUE );
			pd3dDevice->SetRenderState(D3DRS_SRCBLEND, D3DBLEND_SRCALPHA);
			pd3dDevice->SetRenderState(D3DRS_DESTBLEND, D3DBLEND_ONE);
			
			pd3dDevice->SetTextureStageState(0, D3DTSS_ALPHAARG1, D3DTA_TEXTURE);
			pd3dDevice->SetTextureStageState(0, D3DTSS_ALPHAARG2, D3DTA_DIFFUSE);
			pd3dDevice->SetTextureStageState(0, D3DTSS_ALPHAOP,   D3DTOP_MODULATE);
			
			pd3dDevice->SetTextureStageState(0, D3DTSS_COLORARG1, D3DTA_DIFFUSE);
			pd3dDevice->SetTextureStageState(0, D3DTSS_COLORARG2, D3DTA_TEXTURE);
			pd3dDevice->SetTextureStageState(0, D3DTSS_COLOROP,   D3DTOP_MODULATE);
			pd3dDevice->SetFVF( D3DFVF_D3DSUNVERTEX );
			
			pd3dDevice->SetStreamSource( 0, m_pSunVB, 0, sizeof( D3DSUNVERTEX ) );
			pd3dDevice->SetTexture( 0, m_pMoonTexture[0]);
            // The native radial sprite forms a soft halo around the
            // detailed lunar art. A grayscale derivative preserves craters.
			// Regular night keeps its original small, single-pass moon.
			const int passes = moonBlend > 0.001f ? 2 : 1;
			const float eventHalf = moonVisualKind == 2 ? 6.75f : 4.5f;
			const float coreHalf = 2.0f + (eventHalf - 2.0f) * moonBlend;
			for( int pass = 0; pass < passes; ++pass )
			{
				const BOOL halo = moonBlend > 0.001f && pass == 0;
				const float half = halo ? coreHalf * 1.40f : coreHalf;
				D3DSUNVERTEX* pVB;
				if( FAILED( m_pSunVB->Lock( 0, 0, (void**)&pVB, 0 ) ) )
					break;
				pVB[0].p=D3DXVECTOR3(-half, half,30.0f); pVB[0].tu1=0.0f; pVB[0].tv1=0.0f;
				pVB[1].p=D3DXVECTOR3( half, half,30.0f); pVB[1].tu1=1.0f; pVB[1].tv1=0.0f;
				pVB[2].p=D3DXVECTOR3( half,-half,30.0f); pVB[2].tu1=1.0f; pVB[2].tv1=1.0f;
				pVB[3].p=D3DXVECTOR3(-half,-half,30.0f); pVB[3].tu1=0.0f; pVB[3].tv1=1.0f;
				for( int corner = 0; corner < 4; ++corner )
					D3DXVec3TransformCoord( &pVB[corner].p, &pVB[corner].p, &mat );
                const BYTE coreAlpha=(BYTE)MoonVisualRestoreV1::CoreAlpha(g_GameTimer.m_nHour,moonBlend);
				const BYTE moonAlpha = halo ? (BYTE)((moonVisualKind == 1 ? 72.0f : 100.0f) * moonBlend) : coreAlpha;
                const bool blueVisual=moonVisualKind==1&&moonBlend>0.001f;
                const bool superVisual=moonVisualKind==2&&moonBlend>0.001f;
                const auto tint=MoonVisualRestoreV1::ParticleColor(moonVisualKind);
                const BYTE red=blueVisual?(BYTE)(255.0f-100.0f*moonBlend):255;
                const BYTE green=blueVisual?(BYTE)(255.0f-50.0f*moonBlend):255;
                const DWORD moonColor=halo?D3DCOLOR_ARGB(moonAlpha,tint.red,tint.green,tint.blue):
                    D3DCOLOR_ARGB(moonAlpha,red,green,255);
                pVB[0].c=pVB[1].c=pVB[2].c=pVB[3].c=moonColor;
                m_pSunVB->Unlock();
                if(halo)
                {
                    pd3dDevice->SetTexture(0,m_pSunTexture);
                    pd3dDevice->DrawPrimitive(D3DPT_TRIANGLEFAN,0,2);
                    continue;
                }
                pd3dDevice->SetTexture(0,m_pMoonTexture[0]);
                if(superVisual&&m_pMoonTexture[1])
                {
                    // Crossfade native and neutral texture in the same
                    // additive pass; restore normal color at event end.
                    const BYTE normalAlpha=(BYTE)(coreAlpha*(1.0f-moonBlend));
                    const BYTE silverAlpha=(BYTE)(coreAlpha*moonBlend);
                    for(int layer=0;layer<2;++layer)
                    {
                        const BYTE alpha=layer?silverAlpha:normalAlpha;
                        if(!alpha)continue;
                        D3DSUNVERTEX* v=NULL;
                        if(FAILED(m_pSunVB->Lock(0,0,(void**)&v,0)))continue;
                        v[0].c=v[1].c=v[2].c=v[3].c=D3DCOLOR_ARGB(alpha,255,255,255);
                        m_pSunVB->Unlock();
                        pd3dDevice->SetTexture(0,m_pMoonTexture[layer]);
                        pd3dDevice->DrawPrimitive(D3DPT_TRIANGLEFAN,0,2);
                    }
                }
                else
                    pd3dDevice->DrawPrimitive(D3DPT_TRIANGLEFAN,0,2);
            }
		}
		if( moonBlend <= 0.001f && (g_GameTimer.m_nHour >= 7 ) && ( g_GameTimer.m_nHour <= 17 ) )
		{
			D3DSUNVERTEX* pVB;
			m_pSunVB->Lock( 0, 0, (void**)&pVB, 0 );
			
			pVB[0].p=D3DXVECTOR3( -1.0f, 1.0f,30.0f); pVB[0].tu1=0.0f; pVB[0].tv1=0.0f;
			pVB[1].p=D3DXVECTOR3(  1.0f, 1.0f,30.0f); pVB[1].tu1=1.0f; pVB[1].tv1=0.0f;
			pVB[2].p=D3DXVECTOR3(  1.0f,-1.0f,30.0f); pVB[2].tu1=1.0f; pVB[2].tv1=1.0f;
			pVB[3].p=D3DXVECTOR3( -1.0f,-1.0f,30.0f); pVB[3].tu1=0.0f; pVB[3].tv1=1.0f;

			int nS = g_GameTimer.m_nHour;

			CTimeSpan cp( 0, nS, g_GameTimer.m_nMin, g_GameTimer.m_nSec );

			LONG nSec = cp.GetTotalSeconds();

			m_fSunAngle = (nSec*0.00015f)+-90;
			D3DXMatrixRotationX( &mat,m_fSunAngle);
			/*
			D3DXMatrixRotationX( &mat, m_fSunAngle*0.9f );
			D3DXMatrixRotationX( &mat,-m_fSunAngle*3.1415926f/180.0f);
			D3DXMatrixRotationX( &mat,(nSec*0.00015f)+-270);
			*/
			//D3DXMatrixRotationX( &mat,timeGetTime()/9000.0f);
	//		D3DXMatrixRotationX( &mat,-m_fSunAngle*3.1415926f/180.0f);
			D3DXVec3TransformCoord(&pVB[0].p,&pVB[0].p,&mat);
			D3DXVec3TransformCoord(&pVB[1].p,&pVB[1].p,&mat);
			D3DXVec3TransformCoord(&pVB[2].p,&pVB[2].p,&mat);
			D3DXVec3TransformCoord(&pVB[3].p,&pVB[3].p,&mat);
			//	pVB[0].p.y+=pWorld->m_pCamera->m_vPos2.y;///1.5f;
			//	pVB[1].p.y+=pWorld->m_pCamera->m_vPos2.y;///1.5f;
			//	pVB[2].p.y+=pWorld->m_pCamera->m_vPos2.y;///1.5f;
			//	pVB[3].p.y+=pWorld->m_pCamera->m_vPos2.y;///1.5f;
			pVB[0].c=pVB[1].c=pVB[2].c=pVB[3].c=D3DCOLOR_ARGB(255,255,255,255);
			
			m_pSunVB->Unlock();
			
			
			pd3dDevice->SetRenderState( D3DRS_ALPHABLENDENABLE,   TRUE );
			pd3dDevice->SetTextureStageState( 0, D3DTSS_COLOROP,   D3DTOP_MODULATE);
			pd3dDevice->SetTextureStageState( 0, D3DTSS_COLORARG1,   D3DTA_TEXTURE);
			pd3dDevice->SetTextureStageState( 0, D3DTSS_COLORARG2,   D3DTA_DIFFUSE);
			pd3dDevice->SetTextureStageState( 0, D3DTSS_ALPHAOP,   D3DTOP_DISABLE);
			pd3dDevice->SetTextureStageState( 1, D3DTSS_COLOROP,   D3DTOP_DISABLE);
			pd3dDevice->SetTextureStageState( 1, D3DTSS_ALPHAOP,   D3DTOP_DISABLE);
			pd3dDevice->SetRenderState( D3DRS_SRCBLEND,  D3DBLEND_ONE );
			pd3dDevice->SetRenderState( D3DRS_DESTBLEND, D3DBLEND_ONE );
			pd3dDevice->SetFVF( D3DFVF_D3DSUNVERTEX );
		
			/*
			pd3dDevice->SetRenderState( D3DRS_ALPHABLENDENABLE,   TRUE );
			pd3dDevice->SetTextureStageState( 0, D3DTSS_COLOROP,   D3DTOP_MODULATE);
			pd3dDevice->SetTextureStageState( 0, D3DTSS_COLORARG1,   D3DTA_TEXTURE);
			pd3dDevice->SetTextureStageState( 0, D3DTSS_COLORARG2,   D3DTA_DIFFUSE);
			pd3dDevice->SetTextureStageState( 0, D3DTSS_ALPHAOP,   D3DTOP_MODULATE);
			pd3dDevice->SetTextureStageState( 0, D3DTSS_ALPHAARG1,   D3DTA_TEXTURE);
			pd3dDevice->SetTextureStageState( 0, D3DTSS_ALPHAARG2,   D3DTA_DIFFUSE);
			pd3dDevice->SetTextureStageState( 1, D3DTSS_COLOROP,   D3DTOP_DISABLE);
			pd3dDevice->SetTextureStageState( 1, D3DTSS_ALPHAOP,   D3DTOP_DISABLE);
			*/
			pd3dDevice->SetStreamSource( 0, m_pSunVB, 0, sizeof( D3DSUNVERTEX ) );
			pd3dDevice->SetTexture( 0, m_pSunTexture);
			pd3dDevice->DrawPrimitive( D3DPT_TRIANGLEFAN, 0, 2);	
			
			//////////////////////////////////////////////////////////////////////////
			// 태양 출력 2
			//////////////////////////////////////////////////////////////////////////
			
			pd3dDevice->GetTransform( D3DTS_VIEW, &matView );
			matView._41=0.0f;
			matView._42=0.0f;
			matView._43=0.0f;
			pd3dDevice->SetTransform( D3DTS_VIEW, &matView );
			
			pd3dDevice->SetTextureStageState( 0, D3DTSS_COLOROP,   D3DTOP_MODULATE);
			pd3dDevice->SetTextureStageState( 0, D3DTSS_COLORARG1,   D3DTA_TEXTURE);
			pd3dDevice->SetTextureStageState( 0, D3DTSS_COLORARG2,   D3DTA_DIFFUSE);
			pd3dDevice->SetTextureStageState( 0, D3DTSS_ALPHAOP,   D3DTOP_DISABLE);
			pd3dDevice->SetTextureStageState( 1, D3DTSS_COLOROP,   D3DTOP_DISABLE);
			pd3dDevice->SetTextureStageState( 1, D3DTSS_ALPHAOP,   D3DTOP_DISABLE);
			//	pd3dDevice->SetRenderState( D3DRS_SRCBLEND,  D3DBLEND_SRCALPHA );
			//	pd3dDevice->SetRenderState( D3DRS_DESTBLEND, D3DBLEND_INVSRCALPHA );
			pd3dDevice->SetRenderState( D3DRS_SRCBLEND,  D3DBLEND_ONE );
			pd3dDevice->SetRenderState( D3DRS_DESTBLEND, D3DBLEND_ONE );
			pd3dDevice->SetFVF( D3DFVF_D3DSUNVERTEX );
			
			pd3dDevice->SetStreamSource( 0, m_pStarVB, 0, sizeof( D3DSUNVERTEX ) );
			//	pd3dDevice->SetTexture( 0, NULL);
			
			m_pLensFlareVB[0]->Lock( 0, 0, (void**)&pVB, 0 );
			pVB[0].p=D3DXVECTOR3( -5.0f, 5.0f,0.0f); pVB[0].tu1=0.0f; pVB[0].tv1=0.0f;
			pVB[1].p=D3DXVECTOR3(  5.0f, 5.0f,0.0f); pVB[1].tu1=1.0f; pVB[1].tv1=0.0f;
			pVB[2].p=D3DXVECTOR3(  5.0f,-5.0f,0.0f); pVB[2].tu1=1.0f; pVB[2].tv1=1.0f;
			pVB[3].p=D3DXVECTOR3( -5.0f,-5.0f,0.0f); pVB[3].tu1=0.0f; pVB[3].tv1=1.0f;
			pVB[0].c=pVB[1].c=pVB[2].c=pVB[3].c=D3DCOLOR_ARGB(255,255,255,255);
			m_pLensFlareVB[0]->Unlock();
			
			D3DXMatrixRotationX( &mat,m_fSunAngle);
			matWorld._43=30;
			D3DXMatrixMultiply(&matWorld,&matWorld,&mat);
			
			D3DXMATRIX  matView2,matView3,matWorld2;
			matView3=matWorld;
			
			pd3dDevice->GetTransform( D3DTS_VIEW, &matView2 );
			pd3dDevice->GetTransform( D3DTS_WORLD, &matWorld2 );
			D3DXMatrixInverse(&matView2,&fTemp,&matView2);
			matWorld=matView2;
			matWorld._41=matView3._41;matWorld._42=matView3._42;matWorld._43=matView3._43;
			
			pd3dDevice->SetTransform( D3DTS_WORLD, &matWorld );
			
			pd3dDevice->SetTextureStageState( 0, D3DTSS_COLOROP,   D3DTOP_MODULATE);
			pd3dDevice->SetTextureStageState( 0, D3DTSS_COLORARG1,   D3DTA_TEXTURE);
			pd3dDevice->SetTextureStageState( 0, D3DTSS_COLORARG2,   D3DTA_DIFFUSE);
			pd3dDevice->SetTextureStageState( 0, D3DTSS_ALPHAOP,   D3DTOP_MODULATE);
			pd3dDevice->SetTextureStageState( 0, D3DTSS_ALPHAARG1,   D3DTA_TEXTURE);
			pd3dDevice->SetTextureStageState( 0, D3DTSS_ALPHAARG2,   D3DTA_DIFFUSE);
			pd3dDevice->SetRenderState( D3DRS_SRCBLEND,  D3DBLEND_SRCALPHA );
			pd3dDevice->SetRenderState( D3DRS_DESTBLEND, D3DBLEND_INVSRCALPHA );
			pd3dDevice->SetFVF( D3DFVF_D3DSUNVERTEX );
			pd3dDevice->SetStreamSource( 0, m_pLensFlareVB[0], 0, sizeof( D3DSUNVERTEX ) );
			pd3dDevice->SetTexture( 0, m_pSunTexture2);
			pd3dDevice->DrawPrimitive( D3DPT_TRIANGLEFAN, 0, 2);
			pd3dDevice->SetTransform( D3DTS_WORLD, &matWorld2 );
		}

#else __YMOON_1019
		//////////////////////////////////////////////////////////////////////////
		// 태양 출력 1
		//////////////////////////////////////////////////////////////////////////

		D3DSUNVERTEX* pVB;
		m_pSunVB->Lock( 0, 0, (void**)&pVB, 0 );

		pVB[0].p=D3DXVECTOR3( -1.0f, 1.0f,30.0f); pVB[0].tu1=0.0f; pVB[0].tv1=0.0f;
		pVB[1].p=D3DXVECTOR3(  1.0f, 1.0f,30.0f); pVB[1].tu1=1.0f; pVB[1].tv1=0.0f;
		pVB[2].p=D3DXVECTOR3(  1.0f,-1.0f,30.0f); pVB[2].tu1=1.0f; pVB[2].tv1=1.0f;
		pVB[3].p=D3DXVECTOR3( -1.0f,-1.0f,30.0f); pVB[3].tu1=0.0f; pVB[3].tv1=1.0f;
		D3DXMatrixRotationX( &mat,-m_fSunAngle*3.1415926f/180.0f);
		D3DXVec3TransformCoord(&pVB[0].p,&pVB[0].p,&mat);
		D3DXVec3TransformCoord(&pVB[1].p,&pVB[1].p,&mat);
		D3DXVec3TransformCoord(&pVB[2].p,&pVB[2].p,&mat);
		D3DXVec3TransformCoord(&pVB[3].p,&pVB[3].p,&mat);
	//	pVB[0].p.y+=pWorld->m_pCamera->m_vPos2.y;///1.5f;
	//	pVB[1].p.y+=pWorld->m_pCamera->m_vPos2.y;///1.5f;
	//	pVB[2].p.y+=pWorld->m_pCamera->m_vPos2.y;///1.5f;
	//	pVB[3].p.y+=pWorld->m_pCamera->m_vPos2.y;///1.5f;
		pVB[0].c=pVB[1].c=pVB[2].c=pVB[3].c=D3DCOLOR_ARGB(255,255,255,255);

		m_pSunVB->Unlock();
		
		pd3dDevice->SetRenderState( D3DRS_ALPHABLENDENABLE,   TRUE );
		pd3dDevice->SetTextureStageState( 0, D3DTSS_COLOROP,   D3DTOP_MODULATE);
		pd3dDevice->SetTextureStageState( 0, D3DTSS_COLORARG1,   D3DTA_TEXTURE);
		pd3dDevice->SetTextureStageState( 0, D3DTSS_COLORARG2,   D3DTA_DIFFUSE);
		pd3dDevice->SetTextureStageState( 0, D3DTSS_ALPHAOP,   D3DTOP_DISABLE);
		pd3dDevice->SetTextureStageState( 1, D3DTSS_COLOROP,   D3DTOP_DISABLE);
		pd3dDevice->SetTextureStageState( 1, D3DTSS_ALPHAOP,   D3DTOP_DISABLE);
		pd3dDevice->SetRenderState( D3DRS_SRCBLEND,  D3DBLEND_ONE );
		pd3dDevice->SetRenderState( D3DRS_DESTBLEND, D3DBLEND_ONE );
		pd3dDevice->SetFVF( D3DFVF_D3DSUNVERTEX );
		pd3dDevice->SetStreamSource( 0, m_pSunVB, 0, sizeof( D3DSUNVERTEX ) );
		pd3dDevice->SetTexture( 0, m_pSunTexture);
		pd3dDevice->DrawPrimitive( D3DPT_TRIANGLEFAN, 0, 2);

		//////////////////////////////////////////////////////////////////////////
		// 태양 출력 2
		//////////////////////////////////////////////////////////////////////////
		
		pd3dDevice->GetTransform( D3DTS_VIEW, &matView );
		matView._41=0.0f;
		matView._42=0.0f;
		matView._43=0.0f;
		pd3dDevice->SetTransform( D3DTS_VIEW, &matView );
		
		pd3dDevice->SetTextureStageState( 0, D3DTSS_COLOROP,   D3DTOP_MODULATE);
		pd3dDevice->SetTextureStageState( 0, D3DTSS_COLORARG1,   D3DTA_TEXTURE);
		pd3dDevice->SetTextureStageState( 0, D3DTSS_COLORARG2,   D3DTA_DIFFUSE);
		pd3dDevice->SetTextureStageState( 0, D3DTSS_ALPHAOP,   D3DTOP_DISABLE);
		pd3dDevice->SetTextureStageState( 1, D3DTSS_COLOROP,   D3DTOP_DISABLE);
		pd3dDevice->SetTextureStageState( 1, D3DTSS_ALPHAOP,   D3DTOP_DISABLE);
	//	pd3dDevice->SetRenderState( D3DRS_SRCBLEND,  D3DBLEND_SRCALPHA );
	//	pd3dDevice->SetRenderState( D3DRS_DESTBLEND, D3DBLEND_INVSRCALPHA );
		pd3dDevice->SetRenderState( D3DRS_SRCBLEND,  D3DBLEND_ONE );
		pd3dDevice->SetRenderState( D3DRS_DESTBLEND, D3DBLEND_ONE );
		pd3dDevice->SetFVF( D3DFVF_D3DSUNVERTEX );

		pd3dDevice->SetStreamSource( 0, m_pStarVB, 0, sizeof( D3DSUNVERTEX ) );
	//	pd3dDevice->SetTexture( 0, NULL);

		m_pLensFlareVB[0]->Lock( 0, 0, (void**)&pVB, 0 );
		pVB[0].p=D3DXVECTOR3( -5.0f, 5.0f,0.0f); pVB[0].tu1=0.0f; pVB[0].tv1=0.0f;
		pVB[1].p=D3DXVECTOR3(  5.0f, 5.0f,0.0f); pVB[1].tu1=1.0f; pVB[1].tv1=0.0f;
		pVB[2].p=D3DXVECTOR3(  5.0f,-5.0f,0.0f); pVB[2].tu1=1.0f; pVB[2].tv1=1.0f;
		pVB[3].p=D3DXVECTOR3( -5.0f,-5.0f,0.0f); pVB[3].tu1=0.0f; pVB[3].tv1=1.0f;
		pVB[0].c=pVB[1].c=pVB[2].c=pVB[3].c=D3DCOLOR_ARGB(255,255,255,255);
		m_pLensFlareVB[0]->Unlock();

		D3DXMatrixRotationX( &mat,-m_fSunAngle*3.1415926f/180.0f);
		matWorld._43=30;
		D3DXMatrixMultiply(&matWorld,&matWorld,&mat);

		D3DXMATRIX  matView2,matView3,matWorld2;
		matView3=matWorld;
		
		pd3dDevice->GetTransform( D3DTS_VIEW, &matView2 );
		pd3dDevice->GetTransform( D3DTS_WORLD, &matWorld2 );
		D3DXMatrixInverse(&matView2,&fTemp,&matView2);
		matWorld=matView2;
		matWorld._41=matView3._41;matWorld._42=matView3._42;matWorld._43=matView3._43;

		pd3dDevice->SetTransform( D3DTS_WORLD, &matWorld );
		
		pd3dDevice->SetTextureStageState( 0, D3DTSS_COLOROP,   D3DTOP_MODULATE);
		pd3dDevice->SetTextureStageState( 0, D3DTSS_COLORARG1,   D3DTA_TEXTURE);
		pd3dDevice->SetTextureStageState( 0, D3DTSS_COLORARG2,   D3DTA_DIFFUSE);
		pd3dDevice->SetTextureStageState( 0, D3DTSS_ALPHAOP,   D3DTOP_MODULATE);
		pd3dDevice->SetTextureStageState( 0, D3DTSS_ALPHAARG1,   D3DTA_TEXTURE);
		pd3dDevice->SetTextureStageState( 0, D3DTSS_ALPHAARG2,   D3DTA_DIFFUSE);
		pd3dDevice->SetRenderState( D3DRS_SRCBLEND,  D3DBLEND_SRCALPHA );
		pd3dDevice->SetRenderState( D3DRS_DESTBLEND, D3DBLEND_INVSRCALPHA );
		pd3dDevice->SetFVF( D3DFVF_D3DSUNVERTEX );
		pd3dDevice->SetStreamSource( 0, m_pLensFlareVB[0], 0, sizeof( D3DSUNVERTEX ) );
		pd3dDevice->SetTexture( 0, m_pSunTexture2);
		pd3dDevice->DrawPrimitive( D3DPT_TRIANGLEFAN, 0, 2);
		pd3dDevice->SetTransform( D3DTS_WORLD, &matWorld2 );
#endif //__YMOON_1019
	}
	//////////////////////////////////////////////////////////////////////////
	// 상태 초기화 
	//////////////////////////////////////////////////////////////////////////
		
	pd3dDevice->SetTextureStageState( 0, D3DTSS_COLOROP,   D3DTOP_MODULATE);
	pd3dDevice->SetTextureStageState( 0, D3DTSS_COLORARG1,   D3DTA_TEXTURE);
	pd3dDevice->SetTextureStageState( 0, D3DTSS_COLORARG2,   D3DTA_DIFFUSE);
	pd3dDevice->SetTextureStageState( 0, D3DTSS_ALPHAOP,   D3DTOP_DISABLE);
	pd3dDevice->SetTextureStageState( 1, D3DTSS_COLOROP,   D3DTOP_DISABLE);
	pd3dDevice->SetTextureStageState( 1, D3DTSS_ALPHAOP,   D3DTOP_DISABLE);
/*
	if(!m_bOldSkyBox) {
		D3DXMATRIX matTemp;
		pd3dDevice->GetTransform( D3DTS_WORLD, &matTemp );
		D3DXMatrixIdentity(&matWorld);
		for(int i=0;i<m_nStar;i++) {
			pd3dDevice->SetTransform( D3DTS_WORLD, &(m_matStar[i]) );
			pd3dDevice->DrawPrimitive( D3DPT_TRIANGLEFAN, 0, 2);
		}
	}
*/
	pd3dDevice->SetRenderState( D3DRS_LIGHTING, TRUE );
	pd3dDevice->SetRenderState( D3DRS_ZENABLE, TRUE );

	//pd3dDevice->SetRenderState( D3DRS_ZFUNC, D3DCMP_LESSEQUAL);
#endif
}


BOOL CSkyBox::CheckSun(LPDIRECT3DDEVICE9 pd3dDevice)
{
	D3DXMATRIX mat,matView,matProj;
	pd3dDevice->GetTransform( D3DTS_PROJECTION, &matProj );
	D3DXVECTOR3 m_vIntersect;
	D3DXVECTOR3 vSun( 0.0f,0.0f,300.0f);
	D3DXVECTOR3 vPos(m_pWorld->m_pCamera->m_vPos);

#ifdef __YMOON_1019
	D3DXMatrixRotationX( &mat,m_fSunAngle);
#else
	D3DXMatrixRotationX( &mat,-m_fSunAngle*3.1415926f/180.0f);	
#endif //__YMOON_1019
	D3DXVec3TransformCoord(&vSun,&vSun,&mat);
	vSun+=vPos;
	D3DXMatrixLookAtLH( &matView, &vPos, &vSun, &D3DXVECTOR3(0.0f,1.0f,0.0f) );

	CRect rect(0,0,800,600);

	CPoint ptCursor((rect.right-rect.left)/2,(rect.bottom-rect.top)/2);
//return TRUE;
	if( m_pWorld->IsPickTerrain( rect, ptCursor, &matProj, &matView ) )
		return FALSE;
	if( m_pWorld->PickObject_Fast( rect, ptCursor, &matProj, &matView, 0xffffffff, NULL, TRUE ) )
		return FALSE;

	return TRUE;
}

void CSkyBox::DrawLensFlare(LPDIRECT3DDEVICE9 pd3dDevice)
{
    if(GetMoonVisualBlend()>.15f||g_Environment.Visual().cloud>.64f)return;
//	if(m_fSunAngle<10.0f) return;
#ifdef __YMOON_1019

	if( !((g_GameTimer.m_nHour >= 7 ) && ( g_GameTimer.m_nHour <= 17 )) )
		return;

	if( g_GameTimer.m_nHour < 12 )
	{
		if(m_fSunAngle<-84.6f) 
			return;
	}
	else
	{
		if(m_fSunAngle>-81.66f) 
			return;
	}

	
#else
	if(m_fSunAngle<10.0f) return;
#endif //__YMOON_1019
	
	if(!CheckSun(pd3dDevice)) return;
	pd3dDevice->SetRenderState( D3DRS_LIGHTING, FALSE );
	pd3dDevice->SetRenderState( D3DRS_ALPHABLENDENABLE,   TRUE );
	pd3dDevice->SetRenderState( D3DRS_ZWRITEENABLE, FALSE );
	pd3dDevice->SetRenderState( D3DRS_ZENABLE, FALSE );

	D3DSUNVERTEX* pVB;
	D3DXVECTOR3 vecPos( 0, 0, 0 );
	D3DXVECTOR3 vecLookAt = m_pWorld->m_pCamera->m_vLookAt;
	D3DXVECTOR3 vecTempLookAt;
	vecLookAt -= m_pWorld->m_pCamera->GetPos();//m_vPos2;
	float angle1=(float)(atan(vecLookAt.x/vecLookAt.z)*180/3.1415926f);
	if(vecLookAt.z<0) angle1+=180;
	// 하늘 출력 
	D3DXMATRIX mat, matWorld;
	float fTemp=-angle1/360.0f;

	D3DXMatrixIdentity( &matWorld );
	pd3dDevice->SetTransform( D3DTS_WORLD, &matWorld );
	D3DXMATRIX  matView;
	vecLookAt.z=(float)(sqrt((vecLookAt.x*vecLookAt.x)+(vecLookAt.z*vecLookAt.z)));
	vecLookAt.x=0;
	D3DXMatrixRotationY( &mat,angle1*3.1415926f/180.0f);
	D3DXVec3TransformCoord(  &vecLookAt,  &vecLookAt,  &mat );
	vecLookAt.y+=m_pWorld->m_pCamera->GetPos().y;//m_vPos2.y;
	vecPos.y+=m_pWorld->m_pCamera->GetPos().y;//m_vPos2.y;
	vecTempLookAt=vecLookAt;
	D3DXMatrixLookAtLH( &matView, &vecPos, &vecLookAt, &D3DXVECTOR3(0.0f,1.0f,0.0f) );
	matView._41=0;matView._42=0;matView._43=0;
	pd3dDevice->SetTransform( D3DTS_VIEW, &matView );


	pd3dDevice->SetRenderState( D3DRS_CULLMODE, D3DCULL_NONE );
/*
	m_pLensFlareVB[0]->Lock( 0, 0, (void**)&pVB, 0 );
	pVB[0].p=D3DXVECTOR3( -5.0f, 5.0f,0.0f); pVB[0].tu1=0.0f; pVB[0].tv1=0.0f;
	pVB[1].p=D3DXVECTOR3(  5.0f, 5.0f,0.0f); pVB[1].tu1=1.0f; pVB[1].tv1=0.0f;
	pVB[2].p=D3DXVECTOR3(  5.0f,-5.0f,0.0f); pVB[2].tu1=1.0f; pVB[2].tv1=1.0f;
	pVB[3].p=D3DXVECTOR3( -5.0f,-5.0f,0.0f); pVB[3].tu1=0.0f; pVB[3].tv1=1.0f;
	pVB[0].c=pVB[1].c=pVB[2].c=pVB[3].c=D3DCOLOR_ARGB(255,255,255,255);
	m_pLensFlareVB[0]->Unlock();
*/
#ifdef __YMOON_1019
	D3DXMatrixRotationX( &mat,m_fSunAngle);
#else
	D3DXMatrixRotationX( &mat,-m_fSunAngle*3.1415926f/180.0f);	
#endif //__YMOON_1019
	matWorld._43=30;
	D3DXMatrixMultiply(&matWorld,&matWorld,&mat);

	D3DXMATRIX  matView2,matView3;
	matView3=matWorld;

	pd3dDevice->GetTransform( D3DTS_VIEW, &matView2 );
	D3DXMatrixInverse(&matView2,&fTemp,&matView2);
	matWorld=matView2;
	matWorld._41=matView3._41;matWorld._42=matView3._42;matWorld._43=matView3._43;

	pd3dDevice->SetTransform( D3DTS_WORLD, &matWorld );

	pd3dDevice->SetTextureStageState( 0, D3DTSS_COLOROP,   D3DTOP_MODULATE);
	pd3dDevice->SetTextureStageState( 0, D3DTSS_COLORARG1,   D3DTA_TEXTURE);
	pd3dDevice->SetTextureStageState( 0, D3DTSS_COLORARG2,   D3DTA_DIFFUSE);
	pd3dDevice->SetTextureStageState( 0, D3DTSS_ALPHAOP,   D3DTOP_MODULATE);
	pd3dDevice->SetTextureStageState( 0, D3DTSS_ALPHAARG1,   D3DTA_TEXTURE);
	pd3dDevice->SetTextureStageState( 0, D3DTSS_ALPHAARG2,   D3DTA_DIFFUSE);
	pd3dDevice->SetTextureStageState( 1, D3DTSS_COLOROP,   D3DTOP_DISABLE);
	pd3dDevice->SetTextureStageState( 1, D3DTSS_ALPHAOP,   D3DTOP_DISABLE);
	pd3dDevice->SetRenderState( D3DRS_SRCBLEND,  D3DBLEND_SRCALPHA );
	pd3dDevice->SetRenderState( D3DRS_DESTBLEND, D3DBLEND_INVSRCALPHA );
	pd3dDevice->SetFVF( D3DFVF_D3DSUNVERTEX );
/*
	pd3dDevice->SetStreamSource(0,m_pLensFlareVB[0],sizeof(D3DSUNVERTEX));
	pd3dDevice->SetTexture( 0, m_pSunTexture2);
	pd3dDevice->DrawPrimitive( D3DPT_TRIANGLEFAN, 0, 2);
*/
	vecTempLookAt.y-=m_pWorld->m_pCamera->GetPos().y;//m_vPos2.y;
	D3DXVec3Normalize(&vecTempLookAt,&vecTempLookAt);
	vecTempLookAt*=30.0f;
	D3DXVECTOR3 vecSunPos=D3DXVECTOR3(matWorld._41,matWorld._42,matWorld._43);
	D3DXVECTOR3 vecDelta=vecSunPos-vecTempLookAt;
	vecTempLookAt=vecSunPos;
	float fLength=D3DXVec3Length(&vecDelta);
	int nAlpha=0;
	if(fLength<20) nAlpha=255-(int)(fLength*255/20.0f);

	float radius;
	float afRadius[ 8 ] = { 25.0f, 2.0f, 2.0f, 1.0f, 1.0f, 1.0f, 3.0f, 4.0f };
	DWORD adwColor[ 8 ] = 
	{
		D3DCOLOR_ARGB(nAlpha,255,240,220),
		D3DCOLOR_ARGB(nAlpha,255,235,200),
		D3DCOLOR_ARGB(nAlpha,255,235,200),
		D3DCOLOR_ARGB(nAlpha,255,235,200),
		D3DCOLOR_ARGB(nAlpha,50,50,100),
		D3DCOLOR_ARGB(nAlpha,100,0,0),
		D3DCOLOR_ARGB(nAlpha,200,255,200),
		D3DCOLOR_ARGB(nAlpha,255,255,255)
	};
	int i = 0;
for( i = 0; i < 8; i++ )
	{
		m_pLensFlareVB[ i ]->Lock( 0, 0, (void**)&pVB, 0 );
		radius = afRadius[ i];
		pVB[ 0 ].p=D3DXVECTOR3( -radius, radius,0.0f); pVB[0].tu1=0.0f; pVB[0].tv1=0.0f;
		pVB[ 1 ].p=D3DXVECTOR3(  radius, radius,0.0f); pVB[1].tu1=1.0f; pVB[1].tv1=0.0f;
		pVB[ 2 ].p=D3DXVECTOR3(  radius,-radius,0.0f); pVB[2].tu1=1.0f; pVB[2].tv1=1.0f;
		pVB[ 3 ].p=D3DXVECTOR3( -radius,-radius,0.0f); pVB[3].tu1=0.0f; pVB[3].tv1=1.0f;
		pVB[ 0 ].c = pVB[ 1 ].c = pVB[ 2 ].c = pVB[ 3 ].c = adwColor[ i ];//D3DCOLOR_ARGB( nAlpha, 255, 240, 220 );
		m_pLensFlareVB[ i ]->Unlock();
	}
	for( i = 0; i < 7; i++ )
	{
		pd3dDevice->SetStreamSource(0,m_pLensFlareVB[ i + 1 ],0,sizeof(D3DSUNVERTEX));
		pd3dDevice->SetTexture( 0, m_pLensTexture[ 6 - i ]);
		vecTempLookAt-=vecSunPos/10;	vecTempLookAt-=vecDelta/10;
		matWorld._41=vecTempLookAt.x;matWorld._42=vecTempLookAt.y;matWorld._43=vecTempLookAt.z;
		pd3dDevice->SetTransform( D3DTS_WORLD, &matWorld );
		pd3dDevice->DrawPrimitive( D3DPT_TRIANGLEFAN, 0, 2);
	}
/*
	pd3dDevice->SetStreamSource(0,m_pLensFlareVB[0],sizeof(D3DSUNVERTEX));
	pd3dDevice->SetTexture( 0, m_pLensTexture[7]);
	vecTempLookAt+=vecSunPos*7/10;	vecTempLookAt+=vecDelta*7/10;
	matWorld._41=vecTempLookAt.x;matWorld._42=vecTempLookAt.y;matWorld._43=vecTempLookAt.z;
	pd3dDevice->SetTransform( D3DTS_WORLD, &matWorld );
	pd3dDevice->DrawPrimitive( D3DPT_TRIANGLEFAN, 0, 2);
*/
	D3DXMatrixIdentity( &matWorld );
	pd3dDevice->SetTransform( D3DTS_WORLD, &matWorld );
	
	pd3dDevice->SetRenderState( D3DRS_LIGHTING, TRUE );
	pd3dDevice->SetRenderState( D3DRS_ZENABLE, TRUE );
}
// Moon particles are world-space weather visuals, not HUD particles.
// Reuse the existing snow sprite, native density and size. One batch
// replaces one draw per particle; all device state is restored.
static void DrawMoonFall(CWorld* world,LPDIRECT3DDEVICE9 device,LPDIRECT3DTEXTURE9 texture,DWORD count)
{
    static MoonVisualRestoreV1::FallField field;
    using namespace MoonVisualRestoreV1;
    const float blend=GetMoonVisualBlend();
    const int kind=g_nMoonVisualKind;
    if(!world||!device||!texture||!g_pPlayer||g_pPlayer->GetWorld()!=world||
       !world->m_apLand||(kind!=1&&kind!=2)||blend<=0.001f)
    {field.Reset();return;}
    const D3DXVECTOR3 center=g_pPlayer->GetPos();
    const unsigned capped=count>MaxParticles?MaxParticles:(unsigned)count;
    const auto terrain=[world](float x,float z,float& height)->bool {
        if(!world->VecInWorld(x,z)||!world->GetLandscape(D3DXVECTOR3(x,0,z)))return false;
        height=world->GetLandHeight(x,z);
        return std::isfinite(height);
    };
    const DWORD tick=GetTickCount();
    field.Update(tick,g_dwMoonVisualEpoch,world->GetID(),{center.x,center.y,center.z},
        capped,blend,terrain);
    D3DXMATRIX view,inv,previousWorld,identity;
    if(FAILED(device->GetTransform(D3DTS_VIEW,&view))||
       FAILED(device->GetTransform(D3DTS_WORLD,&previousWorld))||
       !D3DXMatrixInverse(&inv,NULL,&view))return;
    D3DXMatrixIdentity(&identity);
    const D3DXVECTOR3 right(inv._11,inv._12,inv._13),up(inv._21,inv._22,inv._23);
    const Color tint=ParticleColor(kind);
    // Bounded reused vectors: at most two sprites per ember, one per
    // impact, and one soft annulus per impact. No per-particle D3D call.
    static std::vector<D3DSUNVERTEX> verts,rings;
    verts.clear();rings.clear();
    verts.reserve((MaxParticles*2+MaxImpacts)*6);
    rings.reserve(MaxImpacts*RingSegments*4*6);
    const unsigned corners[]={0,1,2,0,2,3};
    const auto quad=[&](const D3DXVECTOR3& pos,float half,DWORD color){
        const D3DXVECTOR3 horizontal=right*half,vertical=up*half;
        const D3DXVECTOR3 points[]={pos-horizontal+vertical,pos+horizontal+vertical,
            pos+horizontal-vertical,pos-horizontal-vertical};
        const float u[]={0.0f,1.0f,1.0f,0.0f},v[]={0.0f,0.0f,1.0f,1.0f};
        for(unsigned j=0;j<6;++j)
        {
            const unsigned k=corners[j];
            D3DSUNVERTEX vertex={points[k],color,u[k],v[k]};verts.push_back(vertex);
        }
    };
    for(unsigned i=0;i<capped;++i)
    {
        const MoonVisualRestoreV1::Particle& p=field.At(i);
        if(!p.active)continue;
        const unsigned alpha=ParticleAlpha(blend,p.pos.y-p.ground);
        if(!alpha)continue;
        const D3DXVECTOR3 pos(p.pos.x,p.pos.y,p.pos.z);
        const float half=EmberHalf(i);
        quad(pos,half*1.9f,D3DCOLOR_ARGB(alpha/5,tint.red,tint.green,tint.blue));
        quad(pos,half,D3DCOLOR_ARGB(alpha,tint.red,tint.green,tint.blue));
    }
    for(unsigned i=0;i<MaxImpacts;++i)
    {
        const auto& hit=field.Hit(i);float phase=0;
        if(!hit.active||!ImpactPhase(tick,hit.start,phase))continue;
        const unsigned alpha=ImpactCoreAlpha(blend,phase);
        if(!alpha)continue;
        const D3DXVECTOR3 pos(hit.pos.x,hit.pos.y+0.055f,hit.pos.z);
        quad(pos,0.11f,D3DCOLOR_ARGB(alpha,tint.red,tint.green,tint.blue));
        EmitRing(hit,tick,blend,terrain,[&](const RingPoint& point){
            D3DSUNVERTEX vertex={D3DXVECTOR3(point.pos.x,point.pos.y,point.pos.z),
                D3DCOLOR_ARGB(point.alpha,tint.red,tint.green,tint.blue),0,0};
            rings.push_back(vertex);
        });
    }
    if(verts.empty()&&rings.empty())return;
    LPDIRECT3DSTATEBLOCK9 saved=NULL;
    if(FAILED(device->CreateStateBlock(D3DSBT_ALL,&saved))||!saved)return;
    if(FAILED(saved->Capture())){saved->Release();return;}
    device->SetVertexShader(NULL);device->SetPixelShader(NULL);
    device->SetTransform(D3DTS_WORLD,&identity);
    device->SetRenderState(D3DRS_ZENABLE,D3DZB_TRUE);
    device->SetRenderState(D3DRS_ZWRITEENABLE,FALSE);
    device->SetRenderState(D3DRS_ZFUNC,D3DCMP_LESSEQUAL);
    device->SetRenderState(D3DRS_LIGHTING,FALSE);
    device->SetRenderState(D3DRS_FOGENABLE,FALSE);
    device->SetRenderState(D3DRS_ALPHATESTENABLE,FALSE);
    device->SetRenderState(D3DRS_ALPHABLENDENABLE,TRUE);
    device->SetRenderState(D3DRS_SRCBLEND,D3DBLEND_SRCALPHA);
    device->SetRenderState(D3DRS_DESTBLEND,D3DBLEND_ONE);
    device->SetRenderState(D3DRS_BLENDOP,D3DBLENDOP_ADD);
    device->SetRenderState(D3DRS_SEPARATEALPHABLENDENABLE,FALSE);
    device->SetRenderState(D3DRS_CULLMODE,D3DCULL_NONE);
    device->SetTexture(0,texture);
    device->SetTextureStageState(0,D3DTSS_COLOROP,D3DTOP_MODULATE);
    device->SetTextureStageState(0,D3DTSS_COLORARG1,D3DTA_TEXTURE);
    device->SetTextureStageState(0,D3DTSS_COLORARG2,D3DTA_DIFFUSE);
    device->SetTextureStageState(0,D3DTSS_ALPHAOP,D3DTOP_SELECTARG1);
    device->SetTextureStageState(0,D3DTSS_ALPHAARG1,D3DTA_DIFFUSE);
    device->SetTextureStageState(0,D3DTSS_TEXTURETRANSFORMFLAGS,D3DTTFF_DISABLE);
    device->SetTextureStageState(0,D3DTSS_TEXCOORDINDEX,0);
    device->SetTextureStageState(1,D3DTSS_COLOROP,D3DTOP_DISABLE);
    device->SetTextureStageState(1,D3DTSS_ALPHAOP,D3DTOP_DISABLE);
    device->SetSamplerState(0,D3DSAMP_MINFILTER,D3DTEXF_LINEAR);
    device->SetSamplerState(0,D3DSAMP_MAGFILTER,D3DTEXF_LINEAR);
    device->SetSamplerState(0,D3DSAMP_MIPFILTER,D3DTEXF_NONE);
    device->SetFVF(D3DFVF_D3DSUNVERTEX);
    if(!verts.empty())
        device->DrawPrimitiveUP(D3DPT_TRIANGLELIST,(UINT)(verts.size()/3),verts.data(),sizeof(D3DSUNVERTEX));
    if(!rings.empty())
    {
        device->SetTexture(0,NULL);
        device->SetTextureStageState(0,D3DTSS_COLOROP,D3DTOP_SELECTARG1);
        device->SetTextureStageState(0,D3DTSS_COLORARG1,D3DTA_DIFFUSE);
        device->DrawPrimitiveUP(D3DPT_TRIANGLELIST,(UINT)(rings.size()/3),rings.data(),sizeof(D3DSUNVERTEX));
    }
    saved->Apply();saved->Release();
    device->SetTransform(D3DTS_WORLD,&previousWorld);
}

void CSkyBox::DrawNaturalWeather(LPDIRECT3DDEVICE9 device)
{
    if(!device||!m_pWorld||!m_pWorld->m_pCamera||!g_pPlayer||
        g_pPlayer->GetWorld()!=m_pWorld)return;
#ifdef __DUNGEON_1118
    if(m_pWorld->m_bIsIndoor)return;
#endif
    if(!m_weatherCounts[0]&&!m_weatherCounts[1]&&!m_weatherCounts[2])return;
    LPDIRECT3DSTATEBLOCK9 saved=NULL;
    if(FAILED(device->CreateStateBlock(D3DSBT_ALL,&saved))||!saved)return;
    if(FAILED(saved->Capture())){saved->Release();return;}
    D3DXMATRIX previousWorld,view,world;
    device->GetTransform(D3DTS_WORLD,&previousWorld);device->GetTransform(D3DTS_VIEW,&view);
    D3DXMatrixIdentity(&world);device->SetTransform(D3DTS_WORLD,&world);
    device->SetVertexShader(NULL);device->SetPixelShader(NULL);
    device->SetFVF(D3DFVF_XYZ|D3DFVF_DIFFUSE|D3DFVF_TEX1);
    device->SetRenderState(D3DRS_ZENABLE,TRUE);device->SetRenderState(D3DRS_ZWRITEENABLE,FALSE);
    device->SetRenderState(D3DRS_LIGHTING,FALSE);device->SetRenderState(D3DRS_FOGENABLE,TRUE);
    device->SetRenderState(D3DRS_CULLMODE,D3DCULL_NONE);device->SetRenderState(D3DRS_ALPHATESTENABLE,FALSE);
    device->SetRenderState(D3DRS_ALPHABLENDENABLE,TRUE);
    device->SetRenderState(D3DRS_SRCBLEND,D3DBLEND_SRCALPHA);
    device->SetRenderState(D3DRS_DESTBLEND,D3DBLEND_INVSRCALPHA);
    device->SetTextureStageState(0,D3DTSS_TEXTURETRANSFORMFLAGS,D3DTTFF_DISABLE);
    device->SetTextureStageState(1,D3DTSS_COLOROP,D3DTOP_DISABLE);
    device->SetTextureStageState(1,D3DTSS_ALPHAOP,D3DTOP_DISABLE);
    D3DXVECTOR3 right(view._11,view._21,view._31),up(view._12,view._22,view._32);
    const WeatherClimateV1::Profile p=WeatherClimateV1::MoonPriority(g_Environment.Visual(),GetMoonVisualBlend());
    const unsigned offsets[3]={0,800,1600};
    struct Vertex{D3DXVECTOR3 p;DWORD color;float u,v;};
    std::vector<Vertex> vertices;vertices.reserve(4800);
    for(int type=0;type<3;++type)
    {
        if(!m_weatherCounts[type])continue;
        const bool textured=false; // diffuse-alpha particles: no dark texture fringe
        device->SetTexture(0,textured?m_pSunTexture:NULL);
        device->SetTextureStageState(0,D3DTSS_COLOROP,textured?D3DTOP_MODULATE:D3DTOP_SELECTARG2);
        device->SetTextureStageState(0,D3DTSS_COLORARG1,D3DTA_TEXTURE);
        device->SetTextureStageState(0,D3DTSS_COLORARG2,D3DTA_DIFFUSE);
        device->SetTextureStageState(0,D3DTSS_ALPHAOP,textured?D3DTOP_MODULATE:D3DTOP_SELECTARG2);
        device->SetTextureStageState(0,D3DTSS_ALPHAARG1,D3DTA_TEXTURE);
        device->SetTextureStageState(0,D3DTSS_ALPHAARG2,D3DTA_DIFFUSE);
        vertices.clear();
        for(unsigned j=0;j<m_weatherCounts[type];++j)
        {
            const unsigned i=offsets[type]+j;
            const D3DXVECTOR3& pos=m_vFall[i];
            const float varied=.65f+float((i*37u)%101u)*.006f;
            const float density=type==0?p.rain:type==1?p.snow:p.dust;
            const DWORD c=D3DCOLOR_ARGB((BYTE)((type==0?125.f:type==1?220.f:180.f)*density),
                type==2?207:218,type==2?197:232,type==2?175:248);
            const DWORD faint=c&0x00ffffff;
            if(type==0)
            {
                const D3DXVECTOR3 direction(m_vVelocity[i].x*p.wind*3.6f,m_vVelocity[i].y,m_vVelocity[i].z*p.wind*1.6f);
                const D3DXVECTOR3 tail=pos-direction*(.045f*varied);
                const D3DXVECTOR3 side=right*(.015f*varied);
                vertices.push_back({pos-side,c,0,0});vertices.push_back({pos+side,c,1,0});vertices.push_back({tail+side,faint,1,1});
                vertices.push_back({pos-side,c,0,0});vertices.push_back({tail+side,faint,1,1});vertices.push_back({tail-side,faint,0,1});
            }
            else if(type==1)
            {
                const float size=.09f*varied;
                const D3DXVECTOR3 x=right*size,y=up*size;
                for(int k=0;k<8;++k)
                {
                    const float a=k*D3DX_PI/4.f,b=(k+1)*D3DX_PI/4.f;
                    vertices.push_back({pos,c,0,0});
                    vertices.push_back({pos+x*cosf(a)+y*sinf(a),faint,0,0});
                    vertices.push_back({pos+x*cosf(b)+y*sinf(b),faint,0,0});
                }
            }
            else
            {
                const D3DXVECTOR3 tail=pos-D3DXVECTOR3(m_vVelocity[i].x*p.wind*7.5f,.08f,m_vVelocity[i].z*p.wind*3.375f)*(.07f*varied);
                const D3DXVECTOR3 side=up*(.025f*varied);
                vertices.push_back({pos-side,c,0,0});vertices.push_back({pos+side,c,1,0});vertices.push_back({tail+side,faint,1,1});
                vertices.push_back({pos-side,c,0,0});vertices.push_back({tail+side,faint,1,1});vertices.push_back({tail-side,faint,0,1});
            }
        }
        if(!vertices.empty())device->DrawPrimitiveUP(D3DPT_TRIANGLELIST,(UINT)(vertices.size()/3),vertices.data(),sizeof(Vertex));
    }
    saved->Apply();saved->Release();device->SetTransform(D3DTS_WORLD,&previousWorld);
}
void CSkyBox::RenderFall(LPDIRECT3DDEVICE9 device)
{
    DrawMoonFall(m_pWorld,device,m_pSunTexture,m_nFall);
    DrawNaturalWeather(device);
}
void CSkyBox::DrawRain(LPDIRECT3DDEVICE9 pd3dDevice)
{
	pd3dDevice->SetRenderState( D3DRS_ZWRITEENABLE, FALSE );
	pd3dDevice->SetRenderState( D3DRS_LIGHTING, FALSE );
	pd3dDevice->SetRenderState( D3DRS_ALPHABLENDENABLE,   TRUE );

	pd3dDevice->SetTextureStageState( 0, D3DTSS_COLOROP,   D3DTOP_SELECTARG2);
	pd3dDevice->SetTextureStageState( 0, D3DTSS_COLORARG1,   D3DTA_TEXTURE);
	pd3dDevice->SetTextureStageState( 0, D3DTSS_COLORARG2,   D3DTA_DIFFUSE);
	pd3dDevice->SetTextureStageState( 0, D3DTSS_ALPHAOP,   D3DTOP_SELECTARG1);
	pd3dDevice->SetTextureStageState( 0, D3DTSS_ALPHAARG1,   D3DTA_DIFFUSE);
	pd3dDevice->SetTextureStageState( 1, D3DTSS_COLOROP,   D3DTOP_DISABLE);
	pd3dDevice->SetTextureStageState( 1, D3DTSS_ALPHAOP,   D3DTOP_DISABLE);
//	pd3dDevice->SetRenderState( D3DRS_SRCBLEND,  D3DBLEND_SRCALPHA );
//	pd3dDevice->SetRenderState( D3DRS_DESTBLEND, D3DBLEND_INVSRCALPHA );
	pd3dDevice->SetRenderState( D3DRS_SRCBLEND,  D3DBLEND_SRCALPHA );
	pd3dDevice->SetRenderState( D3DRS_DESTBLEND, D3DBLEND_ONE );
	pd3dDevice->SetFVF( D3DFVF_D3DSUNVERTEX );
	pd3dDevice->SetStreamSource(0,m_pRainVB,0,sizeof(D3DSUNVERTEX));
	pd3dDevice->SetTexture( 0, NULL);

	D3DXMATRIX matTemp,matWorld,matView;
	pd3dDevice->GetTransform( D3DTS_WORLD, &matTemp );
	D3DXMatrixIdentity(&matWorld);
	
	if( m_pWorld ) 
	{
		D3DXVECTOR3 vPos    = m_pWorld->m_pCamera->m_vPos;
		D3DXVECTOR3 vLookAt = m_pWorld->m_pCamera->m_vLookAt;
		vPos.y = 0;
		vLookAt.y = 0;
		D3DXMatrixLookAtLH( &matWorld, &vPos, &vLookAt, &D3DXVECTOR3(0.0f,1.0f,0.0f) );
		float fTemp;
		D3DXMatrixInverse(&matWorld,&fTemp,&matWorld);
		for(int i=0;i<m_nFall;i++) 
		{
			matWorld._41 = m_vFall[i].x; 
			matWorld._42 = m_vFall[i].y; 
			matWorld._43 = m_vFall[i].z;
			pd3dDevice->SetTransform( D3DTS_WORLD, &matWorld );
			pd3dDevice->DrawPrimitive( D3DPT_TRIANGLEFAN, 0, 2);
		}

	}
	pd3dDevice->SetRenderState( D3DRS_LIGHTING, TRUE );
}

void CSkyBox::DrawSnow(LPDIRECT3DDEVICE9 pd3dDevice)
{
	pd3dDevice->SetRenderState( D3DRS_ZWRITEENABLE, FALSE );
	pd3dDevice->SetRenderState( D3DRS_LIGHTING, FALSE );
	pd3dDevice->SetRenderState( D3DRS_ALPHABLENDENABLE,   TRUE );
	pd3dDevice->SetTextureStageState( 0, D3DTSS_COLOROP,   D3DTOP_MODULATE);
	pd3dDevice->SetTextureStageState( 0, D3DTSS_COLORARG1,   D3DTA_TEXTURE);
	pd3dDevice->SetTextureStageState( 0, D3DTSS_COLORARG2,   D3DTA_DIFFUSE);
	pd3dDevice->SetTextureStageState( 0, D3DTSS_ALPHAOP,   D3DTOP_SELECTARG1);
	pd3dDevice->SetTextureStageState( 0, D3DTSS_ALPHAARG1,   D3DTA_DIFFUSE);
	pd3dDevice->SetTextureStageState( 1, D3DTSS_COLOROP,   D3DTOP_DISABLE);
	pd3dDevice->SetTextureStageState( 1, D3DTSS_ALPHAOP,   D3DTOP_DISABLE);
	pd3dDevice->SetRenderState( D3DRS_SRCBLEND,  D3DBLEND_SRCALPHA );
	pd3dDevice->SetRenderState( D3DRS_DESTBLEND, D3DBLEND_ONE );
	pd3dDevice->SetTexture( 0, m_pSunTexture);
	pd3dDevice->SetFVF( D3DFVF_D3DSUNVERTEX );
	pd3dDevice->SetStreamSource(0,m_pSnowVB,0,sizeof(D3DSUNVERTEX));

	D3DXMATRIX  matTemp,matWorld,matView;
	float fTemp;
	pd3dDevice->GetTransform( D3DTS_WORLD, &matTemp );
	pd3dDevice->GetTransform( D3DTS_VIEW, &matView );
	D3DXMatrixInverse(&matView,&fTemp,&matView);
	matWorld=matView;
	for(int i=0;i<m_nFall;i++) 
	{
		matWorld._41=m_vFall[i].x; matWorld._42=m_vFall[i].y; matWorld._43=m_vFall[i].z;
		pd3dDevice->SetTransform( D3DTS_WORLD, &matWorld );
		pd3dDevice->DrawPrimitive( D3DPT_TRIANGLEFAN, 0, 2);
	}
	pd3dDevice->SetTransform( D3DTS_WORLD, &matTemp );
	pd3dDevice->SetRenderState( D3DRS_LIGHTING, TRUE );
}

void CSkyBox::SetVertices()
{
	float tiled=1.0f;
	float radius=110.0f;
	float x,z;
	if( m_pTopSkyBoxVB ) 
	{
		D3DSKYBOXVERTEX* pVB;
		m_pTopSkyBoxVB->Lock( 0, 0, (void**)&pVB, 0 );
//		if(m_pWorld)
//			pVB[0].p=D3DXVECTOR3(0,radius/6+m_pWorld->m_pCamera->m_vPos2.y,0);
//		else
//			pVB[0].p=D3DXVECTOR3(0.0f,radius/6,0.0f);
		pVB[0].p=D3DXVECTOR3(0.0f,100.0f,0.0f);
		pVB[0].tu1=tiled+m_fCloudx;
		pVB[0].tv1=tiled;
		pVB[0].c=D3DCOLOR_ARGB(255,255,255,255);
		int i = 0;
for( i = 1; i < 30; i++ ) 
		{
			x=(float)sin( 2 * D3DX_PI / 28 * i ) * radius;
			z=(float)cos( 2 * D3DX_PI / 28 * i ) * radius;
			pVB[ i ].p   = D3DXVECTOR3( x, 40.0f, z );
			pVB[ i ].tu1 = ( x + radius ) * tiled / radius + m_fCloudx;
			pVB[ i ].tv1 = ( z + radius ) * tiled / radius;
			pVB[ i ].c   = D3DCOLOR_ARGB( 0, 255, 255, 255 );
		}
		m_pTopSkyBoxVB->Unlock();
	}
	if( m_pSideSkyBoxVB ) 
	{
		D3DSKYBOXVERTEX* pVB;
		m_pSideSkyBoxVB->Lock( 0, 0, (void**)&pVB, 0 );
		int i = 0;
for( i = 0; i < 28; i++ ) 
		{
			FLOAT x1 = (float)sin( 2 * D3DX_PI / 28 * i ) * radius;
			FLOAT z1 = (float)cos( 2 * D3DX_PI / 28 * i ) * radius;
			FLOAT x2 = (float)sin( 2 * D3DX_PI / 28 * ( i + 1 ) ) * radius;
			FLOAT z2 = (float)cos( 2 * D3DX_PI / 28 * ( i + 1 ) ) * radius;
			FLOAT fu1 = 1.0f / 28.0f * i;
			FLOAT fu2 = 1.0f / 28.0f * ( i + 1 );

			pVB->p   = D3DXVECTOR3( x1, 150.0f, z1 );
			pVB->tu1 = fu1;
			pVB->tv1 = 0.0f;
			pVB->c   = D3DCOLOR_ARGB( 0, 255, 255, 255 );
			pVB++;

			pVB->p   = D3DXVECTOR3( x1, 0.0f, z1 );
			pVB->tu1 = fu1;
			pVB->tv1 = 0.9f;
			pVB->c   = D3DCOLOR_ARGB( 255, 255, 255, 255 );
			pVB++;
			
			pVB->p   = D3DXVECTOR3( x2, 150.0f, z2 );
			pVB->tu1 = fu2;
			pVB->tv1 = 0.0f;
			pVB->c   = D3DCOLOR_ARGB( 0, 255, 255, 255 );
			pVB++;

			pVB->p   = D3DXVECTOR3( x2, 150.0f, z2 );
			pVB->tu1 = fu2;
			pVB->tv1 = 0.0f;
			pVB->c   = D3DCOLOR_ARGB( 0, 255, 255, 255 );
			pVB++;
			
			pVB->p   = D3DXVECTOR3( x1, 0.0f, z1 );
			pVB->tu1 = fu1;
			pVB->tv1 = 0.9f;
			pVB->c   = D3DCOLOR_ARGB( 255, 255, 255, 255 );
			pVB++;
			
			pVB->p   = D3DXVECTOR3( x2, 0.0f, z2 );
			pVB->tu1 = fu2;
			pVB->tv1 = 0.9f;
			pVB->c   = D3DCOLOR_ARGB( 255, 255, 255, 255 );
			pVB++;
						
			//////////////////

			pVB->p   = D3DXVECTOR3( x1, 0.0f, z1 );
			pVB->tu1 = fu1;
			pVB->tv1 = 0.9f;
			pVB->c   = D3DCOLOR_ARGB( 255, 255, 255, 255 );
			pVB++;
			
			pVB->p   = D3DXVECTOR3( x1, -20.0f, z1 );
			pVB->tu1 = fu1;
			pVB->tv1 = 1.0f;
			pVB->c   = D3DCOLOR_ARGB( 0, 255, 255, 255 );
			pVB++;
			
			pVB->p   = D3DXVECTOR3( x2, 0.0f, z2 );
			pVB->tu1 = fu2;
			pVB->tv1 = 0.9f;
			pVB->c   = D3DCOLOR_ARGB( 255, 255, 255, 255 );
			pVB++;
			
			pVB->p   = D3DXVECTOR3( x2, 0.0f, z2 );
			pVB->tu1 = fu2;
			pVB->tv1 = 0.9f;
			pVB->c   = D3DCOLOR_ARGB( 255, 255, 255, 255 );
			pVB++;
			
			pVB->p   = D3DXVECTOR3( x1, -20.0f, z1 );
			pVB->tu1 = fu1;
			pVB->tv1 = 1.0f;
			pVB->c   = D3DCOLOR_ARGB( 0, 255, 255, 255 );
			pVB++;
			
			pVB->p   = D3DXVECTOR3( x2, -20.0f, z2 );
			pVB->tu1 = fu2;
			pVB->tv1 = 1.0f;
			pVB->c   = D3DCOLOR_ARGB( 0, 255, 255, 255 );
			pVB++;

			
/*
			pVB->p   = D3DXVECTOR3( x, 150.0f, z );
			pVB->p   = D3DXVECTOR3( x,  50.0f, z );
			pVB->p   = D3DXVECTOR3( x, -20.0f, z );
			pVB->tu1 = 1.0f / 28.0f * i;
			pVB->tu1 = pVB[ i * 3 ].tu1;
			pVB->tu1 = pVB[ i * 3 ].tu1;
			pVB->tv1 = 0.0f;
			pVB->tv1 = 0.4f;
			pVB->tv1 = 1.0f;
			pVB->c   = D3DCOLOR_ARGB(0,255,255,255);
			pVB->c   = D3DCOLOR_ARGB(255,255,255,255);
			pVB->c   = D3DCOLOR_ARGB(0,255,255,255);
			

			pVB[ i * 3     ].p   = D3DXVECTOR3( x, 150.0f, z );
			pVB[ i * 3 + 1 ].p   = D3DXVECTOR3( x,  50.0f, z );
			pVB[ i * 3 + 2 ].p   = D3DXVECTOR3( x, -20.0f, z );
			pVB[ i * 3     ].tu1 = 1.0f / 28.0f * i;
			pVB[ i * 3 + 1 ].tu1 = pVB[ i * 3 ].tu1;
			pVB[ i * 3 + 2 ].tu1 = pVB[ i * 3 ].tu1;
			pVB[ i * 3     ].tv1 = 0.0f;
			pVB[ i * 3 + 1 ].tv1 = 0.4f;
			pVB[ i * 3 + 2 ].tv1 = 1.0f;
			pVB[ i * 3     ].c   = D3DCOLOR_ARGB(0,255,255,255);
			pVB[ i * 3 + 1 ].c   = D3DCOLOR_ARGB(255,255,255,255);
			pVB[ i * 3 + 2 ].c   = D3DCOLOR_ARGB(0,255,255,255);
			*/
			/*
			pVB[ i * 3     ].p   = D3DXVECTOR3( x, 150.0f, z );
			pVB[ i * 3 + 1 ].p   = D3DXVECTOR3( x,  50.0f, z );
			pVB[ i * 3 + 2 ].p   = D3DXVECTOR3( x, -20.0f, z );
			pVB[ i * 3     ].tu1 = 1.0f / 28.0f * i;
			pVB[ i * 3 + 1 ].tu1 = pVB[ i * 3 ].tu1;
			pVB[ i * 3 + 2 ].tu1 = pVB[ i * 3 ].tu1;
			pVB[ i * 3     ].tv1 = 0.0f;
			pVB[ i * 3 + 1 ].tv1 = 0.4f;
			pVB[ i * 3 + 2 ].tv1 = 1.0f;
			pVB[ i * 3     ].c   = D3DCOLOR_ARGB(0,255,255,255);
			pVB[ i * 3 + 1 ].c   = D3DCOLOR_ARGB(255,255,255,255);
			pVB[ i * 3 + 2 ].c   = D3DCOLOR_ARGB(0,255,255,255);
			*/
		}
/*
		pVB[58].p=D3DXVECTOR3(0.0f,130.0f,0.0f);
		pVB[58].tu1=.0f;
		pVB[58].tv1=.0f;
		pVB[58].c=D3DCOLOR_ARGB(255,255,255,255);
		for(i=1;i<30;i++) {
			x=(float)sin(2*D3DX_PI/28*i)*radius;
			z=(float)cos(2*D3DX_PI/28*i)*radius;
			pVB[i+58].p=D3DXVECTOR3(x,130.0f,z);
			pVB[i+58].tu1=.0f;
			pVB[i+58].tv1=.01f;
			pVB[i+58].c=D3DCOLOR_ARGB(255,255,255,255);
		}
*/
		m_pSideSkyBoxVB->Unlock();
	}
}
void CSkyBox::SetStarVertices()
{
	//D3DXMATRIX matTemp;
	//for(int i=0;i<m_nStar;i++) 
	//{
	//	D3DXMatrixRotationX( &(m_matStar[i]),rand());
	//	D3DXMatrixRotationY( &matTemp,rand());
	//	D3DXMatrixMultiply(&(m_matStar[i]),&(m_matStar[i]),&matTemp);
	//}
}

#ifdef __YMOON_1019
static LPDIRECT3DTEXTURE9 CreateSilverMoon(LPDIRECT3DDEVICE9 device,LPDIRECT3DTEXTURE9 original)
{
    if(!device||!original)return NULL;
    D3DSURFACE_DESC desc={};
    if(FAILED(original->GetLevelDesc(0,&desc))||!desc.Width||!desc.Height||
       desc.Width>1024||desc.Height>1024)return NULL;
    LPDIRECT3DTEXTURE9 texture=NULL;
    if(FAILED(device->CreateTexture(desc.Width,desc.Height,1,0,D3DFMT_A8R8G8B8,
       D3DPOOL_MANAGED,&texture,NULL))||!texture)return NULL;
    LPDIRECT3DSURFACE9 src=NULL,dst=NULL;
    HRESULT hr=original->GetSurfaceLevel(0,&src);
    if(SUCCEEDED(hr))hr=texture->GetSurfaceLevel(0,&dst);
    if(SUCCEEDED(hr))hr=D3DXLoadSurfaceFromSurface(dst,NULL,NULL,src,NULL,NULL,D3DX_FILTER_NONE,0);
    SAFE_RELEASE(src);SAFE_RELEASE(dst);
    D3DLOCKED_RECT lock={};
    if(SUCCEEDED(hr))hr=texture->LockRect(0,&lock,NULL,0);
    if(FAILED(hr)){texture->Release();return NULL;}
    for(UINT y=0;y<desc.Height;++y)
    {
        DWORD* row=(DWORD*)((BYTE*)lock.pBits+y*lock.Pitch);
        for(UINT x=0;x<desc.Width;++x)
            row[x]=MoonVisualRestoreV1::SilverPixel(row[x]);
    }
    if(FAILED(texture->UnlockRect(0))){texture->Release();return NULL;}
    return texture;
}
#endif

HRESULT CSkyBox::InitDeviceObjects(LPDIRECT3DDEVICE9 pd3dDevice)
{

#ifdef __YMOON_1019
	if( FAILED( LoadTextureFromRes( pd3dDevice, MakePath( DIR_WEATHER, "Moon.dds"),
										&m_pMoonTexture[0] ) ) )
	{
		return D3DAPPERR_MEDIANOTFOUND;
	}
    m_pMoonTexture[1]=CreateSilverMoon(pd3dDevice,m_pMoonTexture[0]);
    if(!m_pMoonTexture[1])WriteLog("MOON_SILVER_TEXTURE_CONVERSION_FAILED");
#endif //__YMOON_1019
	if( FAILED( LoadTextureFromRes( pd3dDevice, MakePath( DIR_WEATHER, "sundisk.bmp"),
									   &m_pSunTexture ) ) )
	{
		return D3DAPPERR_MEDIANOTFOUND;
	}
	if( FAILED( LoadTextureFromRes( pd3dDevice, MakePath( DIR_WEATHER, "flare_3.tga"),
									   &m_pSunTexture2 ) ) )
	{
		return D3DAPPERR_MEDIANOTFOUND;
	}
	if( FAILED( LoadTextureFromRes( pd3dDevice, MakePath( DIR_WEATHER, "lenzflare_001.tga"),
									   &(m_pLensTexture[0])) ) )
	{
		return D3DAPPERR_MEDIANOTFOUND;
	}
	if( FAILED( LoadTextureFromRes( pd3dDevice, MakePath( DIR_WEATHER, "lenzflare_002.tga"),
									   &(m_pLensTexture[1])) ) )
	{
		return D3DAPPERR_MEDIANOTFOUND;
	}
	if( FAILED( LoadTextureFromRes( pd3dDevice, MakePath( DIR_WEATHER, "lenzflare_003.tga"),
									   &(m_pLensTexture[2])) ) )
	{
		return D3DAPPERR_MEDIANOTFOUND;
	}
	if( FAILED( LoadTextureFromRes( pd3dDevice, MakePath( DIR_WEATHER, "lenzflare_004.tga"),
									   &(m_pLensTexture[3])) ) )
	{
		return D3DAPPERR_MEDIANOTFOUND;
	}
	if( FAILED( LoadTextureFromRes( pd3dDevice, MakePath( DIR_WEATHER, "lenzflare_005.tga"),
									   &(m_pLensTexture[4])) ) )
	{
		return D3DAPPERR_MEDIANOTFOUND;
	}
	if( FAILED( LoadTextureFromRes( pd3dDevice, MakePath( DIR_WEATHER, "lenzflare_006.tga"),
									   &(m_pLensTexture[5])) ) )
	{
		return D3DAPPERR_MEDIANOTFOUND;
	}
	if( FAILED( LoadTextureFromRes( pd3dDevice, MakePath( DIR_WEATHER, "lenzflare_007.tga"),
									   &(m_pLensTexture[6])) ) )
	{
		return D3DAPPERR_MEDIANOTFOUND;
	}
	if( FAILED( LoadTextureFromRes( pd3dDevice, MakePath( DIR_WEATHER, "lenzflare_008.tga"),
									   &(m_pLensTexture[7])) ) )
	{
		return D3DAPPERR_MEDIANOTFOUND;
	}
	/*
	if( FAILED( LoadTextureFromRes( pd3dDevice, MakePath( DIR_WEATHER, "snow04.bmp"),
									   &m_pSnowTexture ) ) )
	{
		return D3DAPPERR_MEDIANOTFOUND;
	}
	*/
	if( g_Option.m_nTextureQuality == 2 )
	{
		if( FAILED( LoadTextureFromRes( pd3dDevice, MakePath( DIR_WEATHER, "skybox01_low.dds" ), &m_pSkyBoxTexture ) ) )
		{ return D3DAPPERR_MEDIANOTFOUND; }
		if( FAILED( LoadTextureFromRes( pd3dDevice, MakePath( DIR_WEATHER, "skybox02_low.dds"), &m_pSkyBoxTexture2 ) ) )
		{ return D3DAPPERR_MEDIANOTFOUND; }
		if( FAILED( LoadTextureFromRes( pd3dDevice, MakePath( DIR_WEATHER, "skybox03_low.dds"),  &m_pSkyBoxTexture3 ) ) )
		{ return D3DAPPERR_MEDIANOTFOUND; }
		if( FAILED( LoadTextureFromRes( pd3dDevice, MakePath( DIR_WEATHER, "cloud01_low.dds"), &m_pCloudTexture ) ) )
		{ return D3DAPPERR_MEDIANOTFOUND; }
		if( FAILED( LoadTextureFromRes( pd3dDevice, MakePath( DIR_WEATHER, "cloud02_low.dds"), &m_pCloudTexture2 ) ) )
		{ return D3DAPPERR_MEDIANOTFOUND; }
		if( FAILED( LoadTextureFromRes( pd3dDevice, MakePath( DIR_WEATHER, "cloud03_low.dds"), &m_pCloudTexture3 ) ) )
		{ return D3DAPPERR_MEDIANOTFOUND; }
	}
	else
	if( g_Option.m_nTextureQuality == 1 )
	{
		if( FAILED( LoadTextureFromRes( pd3dDevice, MakePath( DIR_WEATHER, "skybox01_low.dds" ), &m_pSkyBoxTexture ) ) )
		{ return D3DAPPERR_MEDIANOTFOUND; }
		if( FAILED( LoadTextureFromRes( pd3dDevice, MakePath( DIR_WEATHER, "skybox02_low.dds"), &m_pSkyBoxTexture2 ) ) )
		{ return D3DAPPERR_MEDIANOTFOUND; }
		if( FAILED( LoadTextureFromRes( pd3dDevice, MakePath( DIR_WEATHER, "skybox03.dds"),  &m_pSkyBoxTexture3 ) ) )
		{ return D3DAPPERR_MEDIANOTFOUND; }
		if( FAILED( LoadTextureFromRes( pd3dDevice, MakePath( DIR_WEATHER, "cloud01_low.dds"), &m_pCloudTexture ) ) )
		{ return D3DAPPERR_MEDIANOTFOUND; }
		if( FAILED( LoadTextureFromRes( pd3dDevice, MakePath( DIR_WEATHER, "cloud02_low.dds"), &m_pCloudTexture2 ) ) )
		{ return D3DAPPERR_MEDIANOTFOUND; }
		if( FAILED( LoadTextureFromRes( pd3dDevice, MakePath( DIR_WEATHER, "cloud03.dds"), &m_pCloudTexture3 ) ) )
		{ return D3DAPPERR_MEDIANOTFOUND; }
	}
	else
	{
		if( FAILED( LoadTextureFromRes( pd3dDevice, MakePath( DIR_WEATHER, "skybox01.dds" ), &m_pSkyBoxTexture ) ) )
		{ return D3DAPPERR_MEDIANOTFOUND; }
		if( FAILED( LoadTextureFromRes( pd3dDevice, MakePath( DIR_WEATHER, "skybox02.dds"), &m_pSkyBoxTexture2 ) ) )
		{ return D3DAPPERR_MEDIANOTFOUND; }
		if( FAILED( LoadTextureFromRes( pd3dDevice, MakePath( DIR_WEATHER, "skybox03.dds"),  &m_pSkyBoxTexture3 ) ) )
		{ return D3DAPPERR_MEDIANOTFOUND; }
		if( FAILED( LoadTextureFromRes( pd3dDevice, MakePath( DIR_WEATHER, "cloud01.dds"), &m_pCloudTexture ) ) )
		{ return D3DAPPERR_MEDIANOTFOUND; }
		if( FAILED( LoadTextureFromRes( pd3dDevice, MakePath( DIR_WEATHER, "cloud02.dds"), &m_pCloudTexture2 ) ) )
		{ return D3DAPPERR_MEDIANOTFOUND; }
		if( FAILED( LoadTextureFromRes( pd3dDevice, MakePath( DIR_WEATHER, "cloud03.dds"), &m_pCloudTexture3 ) ) )
		{ return D3DAPPERR_MEDIANOTFOUND; }
	}
	return S_OK;
}
HRESULT CSkyBox::RestoreDeviceObjects(LPDIRECT3DDEVICE9 pd3dDevice)
{
	if( m_pTopSkyBoxVB ) return S_OK;

	pd3dDevice->CreateVertexBuffer( 30 *sizeof(D3DSKYBOXVERTEX),
									D3DUSAGE_WRITEONLY, 0, D3DPOOL_SYSTEMMEM ,
									&m_pTopSkyBoxVB, NULL);
	pd3dDevice->CreateVertexBuffer( 348/*58*/ *sizeof(D3DSKYBOXVERTEX),
									D3DUSAGE_WRITEONLY, 0, D3DPOOL_SYSTEMMEM ,
									&m_pSideSkyBoxVB, NULL);
	pd3dDevice->CreateVertexBuffer( 4 *sizeof(D3DSUNVERTEX),
									D3DUSAGE_WRITEONLY, 0, D3DPOOL_SYSTEMMEM ,
									&m_pSunVB, NULL);

	for(int i=0;i<8;i++)
		pd3dDevice->CreateVertexBuffer( 4 *sizeof(D3DSUNVERTEX),
										D3DUSAGE_WRITEONLY, 0, D3DPOOL_SYSTEMMEM ,
										&m_pLensFlareVB[i],NULL);
	pd3dDevice->CreateVertexBuffer( 4*sizeof(D3DSUNVERTEX),
									D3DUSAGE_WRITEONLY, 0, D3DPOOL_SYSTEMMEM ,
									&m_pRainVB, NULL);
	pd3dDevice->CreateVertexBuffer( 4 *sizeof(D3DSUNVERTEX),
									D3DUSAGE_WRITEONLY, 0, D3DPOOL_SYSTEMMEM ,
									&m_pSnowVB, NULL);
	pd3dDevice->CreateVertexBuffer( 4 *sizeof(D3DSUNVERTEX),
									D3DUSAGE_WRITEONLY, 0, D3DPOOL_SYSTEMMEM ,
									&m_pStarVB, NULL);
	D3DSUNVERTEX* pRainVB;
	m_pRainVB->Lock( 0, 0, (void**)&pRainVB, 0 );
	pRainVB[0].p=D3DXVECTOR3( 0.0f, 2.0f, 0.0f); pRainVB[0].tu1=0.0f; pRainVB[0].tv1=0.0f;
	pRainVB[1].p=D3DXVECTOR3( 0.01f,2.0f, 0.0f); pRainVB[1].tu1=1.0f; pRainVB[1].tv1=0.0f;
	pRainVB[2].p=D3DXVECTOR3( 0.01f,0.0f, 0.0f); pRainVB[2].tu1=0.0f; pRainVB[2].tv1=1.0f;
	pRainVB[3].p=D3DXVECTOR3( 0.0f, 0.0f, 0.0f); pRainVB[3].tu1=1.0f; pRainVB[3].tv1=1.0f;
	pRainVB[0].c=pRainVB[1].c=D3DCOLOR_ARGB(0,128,128,128);
	pRainVB[2].c=pRainVB[3].c=D3DCOLOR_ARGB(100,128,128,128);
	m_pRainVB->Unlock();

	D3DSUNVERTEX* pSnowVB;
	m_pSnowVB->Lock( 0, 0, (void**)&pSnowVB, 0 );
	pSnowVB[0].p=D3DXVECTOR3( -0.05f,  0.05f, 0.0f); pSnowVB[0].tu1=0.0f; pSnowVB[0].tv1=0.0f;
	pSnowVB[1].p=D3DXVECTOR3(  0.05f,  0.05f, 0.0f); pSnowVB[1].tu1=1.0f; pSnowVB[1].tv1=0.0f;
	pSnowVB[2].p=D3DXVECTOR3(  0.05f, -0.05f, 0.0f); pSnowVB[2].tu1=1.0f; pSnowVB[2].tv1=1.0f;
	pSnowVB[3].p=D3DXVECTOR3( -0.05f, -0.05f, 0.0f); pSnowVB[3].tu1=0.0f; pSnowVB[3].tv1=1.0f;
	pSnowVB[0].c=pSnowVB[1].c=D3DCOLOR_ARGB(200,200,200,200);
	pSnowVB[2].c=pSnowVB[3].c=D3DCOLOR_ARGB(200,200,200,200);
	m_pSnowVB->Unlock();

	D3DSUNVERTEX* pStarVB;
	m_pStarVB->Lock( 0, 0, (void**)&pStarVB, 0 );
	pStarVB[0].p=D3DXVECTOR3(-0.1f, 50.0f, -0.1f); pStarVB[0].tu1=0.0f; pStarVB[0].tv1=0.0f;
	pStarVB[1].p=D3DXVECTOR3( 0.1f, 50.0f, -0.1f); pStarVB[1].tu1=1.0f; pStarVB[1].tv1=0.0f;
	pStarVB[2].p=D3DXVECTOR3( 0.1f, 50.0f,  0.1f); pStarVB[2].tu1=1.0f; pStarVB[2].tv1=1.0f;
	pStarVB[3].p=D3DXVECTOR3(-0.1f, 50.0f,  0.1f); pStarVB[3].tu1=0.0f; pStarVB[3].tv1=1.0f;
	pStarVB[0].c=pStarVB[1].c=D3DCOLOR_ARGB(255,255,200,100);
	pStarVB[2].c=pStarVB[3].c=D3DCOLOR_ARGB(255,255,200,100);
	m_pStarVB->Unlock();

	SetVertices();
	SetStarVertices();
	HRESULT hr=S_OK;
	return hr;
}
HRESULT CSkyBox::InvalidateDeviceObjects()
{
	SAFE_RELEASE(m_pTopSkyBoxVB);
	SAFE_RELEASE(m_pSideSkyBoxVB);
	SAFE_RELEASE(m_pSunVB);
	for(int i=0;i<8;i++) SAFE_RELEASE(m_pLensFlareVB[i]);
	SAFE_RELEASE(m_pRainVB);
	SAFE_RELEASE(m_pSnowVB);
	SAFE_RELEASE(m_pStarVB);
	return S_OK;
}
HRESULT CSkyBox::DeleteDeviceObjects()
{
#ifdef __YMOON_1019	
	SAFE_RELEASE(m_pMoonTexture[0]);
	SAFE_RELEASE(m_pMoonTexture[1]);
#endif //__YMOON_1019
	SAFE_RELEASE(m_pSkyBoxTexture);
	SAFE_RELEASE(m_pSkyBoxTexture2);
	SAFE_RELEASE(m_pSkyBoxTexture3);
	SAFE_RELEASE(m_pCloudTexture);
	SAFE_RELEASE(m_pCloudTexture2);
	SAFE_RELEASE(m_pCloudTexture3);
	SAFE_RELEASE(m_pSunTexture);
	SAFE_RELEASE(m_pSunTexture2);
	SAFE_RELEASE(m_pSnowTexture);
	int i = 0;
	for(i=0;i<8;i++) SAFE_RELEASE(m_pLensTexture[i]);

	SAFE_RELEASE(m_pTopSkyBoxVB);
	SAFE_RELEASE(m_pSideSkyBoxVB);
	SAFE_RELEASE(m_pSunVB);
	for(i=0;i<8;i++) SAFE_RELEASE(m_pLensFlareVB[i]);
	SAFE_RELEASE(m_pRainVB);
	SAFE_RELEASE(m_pSnowVB);
	SAFE_RELEASE(m_pStarVB);
	return S_OK;
}
