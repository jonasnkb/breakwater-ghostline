/* Headless deterministic regression suite. Execute the actual simulation,
 * input and stereo mixer without a display or an attached gamepad. */
#include "core.c"

#define CHECK(expr) do { if(!(expr)) { \
    fprintf(stderr,"%s:%d: %s failed (state=%d frame=%d level=%d mode=%d skill=%d kit=%d players=%d timer=%d)\n", \
        __FILE__,__LINE__,#expr,state,frame,level,team,skill,kit,total,timer); exit(1); } } while(0)

static void ticks(int count,int bits){
    for(int k=0;k<count;k++)inputStep(bits);
}
static void press(int bits){inputStep(0);inputStep(bits);}

static void checkMixer(void){
    /* All 735 stereo frames must be written, even when crossing chunk and
       score boundaries. The production limiter peaks below the sentinel. */
    for(int i=0;i<COUNT(stereo);i++)stereo[i]=INT16_MIN;
    sound_mix_stereo(stereo,735,state<PLAY||state==RESULTS,level);
    for(int i=0;i<COUNT(stereo);i++)CHECK(stereo[i]!=INT16_MIN);
}
static void checkAudioOutput(void){
    int audibleL=0,audibleR=0,different=0;
    for(int n=0;n<45;n++){
        checkMixer();
        for(int i=0;i<735;i++){
            audibleL|=stereo[2*i]!=0;
            audibleR|=stereo[2*i+1]!=0;
            different|=stereo[2*i]!=stereo[2*i+1];
        }
    }
    CHECK(audibleL&&audibleR&&different);
}

static void checkPacing(void){
    struct retro_system_info info;
    struct retro_system_av_info timing;
    retro_get_system_info(&info); retro_get_system_av_info(&timing);
    CHECK(retro_api_version()==RETRO_API_VERSION);
    CHECK(strstr(info.library_name,"Ghostline"));
    CHECK(timing.timing.fps==60&&timing.timing.sample_rate==44100);
    CHECK(fabsf(timing.geometry.aspect_ratio-4.f/3.f)<.001f);
    retro_reset();duplicate=true;
    for(int k=0;k<50;k++)adaptGPU(5.5);
    CHECK(viewW==1024&&viewH==768);
    for(int k=0;k<24;k++)adaptGPU(16.0);
    CHECK(viewW==512&&viewH==384&&halfRate);
    for(int k=0;k<30;k++)adaptGPU(5.0);
    CHECK(!halfRate);
    duplicate=false;retro_reset();
    for(int k=0;k<60;k++)adaptGPU(35.0);
    CHECK(viewW==512&&viewH==384&&!halfRate);
    retro_reset();
    CHECK(state==HOME&&!quitting&&viewW==768&&viewH==576);
    checkAudioOutput();
    puts("Pacing, frontend metadata and stereo menu mix OK");
}

static void checkNavigation(void){
    CHECK(COUNT(venues)==4&&COUNT(levels)==4);
    for(level=0;level<COUNT(levels);level++){
        /* Bounds are a precondition for route()'s cardinal neighbor offsets. */
        CHECK(strlen(levels[level])==CELLS);
        int walkable=0;
        for(int c=0;c<CELLS;c++){
            bool open=levels[level][c]=='.';
            if(c<NX||c>=CELLS-NX||c%NX==0||c%NX==NX-1)CHECK(!open);
            CHECK(isfinite(heights[level][c])&&heights[level][c]>=0);
            CHECK(open==(heights[level][c]==0));
            walkable+=open;
        }
        route();
        CHECK(terrain==levels[level]&&height==heights[level]);
        CHECK(nopen==walkable&&nopen>MAXP);
        bool seen[CELLS]={false};
        for(int i=0;i<nopen;i++){
            int c=openCell[i];
            CHECK(c>=0&&c<CELLS&&!seen[c]&&!solid(c));
            CHECK(canWalk(cx(c),cy(c)));
            seen[c]=true;
        }
        /* Every routing-table successor must reach the requested destination
           in a finite number of cardinal steps, without crossing a wall. */
        for(int i=0;i<nopen;i++){
            int dest=openCell[i];
            CHECK(nextCell[dest][dest]==dest);
            for(int j=0;j<nopen;j++){
                int c=openCell[j],steps=0;
                while(c!=dest){
                    int next=nextCell[dest][c];
                    CHECK(next>=0&&next<CELLS&&seen[next]);
                    CHECK(abs(c%NX-next%NX)+abs(c/NX-next/NX)==1);
                    CHECK(++steps<nopen);
                    c=next;
                }
            }
        }
        CHECK(!canWalk(-1,1)&&!canWalk(1,-1)&&!canWalk(NX,1)&&!canWalk(1,NY));
        printf("%s: %d connected cells, %d routes OK\n",venues[level],nopen,nopen*nopen);
    }
    level=0;route();
}

static void checkMenus(void){
    retro_reset();level=kit=team=0;assistOn=sensitivity=1;
    skill=0;limit=10;total=2;lengthId=0;
    press(UP);CHECK(menu==6);press(A);CHECK(state==GUIDE);
    press(LEFT);CHECK(!sensitivity);press(LEFT);CHECK(sensitivity==2);
    press(RIGHT);press(RIGHT);CHECK(sensitivity==1);
    press(A);CHECK(!assistOn);ticks(12,A);CHECK(!assistOn);
    press(A);CHECK(assistOn);press(X);CHECK(state==HOME);
    press(DOWN);CHECK(!menu);
    press(DOWN);press(LEFT);CHECK(level==3);press(RIGHT);CHECK(!level);
    press(A);CHECK(state==MAPS&&!selected);
    press(RIGHT);CHECK(selected==1);press(DOWN);CHECK(selected==3);
    press(LEFT);CHECK(selected==2);press(B);CHECK(state==HOME&&!level);
    press(A);press(DOWN);press(RIGHT);press(A);CHECK(state==HOME&&level==3);
    press(DOWN);press(DOWN);press(DOWN);press(DOWN);CHECK(menu==4);
    press(LEFT);CHECK(kit==2);press(RIGHT);CHECK(!kit);
    press(A);CHECK(state==KITS);press(UP);CHECK(selected==2);
    press(B);CHECK(!kit&&state==HOME);
    press(A);press(DOWN);press(A);CHECK(kit==1&&state==HOME);
    press(DOWN);press(DOWN);press(A);CHECK(state==OPTIONS&&option==0);
    press(DOWN);CHECK(option==1);
    for(int k=1;k<=3;k++){press(RIGHT);CHECK(skill==k%3);}
    press(DOWN);CHECK(option==2);
    for(int bots=1;bots<=7;bots++){
        CHECK(total==bots+1);
        press(RIGHT);
    }
    CHECK(total==2);
    press(LEFT);CHECK(total==8);press(RIGHT);press(RIGHT);CHECK(total==3);
    press(UP);press(UP);press(A);CHECK(team==1&&total==4);
    /* Team games require an even player count, including the human. */
    for(int mode=1;mode<=3;mode++){
        CHECK(team==mode);
        press(DOWN);press(DOWN);
        for(int i=0;i<4;i++){CHECK(total==2+2*((i+1)%4));press(RIGHT);}
        press(UP);press(UP);press(RIGHT);
    }
    CHECK(!team&&total==4);press(LEFT);press(LEFT);CHECK(team==2);
    press(UP);CHECK(option==4);
    for(int k=1;k<=4;k++){press(A);CHECK(lengthId==k%4);}
    press(LEFT);CHECK(lengthId==3);
    press(UP);CHECK(option==3);
    for(int k=1;k<=5;k++){press(RIGHT);CHECK(limit==10+10*(k%5));}
    press(LEFT);CHECK(limit==50);
    press(START);CHECK(state==PLAY&&timer==15*3600&&zone>=0);
    CHECK(level==3&&kit==1&&team==2&&total==4&&skill==0);
    press(START);CHECK(state==PAUSE&&!pauseRow);
    int countdown=startTicks,timeLeft=timer;
    press(DOWN);press(A);CHECK(state==GUIDE);
    press(A);CHECK(!assistOn);press(B);CHECK(state==PAUSE);
    ticks(80,LEFT|L2|R2);CHECK(timer==timeLeft&&startTicks==countdown&&!pulse&&!slide);
    press(B);CHECK(state==PLAY);
    press(START);press(UP);press(A);CHECK(state==HOME&&!menu);
    press(DOWN);press(A);press(LEFT);press(START);
    CHECK(state==PLAY&&level==2&&terrain==levels[2]);
    press(START);press(UP);press(A);
    press(DOWN);press(DOWN);press(DOWN);press(DOWN);press(A);press(RIGHT);press(START);
    CHECK(state==PLAY&&kit==2);
    press(START);press(UP);press(A);press(B);CHECK(quitting);
    retro_reset();CHECK(state==HOME&&!quitting);
    puts("Options, all map and kit selectors, assist toggle, pause, countdown and exit OK");
}

static void setupMatch(int m,int mode,int players,int loadout){
    level=m;team=mode;total=players;kit=loadout;
    lengthId=0;limit=10;skill=1;assistOn=1;sensitivity=1;
    lastpad=0;newMatch();
    CHECK(state==PLAY&&timer==10800&&startTicks>0);
    CHECK(!slideCD&&!scanCD&&!pulse&&!reload&&!radar&&!boost);
    CHECK((zone>=0)==(team==2));
    CHECK(!score[0]&&!score[1]);
    for(int i=0;i<total;i++){
        CHECK(p[i].hp==100&&p[i].shield>0&&canWalk(p[i].x,p[i].y));
        CHECK(!p[i].kills&&!p[i].deaths&&!p[i].dead);
    }
    startTicks=0;
}
static void checkMovement(int m,int loadout){
    setupMatch(m,0,2,loadout);
    checkAudioOutput();
    /* Discover a free segment in the actual level. Keep the second player
       stationary for the short input tests. */
    int base=-1;
    for(int i=0;i<nopen;i++){
        int c=openCell[i];
        if(c%NX<NX-4&&!solid(c+1)&&!solid(c+2)&&!solid(c+3)){base=c;break;}
    }
    CHECK(base>=0);
    me.x=cx(base);me.y=cy(base);me.a=0;me.shield=0;
    p[1].x=me.x+3;p[1].y=me.y+.18f;p[1].shield=0;
    /* At three tiles' distance the bot holds its position. Prevent it
       from reacquiring, strafing or returning fire during this fixture. */
    p[1].think=p[1].react=p[1].swap=500;
    p[1].target=0;p[1].dir=0;
    CHECK(sees(&me,&p[1]));
    assistOn=0;ticks(8,L);CHECK(zoom==1&&me.a==0);
    assistOn=1;inputStep(L);CHECK(me.a>0);
    ticks(6,0);CHECK(zoom==0);
    CHECK(p[1].x==me.x+3&&p[1].y==me.y+.18f);
    me.a=0;
    ticks(15,R);
    CHECK(me.kills==1&&p[1].dead&&me.mag==CLIP-3);
    CHECK(feed[0].src==0&&feed[0].dst==1&&feed[0].left);
    press(X);CHECK(reload==RELOAD);
    ticks(RELOAD,0);CHECK(!reload&&me.mag==CLIP);
    /* No AI or respawns to perturb the movement and cooldown checks. */
    p[1].dead=3000;
    me.a=0;
    float startY=me.y;
    ticks(4,A);CHECK(me.y>startY);
    ticks(8,Y);CHECK(me.y<startY);
    ticks(12,0);
    ticks(4,UP);CHECK(me.x>cx(base));
    ticks(8,B|UP);CHECK(sprintBlend>.5f);
    float before=me.x;
    inputStep(L2|UP);CHECK(slide==26&&slideCD==(kit?110:78)&&me.x>before);
    press(L2);CHECK(slide==24&&slideCD==slideTime()-2);
    ticks(24,0);CHECK(!slide&&slideCD>0);
    ticks(slideCD,0);CHECK(!slideCD);
    inputStep(L2);CHECK(slide==26);
    ticks(60,0);
    inputStep(R2);CHECK(scanCD==(kit==1?540:840)&&pulse==180);
    press(R2);CHECK(scanCD==scanTime()-2&&pulse==178);
    press(START);CHECK(state==PAUSE);
    int frozen=scanCD,remaining=timer;
    ticks(90,UP|R2);CHECK(scanCD==frozen&&timer==remaining);
    press(START);CHECK(state==PLAY);
    ticks(pulse,0);CHECK(!pulse&&scanCD>0);
    ticks(scanCD,0);CHECK(!scanCD);
    inputStep(R2);CHECK(scanCD==scanTime()&&pulse==180);
    float old=me.a;
    ticks(10,B|DOWN);CHECK(fabsf(fabsf(wrap(me.a-old))-PI)<.001f);
    float turned=me.a;ticks(6,RIGHT);CHECK(wrap(me.a-turned)>0);
    ticks(14,LEFT);CHECK(wrap(me.a-turned)<0);
    CHECK(canWalk(me.x,me.y));
}

static void checkWalls(int m){
    setupMatch(m,0,2,2);
    /* Pick facing walkable cells either side of a real occluder. If the
       layout changes, these checks should work unchanged on the new grid. */
    int base=-1,other=-1,stride=0;
    for(int i=0;i<nopen&&base<0;i++){
        int c=openCell[i];
        for(int step=1;step<=NX;step+=NX-1){
            if(!cover(c+step))continue;
            int edge=step==1?NX-c%NX:NY-c/NX;
            for(int j=2;j<edge;j++){
                if(solid(c+step*j))continue;
                base=c;other=c+step*j;stride=step;
                break;
            }
            if(base>=0)break;
        }
    }
    CHECK(base>=0&&other>=0&&stride>0);
    me.x=cx(base);me.y=cy(base);me.shield=0;
    p[1].x=cx(other);p[1].y=cy(other);p[1].shield=0;
    p[1].think=500;p[1].target=-1;p[1].goal=base;
    float towards=face(&me,p+1);
    me.a=towards-.055f;
    CHECK(!sees(&me,p+1)&&!sees(p+1,&me));
    inputStep(L);
    CHECK(me.a==towards-.055f);
    me.a=towards;
    inputStep(R);
    CHECK(p[1].hp==100&&me.mag==CLIP-1);
    damage(1,0,50);CHECK(fabsf(me.hp-59.f)<.001f);
    p[1].dead=500;
    ticks(35,L2|UP);
    CHECK(tile(&me)==base&&canWalk(me.x,me.y));
    CHECK((stride==1?me.x-cx(base):me.y-cy(base))>.09f);
    ticks(300,0);CHECK(me.hp==100);
}

static void checkResults(int m){
    for(int mode=0;mode<4;mode++){
        setupMatch(m,mode,4,0);
        timer=1;inputStep(0);CHECK(state==RESULTS&&champion==-1);
        press(A);CHECK(state==RESULTS);
        ticks(40,0);press(A);
        CHECK(state==PLAY&&level==m&&team==mode&&timer==minutes[lengthId]*3600);
        int countdown=startTicks;
        ticks(countdown,UP|R2);
        CHECK(!startTicks&&timer==minutes[lengthId]*3600&&!scanCD);
        if(mode)score[1]=3;
        else p[1].kills=3;
        timer=1;inputStep(0);CHECK(state==RESULTS&&champion==1);
        ticks(42,0);press(B);CHECK(state==HOME&&!menu);
    }
    setupMatch(m,1,4,0);
    damage(1,0,120);CHECK(!me.dead&&me.hp==100);
    me.shield=0;damage(2,0,120);CHECK(!me.dead&&me.hp==100);
    damage(1,0,120);CHECK(me.dead==RESPAWN&&me.deaths==1&&score[1]==1);
    damage(1,0,120);CHECK(me.deaths==1&&score[1]==1);
    ticks(RESPAWN,0);CHECK(!me.dead&&me.shield&&me.hp==100&&me.deaths==1);
    p[1].shield=0;score[0]=limit-1;damage(2,1,120);
    CHECK(state==RESULTS&&champion==2&&score[0]==limit);
    setupMatch(m,0,4,0);
    for(int i=1;i<=limit;i++){
        spawn(2);p[2].shield=0;damage(0,2,120);
        CHECK(me.kills==i&&me.best==i&&p[2].deaths==i&&score[0]==i);
        if(i==3)CHECK(radar>0);
        if(i==5)CHECK(boost>0);
        CHECK(state==(i==limit?RESULTS:PLAY));
    }
    CHECK(champion==0&&standings[0]==0&&standings[3]==2);
    ticks(42,0);press(START);
    CHECK(state==PLAY&&!me.kills&&!me.best&&!p[2].deaths&&!score[0]&&!score[1]);
}

static void checkLockdown(int m){
    setupMatch(m,2,2,1);
    CHECK(zone>=0&&zone<CELLS&&!solid(zone)&&owner==-1&&zoneChange==1800);
    int original=zone;
    me.x=p[1].x=cx(zone);me.y=p[1].y=cy(zone);
    for(int k=0;k<100;k++)holdZone();
    CHECK(owner==2&&!score[0]&&!score[1]&&!zoneCount);
    p[1].shield=0;damage(0,1,120);
    CHECK(me.kills==1&&!score[0]);
    for(int k=0;k<59;k++)holdZone();
    CHECK(owner==0&&!score[0]&&zoneCount==59);
    holdZone();CHECK(score[0]==1&&!zoneCount);
    me.dead=10;holdZone();CHECK(owner==-1&&!zoneCount);
    zoneChange=1;holdZone();
    CHECK(zone!=original&&zone>=0&&zone<CELLS&&!solid(zone)&&zoneChange==1800);
    p[1].dead=0;p[1].hp=100;p[1].x=cx(zone);p[1].y=cy(zone);
    score[1]=limit-1;
    for(int k=0;k<60;k++)holdZone();
    CHECK(score[1]==limit&&champion==1&&state==RESULTS);
}

static void checkGear(int m){
    primary=WAVE;setupMatch(m,0,2,0);
    memset(drops,0,sizeof drops);p[1].dead=900;
    press(B);CHECK(me.weapon==RIPTIDE&&spare==WAVE);
    ticks(16,0);press(B);ticks(16,0);CHECK(me.weapon==WAVE);
    drops[4]=(Drop){me.x,me.y,HAVOC,900,0};
    ticks(17,X);CHECK(pickupTicks==17&&me.weapon==WAVE);
    ticks(1,X);CHECK(me.weapon==HAVOC&&spare==RIPTIDE&&drops[4].type==WAVE);
    ticks(20,0);press(R);ticks(10,0);CHECK(me.mag==gear[HAVOC].capacity-3);
    press(X);ticks(RELOAD,0);CHECK(me.mag==gear[HAVOC].capacity);
    drops[4]=(Drop){me.x,me.y,LYNX,900,0};
    ticks(18,X);CHECK(me.weapon==LYNX&&me.mag==9);
    ticks(20,0);press(B);ticks(18,0);CHECK(spare==LYNX&&me.weapon==RIPTIDE);
    drops[4]=(Drop){me.x,me.y,LYNX,900,0};
    ticks(18,X);CHECK(me.weapon==LYNX&&spare==RIPTIDE&&!drops[4].ttl);
    setupMatch(m,3,2,0);p[1].shield=0;
    damage(0,1,120);CHECK(tags[0].ttl&&tags[0].side==1&&!score[0]);
    me.x=p[1].x;me.y=p[1].y;collectTags();CHECK(score[0]==1&&!tags[0].ttl&&!tagDenied);
    tags[1]=(Tag){me.x,me.y,0,83};collectTags();CHECK(tagDenied&&!tags[1].ttl&&score[0]==1);
    score[0]=limit-1;tags[2]=(Tag){me.x,me.y,1,83};collectTags();CHECK(state==RESULTS&&champion==0);
    state=HOME;menu=0;press(UP);press(UP);press(A);CHECK(state==ARMORY);
    press(LEFT);press(A);CHECK(primary==LYNX&&state==HOME);press(START);CHECK(me.weapon==LYNX);
    primary=WAVE;secondary=RIPTIDE;
}
static void checkLoadouts(void){
    char folder[]="/tmp/ghostline-life-XXXXXX";
    CHECK(mkdtemp(folder));initPacks(folder);retro_reset();
    CHECK(!packFileError&&unchangedPack()&&activePack==0&&secondary==RIPTIDE);
    press(DOWN);press(DOWN);press(DOWN);press(A);
    CHECK(state==LOADOUTS&&packChoice==0);
    press(X);press(RIGHT);CHECK(draft.first==RIPTIDE&&draft.second==WAVE);
    press(DOWN);press(LEFT);CHECK(draft.second==LYNX);
    press(DOWN);press(LEFT);CHECK(draft.optic==3);
    press(DOWN);press(RIGHT);CHECK(draft.operatorId==1);
    press(DOWN);press(RIGHT);CHECK(draft.perk==QUICK);
    press(DOWN);press(LEFT);CHECK(draft.skin==3);
    press(X);CHECK(state==NAME_PACK);
    for(int i=0;i<11;i++)press(X);
    press(START);CHECK(state==NAME_PACK&&!nameValid());
    press(A);press(RIGHT);press(A);press(START);CHECK(state==EDIT_PACK&&!strcmp(draft.name,"AB"));
    press(A);CHECK(state==HOME&&!packFileError&&packDisk.present&&optic==3&&primary==RIPTIDE);
    initPacks(NULL);CHECK(primary==WAVE);
    initPacks(folder);CHECK(!packFileError&&primary==RIPTIDE&&secondary==LYNX&&kit==1);
    CHECK(!strcmp(packs[0].name,"AB")&&optic==3&&skin==3&&perk==QUICK);
    CHECK(lensPower(primary)==415&&lensPower(secondary)==gear[LYNX].zoom&&reloadTime()==44);
    level=1;team=0;total=2;lengthId=1;limit=30;
    press(START);CHECK(state==PLAY&&me.weapon==RIPTIDE&&spare==LYNX);
    startTicks=0;int remaining=timer;press(START);CHECK(state==PAUSE);
    press(DOWN);press(DOWN);press(A);CHECK(state==LOADOUTS&&packOrigin==PAUSE);
    press(DOWN);press(DOWN);press(X);press(RIGHT);press(B);CHECK(state==LOADOUTS&&packs[2].first==HAVOC);
    press(A);CHECK(state==PAUSE&&queuedPack==2&&kit==1&&optic==3&&me.weapon==RIPTIDE&&timer==remaining-1);
    press(START);CHECK(state==PLAY&&queuedPack==2);
    me.shield=0;damage(1,0,500);ticks(RESPAWN,0);
    CHECK(queuedPack<0&&me.weapon==HAVOC&&spare==LYNX&&kit==2&&optic==2&&perk==QUICK&&skin==2);
    initPacks(folder);CHECK(activePack==2&&primary==HAVOC&&unchangedPack());
    for(int slot=0;slot<5;slot++){
        openPacks(HOME);packChoice=slot;press(X);
        for(int row=0;row<6;row++){
            for(int j=0;j<12;j++){press(RIGHT);CHECK(packValid(&draft));}
            press(DOWN);
        }
        press(X);
        for(int j=0;j<12;j++)press(A);
        CHECK(strlen(typed)==NAME_LEN);press(B);press(B);press(B);
        CHECK(state==HOME);
    }
    initPacks(NULL);
    char file[256];snprintf(file,sizeof file,"%s/%s",folder,packFilename);
    CHECK(!unlink(file)&&!rmdir(folder));retro_reset();
    puts("Loadouts: edit, slot swap, optics, finish, rename, cancel, reload from disk and deferred respawn OK");
}
static void checkGame(int round){
    level=round%4;team=round/4%4;skill=round/16%3;primary=(round/16+round)%4;
    kit=(round/4+round%4+round/12)%3;
    secondary=(primary+1+round%3)%4;perk=(round+round/7)%4;optic=(round/3)%4;skin=(round/5)%4;
    int index=round%4+4*(round/12);
    total=team?2+2*((index+round/12)%4):2+index%7;
    lengthId=(round/4+round)%4;limit=10*(1+round%5);
    assistOn=round%2;lastpad=0;
    newMatch();
    CHECK(timer==minutes[lengthId]*3600);
    int frames=0,budget=timer+startTicks;
    for(;state==PLAY&&frames<budget;frames++){
        int k=frames;
        int bits=(k%270<235?UP:DOWN)|(k%170<119?RIGHT:LEFT)
              |(k%280<205?R:B)|(k%370<126?L:0)|(k%100<40?Y:A)
              |(k%275>247?X:0)|(k%161==0?L2:0)|(k%576==0?R2:0)
              |(k%700<34?SELECT:0);
        inputStep(bits);
        if(k%173==0)checkMixer();
        CHECK(timer>=0&&zoom>=0&&zoom<=1&&me.mag>=0&&me.mag<=gear[me.weapon].capacity);
        CHECK(slideCD>=0&&scanCD>=0);
        for(int j=0;j<total;j++){
            Player *v=&p[j];
            CHECK(isfinite(v->x)&&isfinite(v->y)&&isfinite(v->a));
            CHECK(canWalk(v->x,v->y)&&v->hp>=0&&v->hp<=100);
            CHECK(v->target>=-1&&v->target<total);
            CHECK(v->dead>=0&&v->dead<=RESPAWN);
            CHECK(v->best>=v->streak&&v->best<=v->kills);
        }
    }
    CHECK(state==RESULTS&&champion>=-1&&champion<total);
    checkMixer();
    int kills=0,deaths=0,parity[2]={0};
    unsigned placed=0;
    for(int i=0;i<total;i++){
        int j=standings[i];CHECK(j>=0&&j<total&&!(placed&(1u<<j)));
        placed|=1u<<j;
        if(i){
            Player *prev=&p[standings[i-1]];
            CHECK(prev->kills>p[j].kills||(prev->kills==p[j].kills&&prev->deaths<=p[j].deaths));
        }
        kills+=p[i].kills;deaths+=p[i].deaths;parity[i%2]+=p[i].kills;
    }
    CHECK(kills==deaths);
    if(team<2)CHECK(parity[0]==score[0]&&parity[1]==score[1]);
    int best=team?iMax(score[0],score[1]):p[standings[0]].kills;
    CHECK(best<=limit&&(!timer||best==limit));
    bool tied=team?score[0]==score[1]:p[standings[1]].kills==best;
    CHECK((champion<0)==tied);
    if(!tied)CHECK(points(champion)==best);
    printf("%02d  %-12s %-11s %-8s  %d %-4s  %5d ticks  score %d/%d  total %d\n",
           round+1,venues[level],modes[team],difficulty[skill],total-1,total==2?"bot":"bots",frames,best,limit,kills);
}

int main(int argc,char **argv){
    int rounds=argc==1?36:atoi(argv[1]);
    CHECK(rounds>0&&rounds<=10000);
    retro_init();rng=19115;
    checkPacing();checkNavigation();checkMenus();checkLoadouts();
    for(int m=0;m<COUNT(levels);m++){
        for(int k=0;k<COUNT(classes);k++)checkMovement(m,k);
        checkWalls(m);checkResults(m);checkLockdown(m);checkGear(m);
    }
    puts("Movement, assist, slide, scan, scoring, contest, zone switch, rematch and exit OK");
    for(int n=0;n<rounds;n++)checkGame(n);
    retro_deinit();
    printf("Completed %d deterministic matches\n",rounds);
    return 0;
}
