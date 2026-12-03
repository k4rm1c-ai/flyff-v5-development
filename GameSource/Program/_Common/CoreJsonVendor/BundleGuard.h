
#pragma once
// Pure preflight: validate exactly the bytes subsequently parsed. All files and
// the expected manifest SHA-256 are supplied by the caller's trusted release
// configuration, not discovered from an untrusted bundle.
#include <windows.h>
#include <bcrypt.h>
#include <array>
#include <string>
#include <fstream>
#include <stdexcept>
#include <filesystem>
#include <limits>
#include <cstring>
#include <cmath>
#include <set>
#include <map>
#include <vector>
#include "nlohmann/json.hpp"
#include "BundleContract.h"
namespace FlyffBundle {
using Json=nlohmann::json;
inline void require(bool ok,const char* error){if(!ok)throw std::runtime_error(error);}
inline bool isDigest(const std::string& s){return s.size()==64&&s.find_first_not_of("0123456789abcdef")==std::string::npos;}
class Hash {
 BCRYPT_ALG_HANDLE algorithm_=nullptr;
 BCRYPT_HASH_HANDLE hash_=nullptr;
public:
 Hash(){
  require(BCryptOpenAlgorithmProvider(&algorithm_,BCRYPT_SHA256_ALGORITHM,nullptr,0)>=0,"SHA256 provider");
  if(BCryptCreateHash(algorithm_,&hash_,nullptr,0,nullptr,0,0)<0){BCryptCloseAlgorithmProvider(algorithm_,0);algorithm_=nullptr;throw std::runtime_error("SHA256 create");}
 }
 ~Hash(){if(hash_)BCryptDestroyHash(hash_);if(algorithm_)BCryptCloseAlgorithmProvider(algorithm_,0);}
 Hash(const Hash&)=delete;Hash& operator=(const Hash&)=delete;
 void add(const std::string& s){require(s.size()<=ULONG_MAX,"hash input size");require(BCryptHashData(hash_,reinterpret_cast<PUCHAR>(const_cast<char*>(s.data())),static_cast<ULONG>(s.size()),0)>=0,"SHA256 update");}
 std::string finish(){
  unsigned char bytes[32];require(BCryptFinishHash(hash_,bytes,32,0)>=0,"SHA256 finish");
  const char* hex="0123456789abcdef";std::string s;s.reserve(64);for(auto b:bytes){s+=hex[b>>4];s+=hex[b&15];}return s;
 }
};
inline std::string sha256(const std::string& bytes){Hash h;h.add(bytes);return h.finish();}
inline std::string boundedFile(const std::filesystem::path& path,size_t limit){
 std::ifstream f(path,std::ios::binary|std::ios::ate);require(bool(f),"bundle file open");
 const auto n=f.tellg();require(n>0&&static_cast<uint64_t>(n)<=limit,"bundle file size");
 std::string bytes(static_cast<size_t>(n),'\0');f.seekg(0);f.read(&bytes[0],static_cast<std::streamsize>(bytes.size()));
 require(bool(f)&&f.gcount()==static_cast<std::streamsize>(bytes.size()),"bundle file read");
 require(f.peek()==std::char_traits<char>::eof(),"bundle file length changed");
 return bytes;
}
inline Json parse(const std::string& bytes){
 std::map<int,std::set<std::string>> keys;
 auto callback=[&](int depth,Json::parse_event_t event,Json& value){
  require(depth<=16,"JSON nesting exceeds limit");
  if(event==Json::parse_event_t::object_start)keys[depth].clear();
  if(event==Json::parse_event_t::key)require(keys[depth-1].insert(value.get<std::string>()).second,"duplicate JSON object key");
  if(event==Json::parse_event_t::object_end)keys.erase(depth);
  return true;
 };
 return Json::parse(bytes,callback,true,false);
}
inline void keys(const Json& obj,std::initializer_list<const char*> expected){
 require(obj.is_object()&&obj.size()==expected.size(),"unexpected object shape");
 for(auto k:expected)require(obj.contains(k),"required key missing");
}
inline std::string str(const Json& v){
 require(v.is_string(),"expected JSON string");return v.get<std::string>();
}
inline uint64_t nonnegative(const Json& v){
 if(v.is_number_unsigned())return v.get<uint64_t>();
 require(v.is_number_integer(),"expected nonnegative integer");const auto x=v.get<int64_t>();require(x>=0,"negative integer");return static_cast<uint64_t>(x);
}
inline void appendCanonical(const Json& v,std::string& out){
 if(v.is_null())out+="n;";
 else if(v.is_boolean())out+=(v.get<bool>()?"b1;":"b0;");
 else if(v.is_number_unsigned())out+="i"+std::to_string(v.get<uint64_t>())+";";
 else if(v.is_number_integer())out+="i"+std::to_string(v.get<int64_t>())+";";
 else if(v.is_number_float()){
  const double d=v.get<double>();require(std::isfinite(d),"nonfinite number");
  uint64_t bits;static_assert(sizeof(bits)==sizeof(d),"double representation");std::memcpy(&bits,&d,8);
  out+='f';for(unsigned i=0;i<8;++i)out+=static_cast<char>((bits>>(8*i))&255u);
 }else if(v.is_string()){
  const auto& s=v.get_ref<const std::string&>();out+="s"+std::to_string(s.size())+":"+s;
 }else if(v.is_array()){
  out+="a"+std::to_string(v.size())+":";for(const auto& x:v)appendCanonical(x,out);
 }else if(v.is_object()){
  out+="o"+std::to_string(v.size())+":";for(auto it=v.cbegin();it!=v.cend();++it){appendCanonical(Json(it.key()),out);appendCanonical(it.value(),out);}
 }else throw std::runtime_error("unsupported canonical value");
}
inline void verifyImmutable(Json& rows,const FlyffResourceContract::Table& contract){
 require(rows.is_array()&&rows.size()==contract.rows,"baseline row count");
 // Mask only cells that were editable integers in the frozen authoring source.
 // Retain actual values so the verified parsed document is used for assignment.
 struct Saved{Json* field;Json value;};std::vector<Saved> saved;
 for(size_t i=0;i<rows.size();++i){
  auto& props=rows.at(i).at("properties");
  require(props.is_object()&&props.size()==contract.numeric_fields,"property count");
  for(size_t bit=0;bit<contract.edit_count;++bit)if(contract.masks[i]&(1u<<bit)){
   auto& v=props.at(contract.edits[bit].property);const auto x=nonnegative(v);
   require(x<=0x7fffffffu&&(!contract.edits[bit].positive||x>0),"editable value outside supported range");
   saved.push_back({&v,v});v=0;
  }
 }
 std::string canonical;canonical.reserve(12*1024*1024);appendCanonical(rows,canonical);
 require(sha256(canonical)==contract.immutable_sha,"immutable compatibility contract mismatch");
 for(auto& x:saved)*x.field=std::move(x.value);
}
struct Bundle {
 std::string manifest_sha;
 std::array<Json,4> tables;
 size_t bytes=0;
};
inline Bundle stage(const std::filesystem::path& folder,const std::string& expectedManifest){
 require(isDigest(expectedManifest),"trusted manifest SHA256 required");
 const auto manifestBytes=boundedFile(folder/"manifest.json",256*1024);
 require(sha256(manifestBytes)==expectedManifest,"manifest SHA256 mismatch");
 const auto manifest=parse(manifestBytes);
 keys(manifest,{"runtime_schema_version","scope","macro_snapshot_sha256","schema_sha256","tables"});
 require(nonnegative(manifest.at("runtime_schema_version"))==1,"manifest schema version");
 require(str(manifest.at("schema_sha256"))==FlyffResourceContract::SchemaSha,"schema provenance mismatch");
 require(str(manifest.at("macro_snapshot_sha256"))==FlyffResourceContract::MacroSha,"macro provenance mismatch");
 require(manifest.at("scope").is_string(),"manifest scope");
 const auto& tables=manifest.at("tables");require(tables.is_object()&&tables.size()==4,"manifest table count");
 Bundle result;result.manifest_sha=expectedManifest;
 for(size_t i=0;i<4;++i){
  const auto& contract=FlyffResourceContract::Tables[i];
  const auto& meta=tables.at(contract.name);
  keys(meta,{"file","records","numeric_fields","bytes","sha256","schema_summary"});
  require(str(meta.at("file"))==contract.file,"noncanonical table filename");
  require(nonnegative(meta.at("records"))==contract.rows&&nonnegative(meta.at("numeric_fields"))==contract.numeric_fields,"manifest counts");
  require(meta.at("schema_summary").is_object(),"manifest schema summary");
  const auto expected=nonnegative(meta.at("bytes"));require(expected>0&&expected<=24*1024*1024,"manifest table size");
  const auto digest=str(meta.at("sha256"));require(isDigest(digest),"table digest format");
  auto bytes=boundedFile(folder/contract.file,24*1024*1024);
  require(bytes.size()==expected,"table size mismatch");
  require(sha256(bytes)==digest,"table SHA256 mismatch");
  result.bytes+=bytes.size();require(result.bytes<=32*1024*1024,"bundle total size");
  auto doc=parse(bytes);
  keys(doc,{"runtime_schema_version","table","source_sha256","authoring_sha256","rows"});
  require(nonnegative(doc.at("runtime_schema_version"))==1,"runtime schema version");
  require(str(doc.at("table"))==contract.name,"table identity");
  require(str(doc.at("source_sha256"))==contract.source_sha,"source provenance mismatch");
  require(isDigest(str(doc.at("authoring_sha256"))),"authoring digest format");
  verifyImmutable(doc.at("rows"),contract);
  result.tables[i]=std::move(doc);
 }
 // This cross-table contract is also checked explicitly, rather than inferred
 // from the frozen property digest.
 std::set<uint64_t> skills;for(const auto& row:result.tables[2].at("rows"))require(skills.insert(nonnegative(row.at("properties").at("dwID"))).second,"duplicate skill identity");
 for(const auto& row:result.tables[3].at("rows")){
  const auto& p=row.at("properties");require(skills.count(nonnegative(p.at("dwName")))==1&&nonnegative(p.at("dwSkillLvl"))>0,"skill level reference");
 }
 return result;
}
} // namespace FlyffBundle
