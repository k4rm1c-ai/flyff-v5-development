#ifndef FV5_MOON_VISUAL_RESTORE_V1_H
#define FV5_MOON_VISUAL_RESTORE_V1_H
#include <stdint.h>
#include <cmath>
namespace MoonVisualRestoreV1 {
static const uint32_t TransitionMs=4000;
inline float Clamp(float v){return v<=0?0:v>=1?1:v;}
inline float Blend(float from,float to,uint32_t elapsed){
 const float t=elapsed>=TransitionMs?1.0f:float(elapsed)/float(TransitionMs);
 return from+(to-from)*(t*t*(3.0f-2.0f*t));
}
inline bool NaturalNight(int hour){return hour>=0&&hour<24&&(hour>=20||hour<=6);}
inline int MoonHour(int hour){return hour>=0&&hour<=6?24+hour:hour;}
inline bool Visible(int hour,float blend){return NaturalNight(hour)||blend>0.001f;}
inline unsigned CoreAlpha(int hour,float blend){return NaturalNight(hour)?255u:(unsigned)(Clamp(blend)*255.0f);}
// Keep the native angle when the event is absent. At night blend over the
// shortest angular distance; during day the event moon fades out in place.
inline float Angle(float nativeAngle,int hour,float blend){
 if(blend<=0.001f)return nativeAngle;
 const float fixed=-0.32f;
 if(!NaturalNight(hour)||blend>=1.0f)return fixed;
 const float pi=3.14159265358979323846f,tau=2.0f*pi;
 float delta=std::fmod(fixed-nativeAngle,tau);
 if(delta>pi)delta-=tau;else if(delta<-pi)delta+=tau;
 return nativeAngle+delta*Clamp(blend);
}
inline bool Expired(int kind,uint32_t now,uint32_t deadline){
 return kind!=0&&int32_t(deadline-now)<=0;
}
// Both Moon events share the same trajectory and sprite size.
// Color is the only particle style distinction; no gameplay state changes.
struct Color {unsigned red,green,blue;};
inline Color ParticleColor(int kind){return kind==1?Color{110,195,255}:kind==2?Color{180,180,180}:Color{0,0,0};}
inline Color AtmosphereColor(int kind){return kind==1?Color{13,32,75}:Color{55,55,55};}
// Video reference: 8.50-9.30 s, falling ember to fading ground ring.
// The clip has no world-scale metadata. Sizes below are visual tuning,
// not claims of exact donor code or gameplay rules.
static const unsigned MaxParticles=500,MaxImpacts=128,RingSegments=24;
static const uint32_t ImpactMs=850;
static constexpr float Spread=70.0f,HalfSize=0.09f;
inline float EmberHalf(unsigned index){return HalfSize*(0.75f+float((index*37u)%11u)*0.075f);}
inline float RingRadius(float phase){return 0.36f+0.26f*Clamp(phase);}
inline unsigned RingAlpha(float blend,float phase){
 const float t=Clamp(phase);return (unsigned)(190.0f*Clamp(blend)*(1.0f-t)*(1.0f-0.30f*t));
}
inline unsigned ImpactCoreAlpha(float blend,float phase){
 return (unsigned)(235.0f*Clamp(blend)*(1.0f-Clamp(phase)));
}
inline bool ImpactPhase(uint32_t tick,uint32_t start,float& phase){
 const uint32_t age=tick-start;phase=float(age)/float(ImpactMs);return age<ImpactMs;
}
inline uint32_t SilverPixel(uint32_t color){
 const uint32_t r=(color>>16)&255,g=(color>>8)&255,b=color&255;
 const uint32_t m=r>g?r:g,gray=m>b?m:b;
 return (color&0xff000000u)|(gray<<16)|(gray<<8)|gray;
}
struct Vec {float x,y,z;};
struct Particle {Vec pos,velocity;float ground;bool active;};
struct Impact {Vec pos;uint32_t start;bool active;};
inline bool Finite(Vec v){return std::isfinite(v.x)&&std::isfinite(v.y)&&std::isfinite(v.z);}
inline unsigned ParticleAlpha(float blend,float height){
 return (unsigned)(230.0f*Clamp(blend)*Clamp(height*4.0f));
}
struct RingPoint {Vec pos;unsigned alpha;};
template<class Ground,class Emit>
inline unsigned EmitRing(const Impact& hit,uint32_t tick,float blend,Ground terrain,Emit emit){
 float phase=0;
 if(!hit.active||!ImpactPhase(tick,hit.start,phase))return 0;
 const unsigned alpha=RingAlpha(blend,phase);if(!alpha)return 0;
 const float radius=RingRadius(phase),tau=6.2831853071795864769f;
 const float bands[]={0.0f,0.76f,0.91f,1.0f,1.18f};
 const float weights[]={0.06f,0.06f,0.42f,1.0f,0.0f};
 RingPoint points[RingSegments+1][5]={};
 bool valid[RingSegments+1]={};
 for(unsigned j=0;j<=RingSegments;++j){
  const float angle=float(j%RingSegments)*tau/float(RingSegments);
  valid[j]=true;
  for(unsigned k=0;k<5;++k){
   const float x=hit.pos.x+std::cos(angle)*radius*bands[k];
   const float z=hit.pos.z+std::sin(angle)*radius*bands[k];
   float ground=0;
   if(!terrain(x,z,ground)||!std::isfinite(ground)){valid[j]=false;break;}
   points[j][k]={{x,ground+0.04f,z},(unsigned)(alpha*weights[k])};
  }
 }
 unsigned vertices=0;
 for(unsigned j=0;j<RingSegments;++j){
  if(!valid[j]||!valid[j+1])continue;
  for(unsigned k=0;k<4;++k){
   emit(points[j][k]);emit(points[j+1][k]);emit(points[j+1][k+1]);
   emit(points[j][k]);emit(points[j+1][k+1]);emit(points[j][k+1]);vertices+=6;
  }
 }
 return vertices;
}
class FallField {
 Particle particles_[MaxParticles]={};
 Impact impacts_[MaxImpacts]={};
 unsigned impactCursor_=0;
 void Land(Vec point,uint32_t tick){
  impacts_[impactCursor_]={point,tick,true};
  impactCursor_=(impactCursor_+1u)%MaxImpacts;
 }
 uint32_t random_=0x4d4f4f4eu,last_=0,epoch_=0,world_=0;
 bool initialized_=false;
 Vec center_={};
 uint32_t Next(){random_=random_*1664525u+1013904223u;return random_;}
 float Unit(){return float(Next()>>8)*(1.0f/16777216.0f);}
 template<class Ground> void Spawn(Particle& p,Vec center,Ground& ground,bool initial){
  p.active=false;
  p.pos={center.x+(Unit()-0.5f)*Spread,0,center.z+(Unit()-0.5f)*Spread};
  float floor=0;
  if(!ground(p.pos.x,p.pos.z,floor)||!std::isfinite(floor))return;
  p.ground=floor;
  const float base=center.y>floor?center.y:floor;
  p.pos.y=base+(initial?Unit()*30.0f:10.0f+Unit()*20.0f);
  p.velocity={(float(int(Next()%50u)-25)/800.0f)*60.0f,
              (-float(Next()%10u)/200.0f-0.05f)*60.0f,
              (float(int(Next()%50u)-25)/800.0f)*60.0f};
  p.active=Finite(p.pos)&&Finite(p.velocity);
 }
public:
 const Particle& At(unsigned index)const{return particles_[index];}
 const Impact& Hit(unsigned index)const{return impacts_[index];}
 void Reset(){
  initialized_=false;impactCursor_=0;
  for(auto& p:particles_)p.active=false;
  for(auto& hit:impacts_)hit.active=false;
 }
 template<class Ground> void Update(uint32_t tick,uint32_t epoch,uint32_t world,Vec center,
                                  unsigned count,float blend,Ground ground){
  if(count>MaxParticles)count=MaxParticles;
  if(!count||blend<=0.001f||!Finite(center)){Reset();return;}
  const bool restart=!initialized_||epoch_!=epoch||world_!=world||
      std::fabs(center.x-center_.x)>Spread||std::fabs(center.z-center_.z)>Spread||
      std::fabs(center.y-center_.y)>Spread;
  if(restart){impactCursor_=0;for(auto& hit:impacts_)hit.active=false;}
  for(auto& hit:impacts_){
   float phase=0;
   if(hit.active&&(!ImpactPhase(tick,hit.start,phase)||
      std::fabs(hit.pos.x-center.x)>Spread*0.5f||std::fabs(hit.pos.z-center.z)>Spread*0.5f))
    hit.active=false;
  }
  const uint32_t elapsed=restart?0u:tick-last_;
  const float seconds=float(elapsed>100u?100u:elapsed)*0.001f;
  initialized_=true;last_=tick;epoch_=epoch;world_=world;center_=center;
  for(unsigned i=0;i<count;++i){
   auto& p=particles_[i];
   if(restart||!p.active){Spawn(p,center,ground,true);continue;}
   if(std::fabs(p.pos.x-center.x)>Spread*0.5f||std::fabs(p.pos.z-center.z)>Spread*0.5f){
    Spawn(p,center,ground,false);continue;
   }
   if(seconds==0)continue;
   Vec next={p.pos.x+p.velocity.x*seconds,p.pos.y+p.velocity.y*seconds,p.pos.z+p.velocity.z*seconds};
   float floor=0;
   if(!Finite(next)||!ground(next.x,next.z,floor)||!std::isfinite(floor)){
    p.active=false;continue;
   }
   // Interpolate contact between the last and next terrain samples.
   // Emit one transient glow/ring, then recycle; no world objects.
   if(next.y<=floor){
    const float above=p.pos.y-p.ground,below=floor-next.y,denom=above+below;
    const float f=denom>0?Clamp(above/denom):1.0f;
    Vec hit={p.pos.x+(next.x-p.pos.x)*f,0,p.pos.z+(next.z-p.pos.z)*f};
    float groundHeight=0;
    if(ground(hit.x,hit.z,groundHeight)&&std::isfinite(groundHeight)){
     hit.y=groundHeight;Land(hit,tick);
    }
    Spawn(p,center,ground,false);continue;
   }
   p.pos=next;p.ground=floor;
  }
  for(unsigned i=count;i<MaxParticles;++i)particles_[i].active=false;
 }
};
}
#endif
