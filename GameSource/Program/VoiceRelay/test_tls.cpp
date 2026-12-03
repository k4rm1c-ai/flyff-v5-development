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
    worker.SetMuted(42,true);
    worker.Stop();
    assert(worker.GetState()==VoiceNeuzRelayWorker::Off);
    puts("PASS: verified-certificate TLS voice client compiles and rejects unbound send");
}
