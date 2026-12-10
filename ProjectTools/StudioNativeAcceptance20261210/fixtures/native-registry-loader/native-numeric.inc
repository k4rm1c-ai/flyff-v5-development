static BOOL ParseScannerHex(const char* text,DWORD& value,BOOL comma)
{
	if(!text||!*text) return FALSE;
	// Comma fields retain the 0x prefix; ordinary hex tokens omit it.
	if(comma && text[0]=='0' && text[1]=='x') text+=2; // A resolved script macro is already tokenized in ordinary mode.
	if(!*text) return FALSE;
	DWORD result=0;
	for(;*text;++text)
	{
		unsigned digit;
		if(*text>='0' && *text<='9') digit=*text-'0';
		else if(*text>='a' && *text<='f') digit=*text-'a'+10;
		else if(*text>='A' && *text<='F') digit=*text-'A'+10;
		else return FALSE;
		if(result>(0xffffffffUL-digit)/16) return FALSE;
		result=result*16+digit;
	}
	value=result; return TRUE;
}
int CScanner::GetNumber( BOOL bComma )
{
	m_dwDef = 1;
	if( GetToken( bComma ) == HEX )
	{
		DWORD value=0;
		const BOOL valid=ParseScannerHex(token,value,bComma||m_bComma);
		m_dwDef=0;
		if(!valid) { RejectToken(); return 0; }
		return value;
	}
	else
	if(!Token.IsEmpty())
	{
		switch(Token[0])
		{
			case '=': 
				m_dwDef = 0;
				return NULL_ID;
			case '-': 
				if( bComma == FALSE )
				{
					GetToken();	
					m_dwDef = 0;
					return -atoi(Token);
				}
				else
				{
					m_dwDef = 0;
					return atoi(Token);
				}
			case '+':	
				if( bComma == FALSE )
					GetToken();	
		}
		m_dwDef = 0;
		return atoi(Token);
	}
	m_dwDef = 0;
	return 0;
}
FLOAT CScanner::GetFloat( BOOL bComma )
{
	m_dwDef = 1;
	GetToken( bComma );
	if( !Token.IsEmpty() )
	{
		switch( Token[0] )
		{
			case '=': 
				m_dwDef = 0;
				return -1;
			case '-': 
				GetToken(bComma);	
				m_dwDef = 0;
				return (FLOAT)-atof(Token);
			case '+':	
				GetToken(bComma);	
		}
		m_dwDef = 0;
		return (FLOAT)atof(Token);
	}
	m_dwDef = 0;
	return 0.0f;
}
