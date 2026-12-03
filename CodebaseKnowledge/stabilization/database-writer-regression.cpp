#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <climits>
#include <string>
#define __S0709
#define __XCLOAK614
#define __UPGRADEBASE
#define __S1201_NEW_SM_CODE
#define __VOPTEQUIP
const DWORD NULL_ID=0xffffffffUL,IK3_CLOAK=7,SHORTCUT_CHAT=8;
struct SHORTCUT{DWORD m_dwShortcut,m_dwId,m_dwType,m_dwIndex,m_dwUserId,m_dwData;char m_szString[64];};
struct ItemProp{DWORD dwItemKind3;};
struct Project{ItemProp regular{1},cloak{IK3_CLOAK};ItemProp* GetItemProp(DWORD id){return id==100?&regular:id==200?&cloak:nullptr;}} prj;
struct CItemElem{
 DWORD m_dwItemType=0,m_dwObjId=0,m_dwItemId=0,m_dwObjIndex=NULL_ID;
 BOOL m_bEquip=0;int m_nTrade=0;char m_szItemText[32]={};
 short m_nItemNum=0,m_nMaxHitPoint=0;BYTE m_nRepairNumber=0,m_bStolenGoods=0,m_bItemResist=0;
 int m_nHitPoint=0,m_nMaterial=0,m_nResistAbilityOption=0,m_nResistSMItemId=0,option=0;
 DWORD m_dwSerialNumber=0,m_idGuild=0;
 int GetOption(){return option;}void SetOption(int x){option=x;}bool IsEmpty()const{return m_dwItemId==0;}
};
template<class T>struct CItemContainer {
 DWORD m_dwItemType,m_dwIndexNum,m_dwItemMax;T* m_apItem;DWORD* m_apIndex;
 CItemContainer():m_dwItemType(0),m_dwIndexNum(0),m_dwItemMax(0),m_apItem(nullptr),m_apIndex(nullptr){} CItemContainer(DWORD type,DWORD count,DWORD extra):CItemContainer(){SetItemContainer(type,count,extra);} void SetItemContainer(DWORD type,DWORD count,DWORD extra){m_dwItemType=type;m_dwIndexNum=count;m_dwItemMax=count+extra;m_apItem=new T[count+extra];m_apIndex=new DWORD[count+extra];for(DWORD i=0;i<m_dwItemMax;++i){m_apItem[i].m_dwObjId=i;m_apIndex[i]=i<count?i:NULL_ID;m_apItem[i].m_dwObjIndex=m_apIndex[i];}}
 ~CItemContainer(){delete[] m_apItem;delete[] m_apIndex;}
 void Copy(CItemContainer& x){for(DWORD i=0;i<m_dwItemMax;++i){m_apIndex[i]=x.m_apIndex[i];if(!x.m_apItem[i].IsEmpty())m_apItem[i]=x.m_apItem[i];else{m_apItem[i]=T{};m_apItem[i].m_dwObjId=i;}}}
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


static bool ReadSavedItem(DbRestoreReader& r,CItemElem& item,DWORD& index)
{
	DWORD id,equip,trade,num,repair,hp,maxhp,material,stolen,serial,option,resist,resistOption,guild=0,sm;
	if(!r.Number(index,',')||!r.Number(id,',')||!r.Number(equip,',')||
		!r.Number(trade,',')||!r.Text(item.m_szItemText,sizeof(item.m_szItemText))||
		!r.Number(num,',')||!r.Number(repair,',')||!r.Number(hp,',')||
		!r.Number(maxhp,',')||!r.Number(material,',')||!r.Number(stolen,',')||
		!r.Number(serial,',')||!r.Number(option,',')||!r.Number(resist,',')||
		!r.Number(resistOption,',')) return false;
	ItemProp* prop=prj.GetItemProp(id);
	if(!prop || (prop->dwItemKind3==IK3_CLOAK && !r.Number(guild,',')) || !r.Number(sm,'/')) return false;
	if(equip>1 || !num || num>SHRT_MAX || repair>255 || stolen>255 || resist>255 ||
		(int)maxhp<SHRT_MIN || (int)maxhp>SHRT_MAX) return false;
	item.m_dwItemType=0; item.m_dwObjId=index; item.m_dwItemId=id;
	item.m_bEquip=(BOOL)equip; item.m_nTrade=(int)trade;
	item.m_nItemNum=(short)num; item.m_nRepairNumber=(BYTE)repair;
	item.m_nHitPoint=(int)hp; item.m_nMaxHitPoint=(short)maxhp;
	item.m_nMaterial=(int)material; item.m_bStolenGoods=(BYTE)stolen;
	item.m_dwSerialNumber=serial; item.SetOption((int)option);
	item.m_bItemResist=(BYTE)resist; item.m_nResistAbilityOption=(int)resistOption;
	item.m_idGuild=guild; item.m_nResistSMItemId=(int)sm;
	return true;
}
static bool RestoreContainerText(CItemContainer<CItemElem>& target,const char* items,const char* indexes,const char* objects)
{
	const DWORD count=target.m_dwItemMax;
	if(count>255||target.m_dwIndexNum>count||!target.m_apItem||!target.m_apIndex) return false;
	CItemContainer<CItemElem> pending;
	pending.SetItemContainer(target.m_dwItemType,target.m_dwIndexNum,count-target.m_dwIndexNum);
	bool seen[255]={false}, mapped[255]={false};
	DbRestoreReader a(items),b(indexes),c(objects);
	while(!a.Done())
	{
		DWORD index; CItemElem item;
		if(!ReadSavedItem(a,item,index)||index>=count||seen[index]) return false;
		seen[index]=true; pending.m_apItem[index]=item;
	}
	for(DWORD i=0;i<count;++i)
	{
		DWORD index,obj=NULL_ID;
		if(!b.Number(index,'/')||(objects&&!c.Number(obj,'/'))||
			(index!=NULL_ID&&index>=count)||(obj!=NULL_ID&&obj>=count)) return false;
		pending.m_apIndex[i]=index; pending.m_apItem[i].m_dwObjIndex=obj;
	}
	if(!b.Done()||(objects&&!c.Done())) return false;
	for(DWORD i=0;i<count;++i)
	{
		DWORD id=pending.m_apIndex[i];
		if(id==NULL_ID) continue;
		if(mapped[id]||(objects&&pending.m_apItem[id].m_dwObjIndex!=i)) return false;
		if(!objects) pending.m_apItem[id].m_dwObjIndex=i;
		mapped[id]=true;
	}
	for(DWORD i=0;i<count;++i) if(seen[i]&&!mapped[i]) return false;
	target.Copy(pending);
	for(DWORD i=0;i<count;++i) target.m_apItem[i].m_dwObjIndex=pending.m_apItem[i].m_dwObjIndex;
	return true;
}
template<size_t N> static bool RestoreDwordList(DWORD (&target)[N],const char* text)
{
	DWORD pending[N]; memcpy(pending,target,sizeof(pending));
	DbRestoreReader r(text); size_t i=0;
	while(!r.Done()) { if(i>=N||!r.Number(pending[i],'/')) return false; ++i; }
	memcpy(target,pending,sizeof(pending)); return true;
}


static bool AppendContainerText(char* destination,size_t capacity,const char* text)
{
	if(!destination||!capacity||!text) return false;
	size_t used=strnlen(destination,capacity), length=strlen(text);
	if(used>=capacity||length>=capacity-used) return false;
	memcpy(destination+used,text,length+1);
	return true;
}

static bool WriteContainerText(CItemContainer<CItemElem>& container,char* items,size_t itemCapacity,
	char* indexes,size_t indexCapacity,char* objects,size_t objectCapacity)
{
	if(!items||!indexes||!objects||!itemCapacity||!indexCapacity||!objectCapacity) return false;
	items[0]=indexes[0]=objects[0]=0;
	const DWORD count=container.m_dwItemMax;
	if(count>255||container.m_dwIndexNum>count||!container.m_apItem||!container.m_apIndex) return false;
	bool mapped[255]={false};
	for(DWORD i=0;i<count;++i)
	{
		DWORD id=container.m_apIndex[i],obj=container.m_apItem[i].m_dwObjIndex;
		if((id!=NULL_ID&&id>=count)||(obj!=NULL_ID&&obj>=count)) return false;
		if(id!=NULL_ID)
		{
			if(mapped[id]||container.m_apItem[id].m_dwObjIndex!=i) return false;
			mapped[id]=true;
		}
	}
	for(DWORD i=0;i<count;++i)
	{
		CItemElem& x=container.m_apItem[i];
		char row[512], suffix[64], forward[16], reverse[16];
		if(!x.IsEmpty())
		{
			ItemProp* prop=prj.GetItemProp(x.m_dwItemId);
			if(!prop||!mapped[i]||x.m_dwObjId!=i||x.m_nItemNum<=0||
				(x.m_bEquip!=0&&x.m_bEquip!=1)||!memchr(x.m_szItemText,0,sizeof(x.m_szItemText))||
				strpbrk(x.m_szItemText,",/$")) return false;
			int n=sprintf_s(row,sizeof(row),"%d,%d,%d,0,%s,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,",
				(int)x.m_dwObjId,(int)x.m_dwItemId,(int)x.m_bEquip,x.m_szItemText,(int)x.m_nItemNum,
				(int)x.m_nRepairNumber,x.m_nHitPoint,(int)x.m_nMaxHitPoint,x.m_nMaterial,
				(int)x.m_bStolenGoods,(int)x.m_dwSerialNumber,x.GetOption(),(int)x.m_bItemResist,x.m_nResistAbilityOption);
			int m=prop->dwItemKind3==IK3_CLOAK?
				sprintf_s(suffix,sizeof(suffix),"%d,%d/",(int)x.m_idGuild,x.m_nResistSMItemId):
				sprintf_s(suffix,sizeof(suffix),"%d/",x.m_nResistSMItemId);
			if(n<0||m<0||!AppendContainerText(items,itemCapacity,row)||
				!AppendContainerText(items,itemCapacity,suffix)) return false;
		}
		if(sprintf_s(forward,sizeof(forward),"%d/",(int)container.m_apIndex[i])<0||
			sprintf_s(reverse,sizeof(reverse),"%d/",(int)x.m_dwObjIndex)<0||
			!AppendContainerText(indexes,indexCapacity,forward)||!AppendContainerText(objects,objectCapacity,reverse)) return false;
	}
	return AppendContainerText(items,itemCapacity,"$")&&AppendContainerText(indexes,indexCapacity,"$")&&AppendContainerText(objects,objectCapacity,"$");
}
int passed=0;
void check(bool v,const char* name){if(!v){printf("FAIL %s\n",name);fflush(stdout);exit(1);}++passed;printf("PASS %s\n",name);}
const char* regular="0,100,0,0,,5,2,90,100,0,0,-1,3,2,4,999/";
const char* cloak="2,200,1,0,cloak,1,0,50,100,0,0,123,0,0,0,42,888/";
std::string records(){return std::string(regular)+cloak+"$";}
const char* indexes="0/1/2/$";
void bad(const char* items,const char* ix,const char* obj,const char* name){
 CItemContainer<CItemElem> c(0,2,1);c.m_apItem[0].m_dwItemId=777;c.m_apItem[0].m_nItemNum=7;c.m_apItem[0].m_dwObjIndex=0;
 check(!RestoreContainerText(c,items,ix,obj)&&c.m_apItem[0].m_dwItemId==777&&c.m_apItem[0].m_nItemNum==7&&c.m_apIndex[2]==NULL_ID,name);
}
int main(){
 CItemContainer<CItemElem> c(0,2,1);
 check(RestoreContainerText(c,records().c_str(),indexes,indexes),"ordinary and cloak writer grammar");
 check(c.m_apItem[0].m_dwSerialNumber==NULL_ID&&c.m_apItem[0].m_idGuild==0&&c.m_apItem[0].m_nResistSMItemId==999,"ordinary field alignment");
 check(c.m_apItem[2].m_idGuild==42&&c.m_apItem[2].m_nResistSMItemId==888&&strcmp(c.m_apItem[2].m_szItemText,"cloak")==0,"cloak guild and SM field alignment");
 check(c.m_apItem[1].IsEmpty()&&c.m_apItem[1].m_dwObjIndex==1,"empty mapped entry");
 check(RestoreContainerText(c,records().c_str(),indexes,nullptr)&&c.m_apItem[2].m_dwObjIndex==2,"preview derives reverse mapping");
 bad("0,100,0,0,,5,2,90,100,0,0,-1,3,2,4,999,$",indexes,indexes,"missing record delimiter");
 bad("0,100,0,0,,5,2,90,100,0,0,-1,3,2,4,999,1/$",indexes,indexes,"extra ordinary guild field");
 bad("2,200,1,0,cloak,1,0,50,100,0,0,123,0,0,0,888/$",indexes,indexes,"missing cloak guild field");
 bad("0,999,0,0,,5,2,90,100,0,0,-1,3,2,4,999/$",indexes,indexes,"unknown item property");
 bad("3,100,0,0,,5,2,90,100,0,0,-1,3,2,4,999/$",indexes,indexes,"item index out of bounds");
 bad("0,100,0,0,,32768,2,90,100,0,0,-1,3,2,4,999/$",indexes,indexes,"item count narrowing rejected");
 bad("0,100,0,0,,5,256,90,100,0,0,-1,3,2,4,999/$",indexes,indexes,"repair byte overflow rejected");
 bad("0,100,0,0,,5,2,90,32768,0,0,-1,3,2,4,999/$",indexes,indexes,"max HP narrowing rejected");
 std::string longtext="0,100,0,0,"+std::string(32,'x')+",5,2,90,100,0,0,-1,3,2,4,999/$";
 bad(longtext.c_str(),indexes,indexes,"oversized text rejected");
 std::string dup=std::string(regular)+regular+"$";bad(dup.c_str(),indexes,indexes,"duplicate item record");
 bad(records().c_str(),"0/0/2/$",indexes,"duplicate mapped object");
 bad(records().c_str(),indexes,"0/2/1/$","inconsistent reverse mapping");
 bad(records().c_str(),"0/1/3/$",indexes,"out of range mapping");
 bad(records().c_str(),"0/1/-1/$","0/1/-1/$","unmapped nonempty item");
 bad(records().c_str(),"0/1/$",indexes,"truncated forward mapping");
 bad(records().c_str(),indexes,"0/1/2/3/$","extra reverse index");
 bad(records().c_str(),"0/0/2/$",nullptr,"preview duplicate mapping");
 check(RestoreContainerText(c,"$","0/1/-1/$","0/1/-1/$")&&c.m_apItem[0].IsEmpty()&&c.m_apItem[2].m_dwObjIndex==NULL_ID,"empty container commits");
 DWORD a[3]={10,20,30};
 check(RestoreDwordList(a,"1/-1/$")&&a[0]==1&&a[1]==NULL_ID&&a[2]==30,"legacy partial scalar list");
 check(!RestoreDwordList(a,"1/2/3/4/$")&&a[0]==1&&a[1]==NULL_ID&&a[2]==30,"excess scalar list preserves state");
 check(!RestoreDwordList(a,"2/3$")&&a[0]==1&&a[1]==NULL_ID,"malformed scalar list preserves state");
 {
 CItemContainer<CItemElem> z(0,2,1);char out[512],ix[64],obj[64];
 check(RestoreContainerText(z,records().c_str(),indexes,indexes),"writer fixture restored");
 check(WriteContainerText(z,out,sizeof(out),ix,sizeof(ix),obj,sizeof(obj)),"checked writer succeeds");
 check(records()==out&&strcmp(ix,indexes)==0&&strcmp(obj,indexes)==0,"legacy writer bytes unchanged");
 CItemContainer<CItemElem> other(0,2,1);check(RestoreContainerText(other,out,ix,obj)&&other.m_apItem[2].m_idGuild==42&&other.m_apItem[0].m_nResistSMItemId==999,"writer reader round trip");
 char small[16];check(!WriteContainerText(z,small,sizeof(small),ix,sizeof(ix),obj,sizeof(obj)),"insufficient item field capacity");
 char shortIndex[4];check(!WriteContainerText(z,out,sizeof(out),shortIndex,sizeof(shortIndex),obj,sizeof(obj)),"insufficient index field capacity");
 char shortObject[4];check(!WriteContainerText(z,out,sizeof(out),ix,sizeof(ix),shortObject,sizeof(shortObject)),"insufficient object field capacity");
 z.m_apIndex[1]=0;check(!WriteContainerText(z,out,sizeof(out),ix,sizeof(ix),obj,sizeof(obj)),"writer duplicate mapping");z.m_apIndex[1]=1;
 z.m_apItem[0].m_dwObjIndex=2;check(!WriteContainerText(z,out,sizeof(out),ix,sizeof(ix),obj,sizeof(obj)),"writer inconsistent reverse mapping");z.m_apItem[0].m_dwObjIndex=0;
 z.m_apItem[0].m_dwItemId=999;check(!WriteContainerText(z,out,sizeof(out),ix,sizeof(ix),obj,sizeof(obj)),"writer unknown item property");z.m_apItem[0].m_dwItemId=100;
 strcpy_s(z.m_apItem[0].m_szItemText,"a,b");check(!WriteContainerText(z,out,sizeof(out),ix,sizeof(ix),obj,sizeof(obj)),"writer delimiter in text");
 memset(z.m_apItem[0].m_szItemText,'x',sizeof(z.m_apItem[0].m_szItemText));check(!WriteContainerText(z,out,sizeof(out),ix,sizeof(ix),obj,sizeof(obj)),"writer nonterminated text");
 z.m_apItem[0].m_szItemText[0]=0;z.m_apItem[0].m_nItemNum=0;check(!WriteContainerText(z,out,sizeof(out),ix,sizeof(ix),obj,sizeof(obj)),"writer nonpositive stack");z.m_apItem[0].m_nItemNum=5;
 z.m_apItem[0].m_dwObjId=2;check(!WriteContainerText(z,out,sizeof(out),ix,sizeof(ix),obj,sizeof(obj)),"writer inconsistent item identity");z.m_apItem[0].m_dwObjId=0;
 CItemContainer<CItemElem> e(0,2,1);check(WriteContainerText(e,out,sizeof(out),ix,sizeof(ix),obj,sizeof(obj))&&strcmp(out,"$")==0&&strcmp(ix,"0/1/-1/$")==0,"empty bank preserves legacy sentinel");
 char exact[2];check(WriteContainerText(e,exact,sizeof(exact),ix,sizeof(ix),obj,sizeof(obj))&&strcmp(exact,"$")==0,"exact fit sentinel field");
 char tiny[1];check(!WriteContainerText(e,tiny,sizeof(tiny),ix,sizeof(ix),obj,sizeof(obj)),"missing sentinel space rejected");
 }

 printf("TOTAL %d\n",passed);
}
