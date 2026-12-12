/* BREAKWATER — original offline game for the TrimUI Brick. */
#if defined(__APPLE__) && !defined(_DARWIN_C_SOURCE)
#define _DARWIN_C_SOURCE 1
#endif
#define _POSIX_C_SOURCE 200809L
#include "libretro.h"
#include "game.h"
#include "draw.h"
#include "ui.h"
#include "weather.h"
#include <time.h>
#include "gpu.h"
static retro_environment_t env;
static retro_video_refresh_t video;
static retro_audio_sample_batch_t batch;
static retro_audio_sample_t audio;
static retro_input_poll_t poll;
static retro_input_state_t joy;
static int16_t stereo[1470];
static bool duplicate;
/* Keep input, sound and the game clock at 60 Hz. Reuse intervening video
   frames only after sustained pressure, with hysteresis for stable pacing. */
static int halfRate;
static int samples,late,headroom;
static void adaptGPU(double ms){
    if(ms>12.2){late+=2;headroom=0;}
    else {late=iMax(0,late-1);headroom=ms<7.9?headroom+1:iMax(0,headroom-4);}
    if(late>=6){
        if(viewW>512)viewW-=128;
        else if(duplicate)halfRate=1;
        late=headroom=0;
    }else if(headroom>=22){
        if(halfRate)halfRate=0;
        else if(viewW<1024)viewW+=128;
        headroom=late=0;
    }
    viewH=viewW*3/4;
}
static double timeMS(void){
    struct timespec ts;
    if(clock_gettime(CLOCK_MONOTONIC,&ts))return 0;
    return ts.tv_sec*1000.+ts.tv_nsec*.000001;
}
void retro_set_environment(retro_environment_t cb){
    env=cb;bool ok=true;env(RETRO_ENVIRONMENT_SET_SUPPORT_NO_GAME,&ok);
}
void retro_set_video_refresh(retro_video_refresh_t cb){video=cb;}
void retro_set_audio_sample(retro_audio_sample_t cb){audio=cb;}
void retro_set_audio_sample_batch(retro_audio_sample_batch_t cb){batch=cb;}
void retro_set_input_poll(retro_input_poll_t cb){poll=cb;}
void retro_set_input_state(retro_input_state_t cb){joy=cb;}
void retro_init(void){initPacks(getenv("GHOSTLINE_SAVE_DIR"));route();sound_init();rng^=(uint32_t)time(NULL);if(!rng)rng=799;}
void retro_deinit(void){}
unsigned retro_api_version(void){return RETRO_API_VERSION;}
void retro_get_system_info(struct retro_system_info *info){
    *info=(struct retro_system_info){"Breakwater Ghostline","1.2","",false,false};
}
void retro_get_system_av_info(struct retro_system_av_info *info){
    *info=(struct retro_system_av_info){{hardware?viewW:W,hardware?viewH:H,hardware?1024:W,hardware?768:H,4.f/3.f},{60.0,44100.0}};
}
void retro_set_controller_port_device(unsigned port,unsigned device){(void)port;(void)device;}
void retro_reset(void){
    clearPending();state=HOME;frame=0;lastpad=0xffff;menu=0;quitting=0;
    halfRate=0;samples=late=headroom=0;
    viewW=768;viewH=576;resetView();
}
size_t retro_serialize_size(void){return 0;}
bool retro_serialize(void *out,size_t size){(void)out;(void)size;return false;}
bool retro_unserialize(const void *in,size_t size){(void)in;(void)size;return false;}
void retro_cheat_reset(void){}
void retro_cheat_set(unsigned index,bool enabled,const char *code){(void)index;(void)enabled;(void)code;}
bool retro_load_game(const struct retro_game_info *game){
    (void)game;
    enum retro_pixel_format fmt=RETRO_PIXEL_FORMAT_XRGB8888;
    if(!env(RETRO_ENVIRONMENT_SET_PIXEL_FORMAT,&fmt))return false;
    duplicate=false;env(RETRO_ENVIRONMENT_GET_CAN_DUPE,&duplicate);
    hw=(struct retro_hw_render_callback){
        .context_type=RETRO_HW_CONTEXT_OPENGLES2,.context_reset=gpuInit,
        .context_destroy=gpuDestroy,.depth=true,.bottom_left_origin=true
    };
    hardware=env(RETRO_ENVIRONMENT_SET_HW_RENDER,&hw);
    retro_reset();return hardware;
}
bool retro_load_game_special(unsigned type,const struct retro_game_info *info,size_t count){
    (void)type;(void)info;(void)count;return false;
}
void retro_unload_game(void){}
unsigned retro_get_region(void){return RETRO_REGION_NTSC;}
void *retro_get_memory_data(unsigned id){(void)id;return NULL;}
size_t retro_get_memory_size(unsigned id){(void)id;return 0;}
void retro_run(void){
    poll();int keys=0;
    for(int id=0;id<14;id++)if(joy(0,RETRO_DEVICE_JOYPAD,0,id))keys|=1<<id;
    int prev=state;
    inputStep(keys);
    if(quitting){env(RETRO_ENVIRONMENT_SHUTDOWN,NULL);return;}
    bool reuse=state==PLAY?(halfRate&&frame%2):(!tap&&(state!=HOME||frame%3));
    {
        if(!gpuReady||!hw.get_current_framebuffer){env(RETRO_ENVIRONMENT_SHUTDOWN,NULL);return;}
        if(duplicate&&prev==state&&frame>1&&reuse)video(NULL,viewW,viewH,0);
        else{
            bool sample=prev==PLAY&&state==PLAY&&!(++samples%12);
            double start=sample?timeMS():0;
            gpuRender((GLuint)hw.get_current_framebuffer(),viewW,viewH);
            if(sample)glFinish();
            double elapsed=sample?timeMS()-start:0;
            video(RETRO_HW_FRAME_BUFFER_VALID,viewW,viewH,0);
            if(sample)adaptGPU(elapsed);
        }
    }
    sound_mix_stereo(stereo,735,state<PLAY||state==RESULTS,level);
    if(batch)batch(stereo,735);
    else if(audio)for(int i=0;i<735;i++)audio(stereo[2*i],stereo[2*i+1]);
}
