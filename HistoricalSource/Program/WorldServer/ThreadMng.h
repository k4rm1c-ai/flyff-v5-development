#ifndef __THREADMNG_H__
#define __THREADMNG_H__

#if defined(__INFOCRITSECT_DEBUG__) || defined(__DEADLOCK__)
#	ifndef __DEADLOCK__
#include <map>
using	namespace	std;
#	endif	// __DEADLOCK__
u_int	__stdcall	DeadlockThread( LPVOID pParam );
#endif	// __INFOCRITSECT_DEBUG__ or __DEADLOCK__

u_int	__stdcall	ProcessingThread( LPVOID lpvThreadParameter );
u_int	__stdcall	NotifyThread( LPVOID lpvThreadParameter );
u_int	__stdcall	RespawnThread( LPVOID lpvThreadParameter );

#define MAX_WORLD_SIZE	32

#if defined(__INFOCRITSECT_DEBUG__) || defined(__DEADLOCK__)
typedef	struct	_sThread
{
	HANDLE	hThread;
	HANDLE	hClose;
	HANDLE	hHeartbeat;
}	sThread;
#	ifdef __INFOCRITSECT_DEBUG__
#define	MAX_DEADLOCK	0x40
class CThreadDesc
{
public:
	CThreadDesc( const char* sDesc );
	~CThreadDesc()	{}

	static void PrintInfo()
	{
		CTime time	= CTime::GetCurrentTime();
		ofstream fout( (LPCSTR)time.Format( "../Threads%Y%m%d%H%M%S.txt" ) );
		if(!fout)
			return;
		sm_oCritSec.Enter();
		map<DWORD, string>::iterator it = sm_oMap.begin();
		while(it != sm_oMap.end())
		{
			fout << it->first << ": " << it->second << ends << endl;
			it++;
		}
		sm_oCritSec.Leave();
		fout.close();
	}
private:
	static	CMclCritSec		sm_oCritSec;
	static	map<DWORD, string>	sm_oMap;
};
#	endif	// __INFOCRITSECT_DEBUG__
#endif	// __INFOCRITSECT_DEBUG__ or __DEADLOCK__

class CThreadMng
{
public:
	HANDLE	m_ahProcessingThread[MAX_WORLD_SIZE];
	HANDLE	m_hNotifyThread;
	HANDLE	m_hRespawnThread;
	WSAEVENT	m_ahStopProcessing[MAX_WORLD_SIZE];
	WSAEVENT	m_hStopNotify;
	WSAEVENT	m_hStopRespawn;

public:
//	Constructions
	CThreadMng();
	~CThreadMng();

//	Operations
	void	Run( void );
#ifdef __INSTANCE_DUNGEON
	void	AddProcessingThread( CWorld* pWorld );
#endif	// __INSTANCE_DUNGEON
	void	Cleanup( void );
	void	pttrace( CWorld* pWorld );
	void	nttrace( void );
	void	rttrace( int uRespawned );
	void	ToggleProfiling();
};


#endif	// __THREADMNG_H__