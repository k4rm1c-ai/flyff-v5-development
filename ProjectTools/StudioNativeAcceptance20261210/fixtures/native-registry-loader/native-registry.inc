TCHAR szRoot[ MAX_OBJARRAY ][32] = { "obj", "ani", "ctrl", "sfx", "item", "mvr", "region","obj" };
BOOL CModelMng::LoadScript( LPCTSTR lpszFileName )
{
	CScript script;
	if( script.Load( lpszFileName, FALSE ) == FALSE )
		return FALSE;
#ifdef __BEAST
	CPtrArray* apModelElem;// = (LPMODELELEM) //CFixedArray< tagMODELELEM >* apModelElem; 
#else
	CFixedArray< tagMODELELEM >* apModelElem; 
#endif
	TCHAR szObject[48];
	TCHAR szMotion[48];
	UINT iType, iObject, iMotion;
	MODELELEM modelElem;
	script.GetToken(); // subject or FINISHED
	while( script.tok != FINISHED )
	{
		iType = script.GetNumber();
		apModelElem = &m_aaModelElem[ iType ];
		script.GetToken(); // {
		script.GetToken(); // object name or }
		int nBrace = 1;
		// 여기부터 오브젝트 단위 obj, ctrl, item, sfx, mover
		while( nBrace )
		{
			ZeroMemory( &modelElem, sizeof( modelElem ) );
			if( *script.token == '}' ) 
			{
				nBrace--;
				if( nBrace > 0 )
				{
					script.GetToken(); // object name or }
					continue;
				}
				if( nBrace == 0 )
					continue;
			}
#ifdef _DEBUG
			if( sizeof(szObject) <= strlen(script.token) + 1 )
				Message( "%s 스트링의 길이가 너무길다. %d", lpszFileName, strlen(script.token) );
#endif
				
			_tcscpy( szObject, script.token ); // folder 또는 object name
			script.SetMark();
			// 스크립트 실수 검출 루틴 필요. - xuzhu -
			script.GetToken(); // {
			if( *script.token == '{' )
			{
				nBrace++;
				script.GetToken(); // object name or }
#ifdef _DEBUG
				if( sizeof(szObject) <= strlen(script.token) + 1 )
					Message( "%s 스트링의 길이가 너무길다. %d", lpszFileName, strlen(script.token) );
#endif
				
				_tcscpy( szObject, script.token ); // folder 또는 object name
				continue;
			}
			else
				script.GoMark();
			iObject = script.GetNumber();
			if( iObject == 0 )
			{
				CString str;
				str.Format( "CModelMng::LoadScript(%d) 0으로 지정된 모션 아이디 : %s, %s", script.GetLineNum(), szObject, script.token );
//				str.Format( "%d", script.GetLineNum() );
				AfxMessageBox( str );
			}
			modelElem.m_dwType = iType;
			modelElem.m_dwIndex = iObject;
#ifdef _DEBUG
			if( sizeof(modelElem.m_szName) <= strlen(szObject) + 1 )
				Message( "%s 스트링의 길이가 너무길다. %d", lpszFileName, strlen(szObject) );
#endif
			_tcscpy( modelElem.m_szName, szObject );
			modelElem.m_dwModelType = script.GetNumber();
			script.GetToken();
#ifdef _DEBUG
			if( sizeof(modelElem.m_szPart) <= strlen(script.token) + 1 )
				Message( "%s 스트링의 길이가 너무길다. %d", lpszFileName, strlen(script.token) );
#endif
			_tcscpy( modelElem.m_szPart, script.Token );
			modelElem.m_bFly = script.GetNumber();
			modelElem.m_dwDistant = script.GetNumber();
			modelElem.m_bPick = script.GetNumber();
			modelElem.m_fScale = script.GetFloat();
			modelElem.m_bTrans = script.GetNumber();
			modelElem.m_bShadow = script.GetNumber();			
#ifdef __XTEXTURE_EX
 #ifdef __XTEXTURE_EX2
			modelElem.m_bReserved = 0;
			modelElem.m_nTextureEx = script.GetNumber();
#else
			modelElem.m_bTextureEx = script.GetNumber();
 #endif
#endif
#ifdef __MODELRENDEROPTION
			int bRenderOption = script.GetNumber(); //Skip for now
			//script.GetToken();
#endif
			// 최대 크기를 저장 
			//if( iObject >= m_modelElemNum[ iType ] )
			//	m_modelElemNum[ iType ] = iObject + 1;
			script.GetToken(); // object name or { or }
			// 여기부터 애니메이션 
			if( *script.token == '{' )
			{
				script.SetMark();
				script.GetToken(); // motion name or }
				int nMax = 0;
				// 모션 리스트 카운트 
				while( *script.token != '}' )
				{
#ifdef _DEBUG
					if( sizeof(szMotion) <= strlen(script.token) + 1 )
						Message( "%s 스트링의 길이가 너무길다. %d", lpszFileName, strlen(script.token) );
#endif
					_tcscpy( szMotion, script.token );
					iMotion = script.GetNumber();
					if( iMotion > nMax )
						nMax = iMotion;
					script.GetToken(); // motion name or }
				}
				nMax++;
				script.GoMark();
				// 실제 모션 리스트 세팅 
				script.GetToken(); // motion name or }
				modelElem.m_apszMotion = new TCHAR[ nMax * 32 ];
				modelElem.m_nMax = nMax;
				ZeroMemory( modelElem.m_apszMotion, sizeof( TCHAR ) * nMax * 32 );
				TRACE( " %s %p\n", modelElem.m_szName, modelElem.m_apszMotion);
				while( *script.token != '}' )
				{
#ifdef _DEBUG
					if( sizeof(szMotion) <= strlen(script.token) + 1 )
						Message( "%s 스트링의 길이가 너무길다. %d", lpszFileName, strlen(script.token) );
#endif
					_tcscpy( szMotion, script.token );
					iMotion = script.GetNumber();
					TCHAR* lpszMotion = modelElem.GetMotion( iMotion );
					if( lpszMotion[0] )
					{
						CString str;
						str.Format( "CModelMng::LoadScript(%d) %s모션 중복 아이디 : %s", script.GetLineNum(), lpszFileName, lpszMotion );
						AfxMessageBox( str );
					}
					_tcscpy( lpszMotion, szMotion );
					script.GetToken(); // motion name or }
				}
				script.GetToken(); // object name or }
			}
#ifdef __BEAST
			LPMODELELEM pModelElem = new MODELELEM;
			memcpy( pModelElem, &modelElem, sizeof( modelElem ) );
			apModelElem->SetAtGrow( iObject, pModelElem );	
#else
			if( apModelElem->GetAt( iObject ) )
			{
				CString str;
				str.Format( "CModelMng::LoadScript(%d) %s중복 아이디 : type = %d, idx = %d, name = %s", script.GetLineNum(), lpszFileName, iType, iObject, modelElem.m_szName );
				AfxMessageBox( str );
			}
//			TRACE( "%d\n", iObject );
			apModelElem->SetAtGrow( iObject, &modelElem );
			ZeroMemory( &modelElem, sizeof( modelElem ) );		// 이거 클리어를 안시켜서 이전값이 계속 남아있었음.  xuzhu추가.
#endif
		}
		script.GetToken(); // type name or }
#ifndef __BEAST
		apModelElem->Optimize();
#endif
	}
	return TRUE;
}
LPMODELELEM CModelMng::GetModelElem( DWORD dwType, DWORD dwIndex )
{
	int		nSize = m_aaModelElem[ dwType ].GetSize();
	if( (int)dwIndex < 0 || (int)dwIndex >= nSize )
	{
		LPCTSTR szErr = Error( "CModelMng::GetModelElem : 범위를 넘어섬 type=%d, size=%d, index=%d", (int)dwType, nSize, (int)dwIndex );
		ADDERRORMSG( szErr );
		dwIndex = 0;
	}
	return (LPMODELELEM)m_aaModelElem[ dwType ].GetAt( dwIndex );
}
void CModelMng::MakeModelName( TCHAR* pszModelName, DWORD dwType, DWORD dwIndex )
{
	LPMODELELEM lpModelElem = GetModelElem( dwType, dwIndex );
#ifdef  __VSFX040712
	if( lpModelElem == NULL )
	{
		Error( "MakeModelName : dwType=%d dwIndex=%d", dwType, dwIndex );
	}
	if( lpModelElem->m_dwModelType == MODELTYPE_BILLBOARD )//|| lpModelElem->m_dwModelType == MODELTYPE_ANIMATED_BILLBOARD )
	{
		_tcscpy( pszModelName, lpModelElem->m_szName );
		return;
	}
	if( dwType == OT_SFX )
	{
		if( _tcschr( lpModelElem->m_szName, _T( '_' ) ) == NULL )
		{
			_tcscpy( pszModelName, szRoot[ dwType ] );
			_tcscat( pszModelName, "_" );
			_tcscat( pszModelName, lpModelElem->m_szName );
		}
		else
			_tcscpy( pszModelName, lpModelElem->m_szName );
	}
	else
	{
		_tcscpy( pszModelName, szRoot[ dwType ] );
		_tcscat( pszModelName, "_" );
		_tcscat( pszModelName, lpModelElem->m_szName );
	}
	if( lpModelElem->m_dwModelType != MODELTYPE_SFX )
		_tcscat( pszModelName, _T( ".o3d" ) );
	//_tcscat(pszModelName,".skin");
#else
	if( lpModelElem == NULL )
	{
		Error( "MakeModelName : dwType=%d dwIndex=%d", dwType, dwIndex );
	}
	if( lpModelElem->m_dwModelType == MODELTYPE_SFX )
	{
		_tcscpy( pszModelName, lpModelElem->m_szName );
		return;
	}
	
	if( lpModelElem->m_dwModelType == MODELTYPE_BILLBOARD )//|| lpModelElem->m_dwModelType == MODELTYPE_ANIMATED_BILLBOARD )
	{
		_tcscpy( pszModelName, lpModelElem->m_szName );
		return;
	}
	//_tcscpy(pszModelName,"Model\\");
	_tcscpy( pszModelName, szRoot[ dwType ] );
	//_tcscpy(pszModelName,szRoot[ dwType ] );
	_tcscat( pszModelName, "_" );
	_tcscat( pszModelName, lpModelElem->m_szName );
	_tcscat( pszModelName, _T( ".o3d" ) );
	//_tcscat(pszModelName,".skin");
#endif
}
