// stdafx.h : include file for standard system include files,
//  or project specific include files that are used frequently, but
//      are changed infrequently
//

#if !defined(AFX_NEUZVERSION_H__A9DB83DB_A9FD_11D0_BFD1_444553540000__INCLUDED_)
#define AFX_NEUZVERSION_H__A9DB83DB_A9FD_11D0_BFD1_444553540000__INCLUDED_

// 여기에 자신의 버전 정의를 작성한다.
// *Version.h 파일은 소스 세이프에 넣지 말고 각자 작업을 하며 수동으로 타 작업자와 맞춘다.
// 자신만의 버젼을 수정하고 최후에 맞춘다.
// ex) #define __VAMPYRE_COMBAT // 날짜, 내용 
// 정의 형태 __자신의이름_수정키워드_날짜 
// 오류 방지를 위해 앞에 언더바 두 개를 붙일 것
#define		__NEUZ

//#define __J

#define		__VAMPYRE
//#define __VAMPYRE_TITLE // 5월 7일, 타이틀이 포함됨  
//#define __VAMPYRE_3D    // 5월 7일, 남인환이 만든 3D 처리부 
//#define __VAMPYRE_TILE    // 5월 7일, 남인환이 만든 3D 처리부 
#define		__AIMOVER
#define __NEWTRACKING
#define __NEWINTERFACE
#define __NEWMUSIC
#define __NEWQUEST
#define __NEWSCRIPT
#define __NEWQUESTPROP
#define __NEWPROCESS
#define	__MESSENGER
#define __VREVIVAL
#define __VCRITICAL

#define __PK
#define __PVP

#define __PARTS
#define __REV

#define __MASTER		// 최종 마스터버전.

#ifndef __MASTER
#define		__XUZHU
//#define		__XUZHUPOS
//#define		__EXPERT
//#define		__XNOMOB
#define		__PROF
#define		__X15TEST

#define		__DEV

//#define		__AMAKI		// 아마키 동영상 작업용.
#endif // MASTER

#define		__XVS
#define		__DIP
#define		__XCOLL
#define		__XCOLL2
#define		__XPICK
#define		__X2LINK
#define		__XSLIDE
//#define		__X15	// 클라에선 이걸 붙이지 말것
//#define		__X0514
//#define		__X0526
#define		__X0819
#define		__XCOMBO
#define		__X0304

#define	__TRANSFER_ERROR_TEXT
#ifdef __MASTER
//#define	ADDR_CERTIFIER	"218.145.91.2"		// test
//#define   ADDR_CERTIFIER  "211.39.157.172"	// 정식
#ifdef _OFFICETEST
	#define   ADDR_CERTIFIER  "192.168.1.92"	// 정식
#else // _OFFICETEST
	#define   ADDR_CERTIFIER  "211.39.132.149"	// 정식
#endif // _OFFICETEST
#	ifdef __TRANSFER_ERROR_TEXT
#define	ADDR_ACCUMULATOR	"211.33.142.133"		// test
//#define	ADDR_ACCUMULATOR	"211.39.157.172"	// 정식
#	endif	// __TRANSFER_ERROR_TEXT
#else	// __MASTER
#	ifdef __TRANSFER_ERROR_TEXT
#	undef __TRANSFER_ERROR_TEXT
#	endif	// __TRANSFER_ERROR_TEXT
#endif	// __MASTER

#define	__0325
#define	__0326
#define __0410
//#define __0516
#define __0514
#define __0610
#define __J0625
#define __J0703
//#define __J0710	// ntp
#define __J0715
#define __J0716
#define __J0721
#define __J0723
#define __J0820
#define __J0821
#define __J0822
#define	__J0830
#define __J0901
#define __J0906
#define	__JSERIALIZE_0904
#define __J0915
#define __J1017_1
#define	__J1021
#define __J1112
#define	__J1121	// no ntp
#define	__J1127	// RESPAWN, REVIVAL, SHOUT
//#define __J1216
#define	__CRC
#define	__USE_AUTH_KEY
#define	__J0104
#define	__J0108
#define __J0119
#define	__CLOSE_EXISTING_CONNECTION
#define	__J0130
#define	__J0204
#ifndef _OFFICETEST
//	#define	__USE_NPROTECT
//	#define __NPROTECT_VER 0
#endif // _OFFICETEST
#define	__JVENDOR
#define __J0227
#define	__J0309
#define __J0316
#define __J0318
#define	__J0324
#define		__APPPATH	// 정섭 레지스트


// online mode
//#define __REG

#define		__Y0128
#define		__Y0202
#define		__Y0205
#define		__Y0210
#define		__Y0216
#define		__Y0220
#define		__Y0223
#define		__Y0228


#define __VAMPYRE_TITLE
#define __ONLINE

#ifdef __ONLINE
	#define __0411
#endif

/*
#define __VERSION	0x0200
#define	__LATENCYMASKING
#define __CONNECT12
*/

#define		__XDEBUG
#define		__TEXTUREBLENDTEST
#define	__MSVR
#define __TRANSFER_ERROR_TEXT
//#define	__THREAD_PRIORITY_ABOVE_NORMAL
//#define		__ONLINE
//#define		__VERSION	0x0200

// 2004/04/01
#define	__J0401

// 2004/05/03
#define __XFLY
#define __XAIRSHIP
#define __J0223
#define __J0228
#define __J0322
#define __J0323
#define __J0326
#define __J0402
#define	__Y0318
#define	__Y0323
#define	__Y0325
#define	__Y0329
#define	__Y0330
#define	__Y0402
#define	__Y0402_PROP
#define	__Y0413
#define	__Y0414
#define	__Y0414_PROP
#define	__Y0414_MPOWER
#define	__Y0414_MOTION
#define	__Y0420
#define	__Y0420_PROP
#define	__Y0420_PROP_EXP
#define	__Y0421
#define	__Y0422
#define	__Y0423
#define __NEWDIALOG
#define __NEWSVC
#define __VATTACKRANGE
#define __VACTIVEATTACK
#define __VMULTILANG
#define __NEWITEM
#define	__VMULTIIME

// 04/05/14
#define	__Y0513


// 04/06/01
#define		__J0503
//#define		__J0518

// 04/06/08
#define		__18

#define	__MAINSERVER

#define	__SCHOOL0722

#define __SE0722

//{{AFX_INSERT_LOCATION}}
// Microsoft Visual C++ will insert additional declarations immediately before the previous line.

#endif // !defined(AFX_NEUZVERSION_H__A9DB83DB_A9FD_11D0_BFD1_444553540000__INCLUDED_)