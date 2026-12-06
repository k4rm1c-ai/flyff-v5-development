#ifndef FV5_UPGRADE_RECIPE_V1_H
#define FV5_UPGRADE_RECIPE_V1_H
#include "defineItem.h"
#include "defineItemkind.h"
#include <limits.h>
#include <vector>
// Reference material families/bands and elemental support quantities:
// madrigalinside.com/guides/equipment-enhancement/elemental-upgrade/
// madrigalinside.com/guides/equipment-enhancement/equipment-set-weapon-upgrade/
// Preserve V5 monetary schedule, physical socket limits, and outcome mechanics.
// No foreign probability, pity, SFusion, destruction or stat data imported.
namespace UpgradeRecipeV1 {
enum Mode { NORMAL=1, ELEMENT=3 };
enum Element { NONE=0, FIRE=1, WATER=2, ELECTRIC=3, WIND=4, EARTH=5 };
struct Recipe {
 unsigned long support[2];int quantity,penya,chance,element,target;
 Recipe():quantity(0),penya(0),chance(0),element(0),target(0){support[0]=support[1]=0;}
};
inline bool Protection(unsigned long id){return id==II_SYS_SYS_SCR_SMELPROT||id==II_SYS_SYS_SCR_SMELPROT2;}
// 400 equally likely outcomes. Each unit is 0.25 percentage point.
// Premium protection increases the base probability by 25% relatively.
inline bool PiercingProtection(unsigned long id){return id==II_SYS_SYS_SCR_PIEPROT||id==II_SYS_SYS_SCR_PIEPROT2;}
inline int ChanceQuarterUnits(int base,unsigned long protectionId){
 if(base<0||base>100)return -1;
 const bool premium=protectionId==II_SYS_SYS_SCR_SMELPROT2||protectionId==II_SYS_SYS_SCR_PIEPROT2;
 const int units=base*(premium?5:4);
 return units>400?400:units;
}
inline bool TargetKind(unsigned long k2,unsigned long k3,int mode){
 if(mode==ELEMENT)return k3==IK3_SUIT||k2==IK2_WEAPON_MAGIC||k2==IK2_WEAPON_DIRECT;
 return mode==NORMAL&&(k2==IK2_ARMOR||k2==IK2_ARMORETC||k2==IK2_WEAPON_MAGIC||k2==IK2_WEAPON_DIRECT);
}
inline int CardElement(unsigned long id){
 switch(id){
 case II_GEN_MAT_ELE_TOUCH:case II_GEN_MAT_ELE_FLAME:return FIRE;
 case II_GEN_MAT_ELE_LAKE:case II_GEN_MAT_ELE_RIVER:return WATER;
 case II_GEN_MAT_ELE_VOLTAGE:case II_GEN_MAT_ELE_GENERATOR:return ELECTRIC;
 case II_GEN_MAT_ELE_GALE:case II_GEN_MAT_ELE_CYCLON:return WIND;
 case II_GEN_MAT_ELE_STONE:case II_GEN_MAT_ELE_DESERT:return EARTH;
 default:return NONE;
 }}
inline bool HighCard(unsigned long id){return id==II_GEN_MAT_ELE_FLAME||id==II_GEN_MAT_ELE_RIVER||id==II_GEN_MAT_ELE_GENERATOR||id==II_GEN_MAT_ELE_CYCLON||id==II_GEN_MAT_ELE_DESERT;}
inline bool MaterialKind(int mode,unsigned long id,unsigned long kind){
 if(mode==NORMAL)return kind==IK3_DICE&&(id==II_GEN_MAT_DIE_FOUR||id==II_GEN_MAT_DIE_SIX||id==II_GEN_MAT_DIE_TWELVE);
 return mode==ELEMENT&&kind==IK3_ELECARD&&CardElement(id)!=NONE;
}
inline bool SupportKind(unsigned long id){return id==II_GEN_MAT_SUP_MINERAL||id==II_GEN_MAT_SUP_ERONS||id==II_GEN_MAT_SUP_KRASEC||id==II_GEN_MAT_SUP_GURU;}
inline unsigned long PreviewMaterial(int mode,int current,int element){
 if(current<0||current>=10)return 0;
 const bool high=current>=5;
 if(mode==NORMAL)return high?II_GEN_MAT_DIE_SIX:II_GEN_MAT_DIE_FOUR;
 if(mode!=ELEMENT)return 0;
 switch(element){
 case WATER:return high?II_GEN_MAT_ELE_RIVER:II_GEN_MAT_ELE_LAKE;
 case ELECTRIC:return high?II_GEN_MAT_ELE_GENERATOR:II_GEN_MAT_ELE_VOLTAGE;
 case WIND:return high?II_GEN_MAT_ELE_CYCLON:II_GEN_MAT_ELE_GALE;
 case EARTH:return high?II_GEN_MAT_ELE_DESERT:II_GEN_MAT_ELE_STONE;
 default:return high?II_GEN_MAT_ELE_FLAME:II_GEN_MAT_ELE_TOUCH;
 }}
inline int LegacyChance(int grade,int current){
 // Keep old nonzero material/level entries. Newly allowed stages borrow
 // the nearest nonzero V5 tier at the same target level, not external rates.
#ifdef __THAILAND_SUCESS_PERSENT
 static const int table[5][10]={{100,90,80,0,0,0,0,0,0,0},{0,100,90,60,30,0,0,0,0,0},{0,0,0,70,50,20,10,0,0,0},{0,0,0,0,0,60,40,20,10,0},{0,0,0,0,0,0,0,50,25,5}};
#else
 static const int table[5][10]={{80,50,20,0,0,0,0,0,0,0},{0,70,50,20,10,0,0,0,0,0},{0,0,0,60,40,20,10,0,0,0},{0,0,0,0,0,60,40,20,10,0},{0,0,0,0,0,0,0,50,25,5}};
#endif
 if(grade<1||grade>5||current<0||current>=10)return 0;
 const int row=grade-1;
 if(table[row][current])return table[row][current];
 for(int d=1;d<5;++d){
  if(row-d>=0&&table[row-d][current])return table[row-d][current];
  if(row+d<5&&table[row+d][current])return table[row+d][current];
 }
 return 0;
}
inline bool Resolve(int mode,unsigned long id,int current,int existingElement,Recipe& out){
 out=Recipe();if(current<0||current>=10)return false;
 int grade=0;const bool high=current>=5;
 if(mode==NORMAL){
  if(id==II_GEN_MAT_DIE_TWELVE)grade=5;
  else if(!high&&id==II_GEN_MAT_DIE_FOUR)grade=1;
  else if(high&&id==II_GEN_MAT_DIE_SIX)grade=2;
  else return false;
  out.support[0]=II_GEN_MAT_SUP_MINERAL;out.support[1]=II_GEN_MAT_SUP_ERONS;
 }else if(mode==ELEMENT){
  const int e=CardElement(id);
  if(!e||HighCard(id)!=high||existingElement<0||existingElement>EARTH||(existingElement!=NONE&&existingElement!=e))return false;
  grade=high?3:2;out.element=e;
  out.support[0]=II_GEN_MAT_SUP_GURU;out.support[1]=II_GEN_MAT_SUP_KRASEC;
 }else return false;
 static const int normal[10]={10,20,40,70,110,160,220,290,370,460};
 static const int element[10]={10,14,20,27,38,54,75,105,148,207};
 out.quantity=mode==ELEMENT?element[current]:normal[current];
 out.penya=2000*(current+1);out.target=current+1;out.chance=LegacyChance(grade,current);
 return out.chance>0;
}
inline bool ProposedPiercingFee(unsigned long rarity,unsigned long level,int opened,int& fee){
 fee=0;if(opened<0||opened>=10)return false;
 // CoreJSON preserves the raw unset DWORD. Legacy ProjectCmn replaces it
 // with the item level when loading native resources.
 if(rarity==0xfffffffful)rarity=level;
 if(rarity==0xfffffffful)return false;
 const unsigned long factor=400ul+200ul*(unsigned long)opened;
 if(rarity>(unsigned long)INT_MAX/factor)return false;
 fee=(int)(rarity*factor);return true;
}
inline bool PiercingFee(unsigned long rarity,unsigned long level,int opened,int& fee){
 fee=0;if(opened<0||opened>=8)return false;
 return ProposedPiercingFee(rarity,level,opened,fee);
}
struct Stack{unsigned long objectId,material;int count;};
struct Allocation{unsigned long objectId;int count;};
inline bool BuildPlan(const std::vector<Stack>& stacks,const Recipe& recipe,std::vector<Allocation>& out){
 out.clear();
 if(!recipe.support[0]||!recipe.support[1]||recipe.support[0]==recipe.support[1]||recipe.quantity<=0)return false;
 int rem[2]={recipe.quantity,recipe.quantity};
 for(size_t i=0;i<stacks.size();++i){
  const Stack& st=stacks[i];
  if(st.count<=0||st.count>32767)continue;
  const int f=st.material==recipe.support[0]?0:st.material==recipe.support[1]?1:-1;
  if(f<0||rem[f]<=0)continue;
  for(size_t j=0;j<out.size();++j)if(out[j].objectId==st.objectId){out.clear();return false;}
  const int take=st.count<rem[f]?st.count:rem[f];
  Allocation a={st.objectId,take};out.push_back(a);rem[f]-=take;
 }
 if(rem[0]||rem[1]){out.clear();return false;}return true;
}
}
#endif
