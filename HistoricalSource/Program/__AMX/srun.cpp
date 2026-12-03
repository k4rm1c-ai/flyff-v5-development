//  Simple "run-time" for the "Small" Abstract Machine
// 
//  Copyright (c) ITB CompuPhase, 1997-2004
//
//  This file may be freely used. No warranties of any kind.

#include "stdafx.h"
/*
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>     // for memset() (on some compilers) 
*/
#include <signal.h>
#include "osdefs.h"     // for _MAX_PATH 
#include "amx.h"
#include <time.h>
#include "srun.h"

////////////////////////////////////////////////////////////////////////
// extern 
////////////////////////////////////////////////////////////////////////
extern "C" {

extern int amx_ConsoleInit(AMX *amx);
extern int amx_ConsoleCleanup(AMX *amx);
extern int amx_CoreInit(AMX *amx);
extern int amx_CoredCleanp(AMX *amx);
extern int amx_FloatInit(AMX *amx);

}

////////////////////////////////////////////////////////////////////////
// define
////////////////////////////////////////////////////////////////////////
typedef struct tagSTACKINFO 
{
	long maxstack, maxheap;
} STACKINFO;

static int g_nFuncIndex[64];	// public 함수의 인덱스를 담고 있다.

typedef int ( AMXAPI *LPFN_DEBUG_FUNCTION)(AMX*);

////////////////////////////////////////////////////////////////////////
// global
////////////////////////////////////////////////////////////////////////
static int abortflagged = 0;

static AMX				g_amx;
static STACKINFO		g_stackInfo;

////////////////////////////////////////////////////////////////////////
// functions
////////////////////////////////////////////////////////////////////////

void sigabort(int sig)
{
	abortflagged=1;
	signal(sig,sigabort); // re-install the signal handler 
}

// srun_Monitor()
// A simple debug hook, that allows the user to break out of a program
// and that monitors stack usage.
int AMXAPI srun_Monitor( AMX* amx )
{
	int err;
	unsigned short flags;
	STACKINFO *stackinfo;
	
	switch (amx->dbgcode) 
	{
	case DBG_INIT:
		amx_Flags(amx,&flags);
		return (flags & AMX_FLAG_NOCHECKS) ? AMX_ERR_DEBUG : AMX_ERR_NONE;
		
	case DBG_LINE:
		// record the heap and stack usage 
		err = amx_GetUserData(amx, AMX_USERTAG('S','t','c','k'), (void**)&stackinfo);
		if (err == AMX_ERR_NONE) {
			if (amx->stp - amx->stk > stackinfo->maxstack)
				stackinfo->maxstack = amx->stp - amx->stk;
			if (amx->hea - amx->hlw > stackinfo->maxheap)
				stackinfo->maxstack = amx->stp - amx->stk;
		} 
		
		// check whether an "abort" was requested 
		return abortflagged ? AMX_ERR_EXIT : AMX_ERR_NONE;
		
	default:
		return AMX_ERR_DEBUG;
	} 
}


// aux_LoadProgram()
// Load a compiled Small script into memory and initialize the abstract machine.
// This function is extracted out of AMXAUX.C.
int AMXAPI aux_LoadProgram( AMX* amx, 
						    char* filename, 
							void* memblock,
                            LPFN_DEBUG_FUNCTION amx_Debug )
{
	FILE *fp;
	AMX_HEADER hdr;
	int result, didalloc;
	
	// open the file, read and check the header 
	if( (fp = fopen(filename, "rb")) == NULL )
		return AMX_ERR_NOTFOUND;

	fread(&hdr, sizeof hdr, 1, fp);
	amx_Align16(&hdr.magic);
	amx_Align32((uint32_t *)&hdr.size);
	amx_Align32((uint32_t *)&hdr.stp);
	if( hdr.magic != AMX_MAGIC ) 
	{
		fclose(fp);
		return AMX_ERR_FORMAT;
	} 
	
	// allocate the memblock if it is NULL 
	didalloc = 0;
	if( memblock == NULL ) 
	{
		if ((memblock = malloc(hdr.stp)) == NULL) 
		{
			fclose(fp);
			return AMX_ERR_MEMORY;
		} 
		didalloc = 1;
		// after amx_Init(), amx->base points to the memory block 
	} 
	
	// read in the file
	rewind(fp);
	fread(memblock, 1, (size_t)hdr.size, fp);
	fclose(fp);
	
	// initialize the abstract machine 
	memset(amx, 0, sizeof *amx);
	amx_SetDebugHook(amx, amx_Debug);     // set up the debug hook 
	result = amx_Init(amx, memblock);
	
	// free the memory block on error, if it was allocated here 
	if( result != AMX_ERR_NONE && didalloc )  
	{
		free(memblock);
		amx->base = NULL;                   //avoid a double free 
	} 
	
	return result;
}

// aux_FreeProgram()
// Clean up a program and free memory.
// This function is extracted out of AMXAUX.C.
int AMXAPI aux_FreeProgram( AMX* amx )
{
	if( amx->base ) 
	{
		amx_Cleanup( amx );
		free( amx->base );
		memset( amx, 0, sizeof(AMX) );
	} 
	
	return AMX_ERR_NONE;
}

// aux_StrError()
// Convert an error code to a "readable" string.
// This function is extracted out of AMXAUX.C.
char * AMXAPI aux_StrError(int errnum)
{
	static char *messages[] = {
		/* AMX_ERR_NONE      */ "(none)",
		/* AMX_ERR_EXIT      */ "Forced exit",
		/* AMX_ERR_ASSERT    */ "Assertion failed",
		/* AMX_ERR_STACKERR  */ "Stack/heap collision (insufficient stack size)",
		/* AMX_ERR_BOUNDS    */ "Array index out of bounds",
		/* AMX_ERR_MEMACCESS */ "Invalid memory access",
		/* AMX_ERR_INVINSTR  */ "Invalid instruction",
		/* AMX_ERR_STACKLOW  */ "Stack underflow",
		/* AMX_ERR_HEAPLOW   */ "Heap underflow",
		/* AMX_ERR_CALLBACK  */ "No (valid) native function callback",
		/* AMX_ERR_NATIVE    */ "Native function failed",
		/* AMX_ERR_DIVIDE    */ "Divide by zero",
		/* AMX_ERR_SLEEP     */ "(sleep mode)",
		/* 13 */                "(reserved)",
		/* 14 */                "(reserved)",
		/* 15 */                "(reserved)",
		/* AMX_ERR_MEMORY    */ "Out of memory",
		/* AMX_ERR_FORMAT    */ "Invalid/unsupported P-code file format",
		/* AMX_ERR_VERSION   */ "File is for a newer version of the AMX",
		/* AMX_ERR_NOTFOUND  */ "File or function is not found",
		/* AMX_ERR_INDEX     */ "Invalid index parameter (bad entry point)",
		/* AMX_ERR_DEBUG     */ "Debugger cannot run",
		/* AMX_ERR_INIT      */ "AMX not initialized (or doubly initialized)",
		/* AMX_ERR_USERDATA  */ "Unable to set user data field (table full)",
		/* AMX_ERR_INIT_JIT  */ "Cannot initialize the JIT",
		/* AMX_ERR_PARAMS    */ "Parameter error",
    };
	if (errnum < 0 || errnum >= sizeof messages / sizeof messages[0])
		return "(unknown)";
	return messages[errnum];
}

void TraceOnError( AMX *amx, int error )
{
	if( error != AMX_ERR_NONE ) 
	{
		TRACE("Run time error %d: \"%s\" on line %ld\n",
			error, aux_StrError(error), (long)amx->curline);
	} 
}

void ExitInstance_AMX( AMX* amx )
{
	// Free the compiled script and resources. This also unloads and DLLs or
	// shared libraries that were registered automatically by amx_Init().
	aux_FreeProgram( amx );
}

int InitInstance_AMX( AMX* amx, STACKINFO* pSI, const char* szFile, int nFunc, char* szFunctions[] )
{
	int err;
	
	// Load the program and initialize the abstract machine. 
	err = aux_LoadProgram( amx, (char*)szFile, NULL, srun_Monitor );
	if( err != AMX_ERR_NONE ) 
		return 0;

	signal(SIGINT, sigabort);
	
	amx_ConsoleInit( amx );
	
	err = amx_FloatInit( amx );
	TraceOnError( amx, err );
	if( err != AMX_ERR_NONE ) 
		return 0;

	err = amx_CoreInit( amx );
	TraceOnError( amx, err );
	if( err != AMX_ERR_NONE ) 
		return 0;
	
	memset( pSI, 0, sizeof(STACKINFO) );
	err = amx_SetUserData( amx, AMX_USERTAG('S','t','c','k'), pSI );
	TraceOnError( amx, err );
	if( err != AMX_ERR_NONE ) 
		return 0;
	
	for( int i=0; i<nFunc; ++i )
	{
		err = amx_FindPublic( amx, szFunctions[i], &g_nFuncIndex[i] );
		if( err != AMX_ERR_NONE ) 
			return 0;
	}

	return 1;
}

// AMX인스턴스를 모두 클리어 
void Exit_AMX()
{
	ExitInstance_AMX( &g_amx );
}

// AMX인스턴스를 모두 초기화 
int Init_AMX( const char* szFile, int nFunc, char* szFunctions[] )
{
	return InitInstance_AMX( &g_amx, &g_stackInfo, szFile, nFunc, szFunctions );
}

AMX* GetCurrentAMX()
{
	return &g_amx;		// TODO: TlsGetValue( ... );
}


/*

template <class T> 
int Call_AMX( int nIndex, cell* pResult, T a )
{
	AMX* amx = GetCurrentAMX();
	*pResult = 0;
	
	int n = g_nFuncIndex[ nIndex ];
	int err = amx_Exec(amx, pResult, n, 1, a );
	while( err == AMX_ERR_SLEEP )
		err = amx_Exec(amx, pResult, AMX_EXEC_CONT, 0);
	TraceOnError( amx, err );
	return err;
}

template <class T> 
int Call_AMX( int nIndex, cell* pResult, T a, T b )
{
	AMX* amx = GetCurrentAMX();
	*pResult = 0;
	
	int n = g_nFuncIndex[ nIndex ];
	int err = amx_Exec(amx, pResult, n, 2, a, b );
	while( err == AMX_ERR_SLEEP )
		err = amx_Exec(amx, pResult, AMX_EXEC_CONT, 0);
	TraceOnError( amx, err );
	return err;
}
*/
int Call_AMX( int nIndex, cell* pResult, int nCount, cell params[] )
{
	AMX* amx = GetCurrentAMX();
	
	int n = g_nFuncIndex[ nIndex ];
	int err = amx_Execv(amx, pResult, n, nCount, params );
	while( err == AMX_ERR_SLEEP )
		err = amx_Exec(amx, pResult, AMX_EXEC_CONT, 0);
	return err;
}
