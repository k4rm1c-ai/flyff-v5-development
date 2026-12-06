#include "stdafx.h"
#include "Environment.h"
#include <ctime>
#include <cstdio>
#ifdef __CORESERVER
#include <random>
#include <io.h>
#endif

#ifdef __CORESERVER
#include "dpcoresrvr.h"
extern	CDPCoreSrvr g_dpCoreSrvr;
#endif // __CORESERVER

/*--------------------------------------------------------------------------------*/

CEnvironment::CEnvironment()
{
    m_weatherKind=WeatherClimateV1::Sunny;
#ifdef __CLIENT
    m_visualFrom=WeatherClimateV1::For(WeatherClimateV1::Sunny);
    m_visualTick=GetTickCount()-8000u;
#endif
#ifdef __CORESERVER
    m_weatherCommand=-1; // current GM override, not a lossy command mailbox
#endif
	m_bRain = m_bSnow = FALSE;
	m_tRainTime.Set( MIN( 10 ) );
	m_tSnowTime.Set( MIN( 10 ) );
#ifdef __CORESERVER
	m_Authority = FALSE;
	m_hWorker	= m_hCloseWorker	= NULL;
#endif // __CORESERVER
}

CEnvironment::~CEnvironment()
{
#ifdef __CORESERVER
	CloseWorkers();
#endif // __CORESERVER
}

void CEnvironment::SetKind(int kind)
{
    if(!WeatherClimateV1::Valid(kind)||kind==Kind())return;
#ifdef __CLIENT
    m_visualFrom=Visual();m_visualTick=GetTickCount();
#endif
    InterlockedExchange(&m_weatherKind,kind);
    m_bRain=WeatherClimateV1::Rain(kind)?TRUE:FALSE;
    m_bSnow=WeatherClimateV1::Snow(kind)?TRUE:FALSE;
}
#ifdef __CLIENT
WeatherClimateV1::Profile CEnvironment::Visual() const
{
    const float t=WeatherClimateV1::Smooth(float(GetTickCount()-m_visualTick)/8000.f);
    return WeatherClimateV1::Blend(m_visualFrom,WeatherClimateV1::For(Kind()),t);
}
void CEnvironment::ResetVisual()
{
    InterlockedExchange(&m_weatherKind,WeatherClimateV1::Sunny);
    m_bRain=m_bSnow=FALSE;
    m_visualFrom=WeatherClimateV1::For(WeatherClimateV1::Sunny);m_visualTick=GetTickCount()-8000u;
}
#endif
void CEnvironment::Serialize(CAr& ar)
{
    if(ar.IsStoring())
    {
        const int k=Kind();
        const BOOL rain=WeatherClimateV1::Rain(k)?TRUE:FALSE,snow=WeatherClimateV1::Snow(k)?TRUE:FALSE;
        ar << rain << snow << (BYTE)k;
    }
    else
    {
        BOOL rain=FALSE,snow=FALSE;BYTE kind=255;
        ar >> rain >> snow >> kind;
        if(!ar.IsOverrun()&&WeatherClimateV1::Valid(kind)&&
           rain==(WeatherClimateV1::Rain(kind)?TRUE:FALSE)&&snow==(WeatherClimateV1::Snow(kind)?TRUE:FALSE))
            SetKind(kind);
    }
}

#ifdef __CORESERVER
BOOL CEnvironment::CreateWorkers( void )
{
	DWORD dwThreadId;
	m_hCloseWorker	= CreateEvent( NULL, FALSE, FALSE, NULL );
	m_hWorker	= chBEGINTHREADEX( NULL, 0, _Worker, this, 0, &dwThreadId );
	if( m_hWorker == NULL )
		return FALSE;
	return TRUE;
}

void CEnvironment::CloseWorkers( void )
{
	CLOSE_THREAD( m_hWorker, m_hCloseWorker );
}

UINT CEnvironment::_Worker( LPVOID pParam )
{
	CEnvironment* pEnvironment	= (CEnvironment*)pParam;
	pEnvironment->Worker();
	return 0;
}

namespace {
int WeatherDay()
{
    SYSTEMTIME t;GetLocalTime(&t);return t.wYear*10000+t.wMonth*100+t.wDay;
}
WeatherClimateV1::Natural natural={0,-1,0};
std::mt19937& WeatherRng()
{
    static std::mt19937 rng([]()->unsigned {
        try { std::random_device rd;return rd()^unsigned(GetTickCount64()); }
        catch(...) {return unsigned(GetTickCount64())^unsigned(time(NULL))^GetCurrentProcessId();}
    }());return rng;
}
void ReadWeather()
{
    FILE* f=NULL;int day=0,kind=-1;long long until=0;
    if(fopen_s(&f,"WeatherCycleV1.dat","r")||!f)return;
    if(fscanf_s(f,"FV5WEATHER1 %d %d %lld",&day,&kind,&until)==3&&
       WeatherClimateV1::Valid(kind)&&day>0&&until>0)
        natural={day,kind,until};
    fclose(f);
}
void SaveWeather()
{
    FILE* f=NULL;
    if(fopen_s(&f,"WeatherCycleV1.tmp","w")||!f){WriteLog("WEATHER_STATE_WRITE_FAILED");return;}
    const bool ok=fprintf(f,"FV5WEATHER1 %d %d %lld\n",natural.day,natural.kind,(long long)natural.until)>0
        && fflush(f)==0 && _commit(_fileno(f))==0;
    const bool closed=fclose(f)==0;
    if(!ok||!closed||!MoveFileExA("WeatherCycleV1.tmp","WeatherCycleV1.dat",MOVEFILE_REPLACE_EXISTING|MOVEFILE_WRITE_THROUGH))
        WriteLog("WEATHER_STATE_WRITE_FAILED");
}
void RollWeatherIfDue()
{
    const int day=WeatherDay();const int64_t now=(int64_t)time(NULL);
    if(!WeatherClimateV1::NeedsRoll(natural,day,now))return;
    auto& rng=WeatherRng();
    const int kind=WeatherClimateV1::RollKind(natural.kind,rng());
    natural={day,kind,now+60LL*WeatherClimateV1::DurationMinutes(kind,rng())};
    SaveWeather();
    WriteLog("WEATHER_ROLL_V1 day=%d kind=%s duration=%d",day,WeatherClimateV1::Name(kind),(int)((natural.until-now)/60));
}
}
void CEnvironment::QueueWeather(int action)
{
    if(!action||action<-WeatherClimateV1::Count||action>WeatherClimateV1::Count)return;
    LONG previous=InterlockedCompareExchange(&m_weatherCommand,0,0);
    for(;;)
    {
        const LONG next=WeatherClimateV1::Override((int)previous,action);
        const LONG seen=InterlockedCompareExchange(&m_weatherCommand,next,previous);
        if(seen==previous)
        {
            WriteLog("WEATHER_OVERRIDE_V1 action=%d active=%d",action,(int)next);
            return;
        }
        previous=seen;
    }
}
void CEnvironment::Worker(void)
{
    ReadWeather();RollWeatherIfDue();
    unsigned heartbeat=0;
    SetKind(natural.kind);
    g_dpCoreSrvr.SendEnvironment(m_bRain,m_bSnow);
    while(WaitForSingleObject(m_hCloseWorker,1000)==WAIT_TIMEOUT)
    {
        RollWeatherIfDue();
        const int manual=(int)InterlockedCompareExchange(&m_weatherCommand,0,0);
        const int next=WeatherClimateV1::Effective(natural.kind,manual);
        const bool changed=next!=Kind();
        if(changed)SetKind(next);
        if(changed||++heartbeat>=60){heartbeat=0;g_dpCoreSrvr.SendEnvironment(m_bRain,m_bSnow);}
    }
}
#endif // __CORESERVER

CEnvironment	g_Environment;

