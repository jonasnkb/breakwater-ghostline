#define _POSIX_C_SOURCE 200809L
#include <mach/mach.h>
#include <stdio.h>
#include <stdlib.h>
#include <assert.h>
#include "context.h"
static int glchecks,frames,inject,failed,simulated;
static GLenum checked(const char*file,int line){
    GLenum e=glGetError();glchecks++;
    if(e){fprintf(stderr,"GL error 0x%x %s:%d frame %d\n",e,file,line,frames);exit(3);}
    if(failed){failed=0;simulated++;return GL_OUT_OF_MEMORY;}
    return 0;
}
static void texture(GLenum target,GLint lod,GLint fmt,GLsizei w,GLsizei h,GLint border,GLenum mode,GLenum type,const void *bytes){
    glTexImage2D(target,lod,fmt,w,h,border,mode,type,bytes);
    if(inject&&w==h&&w>=1024&&!lod){inject=0;failed=1;}
}
#define glTexImage2D texture
#define glGetError() checked(__FILE__,__LINE__)
#include "core.c"
enum { TW=192,TH=144 };
static int keys,reads,pauses,arounds,weather,flashes,batches,renders,replays;
static uintptr_t target(void){return fbo;}
static bool environment(unsigned cmd,void *v){
    if(cmd==RETRO_ENVIRONMENT_SET_HW_RENDER)((struct retro_hw_render_callback*)v)->get_current_framebuffer=target;
    if(cmd==RETRO_ENVIRONMENT_GET_CAN_DUPE)*(bool*)v=false;
    assert(cmd!=RETRO_ENVIRONMENT_SHUTDOWN);return true;
}
static void sampleImage(void){
    static unsigned char pixels[TH][TW][4];
    glBindFramebuffer(GL_FRAMEBUFFER,fbo);glReadPixels(0,0,TW,TH,GL_RGBA,GL_UNSIGNED_BYTE,pixels);
    int hi=0,lo=255;
    for(int y=30;y<TH-30;y+=7)for(int x=30;x<TW-30;x+=7){
        int l=pixels[y][x][1];if(l>hi)hi=l;if(l<lo)lo=l;
    }
    assert(hi-lo>20);glBindFramebuffer(GL_FRAMEBUFFER,0);glGetError();reads++;
}
static void render(const void *p0,unsigned w,unsigned h,size_t pitch){
    assert(p0==RETRO_HW_FRAME_BUFFER_VALID&&w==TW&&h==TH&&pitch==0);
    if(state>=PLAY)assert(loaded==level);
    if(state==PAUSE)pauses++;
    if(state==PLAY&&level==1){weather++;if(frame%679>=352&&frame%679<369)flashes++;}
    if(state==PLAY&&me.dead&&recorded>8&&!skipReplay){replays++;if(me.dead==67)sampleImage();}
    if(!(frames%47))sampleImage();renders++;
}
static size_t sound(const int16_t *d,size_t size){assert(size==735&&d);batches++;return size;}
static void polling(void){}
static int16_t joypad(unsigned a,unsigned b,unsigned c,unsigned id){
    assert(!a&&b==RETRO_DEVICE_JOYPAD&&!c&&id<16);return (keys>>id)&1;
}
static void tick(int key){
    frames++;keys=key;viewW=TW;viewH=TH;retro_run();
    glGetError();assert(!replaying&&gpuReady&&frames==renders&&frames==batches);
}
static void press(int key){inputStep(0);tick(key);}
static void measure(int pass){
    glFinish();glGetError();
    task_vm_info_data_t info;mach_msg_type_number_t n=TASK_VM_INFO_COUNT;
    assert(task_info(mach_task_self(),TASK_VM_INFO,(task_info_t)&info,&n)==KERN_SUCCESS);
    printf("pass=%d map=%d frames=%d rss=%.2f MiB footprint=%.2f MiB\n",pass,level,frames,
           info.resident_size/1048576.,info.phys_footprint/1048576.);fflush(stdout);
}
/* Keep the real match clock, pickups, audio and input active throughout the
   round. Render one frame per simulated second, plus replay transitions. */
static void nightSession(void){
    total=8;skill=2;lengthId=2;limit=50;team=0;level=1;
    primary=HAVOC;newMatch();
    int k=0;
    for(;k<36121&&state==PLAY;k++){
        int buttons=(k%270<235?UP:DOWN)|(k%170<119?RIGHT:LEFT)
              |(k%280<205?R:B)|(k%370<126?L:0)|(k%100<40?Y:A)
              |(k%275>247?X:0)|(k%161==0?L2:0)|(k%576==0?R2:0)
              |(k%700<34?SELECT:0);
        if(k%920==900)buttons=B;
        int died=me.dead;
        if(k%60==0||died==67||died==1||died==RESPAWN)tick(buttons);
        else {
            inputStep(buttons);
            sound_mix_stereo(stereo,735,state<PLAY||state==RESULTS,level);
        }
        assert(!quitting&&gpuReady&&canWalk(me.x,me.y));
        if(died==1&&!me.dead)arounds++;
        if(!(k%3600))measure(k);
    }
    assert(state==RESULTS&&k>15000&&arounds>0&&replays>0);
    printf("Night Watch complete after %d simulation ticks, %d deaths.\n",k,me.deaths);
    tick(0);sampleImage();measure(k);
}
int main(int argc,char**argv){
    int passes=argc>1?atoi(argv[1]):20;
    assert(context(TW,TH));
    retro_set_environment(environment);retro_set_input_state(joypad);retro_set_input_poll(polling);
    retro_set_audio_sample_batch(sound);retro_set_video_refresh(render);retro_init();assert(retro_load_game(NULL));
    hw.context_reset();assert(gpuReady);glGetError();
    rng=891;total=8;measure(-1);
    if(argc>1&&!strcmp(argv[1],"night"))nightSession();
    for(int i=0;i<passes;i++){
        int next=(i+1)%4;
        team=i/4%4;
        press(DOWN);press(A);assert(state==MAPS);
        if((selected^next)&1)press(RIGHT);
        if((selected^next)&2)press(DOWN);
        assert(selected==next);
        if(argc>2)inject=1;
        press(START);assert(level==next&&loaded==next&&state==PLAY);sampleImage();
        startTicks=3;
        if(level==1)frame+=((335-frame%679)+679)%679;
        for(int j=0;j<39;j++){ if(j%8==0)tick(j<25?RIGHT:UP);else inputStep(j<25?RIGHT:UP);}
        assert(recorded>8&&!me.dead);
        press(START);assert(state==PAUSE);int t=timer;sampleImage();
        press(DOWN);press(A);assert(state==GUIDE);press(B);assert(state==PAUSE&&t==timer);
        press(B);assert(state==PLAY);tick(0);
        /* Trigger the same deterministic replay state on each map. */
        killer=1;me.dead=RESPAWN;me.hp=0;me.deaths++;
        int hist=recorded;
        for(int j=0;j<RESPAWN;j++){
            if(j==35){
                press(START);assert(state==PAUSE);
                int remain=me.dead;tick(0);press(B);assert(me.dead==remain);j++;
            }
            if(j%18==0||j==37||j==104)tick(0);else inputStep(0);if(me.dead)assert(recorded==hist);
        }
        assert(state==PLAY&&!me.dead&&me.hp==100);sampleImage();arounds++;
        press(START);press(UP);press(A);assert(state==HOME&&!menu);measure(i);
        if(argc>3&&i%4==3){
            hw.context_destroy();glGetError();releaseContext();
            assert(context(TW,TH));hw.context_reset();assert(gpuReady);glGetError();
        }
    }
    hw.context_destroy();glGetError();releaseContext();retro_unload_game();retro_deinit();
    printf("Done frames=%d checks=%d reads=%d pauseFrames=%d replayFrames=%d respawns=%d nightFrames=%d lightningFrames=%d syntheticTextureFailures=%d\n",frames,glchecks,reads,pauses,replays,arounds,weather,flashes,simulated);
}
