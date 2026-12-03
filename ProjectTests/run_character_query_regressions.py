"""Exercise the actual character query builder and production journal codec."""
import importlib.util,json,pathlib,re,subprocess,sys
ROOT=pathlib.Path(__file__).resolve().parents[1]
spec=importlib.util.spec_from_file_location('native_helpers',ROOT/'Tests/run_native_regressions.py');h=importlib.util.module_from_spec(spec);spec.loader.exec_module(h)
def main():
 source=ROOT/'Source/Program/_Database';build=ROOT/'Build/CharacterQueryRegression';build.mkdir(parents=True,exist_ok=True)
 header=h.read(source/'DbManager.h');start=header.index('BOOL\tDBQryCharacter(');end=header.index(');',start)+2;declaration=header[start:end]
 declaration='\n'.join(l for l in declaration.splitlines() if not l.lstrip().startswith('#'))
 params=declaration[declaration.index('(')+1:declaration.rfind(')')].split(',')
 caps={'szJobSkill':1024,'szLicenseSkill':1024,'aJobLv':500,'szQuestCntArray':3072,'szCard':4096,'szIndex_Card':512,'szObjIndexCard':512,'szCube':4096,'szIndex_Cube':512,'szObjIndex_Cube':512,'szInventory':12000,'dzapIndex':512,'szadwEquipment':500,'szdwObjIndex':512,'szSlotApplet':3096,'szSlotItem':6192,'szSlotQueue':1024,'szBank':7500,'m_apIndex_Bank':512,'sadwObjIndex_Bank':512,'szSMTime':3072,'szSkillInfluence':3072,'m_aCompleteQuest':1024}
 args=[];arrays=[]
 for parameter in params:
  left=parameter.split('=')[0].strip();name=re.search(r'(\w+)\s*$',left)[1]
  if name=='qryCharacter':args.append('output')
  elif name=='queryCapacity':args.append('capacity')
  elif name=='Gu':args.append('(char*)"U1"')
  elif name in caps:
   size=caps[name];arrays.append(f'char {name}[{size}];memset({name},\'x\',sizeof({name})-2);{name}[sizeof({name})-2]=\'$\';{name}[sizeof({name})-1]=0;');args.append(name)
  elif 'char*' in left or 'char *' in left:args.append('(char*)""')
  elif name=='szAuthority':args.append("'F'")
  else:args.append('1')
 body=h.function(h.read(source/'DbManager.cpp'),'BOOL CDbManager::DBQryCharacter(')
 includes='\n'.join('#include "'+p.as_posix()+'"' for p in [source/'CharacterQueryText.h',source/'SaveJournal.h'])
 fixture=r'''#include <windows.h>
#include <cstdio>
#include <cstdlib>
#include <cstring>
typedef unsigned long u_long;
typedef __int64 EXPINTEGER;
#define __V050322_CACHEQUEST
#define __XACCFUEL0708
#define __SM_CODE_0729SAVE
#define __SSKILLINFLUENCE
#define __11_MONTH_JOB_PRO
#define __EXPEXPAND1104
'''+includes+'\nclass CDbManager {public:'+declaration+'};\n'+body+'\nBOOL maximum(CDbManager& manager,char* output,size_t capacity){\n'+'\n'.join(arrays)+'\nreturn manager.DBQryCharacter('+','.join(args)+');}\n'+r'''
int checks=0;void check(bool value,const char* label){++checks;if(!value){fprintf(stderr,"FAIL %s\n",label);exit(1);}}
int main(){CDbManager manager;char query[65536];
check(maximum(manager,query,sizeof(query)),"all source-sized serialized maxima fit new envelope");
const size_t length=strlen(query);check(length>40959&&length<65536,"fixture crosses old query capacity and retains full content");
struct Guarded {char before[16];char output[128];char after[16];} guardedBuffer;memset(&guardedBuffer,'g',sizeof(guardedBuffer));
check(!maximum(manager,guardedBuffer.output,sizeof(guardedBuffer.output))&&guardedBuffer.output[0]==0,"small output rejects complete query and clears partial SQL");
check(guardedBuffer.before[0]=='g'&&guardedBuffer.before[15]=='g'&&guardedBuffer.after[0]=='g'&&guardedBuffer.after[15]=='g',"query format/append preserve destination canaries");
PLAYER_SAVE_JOB job;job.playerId=1;job.serverId=1;job.statements.push_back(query);std::vector<BYTE> bytes;PLAYER_SAVE_JOB decoded;
check(SaveJournal::Encode(job,bytes)&&SaveJournal::Decode(bytes,decoded)&&decoded.statements==job.statements,"large actual query journal roundtrip");
job.statements[0].assign(SaveJournal::MAX_STATEMENT_BYTES+1,'x');check(!SaveJournal::Encode(job,bytes),"oversized statement remains rejected");
char text[6]="abc";check(!CharacterQueryText::Append(text,sizeof(text),"def")&&text[0]==0,"append overflow clears result");
char exact[7]="abc";check(CharacterQueryText::Append(exact,sizeof(exact),"def")&&!strcmp(exact,"abcdef"),"append exact capacity including terminator succeeds");
printf("%d actual character query assertions passed; maximum serialized fields produce %zu SQL bytes\n",checks,length);return 0;}
'''
 cpp=build/'character_query.cpp';cpp.write_text(fixture,encoding='latin1');cl,env=h.toolchain();exe=build/'character_query.exe'
 c=subprocess.run([str(cl),'/nologo','/std:c++17','/EHsc','/MT','/D_CRT_SECURE_NO_WARNINGS',str(cpp),'/Fe:'+str(exe),'/Fo'+str(build)+'\\'],env=env,cwd=build,capture_output=True,timeout=60)
 result={'compile_exit':c.returncode,'compile_output':(c.stdout+c.stderr).decode(errors='replace')}
 if c.returncode==0:
  t=subprocess.run([str(exe)],env=env,cwd=build,capture_output=True,timeout=30);result.update(test_exit=t.returncode,test_output=(t.stdout+t.stderr).decode(errors='replace'))
 (build/'results.json').write_text(json.dumps(result,indent=2));print(json.dumps(result,indent=2));return result.get('test_exit',c.returncode or 1)
if __name__=='__main__':sys.exit(main())
