#ifdef __CLIENT
#define	D3DDEVICE	g_Neuz.m_pd3dDevice
#else
#define	D3DDEVICE	NULL
#define DLGMESSAGE( pMover, szText, dwColor )
#define	DLGMESSAGE_DBG( pMover, szText, dwColor )
#endif

#define	ERR_FILE	"c:\\neurospace\\program\\worldserver\\ws_err.txt"
// jeff
//#define	__0408	// full height
#define	__0422
#define __0514	// item num
#define	__0610	// optimize link
#define	__J0625
#define	__J0703
//#define __J0710	// sntp
#define	__J0715	// attack
#define	__J0716	// magic
#define __J0821	// QUEST
#define	__J0901	// DEBUG ITEM CONTAINER
#define	__J0906	// X3
#define	__J0915	// new corr
#define	__J1017_1	// pk serialize 
#define	__J1021	// VERIFY PARTY
#define	__J1112	// VENDOR
#define	__J1121	// no ntp
#define	__J1127	// RESPAWN, REVIVAL, SHOUT
#define	__J1128	// DROP PROB
#define	__J0104
#define	__J0109
#define	__J0119	// m_bDestroy
#define	__J0130
#define	__J0204

#define	__MSVR
//#define	__J0825	// MONITOR
//#define __DEV
//#define	__JNORMALIZE_0904
//#define	__EVENT_01	// EXP X 2

// lux
#define	__X1021
#define __XJUMP
#define	__DIP
#define __XCOLL
#define	__XMODEL8
#define __XVS
#define	__X0319
#define	__XCOLL2
#define __XSLIDE
#define __X2LINK
#define __X0617
#define __X0819
#define __X0110
//#define	__PK
#define	__PVP
#define	__XCOMBO
//#define	__EVE_0401A

// vampyre
#define __AIMOVER
#define __NEWTRACKING
#define __PARTS
#define	__NEWQUEST
#define	__NEWQUESTPROP
#define	__SMC_COMPILER
#define	__AIOLDRANGE
#define	__VATTACKRANGE
#define	__VACTIVEATTACK

// ssati
#define __USE_DB_LOG

#define	__Y0128
#define	__Y0210		// ∫‰∆ºº•

#define __ERRORTXT
#define	__USE_AUTH_KEY
#define	__SAVE_SEPARATELY
#define	__IDC
#define	__RESPAWN70

#define	__EH
#define	__ON_ERROR

// 2004/02/24
#define	__JVENDOR

// 2004/03/02
#define	__VREVIVAL
#define	__XNEWSTEAL
#define	__VCRITICAL

// 2004/03/09
#define	__Y0223

// 2004/03/16
#define __J0309

// 2004/03/17

// 2004/03/23
#define	__J0316
#define	__J0318

// 2004/03/30
#define	__J0324	//

// 2004/04/01
#define	__J0401

// 2004/04/08

// 2004/05/03
#define __J0322
#define __J0323
#define	__J0326
#define __J0329
#define	__J0402

#define __XFLY
#define __XAIRSHIP

#define __VMULTILANG

#define __Y0318
#define __Y0323
#define __Y0329
#define __Y0330
#define __Y0402_PROP
#define __Y0413
#define __Y0414
#define __Y0414_PROP
#define __Y0414_MPOWER
#define __Y0420_PROP
#define __Y0420_PROP_EXP
#define __Y0420_EXP
#define __Y0423

#define __NEWITEM
#define	__NEWDIALOG
#define	__NEWSVC
#define	__NEWMON

// 2004/05/14
#define	__Y0513

// 2004/05/18 - debug
//#define	__INFINITE

// 2004/06/01
#define		__XTURBO
#define		__XFXP0521
#define		__J0503

//#define		__J0518
#define	__18

// 2004/06/07
#define	__J0503
//#define __INFOCRITSECT_DEBUG__
#ifdef __INFOCRITSECT_DEBUG__
#ifdef __INFINITE
#undef	__INFINITE
#endif	// __INFINITE
#ifdef __SINGLE_PROCESS_THREAD
#undef	__SINGLE_PROCESS_THREAD
#endif	// __SINGLE_PROCESS_THREAD
#endif	// __INFOCRITSECT_DEBUG__

#define	__SEAM

#define	__EVE_FLY0621
#define	__NEWDROPITEM

#define	__NAN0713

#define	__SCHOOL0722

#define __SE0722

//#define	__SCHOOL0802
//#define	__POSTAIMSG0927
//#define	__THREADPRIORITY1010
#define	__IDSTACK1011

// 10.13
#define __ALL_PROCESS_SERIALIZE041005
#define __SINGLE_PROCESS_THREAD
#define __VERIFY_LOOP041010
#define __VERIFY_MEMPOOL

#define	__MAINSERVER

#define	__VERIFYLINKMAP1017
#define	__BUGFIX_INFINITELOOP041020
#define	__VERIFYITEMPROP1110