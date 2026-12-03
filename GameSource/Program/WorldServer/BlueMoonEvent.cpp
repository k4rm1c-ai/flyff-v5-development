#include "stdafx.h"
#include "BlueMoonEvent.h"
#include "User.h"

extern CUserMng g_UserMng;

namespace {
BlueMoonEvent::Kind active=BlueMoonEvent::None, manualKind=BlueMoonEvent::None;
DWORD manualUntil=0;
volatile LONG pendingCommand=0;
int suppressedDay=0, suppressedSlot=-1;
BlueMoonEvent::Kind suppressedKind=BlueMoonEvent::None;
unsigned remainingSeconds=0;
float baseExp=1,baseItem=1,baseGold=1,appliedExp=1,appliedItem=1,appliedGold=1;
unsigned Mix(unsigned n) { n^=n>>16;n*=0x7feb352du;n^=n>>15;n*=0x846ca68bu;return n^(n>>16); }
int DayKey(const SYSTEMTIME& t) { return t.wYear*10000+t.wMonth*100+t.wDay; }
BlueMoonEvent::Kind Scheduled(const SYSTEMTIME& t,int& slot,unsigned& left) {
    slot=t.wHour/8;
    int minute=t.wHour*60+t.wMinute;
    unsigned day=(unsigned)DayKey(t);
    unsigned seed=day^(unsigned)(slot*0x9e3779b9u);
    int start=slot*480+(int)(Mix(seed)%361u);
    int duration=60+(int)(Mix(seed^0x85ebca6bu)%61u);
    if(minute>=start && minute<start+duration) {
        left=(start+duration-minute)*60-t.wSecond;
        return slot==(int)(Mix(day^0xc2b2ae35u)%3u)?BlueMoonEvent::Super:BlueMoonEvent::Blue;
    }
    left=0;return BlueMoonEvent::None;
}
float Factor(BlueMoonEvent::Kind kind) { return kind==BlueMoonEvent::Super?3.0f:2.0f; }
void BroadcastRates() {
    g_UserMng.AddGameRate(prj.m_fMonsterExpRate,GAME_RATE_MONSTEREXP);
    g_UserMng.AddGameRate(prj.m_fItemDropRate,GAME_RATE_ITEMDROP);
    g_UserMng.AddGameRate(prj.m_fGoldDropRate,GAME_RATE_GOLDDROP);
}
void Change(BlueMoonEvent::Kind next) {
    if(next==active) return;
    if(active!=BlueMoonEvent::None) {
        if(prj.m_fMonsterExpRate!=appliedExp) baseExp=prj.m_fMonsterExpRate;
        if(prj.m_fItemDropRate!=appliedItem) baseItem=prj.m_fItemDropRate;
        if(prj.m_fGoldDropRate!=appliedGold) baseGold=prj.m_fGoldDropRate;
        prj.m_fMonsterExpRate=baseExp;prj.m_fItemDropRate=baseItem;prj.m_fGoldDropRate=baseGold;
        g_UserMng.AddWorldMsg(NULL,active==BlueMoonEvent::Blue?"Blue Moon ends. Rates return to normal.":"Super Moon ends. Rates return to normal.");
    }
    active=next;
    if(next!=BlueMoonEvent::None) {
        baseExp=prj.m_fMonsterExpRate;baseItem=prj.m_fItemDropRate;baseGold=prj.m_fGoldDropRate;
        appliedExp=prj.m_fMonsterExpRate=baseExp*Factor(next);
        appliedItem=prj.m_fItemDropRate=baseItem*Factor(next);
        appliedGold=prj.m_fGoldDropRate=baseGold*Factor(next);
        g_UserMng.AddWorldMsg(NULL,next==BlueMoonEvent::Blue?"Blue Moon begins! EXP, item drops, and penya are 200%. See the event timer below your status.":"Super Moon begins! EXP, item drops, and penya are 300%. See the event timer below your status.");
    }
    BroadcastRates();g_UserMng.AddBlueMoonState((BYTE)active,remainingSeconds);
}
}
namespace BlueMoonEvent {
Kind ActiveKind() { return active; }
unsigned RemainingSeconds() { return active==None?0:remainingSeconds; }
void StartManual(Kind kind) {
    if(kind==None) return;
    InterlockedExchange(&pendingCommand,(LONG)kind);
}
void StopManual(Kind kind) {
    if(kind!=None) InterlockedExchange(&pendingCommand,-(LONG)kind);
}
void Tick() {
    SYSTEMTIME now;GetLocalTime(&now);int slot=-1;unsigned left=0;
    Kind scheduled=Scheduled(now,slot,left);
    const LONG command=InterlockedExchange(&pendingCommand,0);
    if(command>0 && command<=Super) {
        manualKind=(Kind)command;
        const unsigned minutes=60u+Mix((unsigned)DayKey(now)^GetTickCount())%61u;
        manualUntil=GetTickCount()+minutes*60000u;
    } else if(command<0 && -command==active) {
        manualKind=None;manualUntil=0;
        if(scheduled==active) { suppressedDay=DayKey(now);suppressedSlot=slot;suppressedKind=active; }
        scheduled=None;
    }
    if(suppressedDay==DayKey(now)&&suppressedSlot==slot&&suppressedKind==scheduled) scheduled=None;
    bool manual=manualKind!=None&&(LONG)(manualUntil-GetTickCount())>0;
    if(!manual) { manualKind=None;manualUntil=0; }
    Kind next=manual?manualKind:scheduled;
    remainingSeconds=manual?(unsigned)((manualUntil-GetTickCount()+999u)/1000u):(next==None?0:left);
    Change(next);
    if(active==None) return;
    float factor=Factor(active);bool changed=false;
    if(prj.m_fMonsterExpRate!=appliedExp) { baseExp=prj.m_fMonsterExpRate;changed=true; }
    if(prj.m_fItemDropRate!=appliedItem) { baseItem=prj.m_fItemDropRate;changed=true; }
    if(prj.m_fGoldDropRate!=appliedGold) { baseGold=prj.m_fGoldDropRate;changed=true; }
    if(changed) {
        appliedExp=prj.m_fMonsterExpRate=baseExp*factor;
        appliedItem=prj.m_fItemDropRate=baseItem*factor;
        appliedGold=prj.m_fGoldDropRate=baseGold*factor;BroadcastRates();
    }
    if(remainingSeconds%15==0) g_UserMng.AddBlueMoonState((BYTE)active,remainingSeconds);
}
}
