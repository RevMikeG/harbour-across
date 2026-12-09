// SPDX-License-Identifier: MPL-2.0
#include <espeak-ng/speak_lib.h>
#include <atomic>
#include <mutex>
#include <vector>
#include <string>
#include <cstring>
#include <cstdlib>
#include <cstdint>
#include <cmath>
#include <algorithm>
#define EXPORT __attribute__((visibility("default")))
namespace {
std::mutex lock;
std::atomic<bool> cancelled{false};
std::vector<int16_t> pcm;
int rate=0;
bool overflow=false;
std::string languages;
std::string currentData;
int callback(short *wav,int count,espeak_EVENT*) {
    if(cancelled.load()) return 1;
    if(wav && count>0) {
        const size_t limit=std::min<size_t>(size_t(rate)*300,19999999);
        if(pcm.size()>limit || size_t(count)>limit-pcm.size()) {overflow=true;return 1;}
        try {pcm.insert(pcm.end(),wav,wav+count);}
        catch(...) {overflow=true;return 1;}
    }
    return 0;
}
bool init(const char *data) {
    if(!data||!*data)return false;
    if(rate>0 && currentData==data)return true;
    if(rate>0)espeak_Terminate();
    rate=espeak_Initialize(AUDIO_OUTPUT_SYNCHRONOUS,0,data,espeakINITIALIZE_DONT_EXIT);
    if(rate<=0){rate=0;return false;}
    currentData=data;
    espeak_SetSynthCallback(callback);
    return true;
}
}
extern "C" {
EXPORT const char *across_espeak_languages(const char *data) {
    std::lock_guard<std::mutex> guard(lock);
    try {
        languages.clear();
        if(!init(data))return "";
        const espeak_VOICE **voices=espeak_ListVoices(nullptr);
        if(!voices)return "";
        for(;*voices;++voices) {
            const char *p=(*voices)->languages;
            if(!p)continue;
            while(*p) {
                ++p;
                std::string lang(p);
                if(!lang.empty()) {languages+=lang;languages+='\n';}
                p+=lang.size()+1;
            }
        }
        return languages.c_str();
    } catch(...) {return "";}
}
EXPORT void lingua_tts_prepare(){cancelled.store(false);}
EXPORT void lingua_tts_cancel(){cancelled.store(true);}
EXPORT void lingua_tts_free(void *p){std::free(p);}
EXPORT void across_espeak_shutdown(){
    std::lock_guard<std::mutex> guard(lock);
    if(rate>0)espeak_Terminate();
    rate=0;currentData.clear();pcm.clear();
}
EXPORT int lingua_tts_generate(const char *language,const char *,const char *data,
    const char *text,int,float speed,int16_t **out,int *count,int *sampleRate) {
    if(!out||!count||!sampleRate)return -1;
    *out=nullptr;*count=0;*sampleRate=0;
    if(!language||!text||!*text||!std::isfinite(speed))return -1;
    std::lock_guard<std::mutex> guard(lock);
    try {
        if(cancelled.load())return -2;
        if(!init(data))return -3;
        espeak_VOICE voice{};voice.languages=language;
        if(espeak_SetVoiceByProperties(&voice)!=EE_OK)return -3;
        int wpm=int(175*std::max(0.5f,std::min(2.0f,speed)));
        if(espeak_SetParameter(espeakRATE,wpm,0)!=EE_OK)return -4;
        pcm.clear();overflow=false;
        auto rc=espeak_Synth(text,std::strlen(text)+1,0,POS_CHARACTER,0,
                            espeakCHARS_UTF8|espeakENDPAUSE,nullptr,nullptr);
        espeak_Synchronize();
        if(cancelled.load())return -2;
        if(rc!=EE_OK||overflow||pcm.empty())return -4;
        auto p=static_cast<int16_t*>(std::malloc(pcm.size()*sizeof(int16_t)));
        if(!p)return -6;
        std::memcpy(p,pcm.data(),pcm.size()*sizeof(int16_t));
        *out=p;*count=int(pcm.size());*sampleRate=rate;return 0;
    }catch(...){return -7;}
}
}
