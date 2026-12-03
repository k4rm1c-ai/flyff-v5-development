#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <string>
#include <sql.h>
#include <sqlext.h>
#define __XITEMBUFF
const int MAX_SLOT_APPLET=18,MAX_SLOT_ITEM_COUNT=4,MAX_SLOT_ITEM=9,MAX_SLOT_QUEUE=5,MAX_SKILLINFLUENCE=16;
const DWORD SHORTCUT_CHAT=8;
struct SHORTCUT{DWORD m_dwShortcut,m_dwId,m_dwType,m_dwIndex,m_dwUserId,m_dwData;char m_szString[64];};
struct CUserTaskBar{
 SHORTCUT m_aSlotApplet[MAX_SLOT_APPLET]{},m_aSlotItem[MAX_SLOT_ITEM_COUNT][MAX_SLOT_ITEM]{},m_aSlotQueue[MAX_SLOT_QUEUE]{};
 int m_nActionPoint=0;
};
struct SKILLINFLUENCE{WORD wType,wID;DWORD dwLevel,tmCount,tmTime;BOOL bEffect;};
struct CQuery{
 enum{MAXCOL=4,COLUMN_TEXT_CAPACITY=12000};
 char* Col[MAXCOL]={}; SQLLEN lCol[MAXCOL]={}; int nCol=1; BOOL m_bUsesDefaultColumnBuffers=TRUE;
 int FindCol(char* s){return !strcmp(s,"field")?1:-1;}
 BOOL GetBoundedStr(char*,char*,size_t);
};

class DbRestoreReader
{
	const char* cur;
public:
	explicit DbRestoreReader(const char* text) : cur(text) {}
	bool Done() const { return cur && cur[0]=='$' && cur[1]==0; }
	bool Number(DWORD& value, char separator)
	{
		if( !cur ) return false;
		const char* p=cur;
		bool negative=*p=='-';
		if(negative) ++p;
		if(*p<'0'||*p>'9') return false;
		unsigned long long n=0, limit=negative?2147483648ULL:4294967295ULL;
		while(*p>='0'&&*p<='9')
		{
			unsigned digit=(unsigned)(*p-'0');
			if(n>(limit-digit)/10) return false;
			n=n*10+digit; ++p;
		}
		if(*p!=separator) return false;
		value=negative?(DWORD)(0-(DWORD)n):(DWORD)n;
		cur=p+1; return true;
	}
	static int Hex(char c)
	{
		if(c>='0'&&c<='9') return c-'0';
		if(c>='A'&&c<='F') return c-'A'+10;
		if(c>='a'&&c<='f') return c-'a'+10;
		return -1;
	}
	bool Chat(char* out,size_t capacity)
	{
		size_t n=0;
		while(*cur && *cur!='/')
		{
			if(!cur[1] || n+1>=capacity) return false;
			// Legacy writer uses %2X (space-padded for bytes below 16).
			int hi=cur[0]==' '?0:Hex(cur[0]), lo=Hex(cur[1]);
			if(hi<0||lo<0||!(hi*16+lo)) return false;
			out[n++]=(char)(hi*16+lo); cur+=2;
		}
		if(*cur!='/' || !capacity) return false;
		out[n]=0; ++cur; return true;
	}
	bool Shortcut(SHORTCUT& slot,bool allowChat)
	{
		if(!Number(slot.m_dwShortcut,',')||!Number(slot.m_dwId,',')||
			!Number(slot.m_dwType,',')||!Number(slot.m_dwIndex,',')||
			!Number(slot.m_dwUserId,',')) return false;
		const bool chat=allowChat && slot.m_dwShortcut==SHORTCUT_CHAT;
		return Number(slot.m_dwData,chat?',':'/') &&
			(!chat||Chat(slot.m_szString,sizeof(slot.m_szString)));
	}
};

static bool RestoreTaskBarText(CUserTaskBar& taskbar,const char* applets,const char* items,const char* queue,int actionPoints)
{
	CUserTaskBar pending;
	bool seenApp[MAX_SLOT_APPLET]={false};
	bool seenItems[MAX_SLOT_ITEM_COUNT][MAX_SLOT_ITEM]={false};
	bool seenQueue[MAX_SLOT_QUEUE]={false};
	DbRestoreReader a(applets),b(items),c(queue);
	DWORD i,j;
	while(!a.Done())
	{
		if(!a.Number(i,',')||i>=MAX_SLOT_APPLET||seenApp[i]||!a.Shortcut(pending.m_aSlotApplet[i],true)) return false;
		seenApp[i]=true;
	}
	while(!b.Done())
	{
		if(!b.Number(i,',')||!b.Number(j,',')||i>=MAX_SLOT_ITEM_COUNT||j>=MAX_SLOT_ITEM||seenItems[i][j]||!b.Shortcut(pending.m_aSlotItem[i][j],true)) return false;
		seenItems[i][j]=true;
	}
	while(!c.Done())
	{
		if(!c.Number(i,',')||i>=MAX_SLOT_QUEUE||seenQueue[i]||!c.Shortcut(pending.m_aSlotQueue[i],false)) return false;
		seenQueue[i]=true;
	}
	pending.m_nActionPoint=actionPoints;
	taskbar=pending;
	return true;
}

#ifdef __XITEMBUFF
static bool RestoreBuffText(SKILLINFLUENCE (&target)[MAX_SKILLINFLUENCE],const char* text)
{
	SKILLINFLUENCE pending[MAX_SKILLINFLUENCE];
	memset(pending,0,sizeof(pending));
	DbRestoreReader r(text);
	size_t i=0;
	while(!r.Done())
	{
		DWORD type,id,level,time;
		if(i>=MAX_SKILLINFLUENCE||!r.Number(type,',')||!r.Number(id,',')||
			!r.Number(level,',')||!r.Number(time,'/')||type>65535||id>65535) return false;
		pending[i].wType=(WORD)type; pending[i].wID=(WORD)id;
		pending[i].dwLevel=level; pending[i].tmCount=time; ++i;
	}
	memcpy(target,pending,sizeof(pending));
	return true;
}
#endif


BOOL CQuery::GetBoundedStr(char *sCol, char *buf, size_t capacity)
{
	if( !buf || !capacity ) return FALSE;
	buf[0] = 0;
	if( !sCol || !m_bUsesDefaultColumnBuffers ) return FALSE;
	int n = FindCol(sCol);
	if( n < 1 || n > nCol || n > MAXCOL || !Col[n-1] ) return FALSE;
	const SQLLEN length = lCol[n-1];
	if( length < 0 || length >= COLUMN_TEXT_CAPACITY || (size_t)length >= capacity ) return FALSE;
	if( Col[n-1][length] != 0 || memchr(Col[n-1], 0, (size_t)length) ) return FALSE;
	memcpy(buf, Col[n-1], (size_t)length + 1);
	return TRUE;
}

int passed=0;
void check(bool v,const char* msg){if(!v){printf("FAIL %s\n",msg);fflush(stdout);exit(1);}++passed;printf("PASS %s\n",msg);}
bool same(const CUserTaskBar& a,const CUserTaskBar& b){return memcmp(&a,&b,sizeof(a))==0;}
void badBar(const char* a,const char* b,const char* c,const CUserTaskBar& old,const char* name){
 CUserTaskBar t=old;check(!RestoreTaskBarText(t,a,b,c,1)&&same(t,old),name);
}
void badBuff(const char* s,SKILLINFLUENCE (&old)[MAX_SKILLINFLUENCE],const char* name){
 SKILLINFLUENCE t[MAX_SKILLINFLUENCE];memcpy(t,old,sizeof(t));check(!RestoreBuffText(t,s)&&!memcmp(t,old,sizeof(t)),name);
}
int main(){
 CUserTaskBar t;
 check(RestoreTaskBarText(t,"0,8,5,6,7,8,-1,4869 9/17,1,3,4,5,6,7/$","3,8,1,10,20,30,40,50/$","4,1,3,4,5,6,7/$",40),"legacy sparse taskbar");
 check(t.m_aSlotApplet[0].m_dwData==0xffffffffUL&&strcmp(t.m_aSlotApplet[0].m_szString,"Hi\t")==0,"signed sentinel and space padded legacy chat");
 check(t.m_aSlotApplet[17].m_dwId==3&&t.m_aSlotItem[3][8].m_dwId==10&&t.m_aSlotQueue[4].m_dwId==3&&t.m_nActionPoint==40,"all taskbar arrays and action point");
 CUserTaskBar old=t;
 badBar("18,1,0,0,0,0,0/$","$","$",old,"applet index over capacity");
 badBar("-1,1,0,0,0,0,0/$","$","$",old,"negative index");
 badBar("0,1,1,1,1,1,1/0,1,1,1,1,1,1/$","$","$",old,"duplicate applet index");
 badBar("$","4,0,1,1,1,1,1,1/$","$",old,"item page over capacity");
 badBar("$","0,9,1,1,1,1,1,1/$","$",old,"item index over capacity");
 badBar("$","$","5,1,1,1,1,1,1/$",old,"queue index over capacity");
 badBar("$","$","0,1,4294967296,1,1,1,1/$",old,"unsigned numeric overflow");
 badBar("$","$","0,1,-2147483649,1,1,1,1/$",old,"signed numeric overflow");
 badBar("$","$","0,1,1,1,1,1,1/",old,"missing sentinel");
 badBar("$","$","0,1,1,1,1,1,1$",old,"missing record separator");
 badBar("0,8,1,1,1,1,1,GG/$","$","$",old,"invalid chat hex");
 badBar("0,8,1,1,1,1,1,A/$","$","$",old,"odd chat hex");
 std::string longChat="0,8,1,1,1,1,1,";for(int i=0;i<64;i++)longChat+="41";longChat+="/$";
 badBar(longChat.c_str(),"$","$",old,"oversized decoded chat");
 badBar("0,1,1,1,1,1,1/$extra","$","$",old,"trailing sentinel garbage");
 check(RestoreTaskBarText(t,"$","$","$",0)&&t.m_aSlotApplet[0].m_dwShortcut==0&&t.m_nActionPoint==0,"empty taskbar commit");
 SKILLINFLUENCE b[MAX_SKILLINFLUENCE]{};
 check(RestoreBuffText(b,"0,10,1,1000/1,23,2,2000/$")&&b[1].wID==23&&b[1].tmCount==2000,"valid buff legacy rows");
 std::string full;for(int i=0;i<16;i++)full+="0,0,0,0/";full+="$";
 check(RestoreBuffText(b,full.c_str())&&b[15].wID==0,"16 empty buff records");
 check(RestoreBuffText(b,"1,23,2,2000/$"),"buff fixture");
 std::string over;for(int i=0;i<17;i++)over+="1,1,1,1/";over+="$";badBuff(over.c_str(),b,"17 buff records");
 badBuff("1,23,2/$",b,"truncated buff record");
 badBuff("65536,23,2,2000/$",b,"buff type overflow");
 badBuff("1,65536,2,2000/$",b,"buff ID overflow");
 badBuff("1,23,2,2000/",b,"buff sentinel missing");
 check(RestoreBuffText(b,"$")&&b[0].wID==0,"empty buff commit");
 CQuery q;char data[]="abc";char out[4]={};q.Col[0]=data;q.lCol[0]=3;
 check(q.GetBoundedStr("field",out,sizeof(out))&&strcmp(out,"abc")==0,"bounded query exact fit");
 char small[3]={'a','b','c'};check(!q.GetBoundedStr("field",small,sizeof(small))&&small[0]==0,"bounded query insufficient capacity");
 check(!q.GetBoundedStr("missing",out,sizeof(out))&&out[0]==0,"bounded query missing column");
 q.lCol[0]=SQL_NULL_DATA;check(!q.GetBoundedStr("field",out,sizeof(out)),"bounded query NULL");
 q.lCol[0]=2;check(!q.GetBoundedStr("field",out,sizeof(out)),"bounded query mismatched terminator");
 char embedded[]={'a',0,'b',0};q.Col[0]=embedded;q.lCol[0]=3;check(!q.GetBoundedStr("field",out,sizeof(out)),"bounded query embedded NUL");
 q.m_bUsesDefaultColumnBuffers=FALSE;check(!q.GetBoundedStr("field",out,sizeof(out)),"bounded query unsupported binding");
 printf("TOTAL %d\n",passed);
}
