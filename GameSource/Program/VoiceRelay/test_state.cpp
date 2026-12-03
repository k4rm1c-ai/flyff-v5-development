#include "RelayState142.h"
#include <cassert>
#include <cstdio>
int main() {
    std::array<unsigned char,32> key{};key.fill(37);RelayState142 r(key);r.Connect();
    auto send=[&](uint32_t seq,uint32_t who,uint32_t party,int x,uint32_t kind=1,uint64_t session=0,uint32_t owner=7) {
        VoiceControlWire140::Event e{};e.version=1;e.kind=kind;e.character=who;e.owner=owner;
        e.world=3;e.party=party;e.revision=2;e.sequence=seq;e.session=session?session:100+who;e.xCentimeters=x;
        VoiceControlWire140::SignedEvent s{};assert(VoiceControlWire140::Seal(key.data(),e,s));return r.Apply(s);
    };
    assert(send(1,42,9,0));assert(send(2,43,9,100));
    assert(r.SessionMatches(42,7,142,2));
    assert(!r.SessionMatches(42,7,141,2));
    assert(!r.SessionMatches(42,8,142,2));
    VoiceControlWire140::Event forged{};forged.version=1;forged.kind=1;forged.character=43;
    forged.owner=7;forged.world=3;forged.party=8;forged.revision=2;forged.sequence=3;forged.session=143;
    VoiceControlWire140::SignedEvent bad{};assert(VoiceControlWire140::Seal(key.data(),forged,bad));
    bad.event.party=9;assert(!r.Apply(bad)); // signed payload cannot be changed
    std::vector<unsigned char> frame(40,0x44);RelayState142::Frame out;
    assert(r.Queue(42,43,true,100,frame));
    assert(send(3,43,8,100));assert(!r.Deliver(120,out)); // party changed while queued
    assert(send(4,43,9,100));assert(r.Queue(42,43,false,130,frame));
    assert(send(5,43,9,3000));assert(!r.Deliver(140,out)); // movement revokes nearby
    assert(send(6,43,9,100));assert(r.Queue(42,43,true,150,frame));
    assert(send(7,43,9,100,2));assert(!r.Deliver(160,out)); // logout
    assert(!r.SessionMatches(43,7,143,2));
    assert(send(8,43,9,100,1,243));
    assert(!r.SessionMatches(43,7,143,2) && r.SessionMatches(43,7,243,2));
    assert(r.Queue(42,43,true,170,frame));
    assert(r.Deliver(180,out));assert(out.opus==frame);
    for(int i=0;i<20;i++)assert(r.Queue(42,43,true,200+i,frame));
    assert(r.Queued()==16 && r.Dropped()>=7);
    r.Disconnect();assert(!r.Deliver(230,out) && !r.Connected());
    r.Connect();assert(!r.Queue(42,43,true,240,frame)); // no stale route after reconnect
    assert(send(1,42,9,0));assert(send(2,43,9,100,1,343));
    assert(!r.SessionMatches(43,7,243,2) && r.SessionMatches(43,7,343,2));
    assert(r.Queue(42,43,true,250,frame));
    assert(r.Deliver(260,out));
    assert(r.Queue(42,43,true,265,frame));
    assert(send(3,43,8,100,1,343));assert(send(4,43,9,100,1,343));
    assert(!r.Deliver(270,out)); // changed-back route cannot revive queued audio
    assert(r.Queue(42,43,true,300,frame));assert(!r.Deliver(501,out)); // expiry
    assert(!send(6,43,9,100));assert(!r.Connected()); // sequence gap forces resync
    r.Connect();
    assert(send(1,42,9,0));
    assert(send(2,44,9,100,1,244,8));
    assert(r.Route(42,44,true)); // party voice can cross World owners
    assert(!r.Route(42,44,false)); // nearby cannot cross World owners with reused map IDs
    puts("PASS: signed state, queued route revocation, reconnect resync, bounded overflow");
}
