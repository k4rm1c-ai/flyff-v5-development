#ifndef FV5_TRADE_SAVE_PAIR_JOURNAL_V1_H
#define FV5_TRADE_SAVE_PAIR_JOURNAL_V1_H
#include "SavePair179Fvs2File.h"
#include "SaveDeliveryV1.h"

// Candidate paired journal. Until the matched World/DB paired admission and
// worker are activated, the single-owner startup scanner refuses .tradepair.
// Use the same directory, UUID semantics, FVS2 payload codec and write-through
// publication. No individual owner record is published for this operation.
namespace TradeSavePairJournalV1 {
static const size_t MaxBytes=2*UnifiedJournal176::MAX_BYTES+128;
struct Pair {
    BYTE id[16]={0};
    PLAYER_SAVE_JOB low,high;
    std::string path;
    // Transient authenticated live delivery descriptors; never encoded into a
    // recovered journal. Cold replay carries no old notification authority.
    SaveDeliveryV1::Request lowRequest{},highRequest{};
    bool live=false;
};
inline bool Encode(const Pair& pair,std::vector<uint8_t>& bytes) {
    const PLAYER_SAVE_JOB* low=NULL;const PLAYER_SAVE_JOB* high=NULL;
    if(!SavePair179::EncodeTradePair(pair.id,pair.low,pair.high,low,high,bytes))return false;
    unsigned char digest[32];
    if(!SavePair179::HashBytes(bytes,digest))return false;
    bytes.insert(bytes.end(),digest,digest+32);
    return bytes.size()<=MaxBytes;
}
inline bool DecodeOrdinary(const std::vector<uint8_t>& bytes,PLAYER_SAVE_JOB& out) {
    UnifiedJournal176::Record record;
    if(!UnifiedJournal176::Decode(bytes,record) || record.kind!=UnifiedJournal176::EXP_ORDINARY)return false;
    PLAYER_SAVE_JOB job;
    job.playerId=record.player;job.serverId=record.server;job.hasSaveFence=TRUE;
    job.expectedRevision=record.revision;job.expBefore=record.expBefore;job.expAfter=record.expAfter;
    job.sessionId=record.session;job.fvs2Kind=record.kind;
    memcpy(job.saveId,record.saveId,16);
    job.statements=record.statements;job.expLog=record.log;
    std::vector<uint8_t> canonical;
    if(!SavePair179::EncodeJob(job,canonical) || canonical!=bytes)return false;
    out=job;return true;
}
inline bool Decode(const std::vector<uint8_t>& bytes,Pair& out) {
    const char tag[]="FV5-TRADE-PAIR-V1";
    const size_t prefix=sizeof(tag)-1;
    if(bytes.size()<prefix+16+8+32 || bytes.size()>MaxBytes ||
       memcmp(bytes.data(),tag,prefix))return false;
    const size_t payload=bytes.size()-32;
    const std::vector<uint8_t> framed(bytes.begin(),bytes.begin()+payload);
    unsigned char digest[32];
    if(!SavePair179::HashBytes(framed,digest) || memcmp(digest,bytes.data()+payload,32))return false;
    Pair pair;
    size_t pos=prefix;memcpy(pair.id,bytes.data()+pos,16);pos+=16;
    uint32_t a=0,b=0;
    if(!UnifiedJournal176::Get32(bytes,pos,a) || !a || a>UnifiedJournal176::MAX_BYTES ||
       pos>payload || a>payload-pos)return false;
    const std::vector<uint8_t> first(bytes.begin()+pos,bytes.begin()+pos+a);pos+=a;
    if(!UnifiedJournal176::Get32(bytes,pos,b) || !b || b>UnifiedJournal176::MAX_BYTES ||
       pos>payload || b!=payload-pos)return false;
    const std::vector<uint8_t> second(bytes.begin()+pos,bytes.begin()+pos+b);
    if(!DecodeOrdinary(first,pair.low) || !DecodeOrdinary(second,pair.high) ||
       pair.low.playerId>=pair.high.playerId)return false;
    std::vector<uint8_t> canonical;
    if(!Encode(pair,canonical) || canonical!=bytes)return false;
    out=pair;return true;
}
inline bool PathFor(const BYTE id[16],ULONGLONG order,std::string& path) {
    if(!order || !UnifiedJournal176::Has(id,16))return false;
    char hex[33],name[120];
    for(unsigned i=0;i<16;++i)sprintf_s(hex+2*i,sizeof(hex)-2*i,"%02x",id[i]);
    if(sprintf_s(name,sizeof(name),"PendingSavesV2\\%016I64x-%s.tradepair",(unsigned long long)order,hex)<0)return false;
    path=name;return true;
}
inline bool Read(const std::string& path,std::vector<uint8_t>& out) {
    HANDLE h=CreateFileA(path.c_str(),GENERIC_READ,FILE_SHARE_READ,NULL,OPEN_EXISTING,
                         FILE_FLAG_OPEN_REPARSE_POINT,NULL);
    if(h==INVALID_HANDLE_VALUE)return false;
    BY_HANDLE_FILE_INFORMATION info={};LARGE_INTEGER size={};
    bool ok=GetFileInformationByHandle(h,&info)!=0 &&
        !(info.dwFileAttributes&(FILE_ATTRIBUTE_DIRECTORY|FILE_ATTRIBUTE_REPARSE_POINT)) &&
        GetFileSizeEx(h,&size)!=0 && size.QuadPart>0 && size.QuadPart<=(LONGLONG)MaxBytes;
    std::vector<uint8_t> bytes;
    if(ok){
        bytes.resize((size_t)size.QuadPart);DWORD got=0;
        ok=ReadFile(h,bytes.data(),(DWORD)bytes.size(),&got,NULL)!=0 && got==bytes.size();
    }
    CloseHandle(h);
    if(ok)out.swap(bytes);return ok;
}
inline bool Load(const std::string& path,DWORD server,Pair& out) {
    std::vector<uint8_t> bytes;Pair pair;
    if(!Read(path,bytes) || !Decode(bytes,pair) || pair.low.serverId!=server)return false;
    const std::string prefix="PendingSavesV2\\";
    if(path.compare(0,prefix.size(),prefix)!=0)return false;
    char* end=NULL;
    const ULONGLONG order=_strtoui64(path.c_str()+prefix.size(),&end,16);
    std::string expected;
    if(!order || !end || *end!='-' || !PathFor(pair.id,order,expected) || path!=expected)return false;
    pair.path=path;out=pair;return true;
}
// Candidate admission intentionally accepts at most one pair in an otherwise
// empty pending queue. This prevents split owner replay before full worker
// integration. Caller serializes publication with the existing journal lock.
// Detect a pair before the single-owner scanner. Errors are not absence.
inline bool Pending(bool& present) {
    present=false;
    if(!SavePair179File::Directory())return false;
    WIN32_FIND_DATAA data;
    HANDLE scan=FindFirstFileA("PendingSavesV2\\*.tradepair",&data);
    if(scan==INVALID_HANDLE_VALUE)return GetLastError()==ERROR_FILE_NOT_FOUND;
    FindClose(scan);present=true;return true;
}
inline bool Recover(DWORD server,std::vector<Pair>& out) {
    if(!SavePair179File::Directory())return false;
    WIN32_FIND_DATAA data;
    HANDLE scan=FindFirstFileA("PendingSavesV2\\*",&data);
    if(scan==INVALID_HANDLE_VALUE)return GetLastError()==ERROR_FILE_NOT_FOUND;
    std::vector<Pair> found;
    bool valid=true;
    do{
        const std::string name=data.cFileName;
        if(name=="." || name=="..")continue;
        if(data.dwFileAttributes&(FILE_ATTRIBUTE_DIRECTORY|FILE_ATTRIBUTE_REPARSE_POINT)){valid=false;break;}
        if(name.size()>=10 && _stricmp(name.c_str()+name.size()-10,".tradepair")==0){
            Pair pair;
            if(!found.empty() || !Load("PendingSavesV2\\"+name,server,pair)){valid=false;break;}
            found.push_back(pair);
        }else if((name.size()>=5 && name.substr(name.size()-5)==".fvs2") ||
                 (name.size()>=4 && name.substr(name.size()-4)==".tmp")){
            valid=false;break;
        }
    }while(FindNextFileA(scan,&data));
    const DWORD error=GetLastError();FindClose(scan);
    if(!valid || error!=ERROR_NO_MORE_FILES)return false;
    out.swap(found);return true;
}
inline bool Persist(Pair& pair) {
    std::vector<uint8_t> bytes;
    if(!Encode(pair,bytes) || !SavePair179File::Directory())return false;
    WIN32_FIND_DATAA legacy;
    HANDLE old=FindFirstFileA("PendingSaves\\*.save",&legacy);
    if(old!=INVALID_HANDLE_VALUE){FindClose(old);return false;}
    if(GetLastError()!=ERROR_FILE_NOT_FOUND && GetLastError()!=ERROR_PATH_NOT_FOUND)return false;
    std::vector<Pair> pending;
    if(!Recover(pair.low.serverId,pending))return false;
    if(!pending.empty()){
        std::vector<uint8_t> prior;
        if(!Encode(pending.front(),prior) || prior!=bytes)return false;
        pair.path=pending.front().path;return true;
    }
    FILETIME now;GetSystemTimeAsFileTime(&now);
    const ULONGLONG stamp=((ULONGLONG)now.dwHighDateTime<<32)|now.dwLowDateTime;
    if(SaveJournal::sequence==~0ULL)return false;
    SaveJournal::sequence=stamp>SaveJournal::sequence?stamp:SaveJournal::sequence+1;
    std::string path;
    if(!PathFor(pair.id,SaveJournal::sequence,path) || GetFileAttributesA(path.c_str())!=INVALID_FILE_ATTRIBUTES)return false;
    const std::string tmp=path+".tmp";
    HANDLE file=CreateFileA(tmp.c_str(),GENERIC_WRITE,0,NULL,CREATE_NEW,
                            FILE_ATTRIBUTE_NORMAL|FILE_FLAG_WRITE_THROUGH,NULL);
    if(file==INVALID_HANDLE_VALUE)return false;
    DWORD written=0;
    const bool ok=WriteFile(file,bytes.data(),(DWORD)bytes.size(),&written,NULL)!=0 &&
                  written==bytes.size() && FlushFileBuffers(file)!=0;
    CloseHandle(file);
    if(!ok){DeleteFileA(tmp.c_str());return false;}
    if(!MoveFileExA(tmp.c_str(),path.c_str(),MOVEFILE_WRITE_THROUGH)){
        // Do not discard the completed temporary bytes on ambiguous publication.
        return false;
    }
    pair.path=path;return true;
}
inline bool Retire(const Pair& pair,bool committed) {
    Pair loaded;
    std::vector<uint8_t> expected,actual;
    if(!Load(pair.path,pair.low.serverId,loaded) || !Encode(pair,expected) ||
       !Encode(loaded,actual) || expected!=actual)return false;
    const std::string done=pair.path+(committed?".done":".rejected");
    if(!MoveFileExA(pair.path.c_str(),done.c_str(),MOVEFILE_WRITE_THROUGH))return false;
    if(committed)DeleteFileA(done.c_str());return true;
}
inline bool Acknowledge(const Pair& pair){return Retire(pair,true);}
inline bool Matches(const PLAYER_SAVE_JOB& job,const SaveDeliveryV1::Request& request,const BYTE pairId[16]){
    const auto& i=request.identity;
    return !request.tagged&&!request.logout&&job.hasSaveFence&&
        job.fvs2Kind==UnifiedJournal176::EXP_ORDINARY&&!job.hasExpBoxTag&&
        i.binding.owner==job.playerId&&i.binding.session==job.sessionId&&
        i.binding.route.server==job.routeServer&&i.binding.route.cache==job.routeCache&&
        i.binding.route.user==job.routeUser&&i.revision==job.expectedRevision&&i.after==job.expAfter&&
        !memcmp(i.id.data(),job.saveId,16)&&!memcmp(request.pairId.data(),pairId,16);
}
}
#endif
