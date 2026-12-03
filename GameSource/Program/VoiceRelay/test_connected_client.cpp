#include "VoiceTlsClient.h"
#include "VoiceClientCodec.h"
#include <array>
#include <cstdio>
#include <cstring>
int main(int argc,char** argv) {
    if(argc!=7)return 2;
    HANDLE file=CreateFileA(argv[5],GENERIC_READ,FILE_SHARE_READ,nullptr,
                            OPEN_EXISTING,FILE_ATTRIBUTE_NORMAL,nullptr);
    if(file==INVALID_HANDLE_VALUE)return 3;
    std::array<unsigned char,16> token{};
    DWORD read=0;
    bool okay=ReadFile(file,token.data(),16,&read,nullptr)!=0 && read==16;
    CloseHandle(file);
    if(!okay)return 4;
    VoiceTlsClient client;
    const uint32_t character=static_cast<uint32_t>(atoi(argv[4]));
    if(!client.Connect(argv[1],argv[2],"localhost",argv[3],character,token)) {
        fprintf(stderr,"TLS/bind failed stage=%d\n",client.LastError());return 5;
    }
    SecureZeroMemory(token.data(),token.size());
    if(strcmp(argv[6],"send")==0) {
        VoiceClientCodec codec;
        if(!codec.Open())return 6;
        int16_t pcm[320]{};unsigned char packet[512]{};
        for(int i=0;i<320;i++)pcm[i]=static_cast<int16_t>(i-160);
        const int n=codec.Encode(pcm,packet);
        if(n<1 || !client.SendOpus(true,packet,static_cast<uint16_t>(n)))return 7;
        puts("PASS: TLS sender bound and sent Opus");return 0;
    }
    const uint64_t deadline=GetTickCount64()+8000;
    while(GetTickCount64()<deadline) {
        uint32_t speaker=0,sequence=0;uint16_t size=0;
        std::array<unsigned char,512> packet{};
        const int result=client.PollOpus(speaker,sequence,packet,size);
        if(result<0)return 8;
        if(result>0) {
            VoiceClientCodec codec;
            if(!codec.Open())return 9;
            int16_t pcm[320]{};
            if(speaker!=42 || !codec.Decode(packet.data(),size,pcm))return 10;
            puts("PASS: TLS receiver bound and decoded relayed Opus");return 0;
        }
        Sleep(2);
    }
    return 11;
}
