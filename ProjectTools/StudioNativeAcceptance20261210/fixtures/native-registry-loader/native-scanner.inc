static BOOL ConvertScannerToken(const wchar_t* wide,char* narrow,size_t capacity)
{
#ifdef _MULTI_LANGUAGE_
	const UINT cp=g_codePage;
#else
	const UINT cp=CP_ACP;
#endif
	return WideCharToMultiByte(cp,0,wide,-1,narrow,(int)capacity,NULL,NULL)>0;
}
int CScanner::GetToken_Wide( BOOL bComma )
{
	if(!m_pProg||m_bTokenFailed) return RejectToken();
	wchar_t* pProg = (wchar_t*)m_pProg;
	wchar_t* pszTemp = m_wszToken; *pszTemp = '\0';
	tokenType = TEMP; tok = NONE_;
	m_nDoubleOps = 0;
BACK:
	// white space를 스킵
	if( 0 ) //bComma || m_bComma )
	{
		if( *pProg != '\r' && *pProg != '\0') 
		{
			while( iswhite( *pProg ) && *pProg ) 
				pProg++;
		}
		else
		{
			int a = 0;
			a++;	// leftover breakpoint anchor
		}
	}
	else
	while( iswhite( *pProg ) && *pProg ) 
		pProg++;

	while(*pProg=='/') // 주석문 처리
	{
		pProg++;
		if(*pProg=='/') 
		{ 
			pProg++;
			while(*pProg!='\r'&&*pProg!='\0') pProg++;
			if(*pProg=='\r') { ++pProg; if(*pProg=='\n') ++pProg; }
		}
		else
		if(*pProg=='*') 
		{
			pProg++;
			do 
			{
				while(*pProg!='*'&&*pProg!='\0') pProg++;
				// 파일의 끝이라면?
				if(*pProg=='\0') 
				{
					m_pProg=(char*)pProg; return RejectToken();
				}
				pProg++;
			} while(*pProg!='/');
			pProg++;
			while(iswhite(*pProg) && *pProg) pProg++;
		}
		else 
		{
			pProg--;
			break;
		}
		goto BACK;
	}
	// 화일의 끝
	if(*pProg=='\0') 
	{
		tok = FINISHED;
		tokenType = DELIMITER; 
		goto EXIT;
	}
	// Comma 형식의 구분자인가?
	if( bComma || m_bComma )
	{
		// 콤마나 데이타의 끝, 또는 엔터 코드가 나올 때까지 읽는다.
		// 콤마 구분일 경우는 그것은 pszTemp와 NUMBER만을 구분한다.
		if(*pProg=='"') 
		{
			pProg++;
			while(*pProg!='"' && *pProg!='\r' && *pProg!='\0') { if(pszTemp>=m_wszToken+MAX_TOKENSTR-1) goto REJECT; *pszTemp++=*pProg++; }
			if(*pProg!='"') goto REJECT;
			pProg++; 
			tokenType = STRING; 
		}
		else
		{
			while(*pProg!=',' && *pProg!='\r' && *pProg!='\0') 
				{ if(pszTemp>=m_wszToken+MAX_TOKENSTR-1) goto REJECT; *pszTemp++=*pProg++; }
		}
		if( *pProg == ',' || *pProg == '\r')
			pProg++; // skim comma
		// white space를 스킵
		if( pszTemp != m_wszToken )
		{
			while(pszTemp>m_wszToken && iswhite(pszTemp[-1])) --pszTemp;
			*pszTemp=0;
			if( isdigit( m_wszToken[0] ) )
				tokenType = NUMBER;
			if(m_wszToken[0]=='0' && m_wszToken[1]=='x') 
				tokenType = HEX;
		}
		goto EXIT;
	}
	if(strchr("!<>=",*pProg)) 
	{ // is or might be a relation operator
		switch(*pProg) 
		{
			case '=':
				if(*(pProg+1)=='=') 
				{
					{ if(pszTemp>=m_wszToken+MAX_TOKENSTR-1) goto REJECT; *pszTemp++=*pProg++; }
					{ if(pszTemp>=m_wszToken+MAX_TOKENSTR-1) goto REJECT; *pszTemp++=*pProg++; }
					m_nDoubleOps = EQ;
				}
				break;
			case '!':
				if(*(pProg+1)=='=') 
				{
					{ if(pszTemp>=m_wszToken+MAX_TOKENSTR-1) goto REJECT; *pszTemp++=*pProg++; }
					{ if(pszTemp>=m_wszToken+MAX_TOKENSTR-1) goto REJECT; *pszTemp++=*pProg++; }
					m_nDoubleOps = NE;
				}
				else 
				{
					{ if(pszTemp>=m_wszToken+MAX_TOKENSTR-1) goto REJECT; *pszTemp++=*pProg++; }
					m_nDoubleOps = NT;
				}
				break;
			case '<':
				if(*(pProg+1)=='=') 
				{
					{ if(pszTemp>=m_wszToken+MAX_TOKENSTR-1) goto REJECT; *pszTemp++=*pProg++; }
					{ if(pszTemp>=m_wszToken+MAX_TOKENSTR-1) goto REJECT; *pszTemp++=*pProg++; }
					m_nDoubleOps = LE;
				}
				else 
				{
					{ if(pszTemp>=m_wszToken+MAX_TOKENSTR-1) goto REJECT; *pszTemp++=*pProg++; }
					m_nDoubleOps = LT;
				}
				break;
			case '>':
				if(*(pProg+1)=='=') 
				{
					{ if(pszTemp>=m_wszToken+MAX_TOKENSTR-1) goto REJECT; *pszTemp++=*pProg++; }
					{ if(pszTemp>=m_wszToken+MAX_TOKENSTR-1) goto REJECT; *pszTemp++=*pProg++; }
					m_nDoubleOps = GE;
				}
				else 
				{
					{ if(pszTemp>=m_wszToken+MAX_TOKENSTR-1) goto REJECT; *pszTemp++=*pProg++; }
					m_nDoubleOps = GT;
				}
				break;
		}
		if(m_wszToken[0]) { tokenType = DELIMITER; goto EXIT; }
	}
	// delimiter
	if(*pProg == '&' && *(pProg+1) == '&') 
	{
		*pszTemp = *(pszTemp+1) = '&';
		pszTemp+=2; pProg+=2; tokenType = DELIMITER; goto EXIT; 
	}
	if(*pProg == '|' && *(pProg+1) == '|') 
	{
		*pszTemp = *(pszTemp+1) = '|';
		pszTemp+=2; pProg+=2; tokenType = DELIMITER; goto EXIT; 
	}
	if( strchr( "+-*^/%=;(),':{}.", *pProg ) )  
	{
		*pszTemp = *pProg; pProg++;
		pszTemp++;	tokenType = DELIMITER; goto EXIT;
	}
	// 스트링
	if(*pProg=='"')
	{
		++pProg;
		while(*pProg!='"' && *pProg!='\r' && *pProg!=0)
		{
			if(pszTemp>=m_wszToken+MAX_TOKENSTR-1) goto REJECT;
			*pszTemp++=*pProg++;
		}
		if(*pProg!='"') goto REJECT;
		++pProg; tokenType=STRING; goto EXIT;
	}
	// hex
	if( *pProg=='0' && *(pProg + 1 )=='x' ) 
	{
		pProg+=2;
		while(!isdelim(*pProg)) { if(pszTemp>=m_wszToken+MAX_TOKENSTR-1) goto REJECT; *pszTemp++=*pProg++; }
//		if(*pProg=='\r'||*pProg=='\0') SntxErr(SYNTAX);
		//pProg++; 
		tokenType = HEX; goto EXIT;
	}
	// 숫자
	if( isdigit( *pProg ) && !IsDBCSLeadByte( *pProg ) ) //숫자 검사만으로 끝나는데 왜 한글이 아닐 경우도 체크하지?
	{
		while( !isdelim( *pProg ) ) { if(pszTemp>=m_wszToken+MAX_TOKENSTR-1) goto REJECT; *pszTemp++=*pProg++; }
		tokenType = NUMBER; goto EXIT;
	}
	// 변수와 명령
	if( isalpha( *pProg ) || IsDBCSLeadByte( *pProg ) || *pProg == '#' || *pProg == '_' || *pProg == '@' || *pProg=='$' || *pProg == '?' ) 
	{
		while(!isdelim(*pProg)) { if(pszTemp>=m_wszToken+MAX_TOKENSTR-1) goto REJECT; *pszTemp++=*pProg++; }
	}
	else
		{ if(pszTemp>=m_wszToken+MAX_TOKENSTR-1) goto REJECT; *pszTemp++=*pProg++; }
	tokenType = TEMP;
EXIT:
	m_pProg = (char*)pProg;
	*pszTemp = '\0';
	Token = m_wszToken; 
if(!ConvertScannerToken(m_wszToken,m_mszToken,sizeof(m_mszToken))) return RejectToken();
	return tokenType;
REJECT:
	m_pProg=(char*)pProg;
	return RejectToken();
}
