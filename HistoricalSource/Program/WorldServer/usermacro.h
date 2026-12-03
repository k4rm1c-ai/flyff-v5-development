#ifndef __USERMACRO_H__
#define __USERMACRO_H__

#define ALLOCBLOCK( ar )	\
							CAr ar;

#define	GETBLOCK( ar, lpBuf, nBufSize )	\
										int nBufSize;	\
										LPBYTE lpBuf	= ar.GetBuffer( &nBufSize );

#define	USERPTR		\
										( (CUser*)pBucket->m_value )

#define FOR_VISIBILITYRANGE( pCtrl )	\
										CMyBucket<CCtrl*>* pBucket;	\
										pCtrl->m_2pc.Lock();	\
										pBucket	= pCtrl->m_2pc.GetFirstActive();	\
										while( pBucket )	\
										{

#define	NEXT_VISIBILITYRANGE( pCtrl )	\
											pBucket		= pBucket->pNext;	\
										}	\
										pCtrl->m_2pc.Unlock();

#endif // USERMACRO_H