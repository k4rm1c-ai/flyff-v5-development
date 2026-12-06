#ifndef __ENVIRONMENT_H__ 
#define	__ENVIRONMENT_H__

#ifdef __CORESERVER
#include "Ar.h"
#endif // __cORESERVER

#include "WeatherClimateV1.h"

class CEnvironment
{
    volatile LONG m_weatherKind;
#ifdef __CLIENT
    WeatherClimateV1::Profile m_visualFrom;
    DWORD m_visualTick;
#endif
#ifdef __CORESERVER
    volatile LONG m_weatherCommand;
#endif
public:
	BOOL	m_bRain;
	BOOL	m_bSnow;
	CTimer  m_tRainTime;
	CTimer  m_tSnowTime;
public:
//	Constructions
	CEnvironment();
	~CEnvironment();
	void Serialize( CAr & ar );
    int Kind() const {return (int)m_weatherKind;}
    void SetKind(int kind);
#ifdef __CLIENT
    WeatherClimateV1::Profile Visual() const;
    void ResetVisual();
#endif

#ifdef __CORESERVER
public:
	BOOL	m_Authority;
public:
	HANDLE	m_hWorker;
	HANDLE	m_hCloseWorker;
	
public:
	BOOL	CreateWorkers( void );
	void	CloseWorkers( void );
	static	UINT	_Worker( LPVOID pParam );
	void	Worker( void );
    void QueueWeather(int action);
#endif // __CORESERVER
};

#endif	//	__ENVIRONMENT_H__