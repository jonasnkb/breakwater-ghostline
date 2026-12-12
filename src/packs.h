/* A saved loadout is distinct from the gear picked up during a life. */
enum { PACK_COUNT=5, NAME_LEN=10, PERK_COUNT=4, OPTIC_COUNT=4 };
typedef struct { char name[NAME_LEN+1]; int first,second,operatorId,perk,optic,skin; } Loadout;
#define PACK_CHARS "ABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789- "
enum { RECOVER, QUICK, FOCUS, RELAY };
static const char *perks[]={"SECOND WIND","FAST HANDS","QUICKSTEP","RELAY"};
static const char *effects[]={"Recover 20 HP per elimination.","Reload 30% faster.","Slide cooldown is 25% shorter.","Pulse cooldown is 25% shorter."};
#define DEFAULT_PACKS {{"VANGUARD",WAVE,RIPTIDE,0,RECOVER,0,0},{"SURGE",RIPTIDE,HAVOC,0,FOCUS,1,1},{"NOMAD",HAVOC,LYNX,2,QUICK,2,2},{"OVERLOOK",LYNX,WAVE,1,RELAY,3,3},{"PHANTOM",WAVE,HAVOC,1,QUICK,2,2}}
static Loadout packs[PACK_COUNT]=DEFAULT_PACKS;
static int activePack;
#include "packfile.h"
static int secondary=RIPTIDE,perk,optic,skin;
static const char *finishes[]={"FIELD","ARCTIC","COPPER","GRAPHITE"};
static const char *optics[]={"STANDARD","EMBER","HALO","ECLIPSE"};
static const char *opticInfo[]={"Original sight and zoom.","1.3x   /   Red dot","1.7x   /   Illuminated ring","2.5x   /   Fine crosshair"};
static int sightArt(int type,int glass){
    const int models[]={type,WAVE,HAVOC,LYNX};
    return models[glass];
}
static float lensPower(int type){
    const float power[]={gear[type].zoom,83,194,415};
    return power[type==primary?optic:0];
}
static int packChoice,packRow,nameCursor,packOrigin,queuedPack=-1;
static bool packFileError;
static Loadout draft;
static char typed[NAME_LEN+1];
static int reserveFor(int a,int b){return a==b?(a==RIPTIDE?WAVE:RIPTIDE):b;}
static void setPrimary(int v){
    if(secondary==v)secondary=primary;
    primary=v;secondary=reserveFor(primary,secondary);
}
static void applyPack(void){
    const Loadout *l=&packs[activePack];
    primary=l->first;secondary=l->second;kit=l->operatorId;perk=l->perk;optic=l->optic;skin=l->skin;queuedPack=-1;
}
static void initPacks(const char *folder){
    const Loadout base[]=DEFAULT_PACKS;
    memcpy(packs,base,sizeof packs);activePack=0;
    packFileError=!packStorage(folder);
    applyPack();
}
static bool unchangedPack(void){
    Loadout *l=packs+activePack;
    return l->first==primary&&l->second==secondary&&l->operatorId==kit&&l->perk==perk&&l->optic==optic&&l->skin==skin;
}
static void clearPending(void){if(queuedPack>=0)applyPack();}
static void openPacks(int origin){
    packOrigin=origin;packChoice=activePack;state=LOADOUTS;
}
static bool nameValid(void){return typed[strspn(typed," ")]!=0;}
static void typeName(int step,int d){
    if(tap&B){state=EDIT_PACK;return;}
    nameCursor=((nameCursor/10+step+4)%4)*10+(nameCursor%10+d+10)%10;
    size_t n=strlen(typed);
    if((tap&X)||((tap&A)&&nameCursor==38)){if(n)typed[n-1]=0;return;}
    if((tap&START)||((tap&A)&&nameCursor==39)){
        if(!nameValid())return;
        while(n&&typed[n-1]==' ')typed[--n]=0;
        size_t spaces=strspn(typed," ");
        memset(draft.name,0,sizeof draft.name);
        memcpy(draft.name,typed+spaces,n-spaces);state=EDIT_PACK;
    }else if((tap&A)&&n<NAME_LEN){
        typed[n]=PACK_CHARS[nameCursor];typed[n+1]=0;
    }
}
static void editField(int dir){
    if(packRow<=1){
        int *a=packRow?&draft.second:&draft.first,*b=packRow?&draft.first:&draft.second;
        int next=(*a+dir+GEAR_COUNT)%GEAR_COUNT;
        if(next==*b)*b=*a;
        *a=next;
    }
    if(packRow==2)draft.optic=(draft.optic+dir+OPTIC_COUNT)%OPTIC_COUNT;
    if(packRow==3)draft.operatorId=(draft.operatorId+dir+3)%3;
    if(packRow==5)draft.skin=(draft.skin+dir+4)%4;
    if(packRow==4)draft.perk=(draft.perk+dir+PERK_COUNT)%PERK_COUNT;
}
static void newMatch(void);
static void choosePack(bool save,bool deploy){
    bool changed=save||packChoice!=activePack||!packDisk.present||packDisk.previous[7]!=activePack;
    if(save)packs[packChoice]=draft;
    activePack=packChoice;
    if(changed||packFileError)packFileError=!storePacks();
    if(packOrigin==PAUSE){
        queuedPack=activePack;state=PAUSE;pauseRow=0;
    }else{
        applyPack();state=HOME;menu=0;
        if(deploy)newMatch();
    }
}
static void packInput(int step,int d){
    if(state==NAME_PACK){typeName(step,d);return;}
    if(state==LOADOUTS){
        packChoice=(packChoice+step+d+PACK_COUNT)%PACK_COUNT;
        if(tap&B)state=packOrigin;
        else if(tap&X){
            draft=packs[packChoice];packRow=0;state=EDIT_PACK;
            if(packChoice==activePack&&queuedPack<0){
                draft.first=primary;draft.second=reserveFor(primary,secondary);
                draft.operatorId=kit;draft.perk=perk;draft.optic=optic;draft.skin=skin;
            }
        }else if(tap&(A|START))choosePack(false,tap&START);
    }else{
        packRow=(packRow+step+6)%6;
        if(tap&B)state=LOADOUTS;
        else if(tap&X){memcpy(typed,draft.name,sizeof typed);nameCursor=0;state=NAME_PACK;}
        else if(tap&(A|START))choosePack(true,tap&START);
        else if(d)editField(d);
    }
}
static int reloadTime(void){return perk==QUICK?44:RELOAD;}
