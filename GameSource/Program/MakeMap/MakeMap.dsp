# Microsoft Developer Studio Project File - Name="MakeMap" - Package Owner=<4>
# Microsoft Developer Studio Generated Build File, Format Version 6.00
# ** DO NOT EDIT **

# TARGTYPE "Win32 (x86) Application" 0x0101

CFG=MakeMap - Win32 Debug
!MESSAGE This is not a valid makefile. To build this project using NMAKE,
!MESSAGE use the Export Makefile command and run
!MESSAGE 
!MESSAGE NMAKE /f "MakeMap.mak".
!MESSAGE 
!MESSAGE You can specify a configuration when running NMAKE
!MESSAGE by defining the macro CFG on the command line. For example:
!MESSAGE 
!MESSAGE NMAKE /f "MakeMap.mak" CFG="MakeMap - Win32 Debug"
!MESSAGE 
!MESSAGE Possible choices for configuration are:
!MESSAGE 
!MESSAGE "MakeMap - Win32 Release" (based on "Win32 (x86) Application")
!MESSAGE "MakeMap - Win32 Debug" (based on "Win32 (x86) Application")
!MESSAGE 

# Begin Project
# PROP AllowPerConfigDependencies 0
# PROP Scc_ProjName ""$/Neurospace/Program/MakeMap", VANCAAAA"
# PROP Scc_LocalPath "."
CPP=cl.exe
MTL=midl.exe
RSC=rc.exe

!IF  "$(CFG)" == "MakeMap - Win32 Release"

# PROP BASE Use_MFC 6
# PROP BASE Use_Debug_Libraries 0
# PROP BASE Output_Dir "Release"
# PROP BASE Intermediate_Dir "Release"
# PROP BASE Target_Dir ""
# PROP Use_MFC 6
# PROP Use_Debug_Libraries 0
# PROP Output_Dir "Release"
# PROP Intermediate_Dir "Release"
# PROP Ignore_Export_Lib 0
# PROP Target_Dir ""
# ADD BASE CPP /nologo /MD /W3 /GX /O2 /D "WIN32" /D "NDEBUG" /D "_WINDOWS" /D "_AFXDLL" /Yu"stdafx.h" /FD /c
# ADD CPP /nologo /MD /W3 /GX /O2 /I "..\..\Resource" /I "..\_DirectX" /I "..\_Common" /D "WIN32" /D "NDEBUG" /D "_WINDOWS" /D "_AFXDLL" /D "_MBCS" /D "__MAKEMAP" /Yu"stdafx.h" /FD /c
# ADD BASE MTL /nologo /D "NDEBUG" /mktyplib203 /win32
# ADD MTL /nologo /D "NDEBUG" /mktyplib203 /win32
# ADD BASE RSC /l 0x412 /d "NDEBUG" /d "_AFXDLL"
# ADD RSC /l 0x412 /d "NDEBUG" /d "_AFXDLL"
BSC32=bscmake.exe
# ADD BASE BSC32 /nologo
# ADD BSC32 /nologo
LINK32=link.exe
# ADD BASE LINK32 /nologo /subsystem:windows /machine:I386
# ADD LINK32 d3dx9dt.lib d3d9.lib d3dxof.lib dxerr9.lib winmm.lib dxguid.lib imm32.lib /nologo /subsystem:windows /machine:I386

!ELSEIF  "$(CFG)" == "MakeMap - Win32 Debug"

# PROP BASE Use_MFC 6
# PROP BASE Use_Debug_Libraries 1
# PROP BASE Output_Dir "Debug"
# PROP BASE Intermediate_Dir "Debug"
# PROP BASE Target_Dir ""
# PROP Use_MFC 5
# PROP Use_Debug_Libraries 1
# PROP Output_Dir "Debug"
# PROP Intermediate_Dir "Debug"
# PROP Ignore_Export_Lib 0
# PROP Target_Dir ""
# ADD BASE CPP /nologo /MDd /W3 /Gm /GX /ZI /Od /D "WIN32" /D "_DEBUG" /D "_WINDOWS" /D "_AFXDLL" /Yu"stdafx.h" /FD /GZ /c
# ADD CPP /nologo /MTd /W3 /Gm /GX /ZI /Od /I "..\..\Resource" /I "..\_DirectX" /I "..\_Common" /D "WIN32" /D "_DEBUG" /D "_WINDOWS" /D "_MBCS" /D "__MAKEMAP" /Yu"stdafx.h" /FD /GZ /c
# ADD BASE MTL /nologo /D "_DEBUG" /mktyplib203 /win32
# ADD MTL /nologo /D "_DEBUG" /mktyplib203 /win32
# ADD BASE RSC /l 0x412 /d "_DEBUG" /d "_AFXDLL"
# ADD RSC /l 0x412 /d "_DEBUG"
BSC32=bscmake.exe
# ADD BASE BSC32 /nologo
# ADD BSC32 /nologo
LINK32=link.exe
# ADD BASE LINK32 /nologo /subsystem:windows /debug /machine:I386 /pdbtype:sept
# ADD LINK32 d3dx9dt.lib d3d9.lib d3dxof.lib dxerr9.lib winmm.lib dxguid.lib imm32.lib /nologo /subsystem:windows /debug /machine:I386 /pdbtype:sept

!ENDIF 

# Begin Target

# Name "MakeMap - Win32 Release"
# Name "MakeMap - Win32 Debug"
# Begin Group "Source Files"

# PROP Default_Filter "cpp;c;cxx;rc;def;r;odl;idl;hpj;bat"
# Begin Group "_DirectX"

# PROP Default_Filter ""
# Begin Source File

SOURCE=..\_DirectX\d3dapp.cpp
# End Source File
# Begin Source File

SOURCE=..\_DirectX\d3dapp.h
# End Source File
# Begin Source File

SOURCE=..\_DirectX\d3denumeration.cpp
# End Source File
# Begin Source File

SOURCE=..\_DirectX\d3denumeration.h
# End Source File
# Begin Source File

SOURCE=..\_DirectX\d3dfont.cpp
# End Source File
# Begin Source File

SOURCE=..\_DirectX\d3dfont.h
# End Source File
# Begin Source File

SOURCE=..\_DirectX\d3dres.h
# End Source File
# Begin Source File

SOURCE=..\_DirectX\d3dsettings.cpp
# End Source File
# Begin Source File

SOURCE=..\_DirectX\d3dsettings.h
# End Source File
# Begin Source File

SOURCE=..\_DirectX\d3dutil.cpp
# End Source File
# Begin Source File

SOURCE=..\_DirectX\d3dutil.h
# End Source File
# Begin Source File

SOURCE=..\_DirectX\dxutil.cpp
# End Source File
# Begin Source File

SOURCE=..\_DirectX\dxutil.h
# End Source File
# Begin Source File

SOURCE=..\_Common\vUtil.cpp
# End Source File
# Begin Source File

SOURCE=..\_Common\vUtil.h
# End Source File
# End Group
# Begin Source File

SOURCE=..\_Common\2DRender.cpp
# End Source File
# Begin Source File

SOURCE=..\_Common\2DRender.h
# End Source File
# Begin Source File

SOURCE=..\_Common\debug.cpp
# End Source File
# Begin Source File

SOURCE=..\_Common\debug.h
# End Source File
# Begin Source File

SOURCE=..\_Common\File.cpp
# End Source File
# Begin Source File

SOURCE=..\_Common\File.h
# End Source File
# Begin Source File

SOURCE=.\MainFrm.cpp
# End Source File
# Begin Source File

SOURCE=.\MakeMap.cpp
# End Source File
# Begin Source File

SOURCE=.\MakeMap.rc
# End Source File
# Begin Source File

SOURCE=.\MakeMapDoc.cpp
# End Source File
# Begin Source File

SOURCE=.\MakeMapView.cpp
# End Source File
# Begin Source File

SOURCE=..\_Common\scanner.cpp
# End Source File
# Begin Source File

SOURCE=..\_Common\scanner.h
# End Source File
# Begin Source File

SOURCE=.\StdAfx.cpp
# ADD CPP /Yc"stdafx.h"
# End Source File
# Begin Source File

SOURCE=..\_Common\targa.cpp
# End Source File
# Begin Source File

SOURCE=..\_Common\targa.h
# End Source File
# Begin Source File

SOURCE=..\_Common\timer.cpp
# End Source File
# Begin Source File

SOURCE=..\_Common\timer.h
# End Source File
# Begin Source File

SOURCE=..\_Common\xutil.cpp
# End Source File
# Begin Source File

SOURCE=..\_Common\xutil.h
# End Source File
# End Group
# Begin Group "Header Files"

# PROP Default_Filter "h;hpp;hxx;hm;inl"
# Begin Source File

SOURCE=.\MainFrm.h
# End Source File
# Begin Source File

SOURCE=.\MakeMap.h
# End Source File
# Begin Source File

SOURCE=.\MakeMapDoc.h
# End Source File
# Begin Source File

SOURCE=.\MakeMapView.h
# End Source File
# Begin Source File

SOURCE=.\Resource.h
# End Source File
# Begin Source File

SOURCE=.\StdAfx.h
# End Source File
# End Group
# Begin Group "Resource Files"

# PROP Default_Filter "ico;cur;bmp;dlg;rc2;rct;bin;rgs;gif;jpg;jpeg;jpe"
# Begin Source File

SOURCE=.\res\MakeMap.ico
# End Source File
# Begin Source File

SOURCE=.\res\MakeMap.rc2
# End Source File
# Begin Source File

SOURCE=.\res\MakeMapDoc.ico
# End Source File
# Begin Source File

SOURCE=.\res\Toolbar.bmp
# End Source File
# End Group
# Begin Source File

SOURCE=.\ReadMe.txt
# End Source File
# End Target
# End Project
