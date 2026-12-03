#include "VoiceBindControl.h"
#include "VoiceRelaySession.h"
#include <cassert>
#include <cstdio>

int main() {
    VoiceBindRegistry registry;
    VoiceSessionKey original{42,7,142,2}, changed{42,7,143,2};
    VoiceBindToken token{};
    assert(registry.Issue(original,100,token));
    auto forged=token.bytes;forged[0]^=1;
    assert(!registry.Consume(42,forged,original,101));
    assert(!registry.Consume(42,token.bytes,original,101));
    assert(registry.Issue(original,102,token));
    assert(!registry.Consume(42,token.bytes,changed,103));
    assert(registry.Issue(original,104,token));
    assert(registry.Consume(42,token.bytes,original,105));
    assert(!registry.Consume(42,token.bytes,original,106));
    assert(registry.Issue(original,200,token));
    assert(!registry.Consume(42,token.bytes,original,30201));
    assert(registry.Issue(changed,400,token));
    registry.RevokeIfMatches(original);
    assert(registry.PendingCount()==1); // stale logout cannot revoke new session
    registry.RevokeIfMatches(changed);
    assert(registry.PendingCount()==0);
    VoiceBindControl::Event event{};
    event.version=2;event.kind=1;event.character=42;event.owner=7;
    event.session=142;event.revision=2;event.sequence=1;event.expiresMs=31000;
    for(unsigned i=0;i<16;i++) event.token[i]=static_cast<unsigned char>(i+1);
    VoiceBindControl::SignedEvent signedEvent{};
    std::array<unsigned char,32> relayKey{};
    relayKey[0]=0x5a;
    VoiceRelaySession relay(relayKey);
    std::array<unsigned char,16> nonce{};
    assert(relay.Connect(nonce));
    std::array<unsigned char,32> epochKey{};
    assert(VoiceRelaySession::DeriveEpochKey(relayKey,nonce,epochKey));
    VoiceControlWire140::Event state{};
    state.version=1;state.kind=1;state.character=42;state.owner=7;
    state.world=1;state.party=9;state.revision=2;state.sequence=1;state.session=142;
    VoiceControlWire140::SignedEvent signedState{};
    assert(VoiceControlWire140::Seal(epochKey.data(),state,signedState));
    assert(relay.ApplyWorld(signedState));
    event.kind=1;event.sequence=1;
    assert(VoiceBindControl::Seal(epochKey.data(),event,signedEvent));
    assert(relay.ApplyBind(signedEvent,1000));
    assert(relay.PendingBinds()==1);
    std::array<unsigned char,16> relayToken{};
    for(unsigned i=0;i<16;i++) relayToken[i]=static_cast<unsigned char>(i+1);
    assert(!relay.ConsumeBind(42,relayToken,changed,1001));
    assert(relay.ConsumeBind(42,relayToken,1001));
    assert(!relay.ConsumeBind(42,relayToken,original,1002));
    assert(relay.ApplyBind(signedEvent,1003)==false);
    state.kind=2;state.sequence=2;
    assert(VoiceControlWire140::Seal(epochKey.data(),state,signedState));
    assert(relay.ApplyWorld(signedState));
    assert(!relay.ConsumeBind(42,relayToken,original,1004));
    // A previous epoch's valid event cannot initialize the next connection.
    const auto oldState=signedState;
    const auto oldBind=signedEvent;
    std::array<unsigned char,16> nextNonce{};
    assert(relay.Connect(nextNonce));
    assert(nextNonce!=nonce);
    assert(!relay.ApplyWorld(oldState));
    assert(!relay.ApplyBind(oldBind,1005));
    assert(relay.PendingBinds()==0);
    assert(VoiceRelaySession::DeriveEpochKey(relayKey,nextNonce,epochKey));
    state.kind=1;state.sequence=1;
    assert(VoiceControlWire140::Seal(epochKey.data(),state,signedState));
    assert(relay.ApplyWorld(signedState));
    event.kind=1;event.sequence=1;
    assert(VoiceBindControl::Seal(epochKey.data(),event,signedEvent));
    assert(relay.ApplyBind(signedEvent,1006));
    assert(registry.Issue(original,400,token));
    registry.Revoke(42);
    assert(!registry.Consume(42,token.bytes,original,401));
    assert(registry.PendingCount()==0);
    unsigned char signingKey[32]{};
    signingKey[0]=0x5a;
    assert(VoiceBindControl::Seal(signingKey,event,signedEvent));
    uint32_t sequence=0;
    assert(!VoiceBindControl::Apply(signingKey,signedEvent,changed,1000,sequence,registry));
    assert(VoiceBindControl::Apply(signingKey,signedEvent,original,1000,sequence,registry));
    assert(!VoiceBindControl::Apply(signingKey,signedEvent,original,1000,sequence,registry));
    assert(registry.PendingCount()==1);
    auto tampered=signedEvent;tampered.event.sequence=2;
    assert(!VoiceBindControl::Apply(signingKey,tampered,original,1000,sequence,registry));
    event.kind=2;event.sequence=2;
    assert(VoiceBindControl::Seal(signingKey,event,signedEvent));
    assert(VoiceBindControl::Apply(signingKey,signedEvent,original,1000,sequence,registry));
    assert(registry.PendingCount()==0);
    puts("PASS: random one-use voice token, session binding, replay, expiry, revoke");
}
