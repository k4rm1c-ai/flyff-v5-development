#include "VoiceWorldControlWorker.h"
#include "VoiceServiceKey.h"
#include <bcrypt.h>
#include <cassert>
#include <cstdio>
#include <string>

static bool SaveToken(const char* path,const std::array<unsigned char,16>& token) {
    HANDLE file=CreateFileA(path,GENERIC_WRITE,0,nullptr,CREATE_ALWAYS,
                            FILE_ATTRIBUTE_TEMPORARY,nullptr);
    if(file==INVALID_HANDLE_VALUE)return false;
    DWORD n=0;
    bool okay=WriteFile(file,token.data(),16,&n,nullptr)!=0 && n==16;
    CloseHandle(file);return okay;
}
int main(int argc,char** argv) {
    if(argc!=5)return 2;
    wchar_t keyPath[MAX_PATH]{};
    if(!MultiByteToWideChar(CP_UTF8,MB_ERR_INVALID_CHARS,argv[1],-1,keyPath,MAX_PATH))return 3;
    wchar_t pipePath[MAX_PATH]{};
    if(!MultiByteToWideChar(CP_UTF8,MB_ERR_INVALID_CHARS,argv[2],-1,pipePath,MAX_PATH))return 3;
    VoiceWorldControlWorker world;
    if(!world.Start(pipePath,keyPath))return 4;
    VoiceBindRegistry tokens;
    for(int actor=0;actor<2;actor++) {
        uint32_t character=42+actor;
        VoiceSessionKey session{character,7,142+static_cast<uint64_t>(actor),2};
        VoiceBindToken token{};
        if(!tokens.Issue(session,GetTickCount64(),token))return 8;
        VoiceControlWire140::Event state{};
        state.version=1;state.kind=1;state.character=character;state.owner=7;
        state.world=3;state.party=9;state.revision=2;state.session=session.session;
        state.xCentimeters=actor?100:0;
        VoiceBindControl::Event bind{};
        bind.version=2;bind.kind=1;bind.character=character;bind.owner=7;
        bind.revision=2;bind.session=session.session;bind.expiresMs=token.expiresMs;
        memcpy(bind.token,token.bytes.data(),16);
        if(!world.SendPair(state,bind) ||
           !SaveToken(actor?argv[4]:argv[3],token.bytes))return 9;
    }
    puts("World test state and one-use tokens delivered; waiting for clients.");
    Sleep(20000);
    return 0;
}
