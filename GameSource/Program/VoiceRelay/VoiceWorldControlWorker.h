#pragma once
#include "VoiceWorldControlTransport.h"
#include "VoiceServiceKey.h"
#include <atomic>
#include <condition_variable>
#include <deque>
#include <memory>
#include <mutex>
#include <string>
#include <thread>

// The game thread never writes to a named pipe. Login waits briefly for its
// own control result; logout only queues a signed revoke while holding the
// legacy user-manager lock. A disconnected control pipe clears relay state.
class VoiceWorldControlWorker {
    struct Request {
        VoiceControlWire140::Event world{};
        VoiceBindControl::Event bind{};
        bool paired=false;
        HANDLE done=nullptr;
        std::atomic<int> result{0};
        ~Request() { if(done) CloseHandle(done); }
    };
    std::mutex mutex_;
    std::condition_variable wake_;
    std::deque<std::shared_ptr<Request>> queue_;
    std::thread thread_;
    bool stopping_=false;
    bool started_=false;
    bool resetConnection_=false;
    std::wstring pipePath_;
    VoiceServiceKey::Key baseKey_{};
    VoiceWorldControlTransport transport_;
    bool Connect() {
        if(!WaitNamedPipeW(pipePath_.c_str(),500)) return false;
        HANDLE pipe=CreateFileW(pipePath_.c_str(),GENERIC_READ|GENERIC_WRITE,0,
            nullptr,OPEN_EXISTING,FILE_ATTRIBUTE_NORMAL,nullptr);
        if(pipe==INVALID_HANDLE_VALUE) return false;
        if(transport_.Connect(pipe,baseKey_)) return true;
        CloseHandle(pipe);
        return false;
    }
    void Run() {
        for(;;) {
            std::shared_ptr<Request> item;
            {
                std::unique_lock<std::mutex> lock(mutex_);
                wake_.wait(lock,[this]{ return stopping_ || resetConnection_ || !queue_.empty(); });
                if(stopping_) break;
                if(resetConnection_) {
                    resetConnection_=false;
                    lock.unlock();
                    transport_.Disconnect();
                    continue;
                }
                item=queue_.front();
                queue_.pop_front();
            }
            bool okay=ConnectIfNeeded() && transport_.SendWorld(item->world);
            if(okay && item->paired) okay=transport_.SendBind(item->bind);
            if(!okay) transport_.Disconnect();
            item->result.store(okay?1:-1);
            if(item->done) SetEvent(item->done);
        }
        transport_.Disconnect();
        SecureZeroMemory(baseKey_.data(),baseKey_.size());
    }
    bool ConnectIfNeeded() {
        return transport_.IsConnected() || Connect();
    }
    bool Queue(const std::shared_ptr<Request>& item) {
        std::lock_guard<std::mutex> lock(mutex_);
        if(!started_ || stopping_) return false;
        if(queue_.size()>=256) {
            for(auto& pending:queue_) {
                pending->result.store(-1);
                if(pending->done) SetEvent(pending->done);
            }
            queue_.clear();
            resetConnection_=true;
            wake_.notify_one();
            return false;
        }
        queue_.push_back(item);
        wake_.notify_one();
        return true;
    }
public:
    ~VoiceWorldControlWorker() { Stop(); }
    bool Start(const std::wstring& pipe,const wchar_t* protectedKeyFile) {
        if(started_ || pipe.compare(0,9,L"\\\\.\\pipe\\")!=0 ||
           pipe.size()>240 || !VoiceServiceKey::LoadFile(protectedKeyFile,baseKey_))
            return false;
        pipePath_=pipe;
        stopping_=false;
        started_=true;
        thread_=std::thread(&VoiceWorldControlWorker::Run,this);
        return true;
    }
    void Stop() {
        {
            std::lock_guard<std::mutex> lock(mutex_);
            stopping_=true;
            for(auto& item:queue_) {
                item->result.store(-1);
                if(item->done) SetEvent(item->done);
            }
            queue_.clear();
        }
        wake_.notify_all();
        if(thread_.joinable()) thread_.join();
        started_=false;
        SecureZeroMemory(baseKey_.data(),baseKey_.size());
    }
    bool SendPair(const VoiceControlWire140::Event& world,
                  const VoiceBindControl::Event& bind) {
        auto item=std::make_shared<Request>();
        item->world=world;
        item->bind=bind;
        item->paired=true;
        item->done=CreateEventW(nullptr,TRUE,FALSE,nullptr);
        if(!item->done || !Queue(item)) return false;
        return WaitForSingleObject(item->done,1500)==WAIT_OBJECT_0 &&
            item->result.load()==1;
    }
    bool Revoke(const VoiceSessionKey& key) {
        if(!key.character || !key.owner || !key.session || !key.revision) return false;
        auto item=std::make_shared<Request>();
        item->world.version=1;item->world.kind=2;
        item->world.character=key.character;item->world.owner=key.owner;
        item->world.session=key.session;item->world.revision=key.revision;
        return Queue(item);
    }
    bool Publish(const VoiceControlWire140::Event& state) {
        auto item=std::make_shared<Request>();
        item->world=state;
        return Queue(item);
    }
};
