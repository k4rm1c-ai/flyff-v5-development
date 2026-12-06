#pragma once
#include "WeatherClimateV1.h"
#include "WeatherAtmosphereV1.h"
#include "Environment.h"
#include "DSUtil.h"
#include <cmath>
// Dedicated DirectSound buffers. Never replaces the current town BGM,
// never accesses the microphone, and follows the user's music/effect volume.
namespace WeatherAudioV1 {
struct Layer {const char* filename;CSound* sound;bool attempted;float gain;};
static Layer layers[]={
 {"FV5WeatherBreeze.wav",NULL,false,0},{"FV5WeatherWind.wav",NULL,false,0},
 {"FV5WeatherRain.wav",NULL,false,0},{"FV5WeatherStorm.wav",NULL,false,0},
 {"FV5WeatherSnow.wav",NULL,false,0},{"FV5BlueMoonBed.wav",NULL,false,0},
 {"FV5SuperMoonBed.wav",NULL,false,0},{"FV5WeatherThunder.wav",NULL,false,0}};
static DWORD tick=0,thunderDue=0;
static bool lit=false;
inline void Clear(){
 for(auto& l:layers){if(l.sound){l.sound->Stop();delete l.sound;l.sound=NULL;}l.attempted=false;l.gain=0;}
 tick=thunderDue=0;lit=false;
}
inline bool Ready(Layer& l){
 if(l.sound)return true;
 if(l.attempted||!g_SoundMng.GetDirectSound())return false;
 l.attempted=true;
 TCHAR path[MAX_PATH]={};
 _sntprintf_s(path,_countof(path),_TRUNCATE,_T("Sound\\%s"),l.filename);
 if(GetFileAttributes(path)==INVALID_FILE_ATTRIBUTES){WriteLog("WEATHER_AUDIO_MISSING %s",l.filename);return false;}
 if(FAILED(g_SoundMng.Create(&l.sound,path,DSBCAPS_LOCSOFTWARE))||!l.sound){l.sound=NULL;return false;}
 return true;
}
inline void Volume(Layer& l,float value){
 if(!l.sound)return;
 LPDIRECTSOUNDBUFFER buffer=l.sound->GetBuffer(0);
 if(buffer)buffer->SetVolume((LONG)WeatherClimateV1::Clamp(2000.f*log10f(value>.00001f?value:.00001f),-10000.f,0.f));
}
inline void Update(HWND window,bool outdoors,WeatherClimateV1::Profile raw,int kind,int moonKind,float moon,float effect,float music){
 const DWORD now=GetTickCount();
 if(tick && now-tick<80u)return;
 const float dt=tick?WeatherClimateV1::Clamp(float(now-tick)/1000.f,0.f,.3f):.08f;tick=now;
 const bool focused=window&&GetForegroundWindow()==window&&!IsIconic(window);
 effect=WeatherClimateV1::Clamp(effect,0,1);music=WeatherClimateV1::Clamp(music,0,1);
 const auto p=WeatherClimateV1::MoonPriority(raw,moon);
 const float w=outdoors&&focused?1.f:0.f;
 const float natural=w*(1.f-moon);
 const float target[7]={
 .12f*natural*(1.f-raw.cloud)*effect,
 .28f*natural*WeatherClimateV1::Clamp(raw.wind-.15f,0,1)*effect,
 .30f*natural*raw.rain*(1.f-raw.rain*.40f)*effect,
 .25f*natural*WeatherClimateV1::Clamp((raw.rain-.60f)*2.5f,0,1)*effect,
 .14f*natural*raw.snow*effect,
 (moonKind==1?.12f*moon*w:0)*music,
 (moonKind==2?.12f*moon*w:0)*music};
 for(unsigned i=0;i<7;++i){
    Layer& l=layers[i];
    l.gain=focused?WeatherClimateV1::Lerp(l.gain,target[i],WeatherClimateV1::Clamp(dt*.85f,0,1)):0;
    if(l.gain>.006f&&Ready(l)){
        Volume(l,l.gain);
        if(!l.sound->IsSoundPlaying())l.sound->Play(0,DSBPLAY_LOOPING);
    }else if(l.sound)l.sound->Stop();
 }
 const bool storm=outdoors&&focused&&kind==WeatherClimateV1::Stormy&&moon<.1f&&effect>0;
 const bool flash=storm&&WeatherAtmosphereV1::StormLight(GetTickCount64())>.04f;
 if(flash&&!lit)thunderDue=now+1400u;
 lit=flash;
 if(!storm){thunderDue=0;if(layers[7].sound)layers[7].sound->Stop();}
 if(thunderDue&&(LONG)(now-thunderDue)>=0){
    thunderDue=0;Layer& t=layers[7];
    if(Ready(t)){Volume(t,.36f*effect);t.sound->Reset();t.sound->Play(0,0);}
 }
}
}
