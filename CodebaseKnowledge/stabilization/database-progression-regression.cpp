#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <string>
#define __V050322_CACHEQUEST
#define __SM_CODE_0729SAVE
const int MAX_QUEST=100,MAX_COMPLETE_QUEST=300,QS_END=255;
const int SM_MAX=8,SM_MAX_HP50=1,SM_RESIST_ATTACK_LEFT=3,SM_RESIST_ATTACK_RIGHT=4,SM_RESIST_DEFENSE=6;
struct SKILL {DWORD dwSkill,dwExp,dwLevel;BOOL bStop;};
struct QUEST {BYTE m_nState;WORD m_wTime,m_wId;BYTE m_nKillNPCNum[2];BYTE m_bPatrol:1,m_bReserve2:1,m_bReserve3:1,m_bReserve4:1,m_bReserve5:1,m_bReserve6:1,m_bReserve7:1,m_bReserve8:1;};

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
		cur=separator?p+1:p; return true;
	}
	bool Text(char* out,size_t capacity)
	{
		if(!cur||!out||!capacity) return false;
		size_t n=0; while(*cur && *cur!=',' && *cur!='/' && *cur!='$')
		{ if(n+1>=capacity) return false; out[n++]=*cur++; }
		if(*cur!=',') return false;
		out[n]=0; ++cur; return true;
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
};
template<size_t N> static bool RestoreSkillText(SKILL (&target)[N],const char* text)
{
	SKILL pending[N]; memcpy(pending,target,sizeof(pending));
	DbRestoreReader r(text); size_t i=0;
	while(!r.Done())
	{
		DWORD stop;
		if(i>=N||!r.Number(pending[i].dwExp,',')||!r.Number(pending[i].dwLevel,',')||
			!r.Number(pending[i].dwSkill,',')||!r.Number(stop,'/')||stop>1) return false;
		pending[i++].bStop=(BOOL)stop;
	}
	memcpy(target,pending,sizeof(pending)); return true;
}
static bool ReadQuestText(DbRestoreReader& r,QUEST& q)
{
	DWORD id,state,time;
	if(!r.Number(id,',')||!r.Number(state,',')||!r.Number(time,
#ifdef __V050322_CACHEQUEST
		','
#else
		'/'
#endif
	)||id>65535||state>255||time>65535) return false;
	q.m_wId=(WORD)id; q.m_nState=(BYTE)state; q.m_wTime=(WORD)time;
#ifdef __V050322_CACHEQUEST
	DWORD fields[10];
	for(int i=0;i<10;++i) if(!r.Number(fields[i],i==9?'/':',')||fields[i]>(i<2?255:1)) return false;
	q.m_nKillNPCNum[0]=(BYTE)fields[0]; q.m_nKillNPCNum[1]=(BYTE)fields[1];
	q.m_bPatrol=(BYTE)fields[2]; q.m_bReserve2=(BYTE)fields[3];
	q.m_bReserve3=(BYTE)fields[4]; q.m_bReserve4=(BYTE)fields[5];
	q.m_bReserve5=(BYTE)fields[6]; q.m_bReserve6=(BYTE)fields[7];
	q.m_bReserve7=(BYTE)fields[8]; q.m_bReserve8=(BYTE)fields[9];
#endif
	return true;
}
#ifdef __V050322_CACHEQUEST
static bool RestoreQuestText(QUEST* active,BYTE& activeCount,WORD* completed,BYTE& completedCount,const char* activeText,const char* completedText)
{
	if(!active||!completed) return false;
	QUEST pending[MAX_QUEST]={}; WORD done[MAX_COMPLETE_QUEST]={};
	size_t n=0,m=0; DbRestoreReader a(activeText),b(completedText);
	while(!a.Done()) { if(n>=MAX_QUEST||n>=255||!ReadQuestText(a,pending[n])) return false; ++n; }
	while(!b.Done())
	{
		DWORD id; if(m>=MAX_COMPLETE_QUEST||m>=255||!b.Number(id,'/')||id>65535) return false;
		done[m++]=(WORD)id;
	}
	// Preserve legacy migration order: QS_END becomes completed; earlier active duplicate wins.
	for(size_t i=0;i<n;)
	{
		if(pending[i].m_nState==QS_END)
		{
			size_t j=0; while(j<m&&done[j]!=pending[i].m_wId) ++j;
			if(j==m) { if(m>=MAX_COMPLETE_QUEST||m>=255) return false; done[m++]=pending[i].m_wId; }
			for(size_t j=i+1;j<n;++j) pending[j-1]=pending[j];
			--n; continue;
		}
		for(size_t j=i+1;j<n;)
		{
			if(pending[j].m_wId==pending[i].m_wId)
			{ for(size_t z=j+1;z<n;++z) pending[z-1]=pending[z]; --n; }
			else ++j;
		}
		++i;
	}
	memcpy(active,pending,n*sizeof(QUEST)); memcpy(completed,done,m*sizeof(WORD));
	activeCount=(BYTE)n; completedCount=(BYTE)m; return true;
}
#endif
#ifdef __SM_CODE_0729SAVE
static bool RestoreModeText(DWORD (&times)[SM_MAX],LONG& hp,BYTE& left,BYTE& right,BYTE& defense,const char* text)
{
	if(!text) return false;
	// The current writer emits an empty field when no special mode is active.
	if(!*text||strcmp(text,"NULL")==0) return true;
	DWORD pending[SM_MAX]; memcpy(pending,times,sizeof(pending));
	LONG pHP=hp; BYTE pLeft=left,pRight=right,pDefense=defense;
	DbRestoreReader r(text); size_t i=0;
	while(!r.Done())
	{
		if(i>=SM_MAX||!r.Number(pending[i],',')) return false;
		DWORD extra;
		switch(i)
		{
		case SM_MAX_HP50:
			if(!r.Number(extra,',')) return false; pHP=(LONG)extra; break;
		case SM_RESIST_ATTACK_LEFT: case SM_RESIST_ATTACK_RIGHT: case SM_RESIST_DEFENSE:
			if(!r.Number(extra,',')||extra>255) return false;
			if(i==SM_RESIST_ATTACK_LEFT) pLeft=(BYTE)extra;
			else if(i==SM_RESIST_ATTACK_RIGHT) pRight=(BYTE)extra;
			else pDefense=(BYTE)extra;
			break;
		}
		++i;
	}
	memcpy(times,pending,sizeof(pending)); hp=pHP; left=pLeft; right=pRight; defense=pDefense; return true;
}
#endif


int passed=0;
void check(bool x,const char* name){if(!x){printf("FAIL %s\n",name);fflush(stdout);exit(1);}++passed;printf("PASS %s\n",name);}
std::string quest(int id,int state=1){return std::to_string(id)+","+std::to_string(state)+",12,4,5,1,0,1,0,1,0,1,0/";}
std::string completed(int count){std::string s;for(int i=1;i<=count;i++)s+=std::to_string(i)+"/";return s+"$";}
int main(){
 SKILL s[3]={{9,8,7,0},{3,2,1,1},{}};
 check(RestoreSkillText(s,"12,3,42,1/-1,0,-1,0/$")&&s[0].dwSkill==42&&s[0].dwExp==12&&s[0].bStop==1&&s[1].dwSkill==0xffffffffUL,"skill legacy format and DWORD sentinel");
 SKILL old[3];memcpy(old,s,sizeof(s));
 check(!RestoreSkillText(s,"1,2,3,2/$")&&!memcmp(s,old,sizeof(s)),"skill invalid boolean preserves state");
 check(!RestoreSkillText(s,"1,2,3,0/1,2,3,0/1,2,3,0/1,2,3,0/$")&&!memcmp(s,old,sizeof(s)),"skill excess records");
 check(!RestoreSkillText(s,"1,2,3/$")&&!memcmp(s,old,sizeof(s)),"skill truncated row");
 check(!RestoreSkillText(s,"4294967296,2,3,0/$")&&!memcmp(s,old,sizeof(s)),"skill numeric overflow");
 check(RestoreSkillText(s,"$")&&!memcmp(s,old,sizeof(s)),"skill empty list retains defaults");
 QUEST q[MAX_QUEST]={};WORD done[MAX_COMPLETE_QUEST]={};BYTE n=0,m=0;
 std::string a=quest(20)+quest(20,2)+quest(21,QS_END)+"$";
 check(RestoreQuestText(q,n,done,m,a.c_str(),"1/2/3/$")&&n==1&&m==4&&q[0].m_wId==20&&q[0].m_nState==1&&done[3]==21,"quest migration and duplicate ordering");
 check(q[0].m_nKillNPCNum[1]==5&&q[0].m_bPatrol==1&&q[0].m_bReserve3==1,"quest packed field layout");
 check(RestoreQuestText(q,n,done,m,"$",completed(255).c_str())&&m==255,"completed quest count 255 valid");
 check(!RestoreQuestText(q,n,done,m,"$",completed(256).c_str())&&m==255&&done[254]==255,"completed quest byte overflow rejected");
 a=quest(500,QS_END)+"$";check(!RestoreQuestText(q,n,done,m,a.c_str(),completed(255).c_str())&&m==255,"migration cannot overflow completed count");
 check(RestoreQuestText(q,n,done,m,a.c_str(),"500/$")&&n==0&&m==1,"already completed migration does not duplicate");
 check(!RestoreQuestText(q,n,done,m,"1,1,1,1,1,2,0,0,0,0,0,0,0/$","$")&&n==0&&m==1,"quest bitfield narrowing rejected");
 check(!RestoreQuestText(q,n,done,m,"65536,1,1,0,0,0,0,0,0,0,0,0,0/$","$")&&m==1,"quest id narrowing rejected");
 check(!RestoreQuestText(q,n,done,m,"1,1,1/$","$")&&m==1,"quest truncated record rejected");
 std::string many;for(int i=1;i<=101;i++)many+=quest(i);many+="$";check(!RestoreQuestText(q,n,done,m,many.c_str(),"$")&&m==1,"active quest allocated capacity respected");
 check(!RestoreQuestText(q,n,done,m,"$","1/2")&&m==1,"completed list missing terminator");
 check(!RestoreQuestText(nullptr,n,done,m,"$","$"),"unallocated quest storage rejected");
 DWORD times[SM_MAX]={};LONG hp=0;BYTE l=0,r=0,d=0;
 check(RestoreModeText(times,hp,l,r,d,"10,20,100,30,40,4,50,5,60,70,6,80,$")&&hp==100&&l==4&&r==5&&d==6&&times[7]==80,"special mode variable width records");
 DWORD previous[SM_MAX];memcpy(previous,times,sizeof(times));
 check(RestoreModeText(times,hp,l,r,d,"")&&!memcmp(previous,times,sizeof(times)),"empty writer field accepted");
 check(RestoreModeText(times,hp,l,r,d,"NULL")&&!memcmp(previous,times,sizeof(times)),"legacy NULL text accepted");
 check(!RestoreModeText(times,hp,l,r,d,"1,2,$")&&hp==100&&!memcmp(previous,times,sizeof(times)),"missing mode extra rejected");
 check(!RestoreModeText(times,hp,l,r,d,"1,2,3,4,5,256,$")&&l==4&&!memcmp(previous,times,sizeof(times)),"mode byte overflow rejected");
 check(!RestoreModeText(times,hp,l,r,d,"10,20,100,30,40,4,50,5,60,70,6,80,90,$")&&!memcmp(previous,times,sizeof(times)),"mode count overflow rejected");
 DbRestoreReader action("-1,123");DWORD st=0,fl=0;
 check(action.Number(st,',')&&action.Number(fl,0)&&st==0xffffffffUL&&fl==123,"action record exact terminal numeric");
 DbRestoreReader bad("1,2,3");check(bad.Number(st,',')&&!bad.Number(fl,0),"action trailing field rejected");
 DbRestoreReader trunc("1,");check(trunc.Number(st,',')&&!trunc.Number(fl,0),"action missing flags rejected");
 printf("TOTAL %d\n",passed);
}
