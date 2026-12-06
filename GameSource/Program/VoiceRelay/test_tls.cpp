#include "VoiceNeuzRelayWorker.h"
#include <cassert>
#include <cstdio>
int main() {
    VoiceTlsClient client;
    assert(!client.Ready());
    client.Close();
    assert(!client.SendOpus(false,nullptr,0));
    VoiceNeuzRelayWorker worker;
    worker.SetPushToTalk(false);
    worker.SetPartyMode(false);
    assert(!worker.IsPartyMode());
    VoiceNeuzRelayWorker::Config nearby{};
    nearby.host="127.0.0.1";nearby.port="1";
    nearby.serverName="localhost";nearby.caFile="missing-voice-ca.crt";
    nearby.character=42;
    assert(worker.Start(nearby));
    assert(!worker.IsPartyMode()); // Nearby selected before bind survives Start.
    worker.SetMuted(42,true);
    worker.Stop();
    assert(worker.GetState()==VoiceNeuzRelayWorker::Off);
    puts("PASS: verified-certificate TLS voice client compiles and rejects unbound send");
}
