#ifndef __SHORTCUT_H__
#define __SHORTCUT_H__

#pragma once

#define	SHORTCUT_NONE    0
#define	SHORTCUT_ETC     1
#define	SHORTCUT_APPLET  2
#define	SHORTCUT_MOTION  3
#define	SHORTCUT_SCRIPT  4
#define	SHORTCUT_ITEM    5
//#define	SHORTCUT_CARD    5
//#define	SHORTCUT_JACKBOX 6
#define	SHORTCUT_SKILL   6
#define SHORTCUT_OBJECT  7
#define SHORTCUT_CHAT    8

typedef struct tagSHORTCUT
{
	DWORD     m_dwShortcut ; // 历厘 
	DWORD     m_dwId       ; // 历厘 
	DWORD     m_dwType     ; // 历厘 
	DWORD     m_dwIndex    ; // 历厘 
	DWORD     m_dwUserId   ; // 历厘 
	DWORD     m_dwData     ; // 历厘 
	TCHAR     m_szString[128]; // SHORTCUT_CHAT老 版快 历厘.
	BOOL IsEmpty() { return m_dwShortcut == SHORTCUT_NONE; }
	void Empty() { m_dwShortcut = SHORTCUT_NONE; }
} SHORTCUT,* LPSHORTCUT;


#endif //__SHORTCUT_H__
