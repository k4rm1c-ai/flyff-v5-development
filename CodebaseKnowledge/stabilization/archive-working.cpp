#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <cstdint>
#include <vector>
#include <climits>
typedef uint32_t DWORD;
typedef uint16_t WORD;
typedef unsigned char BYTE;
typedef BYTE* LPBYTE;
typedef unsigned long u_long;
typedef int BOOL;
#define UNALIGNED
#define __XSKILL1206
const int MAX_SLOT_APPLET=18,MAX_SLOT_ITEM_COUNT=4,MAX_SLOT_ITEM=9,MAX_SLOT_QUEUE=5,MAX_SKILLINFLUENCE=16,MAX_ADJPARAMARY=16;
const DWORD SHORTCUT_NONE=0,SHORTCUT_CHAT=2;
struct CAr {
 std::vector<BYTE> bytes;size_t cursor=0;bool storing=true,over=false;
 CAr(){} CAr(const std::vector<BYTE>& b):bytes(b),storing(false){}
 bool IsStoring(){return storing;} bool IsOverrun(){return over;}
 unsigned GetRemaining(){return over?0:(unsigned)(bytes.size()-cursor);}
 void OnOverrun(void*,unsigned){over=true;cursor=bytes.size();}
 template<class T>CAr& operator<<(T x){auto p=(BYTE*)&x;bytes.insert(bytes.end(),p,p+sizeof(T));return *this;}
 template<class T>CAr& operator>>(T& x){if(GetRemaining()<sizeof(T)){x=0;OnOverrun(nullptr,0);}else{memcpy(&x,bytes.data()+cursor,sizeof(T));cursor+=sizeof(T);}return *this;}
 void WriteString(const char* s){int n=(int)strlen(s);*this<<n;bytes.insert(bytes.end(),s,s+n);}
 void ReadString(char* s,int cap){int n;*this>>n;if(over||n<0||n>=cap||GetRemaining()<(unsigned)n){*s=0;OnOverrun(nullptr,0);return;}memcpy(s,bytes.data()+cursor,n);s[n]=0;cursor+=n;}
 u_long GetOffset(){return (u_long)bytes.size();}
 LPBYTE GetBuffer(int* size){*size=(int)bytes.size();return bytes.data();}
};
struct SHORTCUT{DWORD m_dwShortcut,m_dwId,m_dwType,m_dwIndex,m_dwUserId,m_dwData;char m_szString[128];};
struct CUserTaskBar{
 SHORTCUT m_aSlotApplet[MAX_SLOT_APPLET]{},m_aSlotItem[MAX_SLOT_ITEM_COUNT][MAX_SLOT_ITEM]{},m_aSlotQueue[MAX_SLOT_QUEUE]{};
 int m_nActionPoint=0;void Serialize(CAr&);
};
struct SKILLINFLUENCE{WORD wType,wID;DWORD dwLevel,tmCount,tmTime;BOOL bEffect;};
struct CSkillInfluence{SKILLINFLUENCE m_aSkillInfluence[MAX_SKILLINFLUENCE]{};SKILLINFLUENCE* m_pEmptyNode=nullptr;void Serialize(CAr&);};
struct CMover{int m_adjParamAry[MAX_ADJPARAMARY]{},m_chgParamAry[MAX_ADJPARAMARY]{};int GetAdjParam(int);int GetChgParam(int);};

void CUserTaskBar::Serialize( CAr &ar )
{
	if( ar.IsStoring() )
	{
		int nCount	= 0;
		u_long uOffset	= ar.GetOffset();
		ar << nCount;
		int i = 0;
		for( i = 0; i < MAX_SLOT_APPLET; i++ )
		{
			if( m_aSlotApplet[i].m_dwShortcut != SHORTCUT_NONE )		// 값이 들어있는지 검사
			{
				ar << i;
				ar << m_aSlotApplet[i].m_dwShortcut <<	m_aSlotApplet[i].m_dwId << m_aSlotApplet[i].m_dwType;
				ar << m_aSlotApplet[i].m_dwIndex <<	m_aSlotApplet[i].m_dwUserId << m_aSlotApplet[i].m_dwData;
				if( m_aSlotApplet[i].m_dwShortcut == SHORTCUT_CHAT)
					ar.WriteString( m_aSlotApplet[i].m_szString );
				nCount++;
			}
		}
		int nBufSize;
		LPBYTE lpBuf	= ar.GetBuffer( &nBufSize );
		*(UNALIGNED int*)( lpBuf + uOffset )	= nCount;

		nCount	= 0;
		uOffset	= ar.GetOffset();
		ar << nCount;
		for( i = 0; i < MAX_SLOT_ITEM_COUNT; i++ )
		{
			int j = 0;
	for( j = 0; j < MAX_SLOT_ITEM; j++ )
			{
				if( m_aSlotItem[i][j].m_dwShortcut != SHORTCUT_NONE )		// 값이 들어있는지 검사
				{
					ar << i << j;
					ar << m_aSlotItem[i][j].m_dwShortcut <<	m_aSlotItem[i][j].m_dwId << m_aSlotItem[i][j].m_dwType;
					ar << m_aSlotItem[i][j].m_dwIndex << m_aSlotItem[i][j].m_dwUserId << m_aSlotItem[i][j].m_dwData;
					if( m_aSlotItem[i][j].m_dwShortcut == SHORTCUT_CHAT)
						ar.WriteString( m_aSlotItem[i][j].m_szString );
					nCount++;
					
				}

				// m_aSlotItem[i][j]이 유효한 숏컷이라면
//				ar << i << j << m_aSlotItem[i][j]의 필요한 정보 저장
//				if( m_aSlotItem[i][j].m_dwType == SHORTCUT_CHAT )
//					ar.WriteString(
			}
		}
		lpBuf	= ar.GetBuffer( &nBufSize );
		*(UNALIGNED int*)( lpBuf + uOffset )	= nCount;

		nCount	= 0;
		uOffset	= ar.GetOffset();
		ar << nCount;
		for( i = 0; i < MAX_SLOT_QUEUE; i++ )
		{
			if( m_aSlotQueue[i].m_dwShortcut != SHORTCUT_NONE )		// 값이 들어있는지 검사
			{
				ar << i;
				ar << m_aSlotQueue[i].m_dwShortcut << m_aSlotQueue[i].m_dwId << m_aSlotQueue[i].m_dwType;
				ar << m_aSlotQueue[i].m_dwIndex << m_aSlotQueue[i].m_dwUserId << m_aSlotQueue[i].m_dwData;
				nCount++;
			}
			
							// m_aSlotQueue[i]이 유효한 숏컷이라면
//				ar << i << m_aSlotQueue[i]의 필요한 정보 저장
		}
		ar << m_nActionPoint;
		lpBuf	= ar.GetBuffer( &nBufSize );
		*(UNALIGNED int*)( lpBuf + uOffset )	= nCount;
	}
	else
	{
		// Preserve the previous taskbar until every serialized field is valid.
		CUserTaskBar pending;
		bool appletSeen[MAX_SLOT_APPLET] = { false };
		bool itemSeen[MAX_SLOT_ITEM_COUNT][MAX_SLOT_ITEM] = { false };
		bool queueSeen[MAX_SLOT_QUEUE] = { false };
		int nCount = 0, nIndex = 0, nIndex2 = 0;
		ar >> nCount;
		if( ar.IsOverrun() || nCount < 0 || nCount > MAX_SLOT_APPLET )
		{ ar.OnOverrun(NULL, 0); return; }
		for( int i = 0; i < nCount; ++i )
		{
			ar >> nIndex;
			if( ar.IsOverrun() || nIndex < 0 || nIndex >= MAX_SLOT_APPLET || appletSeen[nIndex] )
			{ ar.OnOverrun(NULL, 0); return; }
			appletSeen[nIndex] = true;
			SHORTCUT& slot = pending.m_aSlotApplet[nIndex];
			ar >> slot.m_dwShortcut >> slot.m_dwId >> slot.m_dwType;
			ar >> slot.m_dwIndex >> slot.m_dwUserId >> slot.m_dwData;
			if( slot.m_dwShortcut == SHORTCUT_CHAT )
				ar.ReadString( slot.m_szString, sizeof(slot.m_szString) );
			if( ar.IsOverrun() ) return;
		}
		ar >> nCount;
		if( ar.IsOverrun() || nCount < 0 || nCount > MAX_SLOT_ITEM_COUNT * MAX_SLOT_ITEM )
		{ ar.OnOverrun(NULL, 0); return; }
		for( int i = 0; i < nCount; ++i )
		{
			ar >> nIndex >> nIndex2;
			if( ar.IsOverrun() || nIndex < 0 || nIndex >= MAX_SLOT_ITEM_COUNT || nIndex2 < 0 || nIndex2 >= MAX_SLOT_ITEM || itemSeen[nIndex][nIndex2] )
			{ ar.OnOverrun(NULL, 0); return; }
			itemSeen[nIndex][nIndex2] = true;
			SHORTCUT& slot = pending.m_aSlotItem[nIndex][nIndex2];
			ar >> slot.m_dwShortcut >> slot.m_dwId >> slot.m_dwType;
			ar >> slot.m_dwIndex >> slot.m_dwUserId >> slot.m_dwData;
			if( slot.m_dwShortcut == SHORTCUT_CHAT )
				ar.ReadString( slot.m_szString, sizeof(slot.m_szString) );
			if( ar.IsOverrun() ) return;
		}
		ar >> nCount;
		if( ar.IsOverrun() || nCount < 0 || nCount > MAX_SLOT_QUEUE )
		{ ar.OnOverrun(NULL, 0); return; }
		for( int i = 0; i < nCount; ++i )
		{
			ar >> nIndex;
			if( ar.IsOverrun() || nIndex < 0 || nIndex >= MAX_SLOT_QUEUE || queueSeen[nIndex] )
			{ ar.OnOverrun(NULL, 0); return; }
			queueSeen[nIndex] = true;
			SHORTCUT& slot = pending.m_aSlotQueue[nIndex];
			ar >> slot.m_dwShortcut >> slot.m_dwId >> slot.m_dwType;
			ar >> slot.m_dwIndex >> slot.m_dwUserId >> slot.m_dwData;
			if( ar.IsOverrun() ) return;
		}
		ar >> pending.m_nActionPoint;
		if( !ar.IsOverrun() ) *this = pending;
	}
}
void CSkillInfluence::Serialize( CAr & ar )
{
	int j, nMax = 0;
	DWORD	dwOdd;

	if( ar.IsStoring() )	// Saving
	{
		for( j = 0; j < MAX_SKILLINFLUENCE; j++ )		// 데이타 있는것만 개수 셈.
			if( m_aSkillInfluence[j].wID > 0 )
				nMax ++;

		ar << nMax;
		for( j = 0; j < MAX_SKILLINFLUENCE ; ++j )
		{
			if( m_aSkillInfluence[j].wID > 0 )
			{
				ar << m_aSkillInfluence[j].wType;
				ar << m_aSkillInfluence[j].wID;
				ar << m_aSkillInfluence[j].dwLevel;
#ifdef __WORLDSERVER			
				if( m_aSkillInfluence[j].tmCount )
				{
					if( m_aSkillInfluence[j].tmTime )
						dwOdd = m_aSkillInfluence[j].tmCount - (timeGetTime() - m_aSkillInfluence[j].tmTime);	// 남은시간 계산.
					else
						dwOdd = m_aSkillInfluence[j].tmCount;
				}
				else
					dwOdd = 0;
				if( (int)dwOdd < 0 )		dwOdd = 0;
				ar << dwOdd;		// 남은 시간을 저장.
#else // World
				ar << m_aSkillInfluence[j].tmCount;
#endif // not World
			}
		}
	} else
	// Loading
	{

		SKILLINFLUENCE pending[MAX_SKILLINFLUENCE];
		memset( pending, 0, sizeof(pending) );
		ar >> nMax;
		if( ar.IsOverrun() || nMax < 0 || nMax > MAX_SKILLINFLUENCE ||
			ar.GetRemaining() < (unsigned)nMax * (sizeof(WORD) * 2 + sizeof(DWORD) * 2) )
		{ ar.OnOverrun(NULL, 0); return; }
		for( j = 0; j < nMax; ++j )
		{
			ar >> pending[j].wType >> pending[j].wID >> pending[j].dwLevel >> dwOdd;
			if( ar.IsOverrun() ) return;
#ifdef __WORLDSERVER
			if( m_pMover && dwOdd >= MIN(61) )
			{
				Message( "SkillInflu::>Load : %s %d", m_pMover->GetName(), dwOdd );
				dwOdd = MIN(60);
			}
#endif
			pending[j].tmCount = dwOdd;
		}
		memcpy( m_aSkillInfluence, pending, sizeof(pending) );
		m_pEmptyNode = NULL;
	}
}
int CMover::GetAdjParam( int nDestParameter )
{
	if( nDestParameter >= 0 && nDestParameter < MAX_ADJPARAMARY )
		return m_adjParamAry[ nDestParameter ];
	return 0;
}
int CMover::GetChgParam( int nDestParameter )
{
	if( nDestParameter >= 0 && nDestParameter < MAX_ADJPARAMARY )
		return m_chgParamAry[ nDestParameter ];
#ifdef __XSKILL1206
	return 0x7FFFFFFF;
#else
	return 0;
#endif
}

static int passed=0;
void check(bool ok,const char* name){if(!ok){printf("FAIL %s\n",name);fflush(stdout);exit(1);}++passed;printf("PASS %s\n",name);}
bool same(const CUserTaskBar& a,const CUserTaskBar& b){return !memcmp(a.m_aSlotApplet,b.m_aSlotApplet,sizeof(a.m_aSlotApplet))&&!memcmp(a.m_aSlotItem,b.m_aSlotItem,sizeof(a.m_aSlotItem))&&!memcmp(a.m_aSlotQueue,b.m_aSlotQueue,sizeof(a.m_aSlotQueue))&&a.m_nActionPoint==b.m_nActionPoint;}
void badBar(const std::vector<BYTE>& bytes,const CUserTaskBar& old,const char* msg){CUserTaskBar x=old;CAr ar(bytes);x.Serialize(ar);check(ar.IsOverrun()&&same(x,old),msg);}
void badBuff(const std::vector<BYTE>& bytes,const CSkillInfluence& old,const char* msg){CSkillInfluence x=old;CAr ar(bytes);x.Serialize(ar);check(ar.IsOverrun()&&!memcmp(x.m_aSkillInfluence,old.m_aSkillInfluence,sizeof(x.m_aSkillInfluence)),msg);}
int main(){
 CUserTaskBar bar;bar.m_aSlotApplet[17].m_dwShortcut=SHORTCUT_CHAT;strcpy(bar.m_aSlotApplet[17].m_szString,"hello");bar.m_aSlotItem[3][8].m_dwShortcut=1;bar.m_aSlotItem[3][8].m_dwId=93;bar.m_aSlotQueue[4].m_dwShortcut=1;bar.m_aSlotQueue[4].m_dwId=12;bar.m_nActionPoint=40;
 CAr write;bar.Serialize(write);CAr read(write.bytes);CUserTaskBar restored;restored.Serialize(read);check(!read.IsOverrun()&&same(bar,restored),"taskbar sparse round trip");
 CAr rewrite;restored.Serialize(rewrite);check(write.bytes==rewrite.bytes,"taskbar identical wire bytes after round trip");
 CUserTaskBar empty;CAr ew;empty.Serialize(ew);CAr er(ew.bytes);restored.Serialize(er);check(!er.IsOverrun()&&same(empty,restored),"empty taskbar clears");
 CSkillInfluence buff;buff.m_aSkillInfluence[0]={1,10,3,5000,0,0};buff.m_aSkillInfluence[15]={0,23,1,1200,0,0};
 CAr bw;buff.Serialize(bw);CSkillInfluence br;CAr bread(bw.bytes);br.Serialize(bread);check(!bread.IsOverrun()&&br.m_aSkillInfluence[0].wID==10&&br.m_aSkillInfluence[1].wID==23&&br.m_aSkillInfluence[1].tmCount==1200,"buff sparse round trip");
 CAr b2;br.Serialize(b2);check(bw.bytes==b2.bytes,"buff identical wire bytes after round trip");
 CMover m;m.m_adjParamAry[0]=2;m.m_chgParamAry[15]=9;check(m.GetAdjParam(0)==2&&m.GetChgParam(15)==9,"valid parameter indices");
 check(m.GetAdjParam(16)==0&&m.GetChgParam(16)==INT_MAX,"upper invalid parameter fallback");
#ifndef BASELINE
 check(m.GetAdjParam(-1)==0&&m.GetChgParam(-1)==INT_MAX,"lower invalid parameter fallback");
 {CAr a;a<<-1;badBar(a.bytes,bar,"taskbar negative count");}
 {CAr a;a<<19;badBar(a.bytes,bar,"taskbar count over capacity");}
 {CAr a;a<<1<<-1;badBar(a.bytes,bar,"taskbar negative index");}
 {CAr a;a<<1<<18;badBar(a.bytes,bar,"taskbar upper invalid index");}
 {CAr a;a<<0<<1<<4<<0;badBar(a.bytes,bar,"taskbar invalid item page");}
 {CAr a;a<<0<<1<<0<<9;badBar(a.bytes,bar,"taskbar invalid item index");}
 {CAr a;a<<0<<0<<1<<5;badBar(a.bytes,bar,"taskbar invalid queue index");}
 {CAr a;a<<2<<0;for(int i=0;i<6;i++)a<<(DWORD)1;a<<0;badBar(a.bytes,bar,"taskbar duplicate index");}
 {CAr a;a<<1<<0<<SHORTCUT_CHAT;for(int i=0;i<5;i++)a<<(DWORD)0;a<<128;badBar(a.bytes,bar,"taskbar invalid chat length");}
 {auto b=write.bytes;b.pop_back();badBar(b,bar,"taskbar truncated action point");}
 {CAr a;a<<17;badBuff(a.bytes,buff,"buff count over capacity");}
 {CAr a;a<<-1;badBuff(a.bytes,buff,"buff negative count");}
 {auto b=bw.bytes;b.pop_back();badBuff(b,buff,"buff truncated record");}
 {CAr a;a<<0;CSkillInfluence x=buff;CAr ar(a.bytes);x.Serialize(ar);check(!ar.IsOverrun()&&x.m_aSkillInfluence[0].wID==0&&x.m_aSkillInfluence[15].wID==0,"empty buff commit");}
#endif
 printf("TOTAL %d\n",passed);
}
