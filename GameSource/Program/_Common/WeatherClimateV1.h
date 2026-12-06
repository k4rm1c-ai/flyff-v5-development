#pragma once
#include <stdint.h>
namespace WeatherClimateV1 {
enum Kind { Sunny=0,Cloudy,Windy,Rainy,Stormy,Foggy,Snowy,Count };
inline bool Valid(int k){return k>=Sunny&&k<Count;}
inline const char* Name(int k){
 static const char* names[Count]={"Sunny","Cloudy","Windy","Rainy","Stormy","Foggy","Snowy"};
 return Valid(k)?names[k]:"Invalid";
}
inline bool Rain(int k){return k==Rainy||k==Stormy;}
inline bool Snow(int k){return k==Snowy;}
inline float Clamp(float v,float lo,float hi){return v<lo?lo:v>hi?hi:v;}
inline float Lerp(float a,float b,float t){return a+(b-a)*t;}
inline float Smooth(float x){x=Clamp(x,0,1);return x*x*(3-2*x);}
struct Profile {
 float sun,ambient,cloud,wind,visibility,rain,snow,dust,skyR,skyG,skyB;
};
inline Profile For(int k){
 // Diffuse sunlight, ambient fill, cloud coverage, wind, visibility,
 // precipitation/dust, sky tint in linear-ish legacy lighting units.
 static const Profile p[Count]={
  {1.00f,1.00f,.10f,.18f,1.00f,0,0,0,.87f,.94f,1.00f},
  {.57f,.93f,.78f,.35f,.86f,0,0,0,.69f,.73f,.78f},
  {.86f,.93f,.40f,1.00f,.82f,0,0,.32f,.78f,.86f,.94f},
  {.44f,.78f,.91f,.56f,.65f,.63f,0,0,.51f,.58f,.66f},
  {.25f,.57f,1.00f,1.25f,.43f,1.00f,0,0,.28f,.34f,.44f},
  {.36f,.94f,.74f,.12f,.24f,0,0,0,.77f,.79f,.81f},
  {.49f,1.00f,.85f,.40f,.57f,0,.85f,0,.76f,.84f,.93f}
 };
 return p[Valid(k)?k:Sunny];
}
inline Profile Blend(Profile a,Profile b,float t){
 t=Clamp(t,0,1);
 return {Lerp(a.sun,b.sun,t),Lerp(a.ambient,b.ambient,t),Lerp(a.cloud,b.cloud,t),
 Lerp(a.wind,b.wind,t),Lerp(a.visibility,b.visibility,t),Lerp(a.rain,b.rain,t),
 Lerp(a.snow,b.snow,t),Lerp(a.dust,b.dust,t),Lerp(a.skyR,b.skyR,t),Lerp(a.skyG,b.skyG,t),Lerp(a.skyB,b.skyB,t)};
}
inline Profile MoonPriority(Profile p,float moon){
 // Weather is still rolled by Core; only its presentation yields to the Moon.
 return Blend(p,For(Sunny),Clamp(moon,0,1));
}
struct Natural {int day,kind;int64_t until;};
inline bool NeedsRoll(const Natural& s,int day,int64_t now){
 return !Valid(s.kind)||s.day!=day||s.until<=now||s.until-now>10800;
}
inline int DurationMinutes(int kind,unsigned roll){
 static const int minM[Count]={65,45,30,30,12,25,35};
 static const int maxM[Count]={180,120,85,90,35,80,100};
 if(!Valid(kind))kind=Sunny;
 return minM[kind]+int(roll%unsigned(maxM[kind]-minM[kind]+1));
}
inline int RollKind(int previous,unsigned roll){
 // Every state is reachable. Neighboring cloud/rain/storm states are
 // favored, without a fixed timetable or fixed sequence.
 static const unsigned weights[Count][Count]={
  {0,35,24,12,3,16,10},{29,0,18,24,8,12,9},
  {24,28,0,23,10,7,8},{15,34,16,0,23,7,5},
  {6,31,16,34,0,8,5},{23,34,12,16,3,0,12},{18,31,15,17,4,15,0}
 };
 const unsigned* w=weights[Valid(previous)?previous:Sunny];unsigned total=0;
 for(int i=0;i<Count;++i)total+=w[i];
 unsigned n=roll%total;
 for(int i=0;i<Count;++i){if(n<w[i])return i;n-=w[i];}
 return Cloudy;
}
inline int Override(int active,int action){
 if(action>0&&action<=Count)return action-1;
 if(action<0&&action>=-Count&&active==-action-1)return -1;
 return active;
}
inline int Effective(int natural,int manual){return Valid(manual)?manual:(Valid(natural)?natural:Sunny);}
}
