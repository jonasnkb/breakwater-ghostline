/* BREAKWATER GHOSTLINE — fixed step arena simulation. World units are grid cells. */
#include <stdio.h>
#include <stdint.h>
#include <math.h>
#include <stdbool.h>
#include <string.h>
#include <stdlib.h>
#include "assets.h"
#include "sound.h"

#define PI 3.14159265f
#define TAU (2*PI)
#define DT (1.f/60.f)
#define COUNT(x) ((int)(sizeof(x)/sizeof *(x)))
enum { B=1, Y=2, SELECT=4, START=8, UP=16, DOWN=32, LEFT=64, RIGHT=128,
       A=256, X=512, L=1024, R=2048, L2=4096, R2=8192 };
enum { HOME, GUIDE, MAPS, OPTIONS, KITS, ARMORY, LOADOUTS, EDIT_PACK, NAME_PACK, PLAY, PAUSE, RESULTS };
enum { MAXP=8, CLIP=30, RELOAD=63, RESPAWN=105 };
enum { WAVE, RIPTIDE, HAVOC, LYNX, GEAR_COUNT };
typedef struct {
    const char *name,*style;
    int capacity,delay,power;
    float zoom,run;
} Gear;
static const Gear gear[GEAR_COUNT]={
    {"WAVE","ALL-ROUND",30,7,34,125,1.f},
    {"RIPTIDE","RAPID",42,4,21,79,1.08f},
    {"HAVOC","TRIPLE BURST",24,4,39,158,.98f},
    {"LYNX","PRECISION",9,28,92,292,.92f}
};
static int primary,spare,spareAmmo,swapTimer,pickupTicks,nearDrop=-1,burstLeft,award,awardTicks;
static const char *bonus;
static int lastX;
static int state, returning, quitting, lastpad, pad, tap, menu, pauseRow;
static int level,kit,selected,option,zone=-1,zoneCount,owner=-1,zoneChange;
static int slide,slideCD,scanCD,pulse;
static float vx,vy,slideX,slideY,sprintBlend;
static const char *venues[]={"PIER 17","NIGHT WATCH","SØNDERBY","AL MINA"};
static const char *regions[]={"FREIGHT TERMINAL","NORTH SEA","DENMARK","MIDDLE EAST"};
static const char *modes[]={"DEATHMATCH","TEAM DM","LOCKDOWN","RECOVERY"};
static const char *classes[]={"STORM","GHOST","ANCHOR"};
#include "packs.h"
static int team=0, skill=1, total=6, limit=20, sensitivity=1, lengthId=1, assistOn=1;
static const int minutes[]={3,5,10,15};
static void setMode(int step){
    team=(team+step+COUNT(modes))%COUNT(modes);
    if(team&&(total&1))total++;
}
static int frame, timer, startTicks, score[2], champion, endTicks, standings[MAXP];
static float zoom, recoil, walk, pace, hurtAngle, turnVel;
static int hitTicks, killTicks, multi, chain, radar, boost, lastTarget, pivot, reload, killer;
static const char *names[]={"YOU","VIPER","ROOK","TALON","ECHO","KILO","NOVA","BOLT"};
static const char *difficulty[]={"RECRUIT","NORMAL","VETERAN"};
static const char *sensName[]={"LOW","NORMAL","HIGH"};
typedef struct {
    float x,y,a,anim,hp;
    int kills,deaths,streak,best,cool,dead,shield,hurt,flash,mag,noise;
    int goal,next,target,think,react,burst,dir,swap,weapon;
} Player;
static Player p[MAXP];
#define me p[0]
/* Rewind only the picture. The actual match, respawn timer and bots keep running. */
enum { HISTORY=84, GROUND=3 };
static Player tape[HISTORY][MAXP];
static int writeHead,recorded;
static bool replaying,skipReplay;
typedef struct {float x,y;int type,ttl,wait;} Drop;
static Drop drops[16];
static unsigned nextDrop;
static int revenge=-1,roundFirst,matchXP;
typedef struct {float x,y;int side,ttl;} Tag;
static Tag tags[24];
static unsigned tagHead;
static int tagNotice,tagDenied;
static void recordTick(void){
    if(me.dead)return;
    memcpy(tape[writeHead],p,sizeof p);writeHead=(writeHead+1)%HISTORY;
    if(recorded<HISTORY)recorded++;
}
typedef struct {int src,dst,left;} Elim;
static Elim feed[3];
/* The visual effects use their own seed and a fixed size buffer, so they
   never influence the match or allocate during play. */
typedef struct {float x,y,h,vx,vy,vh; int left;} Spark;
static Spark sparks[88];
static unsigned sparkHead,visualSeed=1;
static float sparkRand(void){
    visualSeed=1664525u*visualSeed+1013904223u;
    return (visualSeed>>16)/65536.f;
}
static void scatter(float x,float y,float h,int n){
    for(int k=0;k<n;k++){
        float speed=n>10?.078f:.041f;
        sparks[sparkHead++%COUNT(sparks)]=(Spark){x,y,h,(sparkRand()-.5f)*speed,
            (sparkRand()-.5f)*speed,sparkRand()*speed-.011f,5+(int)(sparkRand()*(n>10?21:10))};
    }
}
static uint32_t rng=0x13ba38du;
static uint32_t rnd(void){rng^=rng<<13; rng^=rng>>17; rng^=rng<<5; return rng;}
static float unit(void){return (rnd()&65535)/65536.f;}
static inline int iMax(int a,int b){return a>b?a:b;}
static inline int iMin(int a,int b){return a<b?a:b;}
static inline float cap(float v,float a,float b){return v<a?a:(v>b?b:v);}
static inline float sq(float x){return x*x;}
static inline float wrap(float a){while(a>PI)a-=TAU; while(a<-PI)a+=TAU;return a;}
static inline void dec(int *x){if(*x>0)--*x;}
static inline float d2(Player *a,Player *b){return sq(a->x-b->x)+sq(a->y-b->y);}
static inline int cell(float x,float y){return (int)y*NX+(int)x;}
static inline int tile(Player *a){return cell(a->x,a->y);}
static inline bool friendly(int i,int j){return team && i%2==j%2;}
static inline int points(int i){return team?score[i%2]:p[i].kills;}
static inline bool solid(int c){return (unsigned)c>=CELLS||terrain[c]!='.';}
static inline bool cover(int c){return (unsigned)c>=CELLS||height[c]>.80f;}
static inline float face(Player *a,Player *b){return atan2f(b->y-a->y,b->x-a->x);}
static inline float cx(int c){return c%NX+.5f;}
static inline float cy(int c){return c/NX+.5f;}
/* Bounded flood fill, with a precomputed next step for every pair of free cells. */
static short nextCell[CELLS][CELLS],openCell[CELLS];
static int nopen;
static void route(void){
    terrain=levels[level];height=heights[level];
    int q[CELLS],dirs[4]={-NX,1,NX,-1};
    memset(nextCell,-1,sizeof nextCell);nopen=0;
    for(int t=0;t<CELLS;t++)if(!solid(t)){
        int head=0,tail=1;q[0]=t;openCell[nopen++]=t;
        nextCell[t][t]=t;
        while(head<tail){
            int a=q[head++];
            for(int j=0;j<4;j++){
                int b=a+dirs[j];
                if(!solid(b)&&nextCell[t][b]<0){q[tail++]=b;nextCell[t][b]=a;}
            }
        }
    }
}
static bool visible(float x,float y,float ex,float ey){
    if(x<0||y<0||ex<0||ey<0||x>=NX||y>=NY||ex>=NX||ey>=NY)return false;
    int t=cell(x,y),end=cell(ex,ey),dx=ex>=x?1:-1,dy=ey>=y?NX:-NX;
    float ax=1.f/(fabsf(ex-x)+1e-8f),ay=1.f/(fabsf(ey-y)+1e-8f);
    float tx=dx>0?((int)x+1-x)*ax:(x-(int)x)*ax;
    float ty=dy>0?((int)y+1-y)*ay:(y-(int)y)*ay;
    for(int k=0;t!=end&&k<NX+NY;k++){
        if(tx<ty){t+=dx;tx+=ax;}else{t+=dy;ty+=ay;}
        if(cover(t))return false;
    }
    return t==end;
}
static bool sees(Player *a,Player *b){return visible(a->x,a->y,b->x,b->y);}
static bool canWalk(float x,float y){
    const float r=.20f;
    if(x<r||y<r||x>=NX-r||y>=NY-r)return false;
    return !solid(cell(x-r,y-r))&&!solid(cell(x+r,y-r))&&
           !solid(cell(x-r,y+r))&&!solid(cell(x+r,y+r));
}
static void move(Player *a,float vx,float vy){
    float x=a->x+vx*DT,y=a->y+vy*DT;
    if(canWalk(x,a->y))a->x=x;
    if(canWalk(a->x,y))a->y=y;
    a->anim+=sqrtf(vx*vx+vy*vy)*DT*3.1f;
}
static void resetView(void){
    walk=zoom=recoil=pace=turnVel=vx=vy=sprintBlend=0;
    slide=slideCD=pulse=0;
    pickupTicks=swapTimer=burstLeft=awardTicks=recorded=writeHead=0;
    nearDrop=-1;skipReplay=false;
    spare=reserveFor(primary,secondary);spareAmmo=gear[spare].capacity;
    hitTicks=killTicks=multi=chain=boost=radar=reload=pivot=0;
}
static void spawn(int i){
    if(!i&&queuedPack>=0){applyPack();scanCD=0;}
    Player *a=&p[i];
    int k=a->kills,d=a->deaths,b=a->best;
    *a=(Player){.hp=100,.kills=k,.deaths=d,.best=b,.mag=CLIP,.target=-1,
          .goal=-1,.next=-1,.dir=(rnd()%2)?1:-1,.shield=i?42:81,.think=8+i*2};
    a->weapon=i?(i+level+d)%GEAR_COUNT:primary;
    a->mag=gear[a->weapon].capacity;
    /* Keep a respawn away from immediate enemy sight lines. */
    float best=-1e9f;
    for(int n=0;n<40;n++){
        int c=openCell[rnd()%nopen];
        float x=cx(c),y=cy(c),closest=99,penalty=0;
        for(int j=0;j<total;j++)if(i!=j&&p[j].hp>0){
            float dist=sq(x-p[j].x)+sq(y-p[j].y);
            if(dist<closest)closest=dist;
            if(!friendly(i,j)&&dist<81&&visible(x,y,p[j].x,p[j].y))penalty+=18;
        }
        float weight=fminf(closest,45)-penalty+unit()*11;
        if(weight>best){a->x=x;a->y=y;best=weight;}
    }
    float longest=-1;
    for(int n=0;n<16;n++){
        float f=n*PI/8,dx=cosf(f),dy=sinf(f),s=.25f;
        while(s<14&&!solid(cell(a->x+dx*s,a->y+dy*s)))s+=.25f;
        float w=s+((NX*.5f-a->x)*dx+(NY*.5f-a->y)*dy)*.34f+unit();
        if(w>longest){a->a=wrap(f);longest=w;}
    }
    if(!i){
        /* An authored first sightline on entry. Respawns are always dynamic. */
        static const float entry[4][3]={{8.5f,12.25f,-.24f},{16.5f,12.93f,3.04f},
            {19.48f,12.36f,-2.91f},{18.39f,12.73f,2.63f}};
        if(startTicks&&!d&&canWalk(entry[level][0],entry[level][1])){
            a->x=entry[level][0];a->y=entry[level][1];a->a=entry[level][2];
        }
        resetView();
    }

}
static void sortScores(void){
    for(int i=0;i<total;i++){
        int j=i;
        while(j>0){
            int q=standings[j-1];
            if(p[q].kills>p[i].kills || (p[q].kills==p[i].kills&&p[q].deaths<=p[i].deaths))break;
            standings[j]=q;j--;
        }
        standings[j]=i;
    }
}
static void finish(int who){
    state=RESULTS;endTicks=0;champion=who;sortScores();
    sound_play(who<0?S_BEEP:who==0||friendly(who,0)?S_WIN:S_LOSE,.87f);
}
static int scanTime(void){return (kit==1?540:840)*(perk==RELAY?3:4)/4;}
static int slideTime(void){return (kit==0?78:110)*(perk==FOCUS?3:4)/4;}
static bool inZone(Player *a){
    return !a->dead && sq(a->x-cx(zone))+sq(a->y-cy(zone))<4.f &&
        visible(a->x,a->y,cx(zone),cy(zone));
}
static void rotateZone(void){
    int best=-1;
    float high=-1e9f;
    for(int i=0;i<nopen;i++){
        int c=openCell[i],space=0;
        float x=cx(c),y=cy(c);
        for(int j=-1;j<2;j++)for(int k=-1;k<2;k++)
            space+=!solid(c+j*NX+k);
        float w=space*.7f-(sq(x-15.5f)+sq(y-12.5f))*.022f;
        if(zone<0)w-=sq(x-15.5f)+sq(y-12.5f);
        else w+=unit()*3.5f+fminf(120,sq(x-cx(zone))+sq(y-cy(zone)))*.07f;
        if(w>high){high=w;best=c;}
    }
    zone=best;zoneCount=0;owner=-1;zoneChange=1800;
    for(int i=1;i<total;i++)p[i].goal=p[i].next=-1;
}
static void holdZone(void){
    if(!--zoneChange){rotateZone();sound_play(S_BEEP,.52f);}
    int teams=0;
    for(int i=0;i<total;i++)if(inZone(p+i))teams|=1<<(i%2);
    int now=teams-1;
    if(now!=owner){owner=now;zoneCount=0;}
    if((now==0||now==1)&&++zoneCount==60){
        zoneCount=0;score[now]++;
        if(score[now]>=limit)finish(now);
    }
}
static void placeCases(void){
    memset(drops,0,sizeof drops);nextDrop=0;
    const int anchors[3][2]={{8,7},{21,16},{15,12}};
    for(int i=0;i<GROUND;i++){
        float best=1e9f;
        for(int j=0;j<nopen;j++){
            int c=openCell[j];float x=cx(c),y=cy(c);
            float cost=sq(x-anchors[i][0])+sq(y-anchors[i][1]);
            if(cost<best){
                best=cost;drops[i]=(Drop){x,y,(primary+i+1)%GEAR_COUNT,1,0};
            }
        }
    }
}
static void groundTick(void){
    float best=1.42f*1.42f;
    int nearby=-1;
    for(int k=0;k<COUNT(drops);k++){
        Drop *d=drops+k;
        if(!d->ttl)continue;
        if(k>=GROUND&&!--d->ttl)continue;
        dec(&d->wait);
        if(me.dead||d->wait)continue;
        if(d->type==me.weapon&&me.mag==gear[me.weapon].capacity)continue;
        float dst=sq(me.x-d->x)+sq(me.y-d->y);
        if(dst<best&&visible(me.x,me.y,d->x,d->y)){
            best=dst;nearby=k;
        }
    }
    if(nearDrop!=nearby)pickupTicks=0;
    nearDrop=nearby;
}
static void collectTags(void){
    dec(&tagNotice);
    for(int k=0;k<COUNT(tags);k++){
        Tag *t=tags+k;
        if(!t->ttl||!--t->ttl)continue;
        int closest=-1;float minD=.77f*.77f;
        for(int i=0;i<total;i++)if(!p[i].dead){
            float d=sq(p[i].x-t->x)+sq(p[i].y-t->y);
            if(d<minD&&visible(p[i].x,p[i].y,t->x,t->y)){minD=d;closest=i;}
        }
        if(closest<0)continue;
        t->ttl=0;
        bool deny=t->side==closest%2;
        if(!closest){tagNotice=70;tagDenied=deny;matchXP+=deny?25:75;sound_play(S_BEEP,.64f);}
        if(!deny&&++score[closest%2]>=limit){finish(closest);return;}
    }
}
static void equipNow(int type,int ammo){
    me.weapon=type;me.mag=ammo;swapTimer=15;
    reload=burstLeft=pickupTicks=0;me.cool=0;
    sound_play(S_SELECT,.69f);
}
static void newMatch(void){
    clearPending();route();scanCD=0;zone=-1;roundFirst=1;revenge=-1;matchXP=tagNotice=tagHead=0;memset(tags,0,sizeof tags);placeCases();
    if(team==2)rotateZone();
    memset(sparks,0,sizeof sparks);
    memset(p,0,sizeof p); memset(feed,0,sizeof feed); score[0]=score[1]=0;
    startTicks=121;timer=3600*minutes[lengthId];state=PLAY;champion=-1;
    for(int i=0;i<total;i++)spawn(i);
    sortScores();
}
static void damage(int i,int j,float amount){
    Player *a=p+i,*v=p+j;
    if(v->shield||v->dead||a->dead||friendly(i,j))return;
    if(!j&&kit==2)amount*=.82f;
    v->hp-=amount;v->hurt=180;
    if(!i){hitTicks=9; sound_play(S_HIT,.75f);}
    if(j&&(!i||v->hp<=0))scatter(v->x,v->y,v->hp>0?.84f:.58f,v->hp>0?6:26);
    if(!j){hurtAngle=face(v,a);sound_play(S_HURT,.58f);}
    if(v->hp>0)return;
    int stopped=v->streak;
    if(j){
        int slot=GROUND+nextDrop++%(COUNT(drops)-GROUND);
        if(nearDrop==slot){pickupTicks=0;nearDrop=-1;}
        drops[slot]=(Drop){v->x,v->y,v->weapon,1200,0};
    }else{
        nearDrop=-1;pickupTicks=0;revenge=i;
        if(recorded) tape[(writeHead+HISTORY-1)%HISTORY][i].flash=3;
    }
    v->hp=0;v->deaths++;v->dead=RESPAWN;v->streak=0;v->flash=0;
    a->kills++;a->streak++;a->best=iMax(a->best,a->streak);if(team<2)score[i%2]++;
    if(team==3)tags[tagHead++%COUNT(tags)]=(Tag){v->x,v->y,j%2,1050};
    feed[2]=feed[1];feed[1]=feed[0];feed[0]=(Elim){i,j,195};
    if(!j){killer=i;reload=0;sound_play(S_DEATH,.8f);}
    if(!i){
        sound_play(S_KILL,.77f);multi=chain?multi+1:1;chain=160;
        killTicks=72;lastTarget=j;
        award=100;awardTicks=82;bonus="ELIMINATION";
        if(roundFirst){bonus="FIRST BLOOD";award+=50;}
        else if(revenge==j){bonus="PAYBACK";award+=50;}
        else if(stopped>=3){bonus="SHUTDOWN";award+=75;}
        else if(multi>=2){bonus=multi>=3?"MULTI KILL":"DOUBLE KILL";award+=50;}
        else if(slide){bonus="ON THE MOVE";award+=25;}
        if(perk==RECOVER)me.hp=fminf(100,me.hp+20);
        matchXP+=award;
        if(revenge==j)revenge=-1;
        if(a->streak==3){radar=900;sound_play(S_STREAK,.7f);}
        if(a->streak==5){boost=600;sound_play(S_STREAK,.75f);}
        if(a->streak==7){radar=900;boost=900;me.hp=100;scanCD=slideCD=0;sound_play(S_STREAK,.8f);}
    }
    roundFirst=0;
    if(team<2&&points(i)>=limit)finish(i);
}
static void shoot(int i){
    Player *a=p+i;
    a->shield=0;a->flash=4;a->noise=92;
    if(!i){
        int type=a->weapon;
        a->mag--;recoil=type==LYNX?1.48f:type==RIPTIDE?.63f:1;
        a->cool=gear[type].delay;
        if(type==HAVOC){
            if(!burstLeft)burstLeft=3;
            if(!--burstLeft)a->cool=15;
        }
        if(!a->mag)burstLeft=0;
        if(boost)a->cool=iMax(3,a->cool*3/4);
        sound_arcade(type);
        float near=1e5f;int t=-1;
        for(int j=1;j<total;j++){
            Player *b=p+j;
            if(b->dead||friendly(0,j)||b->shield)continue;
            float dx=b->x-a->x,dy=b->y-a->y;
            float fw=dx*cosf(a->a)+dy*sinf(a->a),off=fabsf(dx*sinf(a->a)-dy*cosf(a->a));
            if(fw>0&&fw<near&&off<.235f+fw*(.030f+.009f*zoom)&&sees(a,b)){near=fw;t=j;}
        }
        if(t>=0){
            float power=gear[type].power;
            if(type==LYNX&&zoom>.85f)power+=10;
            if(type==RIPTIDE&&near>7.f)power*=.78f;
            damage(0,t,power*(boost?1.33f:1.f));
        }
        else{
            float dx=cosf(a->a)*.04f,dy=sinf(a->a)*.04f,x=a->x,y=a->y;
            for(int k=0;k<850;k++){
                if(solid(cell(x+dx,y+dy))){
                    scatter(x-dx,y-dy,.81f+sparkRand()*.10f,6);
                    break;
                }
                x+=dx;y+=dy;
            }
        }
    }else{
        float d=sqrtf(d2(a,&me));
        if(d<15&&!me.dead)sound_play_pan(S_ENEMY,cap(.58f-d*.038f,.04f,.47f),sinf(face(&me,a)-me.a));
        int j=a->target;
        float range=sqrtf(d2(a,p+j));
        float chance=.58f-range*.027f+(skill-1)*.13f;
        if(!j)chance-=.025f+(slide?.21f:0);
        if(unit()<cap(chance,.12f,.78f)){
            float scale[]={1,.74f,1.15f,1.61f};
            damage(i,j,((j?22:17)+skill*2)*scale[a->weapon]);
        }
        if(--a->burst<=0){a->cool=29-skill*5+rnd()%18;a->burst=3+rnd()%4;}
        else a->cool=(a->weapon==RIPTIDE?7:9)-skill;
        if(a->weapon==LYNX)a->cool=27-skill;
    }
}
static void userStep(void){
    dec(&slideCD);dec(&pulse);dec(&slide);
    if((tap&R2)&&!scanCD){scanCD=scanTime();pulse=180;sound_play(S_STREAK,.54f);}
    dec(&swapTimer);
    if((tap&B)&&!(pad&(UP|DOWN))&&!swapTimer){
        int old=me.weapon,left=me.mag;
        equipNow(spare,spareAmmo);spare=old;spareAmmo=left;
        nearDrop=-1;
    }
    if((pad&X)&&nearDrop>=0&&!swapTimer){
        if(++pickupTicks>=18){
            Drop *d=drops+nearDrop;
            int old=me.weapon;
            if(d->type==spare){spare=old;spareAmmo=me.mag;old=-1;}
            else if(d->type==old)old=-1;
            equipNow(d->type,gear[d->type].capacity);
            if(nearDrop<GROUND)d->wait=1200;
            else if(old<0)d->ttl=0;
            else {d->type=old;d->ttl=960;d->wait=45;}
            nearDrop=-1;
        }
    }else pickupTicks=0;
    bool aiming=(pad&L)&&reload==0&&!swapTimer;
    bool shooting=pad&R;
    int turning=!!(pad&RIGHT)-!!(pad&LEFT),fw=!!(pad&UP)-!!(pad&DOWN),side=!!(pad&A)-!!(pad&Y);
    zoom=cap(zoom+(aiming?.16f:-.19f),0,1);
    float turnScale=me.weapon==primary&&optic?360.f/(277.f+lensPower(me.weapon)):1.f;
    float dest=(2.91f-1.42f*zoom)*turning*(1.f+(turnScale-1.f)*zoom)*(.77f+.23f*sensitivity);
    if(turning*turnVel<0)turnVel=0;
    turnVel+=(dest-turnVel)*(turning?.17f:.6f);
    if(((tap&B)&&fw<0)||((tap&DOWN)&&(pad&B)))pivot=10;
    if(pivot){me.a=wrap(me.a+PI*.1f);pivot--;turnVel=0;}
    else{
        /* Assist only toward an unobscured opponent under or near the reticle. */
        float err=10;
        for(int j=1;j<total;j++)if(!p[j].dead&&!friendly(0,j)&&!p[j].shield){
            float da=wrap(face(&me,p+j)-me.a);
            if(fabsf(da)<fabsf(err)&&fabsf(da)<.105f+.11f*zoom&&sees(&me,p+j))err=da;
        }
        bool assist=assistOn&&err<5;
        float add=turnVel*DT*(assist?.65f:1.f);
        if(assist&&(aiming||shooting))add+=cap(err*.23f,-.027f,.027f)*(turning?.50f:1.f);
        me.a=wrap(me.a+add);
    }
    bool sprint=(pad&B)&&fw>0&&!aiming&&!shooting;
    sprintBlend+=((sprint&&!slide?1.f:0)-sprintBlend)*.16f;
    float speed=(sprint?4.95f:3.18f-zoom*1.24f)*(fw&&side?.7071f:1.f);
    speed*=kit==0?1.08f:kit==2?.91f:1.f;
    speed*=gear[me.weapon].run;
    float fx=cosf(me.a),fy=sinf(me.a);
    float x=me.x,y=me.y;
    if((tap&L2)&&!slideCD){
        int step=fw||side?fw:1;
        float norm=step&&side?.7071f:1.f;
        slideX=(step*fx-side*fy)*norm;slideY=(step*fy+side*fx)*norm;
        slide=26;slideCD=slideTime();sound_play(S_STEP,.84f);
    }
    if(slide){
        vx=slideX*(2.5f+.23f*slide);vy=slideY*(2.5f+.23f*slide);
    }else{
        vx+=((fw*fx-side*fy)*speed-vx)*.37f;
        vy+=((fw*fy+side*fx)*speed-vy)*.37f;
    }
    move(&me,vx,vy);
    float len=sqrtf(sq(me.x-x)+sq(me.y-y));walk+=len*4.5f;
    pace+=(len*20-pace)*.25f;
    if((int)((walk-len*4.5f)/PI)!=(int)(walk/PI))sound_play(S_STEP,.30f);
    if(swapTimer||pickupTicks)return;
    int capacity=gear[me.weapon].capacity;
    if(reload){if(!--reload)me.mag=capacity;}
    else if(((tap&X)||((lastX)&&!(pad&X))||(!me.mag&&!me.cool))&&me.mag<capacity){
        reload=reloadTime();burstLeft=0;sound_play(S_RELOAD,.73f);
    }else if((shooting||burstLeft)&&!me.cool&&me.mag)shoot(0);
}
static void botStep(int i){
    Player *a=p+i;
    dec(&a->think);dec(&a->react);dec(&a->swap);
    if(!a->think){
        int next=-1;float best=1e6f;
        for(int j=0;j<total;j++)if(i!=j&&!friendly(i,j)&&!p[j].dead&&!p[j].shield){
            Player *v=p+j;
            float dist=d2(a,v),delta=fabsf(wrap(face(a,v)-a->a));
            if(dist>256||(dist>7&&delta>1.43f&&!v->noise&&j!=a->target))continue;
            float weight=dist+3*delta-(j==a->target?10:0);
            if(weight<best&&sees(a,v)){best=weight;next=j;}
        }
        if(a->target!=next){a->react=39-13*skill+rnd()%15;a->burst=3+rnd()%4;}
        a->target=next;a->think=7+rnd()%6;
    }
    int t=a->target;
    if(t>=0&&!p[t].dead&&!p[t].shield&&sees(a,p+t)){
        Player *v=p+t;
        float da=wrap(face(a,v)-a->a);
        a->a=wrap(a->a+cap(da,-.085f,.085f));
        if(!a->swap){a->dir=unit()<.5f?1:-1;a->swap=35+rnd()%49;}
        float range=sqrtf(d2(a,v));
        float fw=range>5?1.18f:range<2?-1.35f:0;
        float side=.88f*a->dir;
        move(a,fw*cosf(a->a)-side*sinf(a->a),fw*sinf(a->a)+side*cosf(a->a));
        if(!a->react&&!a->cool&&fabsf(da)<.10f&&sees(a,v))shoot(i);
        a->goal=tile(v);a->next=-1;
    }else{
        int cur=tile(a);
        int tagTarget=-1;
        if(team==3){
            float nearest=105.f;
            for(int j=0;j<COUNT(tags);j++)if(tags[j].ttl){
                float w=sq(tags[j].x-a->x)+sq(tags[j].y-a->y);
                if(tags[j].side==i%2)w*=1.32f;
                if(w<nearest){nearest=w;tagTarget=cell(tags[j].x,tags[j].y);}
            }
        }
        if(tagTarget>=0){
            if(a->goal!=tagTarget){a->goal=tagTarget;a->next=-1;}
        }else if(team==2&&i%4!=3){
            if(inZone(a)){
                a->a=wrap(a->a+.016f*a->dir);a->next=-1;
                return;
            }
            if(a->goal!=zone){a->goal=zone;a->next=-1;}
        }else if(a->goal<0||cur==a->goal){
            a->goal=openCell[rnd()%nopen];a->next=-1;
            if(unit()<.64f){
                int pick=rnd()%total;
                for(int k=0;k<total;k++,pick=(pick+1)%total)
                    if(i!=pick&&!friendly(i,pick)&&!p[pick].dead){a->goal=tile(p+pick);break;}
            }
        }
        if(a->next<0||sq(cx(a->next)-a->x)+sq(cy(a->next)-a->y)<.0225f||
            abs(a->next%NX-cur%NX)+abs(a->next/NX-cur/NX)>1)a->next=nextCell[a->goal][cur];
        if(a->next<0){a->goal=-1;return;}
        float dx=cx(a->next)-a->x,dy=cy(a->next)-a->y;
        if((fabsf(dx)>.49f&&fabsf(dy)>.29f)||(fabsf(dy)>.49f&&fabsf(dx)>.29f)){
            dx=cx(cur)-a->x;dy=cy(cur)-a->y;
        }
        float way=atan2f(dy,dx);
        a->a=wrap(a->a+cap(wrap(way-a->a),-.12f,.12f));
        float speed=1.77f+.21f*skill+.055f*i;
        move(a,cosf(way)*speed,sinf(way)*speed);
    }
}
static void simulate(void){
    if(startTicks>0){
        if(!--startTicks)sound_play(S_START,.75f);
        else if(startTicks%60==0)sound_play(S_BEEP,.52f);
        return;
    }
    if(--timer==0){
        sortScores();
        int t=team?(score[0]==score[1]?-1:score[1]>score[0]):standings[0];
        if(!team&&p[t].kills==p[standings[1]].kills)t=-1;
        finish(t);return;
    }
    groundTick();recordTick();dec(&awardTicks);
    dec(&scanCD);dec(&hitTicks);dec(&killTicks);dec(&chain);dec(&radar);dec(&boost);
    recoil*=.68f;
    for(int k=0;k<COUNT(sparks);k++)if(sparks[k].left){
        Spark *s=sparks+k;
        s->x+=s->vx;s->y+=s->vy;s->h+=s->vh;s->vh-=.004f;s->left--;
        if(s->h<0)s->left=0;
    }
    for(int t=0;t<3;t++)dec(&feed[t].left);
    for(int i=0;i<total&&state==PLAY;i++){
        Player *a=&p[i];
        if(a->dead){
            if(!i&&(tap&A))skipReplay=true;
            if(!i)me.a=wrap(me.a+cap(wrap(face(a,p+killer)-me.a),-.072f,.072f));
            if(!--a->dead)spawn(i);
            continue;
        }
        dec(&a->cool);dec(&a->hurt);dec(&a->shield);dec(&a->flash);dec(&a->noise);
        if(!a->hurt)a->hp=fminf(100,a->hp+(i?.31f:.66f));
        if(!i)userStep();else botStep(i);
        for(int j=0;j<i;j++)if(!p[j].dead&&d2(a,p+j)<.25f){
            float dx=a->x-p[j].x,dy=a->y-p[j].y;
            float push=cap((.51f/sqrtf(dx*dx+dy*dy+.0001f)-1)*30,0,60);
            move(a,dx*push,dy*push);move(p+j,-dx*push,-dy*push);
        }
    }
    if(team==2&&state==PLAY)holdZone();
    if(team==3&&state==PLAY)collectTags();
    sortScores();
}
static void inputStep(int bits){
    lastX=pickupTicks;pad=bits;tap=bits&~lastpad;lastpad=bits;frame++;
    if(state==PLAY){
        if(tap&START){pauseRow=0;state=PAUSE;sound_play(S_SELECT,.65f);}
        else simulate();
        return;
    }
    if(state==RESULTS&&++endTicks<41)return;
    if(!tap)return;
    sound_play(S_SELECT,.56f);
    int step=!!(tap&DOWN)-!!(tap&UP);
    bool ok=tap&(A|START);
    int d=!!(tap&RIGHT)-!!(tap&LEFT);
    if(state==LOADOUTS||state==EDIT_PACK||state==NAME_PACK){packInput(step,d);return;}
    if(state==GUIDE){
        if(tap&(B|START|X))state=returning;
        if(tap&A)assistOn=!assistOn;
        if(tap&(RIGHT|LEFT))sensitivity=(sensitivity+((tap&RIGHT)?1:2))%3;
    }else if(state==HOME){
        menu=(menu+step+7)%7;
        if(tap&X){returning=HOME;state=GUIDE;}
        else if(tap&B)quitting=1;
        else if((tap&START)||(!menu&&ok))newMatch();
        else if(ok){
            if(menu==1){selected=level;state=MAPS;}
            if(menu==2){option=0;state=OPTIONS;}
            if(menu==3)openPacks(HOME);
            if(menu==4){selected=kit;state=KITS;}
            if(menu==5){selected=primary;state=ARMORY;}
            if(menu==6){returning=HOME;state=GUIDE;}
        }else if(d){
            if(menu==1)level=(level+d+4)%4;
            if(menu==2)setMode(d);
            if(menu==3){activePack=(activePack+d+PACK_COUNT)%PACK_COUNT;applyPack();}
            if(menu==4)kit=(kit+d+3)%3;
            if(menu==5)setPrimary((primary+d+4)%4);
        }
    }else if(state==ARMORY){
        selected=(selected+step+d+4)%4;
        if(tap&B)state=HOME;
        else if(ok){setPrimary(selected);menu=0;if(tap&START)newMatch();else state=HOME;}
    }else if(state==MAPS||state==KITS){
        if(state==MAPS){
            if(step)selected^=2;
            if(d)selected^=1;
        }else selected=(selected+step+d+3)%3;
        if(ok){
            if(state==MAPS)level=selected;else kit=selected;
            if(tap&START)newMatch();else {state=HOME;menu=0;}
        }else if(tap&B)state=HOME;
    }else if(state==OPTIONS){
        option=(option+step+5)%5;
        if(tap&B)state=HOME;
        else if(tap&START)newMatch();
        else if(d||(tap&A)){
            if(!d)d=1;
            if(!option)setMode(d);
            if(option==1)skill=(skill+d+3)%3;
            if(option==2)total=team?2+((total/2-1+d+4)%4)*2:2+(total-2+d+7)%7;
            if(option==3)limit=10*(1+(limit/10-1+d+5)%5);
            if(option==4)lengthId=(lengthId+d+4)%4;
        }
    }else if(state==PAUSE){
        pauseRow=(pauseRow+step+4)%4;
        if((tap&(START|B))||(ok&&!pauseRow))state=PLAY;
        else if(ok&&pauseRow==1){returning=PAUSE;state=GUIDE;}
        else if(ok&&pauseRow==2)openPacks(PAUSE);
        else if(ok){clearPending();menu=0;state=HOME;}
    }else if(state==RESULTS){
        if(ok)newMatch();
        else if(tap&B){clearPending();menu=0;state=HOME;}
    }
}
