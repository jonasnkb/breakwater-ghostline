/* Optional desktop preview of the same code, with keyboard equivalents. */
#include <SDL3/SDL.h>
#include "core.c"
#include "context.h"
int main(int argc,char **argv){
    bool check=(argc==2&&!strcmp("--test",argv[1]));
    if(!SDL_Init(SDL_INIT_VIDEO|SDL_INIT_AUDIO))return 1;
    SDL_Window *window=NULL;
    SDL_GLContext macGL=NULL;
    if(check){if(!context(1024,768))return 2;}
    else{
        SDL_GL_SetAttribute(SDL_GL_CONTEXT_MAJOR_VERSION,2);
        SDL_GL_SetAttribute(SDL_GL_CONTEXT_MINOR_VERSION,1);
        SDL_GL_SetAttribute(SDL_GL_DEPTH_SIZE,24);
        SDL_GL_SetAttribute(SDL_GL_DOUBLEBUFFER,1);
        window=SDL_CreateWindow("Breakwater Ghostline",1024,768,SDL_WINDOW_OPENGL);
        if(!window||!(macGL=SDL_GL_CreateContext(window))){fprintf(stderr,"%s\n",SDL_GetError());return 2;}
        SDL_GL_SetSwapInterval(1);
    }
    retro_init();
    if(!check){
        char *base=SDL_GetPrefPath("Breakwater","Ghostline");
        if(base){initPacks(base);SDL_free(base);}else packFileError=true;
    }
    retro_reset();gpuInit();if(!gpuReady)return 3;
    SDL_AudioSpec spec={SDL_AUDIO_S16,2,44100};
    SDL_AudioStream *stream=SDL_OpenAudioDeviceStream(SDL_AUDIO_DEVICE_DEFAULT_PLAYBACK,&spec,NULL,NULL);
    if(stream)SDL_ResumeAudioStreamDevice(stream);
    Uint64 next=SDL_GetTicksNS();
    unsigned k=0;
    int esc=0;
    while(!quitting){
        SDL_Event e;
        while(SDL_PollEvent(&e)){
            if(e.type==SDL_EVENT_QUIT)quitting=1;
            if(!check&&e.type==SDL_EVENT_WINDOW_FOCUS_LOST&&state==PLAY){pauseRow=0;state=PAUSE;}
        }
        const bool *kb=SDL_GetKeyboardState(NULL);
#define MAP(name,val) (kb[SDL_SCANCODE_##name]?(val):0)
        int b=MAP(LEFT,LEFT)|MAP(RIGHT,RIGHT)|MAP(UP,UP)|MAP(DOWN,DOWN)|
            MAP(W,UP)|MAP(S,DOWN)|MAP(A,Y)|MAP(D,A)|MAP(RETURN,A)|
            MAP(LSHIFT,B)|MAP(BACKSPACE,X)|MAP(X,X)|MAP(R,X)|MAP(SPACE,R)|MAP(LCTRL,L)|MAP(Z,L)|
            MAP(TAB,SELECT)|MAP(P,START)|MAP(B,B)|MAP(Q,L2)|MAP(E,R2);
#undef MAP
        /* Hold one mapping until key-up so one Esc press pauses only once. */
        if(!kb[SDL_SCANCODE_ESCAPE])esc=0;
        else if(!esc)esc=state==PLAY?START:B;
        b|=esc;
        if(check){
            b=k==6?A:k>130?(R|UP|LEFT):0;
            if(k==145)b|=L2;
            if(k==194)b|=R2;
        }
        inputStep(b);
        if(!check||k==0||k==10||k==160||k==201){
            gpuRender(check?fbo:0,1024,768);
            if(!check&&!SDL_GL_SwapWindow(window))return 4;
            if(check)glFinish();
            if(glGetError())return 6;
        }
        sound_mix_stereo(stereo,735,state<PLAY||state==RESULTS,level);
        if(stream&&SDL_GetAudioStreamQueued(stream)<5*(int)sizeof stereo)
            SDL_PutAudioStreamData(stream,stereo,sizeof stereo);
        k++;
        if(check&&k>=240){printf("Ghostline: %u steps, game=%d, audio=%d\n",k,state==PLAY,stream!=NULL);break;}
        if(check)continue;
        next+=16666667;
        Uint64 now=SDL_GetTicksNS();
        if(now<next)SDL_DelayPrecise(next-now);
        else if(now-next>50000000)next=now;
    }
    bool ok=!check||(k==240&&state==PLAY&&stream);
    if(stream)SDL_DestroyAudioStream(stream);
    gpuDestroy();retro_deinit();
    if(check)releaseContext();
    else{SDL_GL_DestroyContext(macGL);SDL_DestroyWindow(window);}
    SDL_Quit();
    return ok?0:7;
}
