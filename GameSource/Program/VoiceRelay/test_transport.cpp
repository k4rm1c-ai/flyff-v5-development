#include "VoiceControlPipeServer.h"
#include <cassert>
#include <cstdio>
#include <string>
#include <thread>

static bool Exact(HANDLE pipe,void* data,DWORD size,bool write) {
    auto p=static_cast<unsigned char*>(data);
    for(DWORD at=0;at<size;) {
        DWORD n=0;
        BOOL ok=write?WriteFile(pipe,p+at,size-at,&n,nullptr):
            ReadFile(pipe,p+at,size-at,&n,nullptr);
        if(!ok || !n) return false;
        at+=n;
    }
    return true;
}
int main() {
    const std::string path="\\\\.\\pipe\\FlyffVoiceEpochFixture-"+
        std::to_string(GetCurrentProcessId());
    std::array<unsigned char,32> base{};base[0]=0x55;
    auto server=[&](int round) {
        HANDLE pipe=CreateNamedPipeA(path.c_str(),PIPE_ACCESS_DUPLEX,
            PIPE_TYPE_BYTE|PIPE_READMODE_BYTE|PIPE_WAIT|PIPE_REJECT_REMOTE_CLIENTS,
            1,4096,4096,5000,nullptr);
        assert(pipe!=INVALID_HANDLE_VALUE);
        assert(ConnectNamedPipe(pipe,nullptr)||GetLastError()==ERROR_PIPE_CONNECTED);
        VoiceRelaySession relay(base);
        std::array<unsigned char,16> nonce{};
        assert(relay.Connect(nonce));
        VoiceWorldControlTransport::Challenge challenge{};
        assert(VoiceWorldControlTransport::MakeChallenge(base,nonce,challenge));
        if(round==1) challenge.proof[0]^=1;
        assert(Exact(pipe,&challenge,sizeof(challenge),true));
        if(round==0) {
            unsigned char kind=0;
            VoiceControlWire140::SignedEvent state{};
            assert(Exact(pipe,&kind,1,false) && kind==1);
            assert(Exact(pipe,&state,sizeof(state),false));
            assert(relay.ApplyWorld(state));
            VoiceBindControl::SignedEvent bind{};
            assert(Exact(pipe,&kind,1,false) && kind==2);
            assert(Exact(pipe,&bind,sizeof(bind),false));
            assert(relay.ApplyBind(bind,1000));
            assert(relay.PendingBinds()==1);
        }
        FlushFileBuffers(pipe);DisconnectNamedPipe(pipe);CloseHandle(pipe);
    };
    for(int round=0;round<2;round++) {
        std::thread worker(server,round);
        bool ready=false;
        for(int attempt=0;attempt<100 && !ready;attempt++) {
            ready=WaitNamedPipeA(path.c_str(),50)!=0;
            if(!ready) Sleep(10);
        }
        assert(ready);
        HANDLE client=CreateFileA(path.c_str(),GENERIC_READ|GENERIC_WRITE,
            0,nullptr,OPEN_EXISTING,0,nullptr);
        assert(client!=INVALID_HANDLE_VALUE);
        VoiceWorldControlTransport world;
        bool connected=world.Connect(client,base);
        assert(connected==(round==0));
        if(connected) {
            VoiceControlWire140::Event state{};
            state.version=1;state.kind=1;state.character=42;state.owner=7;
            state.world=1;state.party=9;state.revision=2;state.session=142;
            assert(world.SendWorld(state));
            VoiceBindControl::Event bind{};
            bind.version=2;bind.kind=1;bind.character=42;bind.owner=7;
            bind.revision=2;bind.session=142;bind.expiresMs=31000;
            for(unsigned i=0;i<16;i++)bind.token[i]=static_cast<unsigned char>(i+1);
            assert(world.SendBind(bind));
            world.Disconnect();
        } else CloseHandle(client);
        worker.join();
    }
    VoiceRelaySession serviceRelay(base);
    std::mutex serviceMutex;
    VoiceControlPipeServer service(serviceRelay,serviceMutex,base,path);
    assert(service.Start());
    service.Stop();
    puts("PASS: relay nonce proof, World state/token pipe delivery, bad proof rejected");
}
