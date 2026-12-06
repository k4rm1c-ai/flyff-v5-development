#define WIN32_LEAN_AND_MEAN
#define NOMINMAX
#include "CoreJsonBridge.h"
#include "CoreJsonVendor/BundleGuard.h"
#include <cstdio>
#include <memory>
#include <type_traits>
#pragma comment(lib,"bcrypt.lib")
using FlyffBundle::Json;
using FlyffBundle::require;
namespace {
enum Kind { U32, S32, S16, S64, F32 };
struct Field { const char* name; Kind kind; };
struct HeaderPin {const char* name; const char* digest;};
static const Field Fields0[] = {
    {"dwID",U32},
    {"dwAI",U32},
    {"dwStr",U32},
    {"dwSta",U32},
    {"dwDex",U32},
    {"dwInt",U32},
    {"dwHR",U32},
    {"dwER",U32},
    {"dwRace",U32},
    {"dwBelligerence",U32},
    {"dwGender",U32},
    {"dwLevel",U32},
    {"dwFlightLevel",U32},
    {"dwSize",U32},
    {"dwClass",U32},
    {"bIfParts",S32},
    {"nChaotic",S32},
    {"dwUseable",U32},
    {"dwActionRadius",U32},
    {"dwAtkMin",U32},
    {"dwAtkMax",U32},
    {"dwAtk1",U32},
    {"dwAtk2",U32},
    {"dwAtk3",U32},
    {"dwAtk4",U32},
    {"dwVerticalRate",U32},
    {"dwDiagonalRate",U32},
    {"dwThrustRate",U32},
    {"dwChestRate",U32},
    {"dwHeadRate",U32},
    {"dwArmRate",U32},
    {"dwLegRate",U32},
    {"dwAttackSpeed",U32},
    {"dwReAttackDelay",U32},
    {"dwAddHp",U32},
    {"dwAddMp",U32},
    {"dwNaturalArmor",U32},
    {"nAbrasion",S32},
    {"nHardness",S32},
    {"dwAdjAtkDelay",U32},
    {"eElementType",S32},
    {"wElementAtk",S16},
    {"dwHideLevel",U32},
    {"fSpeed",F32},
    {"dwShelter",U32},
    {"dwFlying",U32},
    {"dwJumpIng",U32},
    {"dwAirJump",U32},
    {"bTaming",U32},
    {"dwResisMgic",U32},
    {"nResistElecricity",S32},
    {"nResistFire",S32},
    {"nResistWind",S32},
    {"nResistWater",S32},
    {"nResistEarth",S32},
    {"dwCash",U32},
    {"dwSourceMaterial",U32},
    {"dwMaterialAmount",U32},
    {"dwCohesion",U32},
    {"dwHoldingTime",U32},
    {"dwCorrectionValue",U32},
    {"nExpValue",S64},
    {"nFxpValue",S32},
    {"nBodyState",U32},
    {"dwAddAbility",U32},
    {"bKillable",U32},
    {"dwVirtItem[0]",U32},
    {"dwVirtItem[1]",U32},
    {"dwVirtItem[2]",U32},
    {"bVirtType[0]",U32},
    {"bVirtType[1]",U32},
    {"bVirtType[2]",U32},
    {"dwSndAtk1",U32},
    {"dwSndAtk2",U32},
    {"dwSndDie1",U32},
    {"dwSndDie2",U32},
    {"dwSndDmg1",U32},
    {"dwSndDmg2",U32},
    {"dwSndDmg3",U32},
    {"dwSndIdle1",U32},
    {"dwSndIdle2",U32},
};
static const Field Fields1[] = {
    {"dwID",U32},
    {"dwNum",U32},
    {"dwPackMax",U32},
    {"dwItemKind1",U32},
    {"dwItemKind2",U32},
    {"dwItemKind3",U32},
    {"dwItemJob",U32},
    {"bPermanence",S32},
    {"dwUseable",U32},
    {"dwItemSex",U32},
    {"dwWeight",U32},
    {"dwCost",U32},
    {"dwCash",U32},
    {"dwEndurance",U32},
    {"dwRepairNumber",U32},
    {"bRepairUnable",S32},
    {"bJammed",S32},
    {"nAbrasion",S32},
    {"nHardness",S32},
    {"dwHanded",U32},
    {"dwHeelH",U32},
    {"dwParts",U32},
    {"dwPartsub",U32},
    {"bPartsFile",U32},
    {"dwExclusive",U32},
    {"dwBasePartsIgnore",U32},
    {"dwItemLV",U32},
    {"dwAddLV",U32},
    {"dwItemRare",U32},
    {"dwShopAble",U32},
    {"nLog",S32},
    {"bCharged",S32},
    {"dwSpeedPenalty",U32},
    {"dwLinkKindBullet",U32},
    {"dwLinkKind",U32},
    {"dwAbilityMin",U32},
    {"dwAbilityMax",U32},
    {"dwSetItem",U32},
    {"eItemType",S32},
    {"wItemEatk",S16},
    {"dwParry",U32},
    {"dwAtkRating",U32},
    {"dwblockRating",U32},
    {"nAddSkillMin",S32},
    {"nAddSkillMax",S32},
    {"dwAtkStyle",U32},
    {"dwAtkType",U32},
    {"dwWeaponType",U32},
    {"dwItemAtkOrder1",U32},
    {"dwItemAtkOrder2",U32},
    {"dwItemAtkOrder3",U32},
    {"dwItemAtkOrder4",U32},
    {"dwItemMotion1",U32},
    {"dwItemMotion2",U32},
    {"dwItemMotion3",U32},
    {"dwItemMotion4",U32},
    {"tmContinuousPain",U32},
    {"nShellQuantity",S32},
    {"dwRecoil",U32},
    {"dwCaliber",U32},
    {"dwBarrageRate",U32},
    {"dwLoadingTime",U32},
    {"nAdjHitRate",S32},
    {"nAdjSpellRate",S32},
    {"fAttackSpeed",F32},
    {"dwDmgShift",U32},
    {"dwAttackRange",U32},
    {"nProbability",S32},
    {"dwDestParam[0]",U32},
    {"dwDestParam[1]",U32},
    {"nAdjParamVal[0]",S32},
    {"nAdjParamVal[1]",S32},
    {"dwChgParamVal[0]",U32},
    {"dwChgParamVal[1]",U32},
    {"nDestData1[0]",S32},
    {"nDestData1[1]",S32},
    {"nDestData1[2]",S32},
    {"dwActiveSkill",U32},
    {"dwActiveSkillLv",U32},
    {"dwActiveSkillRate",U32},
    {"dwReqJob",U32},
    {"dwReqStr",U32},
    {"dwReqSta",U32},
    {"dwReqDex",U32},
    {"dwReqInt",U32},
    {"dwReqMp",U32},
    {"dwReqFp",U32},
    {"dwReqJobLV",U32},
    {"dwReqDisLV",U32},
    {"dwReSkill1",U32},
    {"dwReSkillLevel1",U32},
    {"dwReSkill2",U32},
    {"dwReSkillLevel2",U32},
    {"dwBaseSkill",U32},
    {"dwSkillReadyType",U32},
    {"dwSkillReady",U32},
    {"_dwSkillRange",U32},
    {"dwSfxElemental",U32},
    {"dwSfxObj",U32},
    {"dwSfxObj2",U32},
    {"dwSfxObj3",U32},
    {"dwSfxObj4",U32},
    {"dwSfxObj5",U32},
    {"dwUseMotion",U32},
    {"dwCircleTime",U32},
    {"dwSkillTime",U32},
    {"dwExeChance",U32},
    {"dwExeTarget",U32},
    {"dwUseChance",U32},
    {"dwSpellRegion",U32},
    {"dwSpellType",U32},
    {"dwReferStat1",U32},
    {"dwReferStat2",U32},
    {"dwReferTarget1",U32},
    {"dwReferTarget2",U32},
    {"dwReferValue1",U32},
    {"dwReferValue2",U32},
    {"dwSkillType",U32},
    {"dwItemResistMagic",U32},
    {"nItemResistElecricity",S32},
    {"nItemResistFire",S32},
    {"nItemResistWind",S32},
    {"nItemResistWater",S32},
    {"nItemResistEarth",S32},
    {"bAmplification",S32},
    {"bFusion",S32},
    {"nEvildoing",S32},
    {"bGrow",S32},
    {"bCraft",S32},
    {"dwExpertLV",U32},
    {"dwExpertMax",U32},
    {"dwSubDefine",U32},
    {"dwExp",U32},
    {"LVRatio",U32},
    {"dwComboStyle",U32},
    {"dwComboSkillTime",U32},
    {"dwCardType",U32},
    {"fFlightSpeed",F32},
    {"fFlightLRAngle",F32},
    {"fFlightTBAngle",F32},
    {"dwFlightLimit",U32},
    {"dwFFuelReMax",U32},
    {"dwFFuelSp",U32},
    {"dwAFuelReMax",U32},
    {"dwFuelRe",U32},
    {"dwLimitJob1",U32},
    {"dwLimitLevel1",U32},
    {"dwLimitJob2",U32},
    {"dwLimitLevel2",U32},
    {"nReflect",S32},
    {"dwSndAttack1",U32},
    {"dwSndAttack2",U32},
    {"dwSndAttack3",U32},
    {"dwSndAttack4",U32},
    {"dwSndDefense",U32},
    {"dwSndHit",U32},
    {"dwSndDamage",U32},
    {"dwSndClang",U32},
    {"dwQuestId",U32},
};
static const Field Fields2[] = {
    {"dwID",U32},
    {"dwNum",U32},
    {"dwPackMax",U32},
    {"dwItemKind1",U32},
    {"dwItemKind2",U32},
    {"dwItemKind3",U32},
    {"dwItemJob",U32},
    {"bPermanence",S32},
    {"dwUseable",U32},
    {"dwItemSex",U32},
    {"dwWeight",U32},
    {"dwCost",U32},
    {"dwCash",U32},
    {"dwEndurance",U32},
    {"dwRepairNumber",U32},
    {"bRepairUnable",S32},
    {"bJammed",S32},
    {"nAbrasion",S32},
    {"nHardness",S32},
    {"dwHanded",U32},
    {"dwHeelH",U32},
    {"dwParts",U32},
    {"dwPartsub",U32},
    {"bPartsFile",U32},
    {"dwExclusive",U32},
    {"dwBasePartsIgnore",U32},
    {"dwItemLV",U32},
    {"dwAddLV",U32},
    {"dwItemRare",U32},
    {"dwShopAble",U32},
    {"nLog",S32},
    {"bCharged",S32},
    {"dwSpeedPenalty",U32},
    {"dwLinkKindBullet",U32},
    {"dwLinkKind",U32},
    {"dwAbilityMin",U32},
    {"dwAbilityMax",U32},
    {"dwSetItem",U32},
    {"eItemType",S32},
    {"wItemEatk",S16},
    {"dwParry",U32},
    {"dwAtkRating",U32},
    {"dwblockRating",U32},
    {"nAddSkillMin",S32},
    {"nAddSkillMax",S32},
    {"dwAtkStyle",U32},
    {"dwAtkType",U32},
    {"dwWeaponType",U32},
    {"dwItemAtkOrder1",U32},
    {"dwItemAtkOrder2",U32},
    {"dwItemAtkOrder3",U32},
    {"dwItemAtkOrder4",U32},
    {"dwItemMotion1",U32},
    {"dwItemMotion2",U32},
    {"dwItemMotion3",U32},
    {"dwItemMotion4",U32},
    {"tmContinuousPain",U32},
    {"nShellQuantity",S32},
    {"dwRecoil",U32},
    {"dwCaliber",U32},
    {"dwBarrageRate",U32},
    {"dwLoadingTime",U32},
    {"nAdjHitRate",S32},
    {"nAdjSpellRate",S32},
    {"fAttackSpeed",F32},
    {"dwDmgShift",U32},
    {"dwAttackRange",U32},
    {"nProbability",S32},
    {"dwDestParam[0]",U32},
    {"dwDestParam[1]",U32},
    {"nAdjParamVal[0]",S32},
    {"nAdjParamVal[1]",S32},
    {"dwChgParamVal[0]",U32},
    {"dwChgParamVal[1]",U32},
    {"nDestData1[0]",S32},
    {"nDestData1[1]",S32},
    {"nDestData1[2]",S32},
    {"dwActiveSkill",U32},
    {"dwActiveSkillLv",U32},
    {"dwActiveSkillRate",U32},
    {"dwReqJob",U32},
    {"dwReqStr",U32},
    {"dwReqSta",U32},
    {"dwReqDex",U32},
    {"dwReqInt",U32},
    {"dwReqMp",U32},
    {"dwReqFp",U32},
    {"dwReqJobLV",U32},
    {"dwReqDisLV",U32},
    {"dwReSkill1",U32},
    {"dwReSkillLevel1",U32},
    {"dwReSkill2",U32},
    {"dwReSkillLevel2",U32},
    {"dwBaseSkill",U32},
    {"dwSkillReadyType",U32},
    {"dwSkillReady",U32},
    {"_dwSkillRange",U32},
    {"dwSfxElemental",U32},
    {"dwSfxObj",U32},
    {"dwSfxObj2",U32},
    {"dwSfxObj3",U32},
    {"dwSfxObj4",U32},
    {"dwSfxObj5",U32},
    {"dwUseMotion",U32},
    {"dwCircleTime",U32},
    {"dwSkillTime",U32},
    {"dwExeChance",U32},
    {"dwExeTarget",U32},
    {"dwUseChance",U32},
    {"dwSpellRegion",U32},
    {"dwSpellType",U32},
    {"dwReferStat1",U32},
    {"dwReferStat2",U32},
    {"dwReferTarget1",U32},
    {"dwReferTarget2",U32},
    {"dwReferValue1",U32},
    {"dwReferValue2",U32},
    {"dwSkillType",U32},
    {"dwItemResistMagic",U32},
    {"nItemResistElecricity",S32},
    {"nItemResistFire",S32},
    {"nItemResistWind",S32},
    {"nItemResistWater",S32},
    {"nItemResistEarth",S32},
    {"bAmplification",S32},
    {"bFusion",S32},
    {"nEvildoing",S32},
    {"bGrow",S32},
    {"bCraft",S32},
    {"dwExpertLV",U32},
    {"dwExpertMax",U32},
    {"dwSubDefine",U32},
    {"dwExp",U32},
    {"LVRatio",U32},
    {"dwComboStyle",U32},
    {"dwComboSkillTime",U32},
    {"dwCardType",U32},
    {"fFlightSpeed",F32},
    {"fFlightLRAngle",F32},
    {"fFlightTBAngle",F32},
    {"dwFlightLimit",U32},
    {"dwFFuelReMax",U32},
    {"dwFFuelSp",U32},
    {"dwAFuelReMax",U32},
    {"dwFuelRe",U32},
    {"dwLimitJob1",U32},
    {"dwLimitLevel1",U32},
    {"dwLimitJob2",U32},
    {"dwLimitLevel2",U32},
    {"nReflect",S32},
    {"dwSndAttack1",U32},
    {"dwSndAttack2",U32},
    {"dwSndAttack3",U32},
    {"dwSndAttack4",U32},
    {"dwSndDefense",U32},
    {"dwSndHit",U32},
    {"dwSndDamage",U32},
    {"dwSndClang",U32},
    {"dwQuestId",U32},
};
static const Field Fields3[] = {
    {"dwID",U32},
    {"dwName",U32},
    {"dwSkillLvl",U32},
    {"dwAbilityMin",U32},
    {"dwAbilityMax",U32},
    {"dwAttackSpeed",U32},
    {"dwDmgShift",U32},
    {"nProbability",U32},
    {"dwTaunt",U32},
    {"dwDestParam[0]",U32},
    {"dwDestParam[1]",U32},
    {"nAdjParamVal[0]",U32},
    {"nAdjParamVal[1]",U32},
    {"dwChgParamVal[0]",U32},
    {"dwChgParamVal[1]",U32},
    {"nDestData1[0]",S32},
    {"nDestData1[1]",S32},
    {"nDestData1[2]",S32},
    {"dwActiveSkill",U32},
    {"dwActiveSkillRate",U32},
    {"nReqMp",S32},
    {"nReqFp",S32},
    {"dwSkillReady",U32},
    {"dwSkillRange",U32},
    {"dwCircleTime",U32},
    {"dwPainTime",U32},
    {"dwSkillTime",U32},
    {"nSkillCount",S32},
    {"dwSkillExp",U32},
    {"dwExp",U32},
    {"dwComboSkillTime",U32},
};
static const Field* FieldTables[]={Fields0,Fields1,Fields2,Fields3};
static const size_t FieldCounts[]={81,159,159,31};
static const HeaderPin Headers[]={
    {"define.h","e8c331e16c07f5a0b8ed271bbb983e7364034d98fa7c77ed49d12dd39f3966ad"},
    {"defineNeuz.h","e09439f26aace8a3ab5a85ac6ad6bbda993787d1f70f5de15eb059df0612c4fe"},
    {"defineQuest.h","624ca7c86cce937892f86a81491444385ba4fd3f0ea08e1f21f218a68001ab60"},
    {"defineJob.h","3fbbac26128913bee3e0733ed427f035581c34eb4aba6431aeef80f0d390afb0"},
    {"defineItem.h","de76f1f6c01b4052cd06dd32e829fc34aa2a7881b6a054ceb5fc5f411dc32a33"},
    {"defineWorld.h","074c208f90213c61b14b0e068a38fa8488ee5bef343c0e9be07300043eaf5289"},
    {"defineItemkind.h","b7ea525ab2c15118a3b6494a6614edbf0d5ac8a4023c4b6d5d84b15ba4fce76b"},
    {"lang.h","a285c1df3a7771c2463c94359e55a4071fa9f20f32b1c31a5630b89a4cb7b7d7"},
    {"defineObj.h","5ce7133e6874b73f0e88dfd1dabc255395ceccb264bcbbdd931c732610dd470f"},
    {"defineAttribute.h","d11070194afcd3b26b167a358c6b2a96ace7c317b0d609f02b4852d5467d753a"},
    {"defineSkill.h","c5cd4dea4bb8a64f5dd6a662d612af9cc9fb9715886e327b1436b0938a390b79"},
    {"defineText.h","bcf6c8d7f7a82ccee40b08ab3628a669deee06d2977b98a090c60e15d769a117"},
    {"defineSound.h","33fc3b903aabe9cf8fb3ff9ac26aaa44a0a9d1bcffc505c7a0c2eb20d0692b99"},
};
static const char* ManifestPin="a916184aff5c3aa180de6b986ab2d475c25d62dab341fbfaef0fff9dc0723352";
static const char* ProjectPin="074dd2b82421b321de465ef0f2ffa9a3791241d8a248fa449bf913fdee8e992e";
int64_t integerValue(const Json& v, Kind k)
{
    int64_t lo = k==U32?0:k==S16?INT16_MIN:k==S32?INT32_MIN:INT64_MIN;
    int64_t hi = k==U32?UINT32_MAX:k==S16?INT16_MAX:k==S32?INT32_MAX:INT64_MAX;
    require(v.is_number_integer(),"integer field type");
    if(v.is_number_unsigned()) {
        auto x=v.get<uint64_t>(); require(x<=static_cast<uint64_t>(hi),"unsigned field range"); return static_cast<int64_t>(x);
    }
    auto x=v.get<int64_t>(); require(x>=lo&&x<=hi,"signed field range"); return x;
}
float floatValue(const Json& v)
{
    require(v.is_number(),"float field type");
    const double d=v.get<double>();require(std::isfinite(d),"finite float required");
    const float f=static_cast<float>(d);
    require(std::isfinite(f)&&static_cast<double>(f)==d,"float32 representation mismatch");
    return f;
}
std::string textValue(const Json& v,UINT cp)
{
    require(v.is_string(),"localized string type");
    auto s=v.get<std::string>();require(s.size()<=4096&&s.find('\0')==std::string::npos,"localized string capacity");
    if(s.empty()) return "";
    int n=MultiByteToWideChar(CP_UTF8,MB_ERR_INVALID_CHARS,s.data(),static_cast<int>(s.size()),nullptr,0);
    require(n>0,"invalid UTF8");
    std::wstring wide(n,L'\0');
    require(MultiByteToWideChar(CP_UTF8,MB_ERR_INVALID_CHARS,s.data(),static_cast<int>(s.size()),&wide[0],n)==n,"UTF8 conversion");
    int bytes=WideCharToMultiByte(cp,0,wide.c_str(),-1,nullptr,0,nullptr,nullptr);
    require(bytes>0&&bytes<=1024,"legacy text capacity");
    std::string out(bytes,'\0');
    require(WideCharToMultiByte(cp,0,wide.c_str(),-1,&out[0],bytes,nullptr,nullptr)==bytes,"legacy text conversion");
    out.pop_back();return out;
}
template<size_t N> void copyText(char(&dest)[N],const std::string& text)
{
    require(text.size()<N,"localized destination capacity");
    std::memcpy(dest,text.c_str(),text.size()+1);
}
void copyCommand(char(&dest)[128],const std::string& text,UINT cp)
{
    if(text.size()<sizeof(dest)){copyText(dest,text);return;}
    size_t n=sizeof(dest)-1;
    while(n&&MultiByteToWideChar(cp,MB_ERR_INVALID_CHARS,text.data(),static_cast<int>(n),nullptr,0)==0)--n;
    require(n>0,"command prefix conversion");
    std::memcpy(dest,text.data(),n);dest[n]=0;
}
void verifyLooseProject(const char* project)
{
    require(project&&_stricmp(project,"Masquerade.prj")==0,"unsupported project for native JSON");
    require(FlyffBundle::sha256(FlyffBundle::boundedFile(project,2*1024*1024))==ProjectPin,"current project provenance mismatch");
    for(const auto& h:Headers)
        require(FlyffBundle::sha256(FlyffBundle::boundedFile(h.name,8*1024*1024))==h.digest,"current definition provenance mismatch");
}
}
struct CoreJsonSession {
    std::array<std::vector<CoreJsonRow>,4> rows;
    int language;
    unsigned codepage;
};
int CoreJsonOpen(const char* project,int language,unsigned cp,int includeEnglish,CoreJsonSession** out,char* error,size_t cap) noexcept
{
    if(out)*out=nullptr;
    if(error&&cap)error[0]=0;
    try {
        require(out!=nullptr,"missing staging output");
        DWORD attr=GetFileAttributesA("CoreJson");
        if(attr==INVALID_FILE_ATTRIBUTES) {
            DWORD code=GetLastError();
            if(code==ERROR_FILE_NOT_FOUND||code==ERROR_PATH_NOT_FOUND)return 0;
            throw std::runtime_error("cannot inspect CoreJson directory");
        }
        require((attr&FILE_ATTRIBUTE_DIRECTORY)!=0,"CoreJson must be a directory");
        require(language>=0&&language<6&&language!=4,"unverified native JSON locale");
        verifyLooseProject(project);
        auto bundle=FlyffBundle::stage("CoreJson",ManifestPin);
        auto s=std::make_unique<CoreJsonSession>();s->language=language;s->codepage=cp;
        for(unsigned t=0;t<4;++t) {
            const auto& rows=bundle.tables[t].at("rows");
            s->rows[t].reserve(rows.size());std::set<int64_t> ids;
            for(const auto& row:rows) {
                CoreJsonRow data{};
                const auto& props=row.at("properties");
                for(size_t j=0;j<FieldCounts[t];++j){
                    const auto& f=FieldTables[t][j];
                    if(f.kind==F32)data.values[j].real=floatValue(props.at(f.name));
                    else data.values[j].integer=integerValue(props.at(f.name),f.kind);
                }
                const auto id=data.values[0].integer;
                require(id>0&&id<=INT32_MAX&&ids.insert(id).second,"invalid numeric identity");
                if(t!=3) {
                    const auto& names=row.at("names");require(names.is_array()&&names.size()==6,"name array");
                    copyText(data.name,textValue(names.at(language),cp));require(data.name[0]!=0,"empty name");
                    if(includeEnglish){copyText(data.english,textValue(names.at(1),cp));require(data.english[0]!=0,"empty English name");}
                    if(t!=0){
                        copyText(data.icon,textValue(row.at("icon"),cp));
                        copyText(data.textFile,textValue(row.at("text_file"),cp));
                        const auto& commands=row.at("commands");require(commands.is_array()&&commands.size()==6,"command array");
                        copyCommand(data.command,textValue(commands.at(language),cp),cp);
                    }
                }
                s->rows[t].push_back(data);
            }
            bundle.tables[t]=Json();
        }
        *out=s.release();return 1;
    }catch(const std::exception& ex){
        if(error&&cap)std::snprintf(error,cap,"%s",ex.what());
        return -1;
    }catch(...){
        if(error&&cap)std::snprintf(error,cap,"unknown native JSON startup error");
        return -1;
    }
}
void CoreJsonClose(CoreJsonSession* s) noexcept{delete s;}
const CoreJsonRow* CoreJsonRows(const CoreJsonSession* s,unsigned t,size_t* count) noexcept
{
    if(count)*count=0;
    if(!s||!count||t>=4)return nullptr;
    *count=s->rows[t].size();return s->rows[t].data();
}
bool CoreJsonReceipt(const CoreJsonSession* s) noexcept
{
    if(!s)return false;
    const DWORD pid=GetCurrentProcessId();
#ifdef WEBCTRL_AUTOINIT
    // Concurrent Neuz clients must publish independent startup receipts.
    // Keep the original shared file as an atomic, best-effort compatibility view.
    char receipt[64]={0}, latest[80]={0};
    if(std::snprintf(receipt,sizeof(receipt),"CoreJsonStartup-%lu.log",pid)<=0 ||
       std::snprintf(latest,sizeof(latest),"CoreJsonStartup-%lu.latest.tmp",pid)<=0)return false;
    FILE* f=nullptr;if(fopen_s(&f,receipt,"wb")!=0||!f)return false;
#else
    FILE* f=nullptr;if(fopen_s(&f,"CoreJsonStartup.log","wb")!=0||!f)return false;
#endif
    const int n=std::fprintf(f,"CORE_JSON_READY %s PID %lu LANG %d CP %u ROWS %zu %zu %zu %zu\n",ManifestPin,pid,s->language,s->codepage,s->rows[0].size(),s->rows[1].size(),s->rows[2].size(),s->rows[3].size());
    const int result=std::fclose(f);
    if(n<=0||result!=0)return false;
#ifdef WEBCTRL_AUTOINIT
    if(CopyFileA(receipt,latest,FALSE)){
        if(!MoveFileExA(latest,"CoreJsonStartup.log",MOVEFILE_REPLACE_EXISTING|MOVEFILE_WRITE_THROUGH))
            DeleteFileA(latest);
    }
#endif
    return true;
}
