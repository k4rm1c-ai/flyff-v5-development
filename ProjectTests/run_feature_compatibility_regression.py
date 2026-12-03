"""Preprocess actual process feature gates; no server, SQL or database connection."""
import importlib.util,json,pathlib,subprocess,sys,argparse,re
ROOT=pathlib.Path(__file__).resolve().parents[1]
if not (ROOT/"Source/Program").is_dir(): ROOT=ROOT/"repair"
spec=importlib.util.spec_from_file_location('native_helpers',ROOT/'Tests/run_native_regressions.py');helpers=importlib.util.module_from_spec(spec);spec.loader.exec_module(helpers)
def main():
 parser=argparse.ArgumentParser();parser.add_argument('--database-source',type=pathlib.Path,default=ROOT/'Source/Program/DatabaseServer/DPDatabaseSrvr.cpp');parser.add_argument('--command-source',type=pathlib.Path,default=ROOT/'Source/Program/_Interface/FuncTextCmd.cpp');args=parser.parse_args()
 cl,env=helpers.toolchain();build=ROOT/'Build/FeatureCompatibilityRegression';build.mkdir(parents=True,exist_ok=True)
 source=ROOT/'Source/Program';results=[]
 cases=[('AccountServer','__ACCOUNT','compile.h'),('CacheServer','__CACHESERVER','Compile.h'),('Certifier','__CERTIFIER','compile.h'),('CoreServer','__CORESERVER','Compile.h'),('DatabaseServer','__DBSERVER','Compile.h'),('LoginServer','__LOGINSERVER','Compile.h'),('WorldServer','__WORLDSERVER','Compile.h'),('Neuz','__CLIENT','NeuzVersion.h'),('ResourceTool','__RESOURCE_TOOL',None)]
 for name,macro,header in cases:
  text='#define '+macro+'\n#define __NEWGUILD\n#define __H0621_GUILDRANK__\n'
  text+='\n'.join('#define '+flag for flag in ['__SCHOOL0701','__SCHOOL0719','__SCHOOL0722','__SCHOOL0802','__H0809_GUILDRANK__'])+'\n'
  if header:text+='#include "'+(source/name/header).as_posix()+'"\n'
  text+='#include "'+(source/'_Common/VersionCommon.h').as_posix()+'"\n'
  text+='''#if defined(__SCHOOL0701) || defined(__SCHOOL0719) || defined(__SCHOOL0722) || defined(__SCHOOL0802) || defined(__H0809_GUILDRANK__)
#error Unsupported database features enabled
#endif
#if !defined(__NEWGUILD) || !defined(__H0621_GUILDRANK__)
#error Ordinary guilds or supported read rankings were disabled
#endif
FEATURE_COMPATIBILITY_PASSED
'''
  fixture=build/(name+'.cpp');fixture.write_text(text)
  c=subprocess.run([str(cl),'/nologo','/EP',str(fixture)],env=env,cwd=build,capture_output=True,timeout=30)
  passed=c.returncode==0 and b'FEATURE_COMPATIBILITY_PASSED' in c.stdout
  results.append({'process':name,'passed':passed,'exit':c.returncode,'diagnostics':c.stderr.decode(errors='replace') if not passed else ''})
 def preprocess_dispatch(name,text):
  fixture=build/(name+'.cpp');fixture.write_text(text,encoding='latin1')
  c=subprocess.run([str(cl),'/nologo','/EP',str(fixture)],env=env,cwd=build,capture_output=True,timeout=30)
  return c.returncode,c.stdout.decode('latin1'),c.stderr.decode(errors='replace')
 def preamble(process,macro):
  return '#define '+macro+'\n#include "'+(source/process/'Compile.h').as_posix()+'"\n#include "'+(source/'_Common/VersionCommon.h').as_posix()+'"\n'
 constructor=helpers.function(helpers.read(args.database_source),'CDPDatabaseSrvr::CDPDatabaseSrvr()')
 status,output,diagnostics=preprocess_dispatch('DatabaseDispatch',preamble('DatabaseServer','__DBSERVER')+'#define ON_MSG(packet,handler) ACTIVE_MESSAGE_##packet\n'+constructor)
 dispatch=[{'check':'read ranking handler remains registered','passed':status==0 and bool(re.search(r'\bACTIVE_MESSAGE_PACKETTYPE_UPDATE_GUILD_RANKING\b',output))}, {'check':'unsupported ranking and school handlers are absent','passed':status==0 and not any(re.search(r'\bACTIVE_MESSAGE_'+token+r'\b',output) for token in ['PACKETTYPE_UPDATE_GUILD_RANKING_DB','PACKETTYPE_SCHOOL_REPORT','PACKETTYPE_LOG_SCHOOL'])}]
 commands=helpers.read(args.command_source);start=commands.index('\nBEGINE_TEXTCMDFUNC_MAP');end=commands.index('\nEND_TEXTCMDFUNC_MAP',start);table=commands[start:end]
 status,output,diagnostics=preprocess_dispatch('WorldTextDispatch',preamble('WorldServer','__WORLDSERVER')+'#define ON_TEXTCMDFUNC(a,b,c,d,e,f,g,h) ACTIVE_TEXT_##a\n'+table)
 unsupported=['sbready','sbstart','sbstart2','sbend','sbreport','ItemMode','ItemNotMode','AttackMode','AttackNotMode','CommunityMode','CommunityNotMode','ObserveMode','ObserveNotMode','EscapeReset','OpenBattleServer','CloseBattleServer','GuildRankingDBUpdate']
 dispatch.extend([{'check':'ordinary guild commands and ranking reads remain registered','passed':status==0 and all(re.search(r'\bACTIVE_TEXT_TextCmd_'+token+r'\b',output) for token in ['CreateGuild','GuildRanking'])}, {'check':'school-dependent command registrations match disabled definitions','passed':status==0 and not any(re.search(r'\bACTIVE_TEXT_TextCmd_'+token+r'\b',output) for token in unsupported)}])
 result={'passed':all(x['passed'] for x in results+dispatch),'checks':len(results)*2+len(dispatch),'dispatch_checks':dispatch,'process_gates':results,'sql_connections':0};(build/'results.json').write_text(json.dumps(result,indent=2));print(json.dumps(result,indent=2));return 0 if result['passed'] else 1
if __name__=='__main__':sys.exit(main())
