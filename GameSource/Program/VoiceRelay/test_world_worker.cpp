#include "VoiceWorldControlWorker.h"
#include <cassert>
#include <cstdio>

int main() {
    VoiceWorldControlWorker worker;
    VoiceControlWire140::Event world{};
    VoiceBindControl::Event bind{};
    VoiceSessionKey key{1,1,1,1};
    assert(!worker.SendPair(world,bind));
    assert(!worker.Revoke(key));
    assert(!worker.Start(L"invalid-pipe",L"missing-key"));
    worker.Stop();
    std::puts("voice world worker fail-closed: PASS");
}
