#pragma once
#include "VoiceWorldControlTransport.h"
#include <aclapi.h>
#include <atomic>
#include <mutex>
#include <string>
#include <thread>
#include <vector>
#pragma comment(lib,"advapi32.lib")

// Relay control listener. It rejects remote pipe clients and grants local
// access only to the service account that also owns the DPAPI control key.
class VoiceControlPipeServer {
    VoiceRelaySession& relay_;
    std::mutex& relayMutex_;
    std::array<unsigned char,32> baseKey_;
    std::string name_;
    std::thread thread_;
    std::atomic<bool> running_{false};
    static bool Exact(HANDLE pipe,void* buffer,DWORD size,bool write) {
        auto p=static_cast<unsigned char*>(buffer);
        for(DWORD at=0;at<size;) {
            DWORD n=0;
            BOOL okay=write?WriteFile(pipe,p+at,size-at,&n,nullptr):
                ReadFile(pipe,p+at,size-at,&n,nullptr);
            if(!okay || !n) return false;
            at+=n;
        }
        return true;
    }
    HANDLE MakePipe() {
        HANDLE token=nullptr;
        if(!OpenProcessToken(GetCurrentProcess(),TOKEN_QUERY,&token)) return INVALID_HANDLE_VALUE;
        DWORD size=0;GetTokenInformation(token,TokenUser,nullptr,0,&size);
        std::vector<unsigned char> user(size);
        if(!size || !GetTokenInformation(token,TokenUser,user.data(),size,&size)) {
            CloseHandle(token);return INVALID_HANDLE_VALUE;
        }
        CloseHandle(token);
        EXPLICIT_ACCESSA access{};
        access.grfAccessPermissions=GENERIC_ALL;
        access.grfAccessMode=SET_ACCESS;
        access.grfInheritance=NO_INHERITANCE;
        access.Trustee.TrusteeForm=TRUSTEE_IS_SID;
        access.Trustee.TrusteeType=TRUSTEE_IS_USER;
        access.Trustee.ptstrName=reinterpret_cast<LPSTR>(
            reinterpret_cast<TOKEN_USER*>(user.data())->User.Sid);
        PACL acl=nullptr;
        if(SetEntriesInAclA(1,&access,nullptr,&acl)!=ERROR_SUCCESS) return INVALID_HANDLE_VALUE;
        SECURITY_DESCRIPTOR descriptor{};
        bool okay=InitializeSecurityDescriptor(&descriptor,SECURITY_DESCRIPTOR_REVISION)!=0 &&
            SetSecurityDescriptorDacl(&descriptor,TRUE,acl,FALSE)!=0;
        SECURITY_ATTRIBUTES attributes={sizeof(attributes),&descriptor,FALSE};
        HANDLE pipe=okay?CreateNamedPipeA(name_.c_str(),PIPE_ACCESS_DUPLEX,
            PIPE_TYPE_BYTE|PIPE_READMODE_BYTE|PIPE_WAIT|PIPE_REJECT_REMOTE_CLIENTS,
            1,4096,4096,5000,&attributes):INVALID_HANDLE_VALUE;
        LocalFree(acl);
        return pipe;
    }
    void Run() {
        while(running_) {
            HANDLE pipe=MakePipe();
            if(pipe==INVALID_HANDLE_VALUE) break;
            if(!(ConnectNamedPipe(pipe,nullptr)||GetLastError()==ERROR_PIPE_CONNECTED)) {
                CloseHandle(pipe);
                if(running_) Sleep(100);
                continue;
            }
            std::array<unsigned char,16> nonce{};
            bool connected=false;
            {
                std::lock_guard<std::mutex> guard(relayMutex_);
                connected=relay_.Connect(nonce);
            }
            VoiceWorldControlTransport::Challenge challenge{};
            connected=connected &&
                VoiceWorldControlTransport::MakeChallenge(baseKey_,nonce,challenge) &&
                Exact(pipe,&challenge,sizeof(challenge),true);
            while(running_ && connected) {
                unsigned char kind=0;
                if(!Exact(pipe,&kind,1,false)) break;
                if(kind==1) {
                    VoiceControlWire140::SignedEvent event{};
                    if(!Exact(pipe,&event,sizeof(event),false)) break;
                    std::lock_guard<std::mutex> guard(relayMutex_);
                    if(!relay_.ApplyWorld(event)) break;
                } else if(kind==2) {
                    VoiceBindControl::SignedEvent event{};
                    if(!Exact(pipe,&event,sizeof(event),false)) break;
                    std::lock_guard<std::mutex> guard(relayMutex_);
                    if(!relay_.ApplyBind(event,GetTickCount64())) break;
                } else break;
            }
            {
                std::lock_guard<std::mutex> guard(relayMutex_);
                relay_.Disconnect();
            }
            DisconnectNamedPipe(pipe);CloseHandle(pipe);
        }
    }
public:
    VoiceControlPipeServer(VoiceRelaySession& relay,std::mutex& mutex,
                           const std::array<unsigned char,32>& key,
                           const std::string& name)
        :relay_(relay),relayMutex_(mutex),baseKey_(key),name_(name) {}
    ~VoiceControlPipeServer() { Stop();SecureZeroMemory(baseKey_.data(),baseKey_.size()); }
    bool Start() {
        if(running_ || thread_.joinable() ||
           name_.compare(0,9,"\\\\.\\pipe\\")!=0 || name_.size()>180) return false;
        running_=true;
        thread_=std::thread(&VoiceControlPipeServer::Run,this);
        return true;
    }
    void Stop() {
        running_=false;
        if(thread_.joinable()) {
            CancelSynchronousIo(thread_.native_handle());
            thread_.join();
        }
    }
};
