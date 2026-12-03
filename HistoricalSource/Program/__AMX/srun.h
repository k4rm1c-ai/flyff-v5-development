#ifndef _SRUN_H_
#define _SRUN_H_

#include "amx.h"

// AMX인스턴스를 모두 초기화 
extern int Init_AMX( const char* szFile, int nFunc, char* szFunctions[] );

// AMX인스턴스를 모두 클리어 
extern void Exit_AMX();

// 스크립트 함수를 콜한다. 
extern int Call_AMX( int nIndex, cell* pResult, int nCount, cell nParams[] );
#endif // _SRUN_H_