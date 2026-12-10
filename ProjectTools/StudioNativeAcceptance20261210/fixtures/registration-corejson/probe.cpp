#include <cstdio>
#include <cstdlib>
#include <fstream>
#include "CoreJsonBridge.h"
int main(int argc,char** argv){
 if(argc!=2)return 3;const unsigned cp=(unsigned)std::strtoul(argv[1],nullptr,10);
 if(cp!=949&&cp!=1252)return 3;
 for(int english=0;english<2;++english){
 char err[512]={};CoreJsonSession* s=nullptr;
 int rc=CoreJsonOpen("Masquerade.prj",1,cp,english,&s,err,sizeof(err));
 if(rc!=1){printf("FAIL cp=%u english=%d code=%d error=%s\n",cp,english,rc,err);CoreJsonClose(s);return 1;}
 printf("PASS cp=%u english=%d",cp,english);
 for(unsigned i=0;i<4;++i){size_t n=0;if(!CoreJsonRows(s,i,&n)||!n){CoreJsonClose(s);return 2;}printf(" %zu",n);}
 puts("");CoreJsonClose(s);
 }
 return 0;
}
