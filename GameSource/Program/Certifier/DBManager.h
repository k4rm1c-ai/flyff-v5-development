#ifndef __DBMANAGER_H__
#define	__DBMANAGER_H__

#include "query.h"
#include "ar.h"
#include "mempool.h"
#include "LegacyLoginIngressV1.h"
#include <dplay.h>

#include <map>
#include <string>
#include <set>
using	namespace	std;

const	DWORD	DB_QUERY_TIME_LIMIT	= INFINITE;
enum QUERYMODE
	{	NEW_ACCOUNT, CERTIFY, CLOSE_EXISTING_CONNECTION,	};

typedef	struct	tagACCOUNT_INFO
{
	char	szAccount[MAX_ACCOUNT];
	char	szPassword[MAX_PASSWORD];
}	ACCOUNT_INFO, *LPACCOUNT_INFO;

typedef	struct tagDB_OVERLAPPED_PLUS
{
	OVERLAPPED Overlapped;
	int		nQueryMode;
	char	szQuery[128];
	ACCOUNT_INFO	AccountInfo;
	DWORD	dpId;
	CAr ar;
	BYTE	lpBuf[512];
	u_long	uBufSize;
}	DB_OVERLAPPED_PLUS, *LPDB_OVERLAPPED_PLUS;

class CDbManager
{
protected:
	enum	{	DEFAULT_DB_WORKER_THREAD_NUM	= 8	};
	HANDLE	m_hDbWorkerThreadTerminate[DEFAULT_DB_WORKER_THREAD_NUM];
    LegacyLoginIngressV1::QueueGate m_loginQueue;
public:
	CMemPool<DB_OVERLAPPED_PLUS>*	m_pDbIOData;
	HANDLE	m_hDbCompletionPort;
    BOOL QueueRequest(const BYTE* payload,u_long bytes,DPID dpid,int mode);
    void ReleaseRequest(LPDB_OVERLAPPED_PLUS job);

public:
	void GetStrTime( CTime *time, char *strbuf );
//	Constructions
	CDbManager();
	~CDbManager();
//	Operations
	void	Certify( CQuery & qry, LPDB_OVERLAPPED_PLUS lpDbOverlappedPlus );
	BOOL	DBQryAccount( CQuery& query, char* szAccount, char* szPass );
	void	CloseExistingConnection( CQuery & qry, LPDB_OVERLAPPED_PLUS lpDbOverlappedPlus );
#ifdef __SCHOOL0701
	set<string>	m_eveSchoolAccount;
	BOOL	LoadEveSchoolAccount( void );
#endif	// __SCHOOL0701
	BOOL	IsEveSchoolAccount( const char* pszAccount );
	BYTE	GetAccountFlag( int f18, LPCTSTR szAccount );
	void	OnCertifyQueryOK( CQuery & qry, LPDB_OVERLAPPED_PLUS lpDbOverlappedPlus );
};

u_int	__stdcall	DbWorkerThread( LPVOID lpDbManager );	// DbWorkerThread

#endif	// __DBMANAGER_H__