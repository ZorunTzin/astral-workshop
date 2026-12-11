#pragma once
#include "engine.h"
#include <windows.h>
#include <filesystem>
#include <fstream>
#include <sstream>
#include <string>
namespace Paragon {
inline uint64_t Checksum(const std::string& text){uint64_t h=14695981039346656037ull;for(unsigned char c:text){h^=c;h*=1099511628211ull;}return h;}
inline std::string Encode(const State& s){std::ostringstream o;o<<"WPAR4 "<<s.xp;for(auto n:s.points)o<<' '<<n;auto body=o.str();return body+' '+std::to_string(Checksum(body))+"\n";}
inline bool Decode(const std::string& raw,State& out,bool* migrated=nullptr){
 auto text=raw;if(!text.empty()&&text.back()=='\n')text.pop_back();auto pos=text.rfind(' ');if(pos==std::string::npos)return false;
 std::istringstream hash(text.substr(pos+1));uint64_t expected=0;if(!(hash>>expected)||!hash.eof()||Checksum(text.substr(0,pos))!=expected)return false;
 std::istringstream in(text.substr(0,pos));std::string magic;State s;if(!(in>>magic>>s.xp))return false;
 if(magic=="WPAR1"||magic=="WPAR2"||magic=="WPAR3"){
  const uint64_t scale=magic=="WPAR3"?10:XpCostMultiplier;
  if(s.xp>Threshold(MaxLevel)/scale)return false;
  s.xp*=scale; // Preserve earned levels and fractional progress once.
 }
 if(magic=="WPAR1"){
  std::array<uint32_t,16> old{};for(auto& n:old)if(!(in>>n))return false;
  if(s.xp>Threshold(MaxLevel))return false;auto level=Level(s.xp);
  for(unsigned i=4;i<16;++i)if(old[i]>50)return false;
  for(unsigned c=0;c<4;++c){uint64_t spent=0;for(unsigned i=c*4;i<c*4+4;++i)spent+=old[i];unsigned budget=(std::min(level,800u)+3-c)/4+(c==0&&level>800?level-800:0);if(spent>budget)return false;}
  // New category budgets require a full refund, retaining every earned XP.
 }else if((magic=="WPAR2"||magic=="WPAR3"||magic=="WPAR4")){for(auto& n:s.points)if(!(in>>n))return false;}else return false;
 if(!in.eof()||!Valid(s))return false;out=s;if(migrated)*migrated=magic!="WPAR4";return true;
}
inline bool Read(const std::filesystem::path& path,State& state,bool* migrated=nullptr){if(migrated)*migrated=false;if(!std::filesystem::exists(path)){state={};return true;}if(std::filesystem::file_size(path)>2048)return false;std::ifstream in(path,std::ios::binary);if(!in)return false;std::string data((std::istreambuf_iterator<char>(in)),{});return Decode(data,state,migrated);}
inline bool Write(const std::filesystem::path& path,const State& state){if(!Valid(state))return false;std::filesystem::create_directories(path.parent_path());auto temp=path;temp+=L".tmp";auto bytes=Encode(state);HANDLE h=CreateFileW(temp.c_str(),GENERIC_WRITE,0,nullptr,CREATE_ALWAYS,FILE_ATTRIBUTE_NORMAL,nullptr);if(h==INVALID_HANDLE_VALUE)return false;DWORD written=0;bool ok=WriteFile(h,bytes.data(),DWORD(bytes.size()),&written,nullptr)&&written==bytes.size()&&FlushFileBuffers(h);CloseHandle(h);if(!ok)return false;if(std::filesystem::exists(path)){auto backup=path;backup+=L".bak";return ReplaceFileW(path.c_str(),temp.c_str(),backup.c_str(),REPLACEFILE_IGNORE_MERGE_ERRORS,nullptr,nullptr)!=0;}return MoveFileExW(temp.c_str(),path.c_str(),MOVEFILE_WRITE_THROUGH)!=0;}
}
