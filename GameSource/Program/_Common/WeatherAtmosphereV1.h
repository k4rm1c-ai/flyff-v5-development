#pragma once
#include "WeatherClimateV1.h"
namespace WeatherAtmosphereV1 {
using namespace WeatherClimateV1;
struct RGB {float r,g,b;};
inline RGB Mix(RGB a,RGB b,float t){return {Lerp(a.r,b.r,t),Lerp(a.g,b.g,t),Lerp(a.b,b.b,t)};}
inline unsigned Hash(unsigned x){x^=x>>16;x*=0x7feb352dU;x^=x>>15;x*=0x846ca68bU;return x^(x>>16);}
inline float StormLight(uint64_t ms){
 // Single soft sky/scene illumination every 58 seconds, never a fullscreen
 // flash. The varying offset keeps storm lightning from feeling rhythmic.
 const uint64_t block=ms/58000u;
 const unsigned start=10000u+Hash((unsigned)block^0x67d732b1u)%40000u;
 const unsigned phase=(unsigned)(ms%58000u);
 if(phase<start||phase>=start+850u)return 0;
 const float t=(phase-start)/850.f;
 return .22f*Smooth(t<.28f?t/.28f:(1.f-t)/.72f);
}
inline RGB Diffuse(RGB day,Profile p,int moon,float blend,float flash){
 const RGB weather={Clamp(day.r*p.sun+flash,0,1),Clamp(day.g*p.sun+flash,0,1),Clamp(day.b*p.sun+flash,0,1)};
 return Mix(weather,moon==1?RGB{.34f,.44f,.70f}:RGB{.48f,.50f,.53f},blend);
}
inline RGB Ambient(RGB day,Profile p,int moon,float blend){
 const RGB weather={day.r*p.ambient,day.g*p.ambient,day.b*p.ambient};
 return Mix(weather,moon==1?RGB{.25f,.32f,.47f}:RGB{.33f,.34f,.36f},blend);
}
inline float Visibility(Profile p,float moon){return Lerp(p.visibility,.82f,moon);}
inline unsigned ParticleCount(unsigned base,float density,float factor,unsigned cap){
 const unsigned n=(unsigned)(base*Clamp(density,0,1)*factor+.5f);return n>cap?cap:n;
}
}
