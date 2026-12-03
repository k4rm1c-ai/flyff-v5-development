#include "VoiceNeuzAudioSession.h"
#include <cassert>
#include <cstdio>
int main() {
    VoiceAudioDevice audio;
    audio.SetTransmit(false);
    audio.Stop();
    assert(!audio.Play(nullptr));
    VoiceNeuzAudioSession session;
    session.SetPushToTalk(false);
    assert(!session.Receive(1,nullptr,0));
    session.Stop();
    puts("PASS: guarded Win32 capture/playback component compiles and closes idle");
}
