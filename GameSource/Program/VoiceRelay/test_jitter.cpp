#include "VoiceJitterBuffer.h"
#include <cassert>
#include <cstdio>
int main() {
    VoiceJitterBuffer jitter;
    unsigned char frame[]={1,2,3};
    VoiceJitterBuffer::Output out{};
    assert(jitter.Push(42,1,frame,sizeof(frame),100));
    assert(jitter.Push(42,3,frame,sizeof(frame),101));
    assert(!jitter.Push(42,3,frame,sizeof(frame),102));
    assert(!jitter.Pop(139,out));
    assert(jitter.Pop(140,out) && out.sequence==1 && !out.concealed);
    assert(!jitter.Push(42,1,frame,sizeof(frame),141));
    assert(jitter.Pop(160,out) && out.sequence==2 && out.concealed);
    assert(jitter.Pop(180,out) && out.sequence==3 && !out.concealed);
    for(unsigned i=0;i<3;i++)assert(jitter.Pop(200+i*20,out) && out.concealed);
    assert(!jitter.Pop(260,out));
    assert(jitter.Push(42,8,frame,sizeof(frame),300));
    assert(jitter.Pop(340,out) && out.sequence==8);
    puts("PASS: 40 ms jitter, ordered frames, duplicate/late rejection, bounded loss concealment");
}
