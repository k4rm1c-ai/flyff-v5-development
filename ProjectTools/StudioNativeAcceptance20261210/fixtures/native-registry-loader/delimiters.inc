	int isdelim( wchar_t c )
	{
		// LeadByte면 delim가 아니므로 0
		if(strchr(" !:;,+-<>'/*%^=()&|\"{}",c) || c == 9 || c == '\r' || c == 0 || c == '\n' ) 
			return 1;
		return 0;
	}
	int iswhite( wchar_t c )
	{
		if(c > 0 && c <= 0x20)
			return 1;
		return 0;
	}

