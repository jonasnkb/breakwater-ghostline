/* GHOSTLINE / 4:3 interface. Artwork and preview cards run at output resolution. */
enum { WHITE=0xf5f4ed, GOLD=0xf2d295, ORANGE=0xf2be79, BLUE=0xc0dadb,
       INK=0x060d10, RED=0xdb917b, MUTED=0xb3bfc1 };
static void key(int x,int y,const char *label,const char *action){
    int w=iMax(16,width(0,label)+8);
    box(x,y-12,w,16,WHITE,222);box(x+1,y-11,w-2,14,INK,256);
    center(0,x+w/2,y,WHITE,label);text(0,x+w+6,y,WHITE,action);
}
static void rain(int count,int strength){
    for(int i=1;i<=count;i++){
        unsigned h=i*1973671u+21103u;
        h^=h>>9;h*=987533u;
        unsigned l=5+(h>>24)%10;
        int y=(int)((h+(unsigned)frame*l)%396)-16;
        int x=(int)(((h>>12)+(unsigned)frame*0x3e00u)%512)-y/4+45;
        for(unsigned j=0;j<l;j++){
            int u=x-(int)j/4,v=y+j;
            if((unsigned)u<W&&(unsigned)v<H)fb[v][u]=mix(fb[v][u],0xcce3e9,strength*(j+1)/l);
        }
    }
}
static void footer(void){
    box(0,320,480,40,INK,197);box(20,320,440,1,MUTED,62);
}
static void heading(const char *label,const char *caption){
    text(4,22,44,WHITE,label);right(0,457,41,MUTED,caption);
    box(22,53,436,1,MUTED,89);box(22,53,32,1,GOLD,256);
    footer();
}
static void highlight(int x,int y,int w,int h){
    int a=(int)(177+13*sinf(frame*.056f));
    for(int i=0;i<w;i++)box(x+i,y,1,h,0x6a573b,a*(w-i)/w);
    box(x,y,3,h,GOLD,256);box(x+3,y,w-3,1,GOLD,70);box(x+3,y+h-1,w-3,1,GOLD,65);
}
#include "pack_ui.h"
static void home(void){
    rain(103,71);
    for(int i=0;i<4;i++){
        int y=43+i*71;box(452,y,9,1,WHITE,69);box(456,y-4,1,9,WHITE,69);
    }
    const char *label[]={"DEPLOY","MAP SELECT","MATCH SETUP","LOADOUTS","OPERATOR","ARMORY","CONTROLS"};
    const char *value[]={"",venues[level],modes[team],unchangedPack()?packs[activePack].name:"CUSTOM",classes[kit],gear[primary].name,""};
    box(24,93,26,1,GOLD,230);text(0,57,97,MUTED,"LOCAL PLAY    /    OFFLINE");
    for(int i=0;i<7;i++){
        int y=101+i*25+(i?13:0);
        bool active=menu==i;
        if(active)highlight(23,y,213,i?25:37);
        int x=active?36:30;
        if(i==0){
            shadeText(4,x,y+31,active?GOLD:WHITE,label[i]);
            if(active)text(3,204,y+28,GOLD,">>");
        }else{
            shadeText(3,x,y+21,active?GOLD:WHITE,label[i]);
            if(i<6)right(width(2,value[i])>218-x-width(3,label[i])?0:2,229,y+19,active?GOLD:WHITE,value[i]);
        }
    }
    char info[58];snprintf(info,sizeof info,"%d %s   /   %s   /   %d PTS",total-1,total==2?"BOT":"BOTS",difficulty[skill],limit);
    shadeText(0,25,306,packFileError?RED:MUTED,packFileError?"LOADOUTS   /   SAVE UNAVAILABLE":info);
    footer();key(24,344,"A","SELECT");key(120,344,"START","DEPLOY");key(262,344,"X","CONTROLS");key(398,344,"B","EXIT");
}
static void chooseMap(void){
    heading("MAP SELECT","04    /    LOCATIONS");
    for(int i=0;i<4;i++){
        bool on=i==selected;
        int x=22+(i%2)*222,y=65+(i/2)*126;
        for(int j=0;j<52;j++)box(x,y+63+j,214,1,INK,j*4);
        box(x+8,y+8,25,17,on?GOLD:INK,230);
        char s[6];snprintf(s,sizeof s,"%02d",i+1);
        center(0,x+20,y+20,on?INK:WHITE,s);
        shadeText(3,x+10,y+105,on?GOLD:WHITE,venues[i]);right(0,x+203,y+103,WHITE,regions[i]);
        if(on){
            box(x-1,y-1,216,2,GOLD,256);box(x-1,y+114,216,2,GOLD,256);
            box(x-1,y,2,114,GOLD,256);box(x+213,y,2,114,GOLD,256);
        }
    }
    key(24,344,"A","SELECT");key(139,344,"START","DEPLOY");key(389,344,"B","BACK");
}
static void options(void){
    heading("MATCH SETUP",venues[level]);
    const char *keys[]={"GAME MODE","DIFFICULTY","BOTS","SCORE LIMIT","TIME LIMIT"};
    const char *descs[]={"Every player for themselves. First to the score limit wins.",
        "Two teams. Every elimination earns a point for your team.",
        "Keep rivals out of the zone. It moves every 30 seconds.",
        "Collect enemy tags to score. Recover friendly tags to deny."};
    char num[5],pts[5];snprintf(num,5,"%d",total-1);snprintf(pts,5,"%d",limit);
    char timeLimit[12];snprintf(timeLimit,sizeof timeLimit,"%d MIN",minutes[lengthId]);
    const char *values[]={modes[team],difficulty[skill],num,pts,timeLimit};
    for(int i=0;i<5;i++){
        int y=64+38*i;
        bool on=i==option;
        box(22,y,436,37,INK,150);
        if(on)highlight(22,y,436,37);
        text(3,36,y+27,on?GOLD:WHITE,keys[i]);center(3,349,y+27,on?GOLD:WHITE,values[i]);
        if(on){text(2,265,y+25,GOLD,"<");text(2,425,y+25,GOLD,">");}
    }
    const char *detail[]={"Slower reactions and more missed shots.","Balanced reaction speed and accuracy.","Fast reactions, sharper aim and quicker movement."};
    text(0,25,273,GOLD,option==1?"BOT SKILL":option==2?"ROSTER":"RULES");
    char how[64];
    if(team)snprintf(how,sizeof how,"%d vs %d   /   Teams stay balanced as you add bots.",total/2,total/2);
    else snprintf(how,sizeof how,"You and %d %s. Every player is a rival.",total-1,total==2?"bot":"bots");
    text(1,25,295,WHITE,option==1?detail[skill]:option==2?how:descs[team]);
    key(24,344,"< >","CHANGE");key(139,344,"START","DEPLOY");key(389,344,"B","BACK");
}
static void kits(void){
    heading("OPERATOR","03    /    PROFILES");
    const char *desc[]={"8% faster movement. Slide again in 1.3 seconds.",
        "Pulse recharges in 9 seconds instead of 14.",
        "Take 18% less damage. Move 9% slower."};
    for(int i=0;i<3;i++){
        int y=74+78*i;
        bool on=selected==i;
        box(22,y,436,67,INK,153);if(on)highlight(22,y,436,67);
        for(int j=0;j<=i;j++)for(int k=0;k<19;k++)box(46+j*7-k/3,y+22+k,4,1,on?GOLD:MUTED,256);
        text(3,83,y+30,on?GOLD:WHITE,classes[i]);text(1,83,y+50,WHITE,desc[i]);
        if(kit==i)right(0,441,y+28,MUTED,"ACTIVE");
    }
    key(24,344,"A","SELECT");key(139,344,"START","DEPLOY");key(389,344,"B","BACK");
}
static void armory(void){
    heading("ARMORY","PRIMARY    /    SELECT");
    for(int i=0;i<4;i++){
        int y=74+43*i;
        bool on=i==selected;
        box(22,y,142,38,INK,151);
        if(on)highlight(22,y,142,38);
        text(3,34,y+27,on?GOLD:WHITE,gear[i].name);
        if(i==primary)right(0,154,y+23,MUTED,"SET");
    }
    const Gear *g=gear+selected;
    char numbers[42];snprintf(numbers,sizeof numbers,"%02d   /   %s",g->capacity,g->style);
    text(3,186,96,WHITE,g->name);text(0,186,113,GOLD,numbers);
    box(22,256,436,1,MUTED,105);
    const char *description[]={"Balanced speed and a steady rhythm.","Light and fast with a deep ammo pool.",
        "One tap sends a volley of three.","High zoom with a longer cooldown."};
    text(1,23,279,WHITE,description[selected]);
    snprintf(numbers,sizeof numbers,"BACKUP   /   %s",gear[selected==secondary?primary:secondary].name);text(0,23,302,MUTED,numbers);
    right(0,456,302,GOLD,"TAP B TO SWITCH IN A MATCH");
    key(24,344,"A","EQUIP");key(139,344,"START","DEPLOY");key(389,344,"B","BACK");
}
static void guide(void){
    heading("CONTROLS",assistOn?"AIM ASSIST    /    ON":"AIM ASSIST    /    OFF");
    const char *buttons[]={"UP / DOWN","LEFT / RIGHT","Y / A","UP + B","DOWN + B","L1 / R1","L2","R2","X  /  HOLD X","TAP B","SELECT / START"};
    const char *act[]={"MOVE FORWARD / BACK","TURN","STRAFE LEFT / RIGHT","SPRINT","QUICK TURN","AIM / FIRE","SLIDE IN MOVE DIRECTION","RADAR PULSE","RELOAD / PICK UP","SWITCH WEAPON","SCORES / PAUSE"};
    for(int i=0;i<11;i++){
        int y=71+i*19;
        if(!(i%2))box(22,y-15,436,21,0x606a6c,64);
        text(1,34,y,GOLD,buttons[i]);text(1,208,y,WHITE,act[i]);
    }
    highlight(22,277,436,30);text(1,34,297,WHITE,"TURN SPEED");
    text(1,208,297,GOLD,"<");center(1,325,297,GOLD,sensName[sensitivity]);text(1,428,297,GOLD,">");
    key(24,344,"< >","CHANGE");key(161,344,"A","AIM ASSIST");key(389,344,"B","BACK");
}
static void pauseMenu(void){
    box(0,0,W,H,INK,189);center(1,240,54,MUTED,venues[level]);center(5,240,103,WHITE,"PAUSED");
    const char *items[]={"RESUME","CONTROLS","LOADOUTS","LEAVE MATCH"};
    for(int i=0;i<4;i++){
        int y=114+39*i;
        box(127,y,226,36,INK,155);if(i==pauseRow)highlight(127,y,226,36);
        center(3,240,y+26,i==pauseRow?GOLD:WHITE,items[i]);
    }
    char next[64];snprintf(next,sizeof next,"%s    /    %s",queuedPack>=0?"NEXT SPAWN":"LOADOUT",queuedPack>=0||unchangedPack()?packs[activePack].name:"CUSTOM");
    center(0,240,290,packFileError?RED:GOLD,packFileError?"LOADOUTS   /   SAVE UNAVAILABLE":next);
    key(127,323,"A","SELECT");key(259,323,"B","BACK");
}
static void results(bool over){
    char s[64];
    box(0,0,W,H,INK,218);
    bool won=champion==0||friendly(0,champion);
    const char *headline=!over?"STANDINGS":champion<0?"DRAW":won?"VICTORY":"DEFEAT";
    text(4,40,47,!over||champion<0?WHITE:won?BLUE:RED,headline);
    if(team)snprintf(s,sizeof s,"ALPHA  %02d    /    %02d  BRAVO",score[0],score[1]);
    else snprintf(s,sizeof s,"%s   /   FIRST TO %d",venues[level],limit);
    right(1,440,44,MUTED,s);box(40,56,400,2,GOLD,256);
    text(0,50,78,MUTED,"RANK");text(0,112,78,MUTED,"PLAYER");
    right(0,277,78,MUTED,"KILLS");right(0,352,78,MUTED,"DEATHS");right(0,430,78,MUTED,"BEST");
    for(int k=0;k<total;k++){
        int id=standings[k],y=101+25*k;
        Color col=id?WHITE:INK;
        box(40,y-17,400,23,id?0x364043:GOLD,id?132:256);
        snprintf(s,sizeof s,"%02d",k+1);text(2,52,y,col,s);
        if(team)box(93,y-12,5,12,id%2?RED:BLUE,256);
        text(1,112,y,col,names[id]);
        int stat[]={p[id].kills,p[id].deaths,p[id].best};
        for(int j=0;j<3;j++){snprintf(s,sizeof s,"%d",stat[j]);right(2,277+j*76,y,col,s);}
    }
    if(over){snprintf(s,sizeof s,"%d  XP",matchXP);center(2,240,330,GOLD,s);}
    if(over){key(41,330,"A","REPLAY");key(366,330,"B","MENU");}
    else center(1,240,330,WHITE,"RELEASE SELECT TO CLOSE");
}
static void map(void){
    int x0=12,y0=12;
    box(x0-2,y0-2,NX*2+4,NY*2+4,0x070b0c,185);
    for(int c=0;c<CELLS;c++)if(solid(c)){
        box(x0+c%NX*2,y0+c/NX*2,2,2,height[c]>2?0xb6b9b8:0x828381,202);
    }
    if(team==2){
        int u=x0+2*cx(zone),v=y0+2*cy(zone);
        for(int i=0;i<30;i++)pix(u+roundf(cosf(i*TAU/30)*4),v+roundf(sinf(i*TAU/30)*4),GOLD);
    }
    if(team==3)for(int i=0;i<COUNT(tags);i++)if(tags[i].ttl){
        int u=x0+2*tags[i].x,v=y0+2*tags[i].y;
        box(u-1,v-2,3,4,tags[i].side?GOLD:BLUE,256);
    }
    int x=x0+(int)(me.x*2),y=y0+(int)(me.y*2);
    for(int i=1;i<total;i++)if(!p[i].dead){
        bool ally=friendly(i,0);
        if(ally||p[i].noise||radar||pulse){
            int u=x0+(int)(p[i].x*2),v=y0+(int)(p[i].y*2);
            box(u-2,v-2,5,5,INK,169);
            box(u-1,v-1,3,3,ally?BLUE:RED,256);
        }
    }
    line(x,y,x+(int)(8*cosf(me.a)),y+(int)(8*sinf(me.a)),WHITE);
    box(x-2,y-2,5,5,INK,220);box(x-1,y-1,3,3,WHITE,256);
    if(pulse)box(x0,y0+NY*2+2,60*pulse/180,2,GOLD,256);
    if(radar)box(x0,y0+NY*2+2,60*radar/900,2,BLUE,256);
}
static void badge(int x,int y,int w,const char *s,Color col){
    box(x-w/2,y-14,w,20,INK,214);center(0,x,y,col,s);
}
static void groundMarkers(float ca,float sa,float f,float horizon,float eye){
    int n=team==3?COUNT(tags):0;
    for(int k=-COUNT(drops);k<n;k++){
        float x,y;
        if(k<0){
            Drop *d=drops+(-k-1);
            if(!d->ttl||d->wait)continue;
            x=d->x;y=d->y;
        }else{
            if(!tags[k].ttl)continue;
            x=tags[k].x;y=tags[k].y;
        }
        float dx=x-me.x,dy=y-me.y,z=dx*ca+dy*sa;
        if(z<.5f||z>(k<0?6.f:12.f)||!visible(me.x,me.y,x,y))continue;
        int u=240+f*(dy*ca-dx*sa)/z,v=horizon+(eye-(k<0?.42f:.598f))*f/z;
        if(u<9||u>470||v<66||v>315)continue;
        if(k<0){
            int fade=z<4?223:140;
            for(int j=-4;j<=4;j++)box(u+j,v-abs(j)/2,1,2,GOLD,fade);
        }else{
            Color c=tags[k].side?GOLD:BLUE;
            v+=sinf(frame*.09f+k)*2.5f;
            box(u-6,v-8,12,16,INK,200);
            box(u-4,v-6,5,9,c,231);box(u+2,v-3,3,9,c,218);
            pix(u-2,v-5,INK);
        }
    }
}
static void zoneMarker(float ca,float sa,float f,float horizon,float eye){
    float dx=cx(zone)-me.x,dy=cy(zone)-me.y,z=dx*ca+dy*sa,u=dy*ca-dx*sa;
    int x=z>.01f?(int)cap(240+f*u/z,22,458):(u>=0?458:22);
    int y=z>.01f?(int)cap(horizon+(eye-1.6f)*f/z,76,151):150;
    if(inZone(&me)){x=240;y=78;}
    Color c=owner==0?BLUE:owner==1?RED:GOLD;
    for(int k=-10;k<=10;k++)box(x-10+abs(k),y+k,21-2*abs(k),1,INK,190);
    for(int k=-9;k<=9;k++){pix(x+k,y-9+abs(k),c);pix(x+k,y+9-abs(k),c);}
    center(0,x,y+4,c,x==22?"<":x==458?">":"Z");
    if(z>0&&z<11)for(int j=0;j<90;j++){
        float a=j*TAU/90,tx=cx(zone)+cosf(a)*2,ty=cy(zone)+sinf(a)*2;
        if(!canWalk(tx,ty))continue;
        float px=tx-me.x,py=ty-me.y,depth=px*ca+py*sa;
        if(depth<1||!visible(me.x,me.y,tx,ty))continue;
        int i=240+f*(py*ca-px*sa)/depth,k=horizon+(eye-.025f)*f/depth;
        box(i-1,k,3,2,c,163);
    }
}
static void HUD(void){
    char s[80];

    if(level==1)rain(82,104);
    if(pulse>135){
        int r=7*(180-pulse);
        for(int i=0;i<360;i++)
            box(240+cosf(i*PI/180)*r,180+sinf(i*PI/180)*r,2,1,BLUE,(pulse-135)*3);
    }
    if(!me.dead){

        if(me.hurt>0){
            int opacity=(int)cap((100-me.hp)*1.6f+(me.hurt>170?55:0),0,205);
            for(int j=0;j<28;j++){
                int a=(28-j)*opacity/28;
                box(j,j,W-j*2,1,0x872725,a);box(j,H-1-j,W-j*2,1,0x872725,a);
                box(j,1+j,1,H-2-j*2,0x872725,a);box(W-1-j,1+j,1,H-2-j*2,0x872725,a);
            }
            if(me.hurt>130)for(int k=-13;k<=13;k++){
                float angle=hurtAngle-me.a+k*.025f;
                box(239+(int)(sinf(angle)*61),179-(int)(cosf(angle)*61),3,3,0xe88162,256);
            }
        }
        if(!reload){
            if(zoom<.62f){
                int gap=5+(int)(recoil*6+pace*3);
                for(int d=-1;d<=1;d+=2){
                    int px=240+gap*d+(d==-1?-5:0),py=180+gap*d+(d==-1?-5:0);
                    box(px-1,179,8,3,INK,127);box(239,py-1,3,8,INK,127);
                    box(px,180,6,1,WHITE,256);box(240,py,1,6,WHITE,256);
                }
            }
            if(zoom>=.62f&&me.weapon==primary&&optic)glassMark(240,180,optic,1);
            else {box(238,178,5,5,INK,104);box(239,179,3,3,zoom>.62f?0xffcf96:WHITE,256);}
        }
        if(hitTicks){
            for(int i=-1;i<=1;i+=2)for(int j=-1;j<=1;j+=2){
                for(int n=5;n<=10;n++)box(239+i*n,179+j*n,2,2,killTicks>62?GOLD:WHITE,256);
            }
        }
        if(awardTicks){
            snprintf(s,sizeof s,"+%d   %s",award,bonus);
            badge(240,120,152,s,GOLD);
            if(killTicks>22)center(0,240,136,WHITE,names[lastTarget]);
            if(me.streak==3||me.streak==5||me.streak==7||multi>=2){
                if(me.streak==3)strcpy(s,"RADAR ONLINE");
                else if(me.streak==5)strcpy(s,"OVERDRIVE");
                else if(me.streak==7)strcpy(s,"GHOSTLINE");
                else snprintf(s,sizeof s,"%d STREAK",multi);
                badge(240,96,120,s,WHITE);
            }
        }
        if(nearDrop>=0){
            int which=drops[nearDrop].type;
            snprintf(s,sizeof s,"HOLD X   /   %s %s",which==me.weapon?"REFILL":"TAKE",gear[which].name);
            badge(240,242,173,s,GOLD);
            box(154,248,172,2,INK,210);box(154,248,172*pickupTicks/18,2,GOLD,256);
        }else if(swapTimer){
            badge(240,239,88,gear[me.weapon].name,WHITE);
        }else if(reload){
            badge(240,238,82,"RELOADING",WHITE);
            box(199,244,82-82*reload/reloadTime(),2,GOLD,256);
        }
        if(boost)badge(240,282,117,"OVERDRIVE",GOLD);
        if(me.shield>5&&!startTicks)badge(240,278,114,"PROTECTED",BLUE);
        box(11,312,91,36,INK,149);
        box(22,321,3,11,WHITE,242);box(18,325,11,3,WHITE,242);
        snprintf(s,sizeof s,"%d",(int)ceilf(me.hp));text(3,34,335,WHITE,s);
        box(17,340,78,3,MUTED,125);box(17,340,(int)(.78f*me.hp),3,me.hp>34?WHITE:RED,256);
        for(int i=1;i<5;i++)box(17+78*i/5,340,1,3,INK,208);
        if(me.streak>=2){
            snprintf(s,sizeof s,"%d STREAK",me.streak);shadeText(0,14,305,GOLD,s);
        }
        box(383,312,86,36,INK,155);
        int typ=me.weapon;
        const char *current=gear[typ].name;
        if(typ==primary&&optic){int x=456-width(0,current);right(0,x,306,GOLD,optics[optic]);}
        shadeText(0,466-width(0,current),306,WHITE,current);
        snprintf(s,sizeof s,"%02d",me.mag);right(4,436,343,me.mag<7?GOLD:WHITE,s);
        snprintf(s,sizeof s,"/%02d",gear[typ].capacity);text(0,441,339,MUTED,s);
        int cd[]={slideCD,scanCD},max[]={slideTime(),scanTime()};
        for(int i=0;i<2;i++){
            int u=177+66*i;
            box(u,326,60,21,INK,155);
            center(0,u+30,340,cd[i]?MUTED:WHITE,i?"R2  PULSE":"L2  SLIDE");
            box(u,346,60-60*cd[i]/max[i],1,cd[i]?GOLD:WHITE,235);
        }
    }else{
        box(0,0,W,H,INK,112);
        box(0,141,W,79,INK,200);
        snprintf(s,sizeof s,"ELIMINATED BY %s",names[killer]);center(4,240,179,RED,s);
        center(1,240,202,WHITE,"RESPAWNING");
        box(171,215,138*(RESPAWN-me.dead)/RESPAWN,3,GOLD,256);
    }
    map();
    int enemy=team?1:(standings[0]==0?standings[1]:standings[0]);
    box(174,10,132,27,INK,208);
    if(team==3)badge(240,53,145,tagNotice?(tagDenied?"DENIED   +25":"SECURED   +75"):"COLLECT TAGS",tagNotice?GOLD:WHITE);
    box(218,18,1,12,MUTED,135);box(261,18,1,12,MUTED,135);
    if(team==2){
        const char *status[]={"CAPTURE","HOLDING","HOSTILE","CONTESTED"};
        snprintf(s,sizeof s,"%s    %02d",status[owner+1],(zoneChange+59)/60);badge(240,53,122,s,owner==1?RED:GOLD);
    }
    snprintf(s,sizeof s,"%02d",points(0));center(3,194,32,WHITE,s);
    snprintf(s,sizeof s,"%02d",points(enemy));center(3,286,32,MUTED,s);
    snprintf(s,sizeof s,"%d:%02d",((timer+59)/60)/60,((timer+59)/60)%60);center(1,240,29,WHITE,s);
    for(int k=0;k<3;k++)if(feed[k].left){
        int a=feed[k].src,b=feed[k].dst,y=22+k*17;
        snprintf(s,sizeof s,"%s  >  %s",names[a],names[b]);
        int w=width(0,s);
        box(463-w,y-11,w+8,15,INK,187);right(0,467,y,!a?GOLD:!b?RED:WHITE,s);
    }
    if(startTicks){
        box(108,69,264,67,INK,186);
        snprintf(s,sizeof s,"%s  /  %s",venues[level],modes[team]);
        center(1,240,92,WHITE,s);snprintf(s,sizeof s,"%d",(startTicks+59)/60);center(4,240,126,GOLD,s);
    }
    if(pad&SELECT)results(false);
}

static void replayHUD(int ticks){
    char label[56];snprintf(label,sizeof label,"%s    /    %s",names[killer],gear[me.weapon].name);
    box(0,0,W,39,INK,202);box(0,321,W,39,INK,204);
    box(16,16,6,6,RED,235);text(2,29,25,WHITE,"KILLCAM");right(0,460,24,MUTED,venues[level]);
    text(2,17,347,WHITE,label);right(0,461,344,MUTED,"A    /    SKIP REPLAY");
    box(0,319,W*(RESPAWN-ticks)/RESPAWN,2,RED,232);
    box(232,180,5,1,WHITE,225);box(244,180,5,1,WHITE,225);box(240,178,1,5,WHITE,235);
}
