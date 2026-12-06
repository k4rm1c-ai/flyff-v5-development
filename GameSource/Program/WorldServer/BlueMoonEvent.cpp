#include "stdafx.h"
#include "BlueMoonEvent.h"
#include "MoonGameplayV1.h"
#include <atomic>
#include "User.h"

extern CUserMng g_UserMng;

namespace {
std::atomic<BlueMoonEvent::Kind> active(BlueMoonEvent::None),gameplay(BlueMoonEvent::None);
BlueMoonEvent::Kind manualKind=BlueMoonEvent::None;
DWORD manualUntil=0;
volatile LONG pendingCommand=0;
int suppressedDay=0, suppressedSlot=-1;
BlueMoonEvent::Kind suppressedKind=BlueMoonEvent::None;
std::atomic<unsigned> remainingSeconds(0);
float baseExp=1,baseItem=1,baseGold=1,appliedExp=1,appliedItem=1,appliedGold=1;
unsigned Mix(unsigned n) { n^=n>>16;n*=0x7feb352du;n^=n>>15;n*=0x846ca68bu;return n^(n>>16); }
int DayKey(const SYSTEMTIME& t) { return t.wYear*10000+t.wMonth*100+t.wDay; }
BlueMoonEvent::Kind Scheduled(const SYSTEMTIME& t,int& slot,unsigned& left) {
    slot=0;
    int minute=t.wHour*60+t.wMinute;
    unsigned day=(unsigned)DayKey(t);
    const MoonGameplayV1::Window w=MoonGameplayV1::Daily(day,slot);
    if(minute>=w.start&&minute<w.start+w.duration) {
        left=(w.start+w.duration-minute)*60-t.wSecond;
        return (BlueMoonEvent::Kind)w.kind;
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
        g_UserMng.AddWorldMsg(NULL,next==BlueMoonEvent::Blue?"Blue Moon begins! 2x EXP, drops, penya and natural respawn; monster HP and attack -25%.":"Super Moon begins! 3x EXP, drops, penya and natural respawn; monster HP and attack -50%.");
    }
    BroadcastRates();g_UserMng.AddBlueMoonState((BYTE)active.load(),remainingSeconds.load());
    // Publish the client phase before any monster HP rebases.
    gameplay.store(next,std::memory_order_release);
    WriteLog("MOON_PHASE_V2 kind=%d respawn=%d exp=%.3f item=%.3f gold=%.3f",(int)next,MoonGameplayV1::SpawnFactor(next),prj.m_fMonsterExpRate,prj.m_fItemDropRate,prj.m_fGoldDropRate);
}
}
namespace BlueMoonEvent {
Kind ActiveKind() { return active.load(); }
Kind GameplayKind() {return gameplay.load(std::memory_order_acquire);}
unsigned RemainingSeconds() { return active==None?0:remainingSeconds.load(); }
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
        const unsigned minutes=60u+Mix((unsigned)DayKey(now)^GetTickCount())%121u;
        manualUntil=GetTickCount()+minutes*60000u;
    } else if(command<0 && -command==active) {
        manualKind=None;manualUntil=0;
        if(scheduled!=None) { suppressedDay=DayKey(now);suppressedSlot=slot;suppressedKind=scheduled; }
        scheduled=None;
    }
    if(suppressedDay==DayKey(now)&&suppressedSlot==slot&&suppressedKind==scheduled) scheduled=None;
    bool manual=manualKind!=None&&(LONG)(manualUntil-GetTickCount())>0;
    if(!manual) { manualKind=None;manualUntil=0; }
    Kind next=manual?manualKind:scheduled;
    remainingSeconds=manual?(unsigned)((manualUntil-GetTickCount()+999u)/1000u):(next==None?0:left);
    Change(next);
    if(active==None) return;
    float factor=Factor(active.load());bool changed=false;
    if(prj.m_fMonsterExpRate!=appliedExp) { baseExp=prj.m_fMonsterExpRate;changed=true; }
    if(prj.m_fItemDropRate!=appliedItem) { baseItem=prj.m_fItemDropRate;changed=true; }
    if(prj.m_fGoldDropRate!=appliedGold) { baseGold=prj.m_fGoldDropRate;changed=true; }
    if(changed) {
        appliedExp=prj.m_fMonsterExpRate=baseExp*factor;
        appliedItem=prj.m_fItemDropRate=baseItem*factor;
        appliedGold=prj.m_fGoldDropRate=baseGold*factor;BroadcastRates();
    }
    if(remainingSeconds.load()%15==0) g_UserMng.AddBlueMoonState((BYTE)active.load(),remainingSeconds.load());
}
}
