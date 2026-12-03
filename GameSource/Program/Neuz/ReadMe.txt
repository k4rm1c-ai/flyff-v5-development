========================================================================
       WIN32 APPLICATION : Neuz
========================================================================


AppWizard has created this Neuz application for you.  

This file contains a summary of what you will find in each of the files that
make up your Neuz application.

Neuz.cpp
    This is the main application source file.

Neuz.dsp
    This file (the project file) contains information at the project level and
    is used to build a single project or subproject. Other users can share the
    project (.dsp) file, but they should export the makefiles locally.
	

/////////////////////////////////////////////////////////////////////////////
Other standard files:

StdAfx.h, StdAfx.cpp
    These files are used to build a precompiled header (PCH) file
    named Neuz.pch and a precompiled types file named StdAfx.obj.


/////////////////////////////////////////////////////////////////////////////
Other notes:

AppWizard uses "TODO:" to indicate parts of the source code you
should add to or customize.


/////////////////////////////////////////////////////////////////////////////

코딩 규칙

1.블럭 지정
  예)
  {
  }로 한다.
	잘못된예)
	  {
	}는 불가 

2. 가독성  
  각 토큰 사이는 스페이스로 분리 한다.
  예) int APIENTRY WinMain( HINSTANCE hInstance, HINSTANCE hPrevInstance, LPSTR lpCmdLine, int nCmdShow )
	    for ( int i = 0 ; i < 10 ; i++ )
	잘못된 예) int APIENTRY WinMain(HINSTANCE hInstance,HINSTANCE hPrevInstance,LPSTR lpCmdLine,int nCmdShow)
	           int i = 0;
for( i = 0; i < 10; i++)
						  
3. 변수 선언
	int와 DWORD, 음수 관련 ...

4. 맴버 함수 지정 
   콜론과 스트링 사이는 붙인다.
	 예) CFuck::Init();
	 틀린예) CFuck :: Init();


5. 포인터 형 선언
   '*'은 데이타 타입에 붙여 쓴다.
	  예) DWORD* pData;

6. 헝가리안 표기법
   BYTE        byData  ; 
   int         nData   ;
	 WORD        wData   ;
	 DWORD       dwData  ;
	 D3DXMATRIX  mData   ;
	 D3DXVECTOR  vData   ;
	 CPoint      ptData  ;
	 CRect       rData   ; 
	 CString     strData ;
	 TCHAR[10]   szData  ;
	 CArray      aData   ;
	 BYTE*       pbyData ; 
   int*        pnData  ;
	 DWORD*      pdwData ;
	 D3DXMATRIX* pmData  ;
	 D3DXVECTOR* pvData  ;
	 CPoint*     pptData ;
	 CRect*      prData  ;
	 CString*    pstrData;

	 포인터가 제일 앞, 다음에 Array

7.manager의 약자는 Mng

8.struct는 대문자로

9.class는 C로 시작

10.글로벌 변수에는 g_를 붙임

11.class 맴버 변수에는 m_을 붙임

12.struct 맴버 변수는 ??

13.변수의 시작은 늘 소문자로 한다.??
  예) m_data, g_data 
	잘못된 예 m_Data, g_Data
	  



	       

