/* Extended CPU test. Step the simulation, weather, HUD and stereo mix on every
   tick. Device and GL tests are separate from this deterministic regression. */
#define main check_main
#include "check.c"
#undef main
int main(void) {
    retro_init();retro_reset();
    rng=20261212;level=1;skill=2;lengthId=3;limit=50;
    int count=0,longest=0,respawns=0;
    for (int round=0;round<4;round++) {
        primary=round;team=round==3?3:0;total=round==0?2:8;
        newMatch();int n=0;
        while(state==PLAY && n<54121) {
            int k=n++;
            int buttons=k%280<210?UP:DOWN;
            buttons|=k%200<145?RIGHT:LEFT;
            if(k%380<130)buttons|=L;
            if(k%250<184)buttons|=R;
            if(k%307<20)buttons|=X;
            if(k%757==4)buttons=B;
            if(k%207==0)buttons|=L2;
            if(k%630==0)buttons|=R2;
            if(k%301<35)buttons|=SELECT;
            int died=me.dead;
            inputStep(buttons);
            if(died==1 && !me.dead)respawns++;
            CHECK(!quitting && (state==PLAY||state==RESULTS));
            CHECK(isfinite(me.a)&&canWalk(me.x,me.y));
            CHECK(recorded<=HISTORY&&writeHead>=0&&writeHead<HISTORY);
            CHECK(nearDrop>=-1&&nearDrop<COUNT(drops));
            checkMixer();
            memset(fb,0,sizeof fb);hudBlit=true;
            float ca=cosf(me.a),sa=sinf(me.a),f=277+zoom*gear[me.weapon].zoom;
            atmosphere(ca,sa,f,180,.86f);
            if(state==RESULTS)results(true);
            else if(me.dead && recorded>8 && !skipReplay)replayHUD(me.dead);
            else {groundMarkers(ca,sa,f,180,.86f);HUD();}
            hudBlit=false;
            count++;
        }
        CHECK(state==RESULTS);
        if(n>longest)longest=n;
        printf("Night Watch %s, %d veteran bot%s, %d ticks, %.1f seconds including countdown, leading score %d\n",modes[team],total-1,total==2?"":"s",n,n/60.,team?iMax(score[0],score[1]):p[standings[0]].kills);
        fflush(stdout);
    }
    CHECK(respawns>0 && longest>=18121);
    printf("OK. %d complete game, stereo, weather and interface ticks, %d respawns, longest %d ticks.\n",count,respawns,longest);
    retro_deinit();
}
