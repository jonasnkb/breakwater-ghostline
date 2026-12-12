/* Compile standalone with cc -std=c99 -Wall -Wextra tools/test_packfile.c */
#ifdef __APPLE__
#define _DARWIN_C_SOURCE 1
#endif
#define _POSIX_C_SOURCE 200809L
#ifdef NDEBUG
#undef NDEBUG
#endif
#include <stdlib.h>
#include <assert.h>
#include <errno.h>
#include <unistd.h>
enum { PACK_COUNT=5, NAME_LEN=10, PERK_COUNT=4, GEAR_COUNT=4 };
typedef struct { char name[NAME_LEN+1]; int first,second,operatorId,perk,optic,skin; } Loadout;
static Loadout packs[PACK_COUNT];
static int activePack;
#define PACK_CHARS "ABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789- "
/* Model a failed flush of the temporary file, just before replacement. */
static int failFlush;
static int testFlush(int fd){
    if(failFlush){errno=EIO;return -1;}
    return fsync(fd);
}
#define fsync testFlush
#include "../src/packfile.h"
#undef fsync

static char path[256];
static void raw(const uint8_t *bytes,size_t n){
    FILE *f=fopen(path,"wb");assert(f);
    assert(fwrite(bytes,1,n,f)==n);assert(!fclose(f));
}
static void unchanged(const uint8_t *bytes,size_t n){
    uint8_t got[PACK_BYTES+2];
    FILE *f=fopen(path,"rb");assert(f);
    assert(fread(got,1,sizeof got,f)==n);assert(!ferror(f));assert(!memcmp(got,bytes,n));
    assert(!fclose(f));
}
static void malformed(const char *dir,const uint8_t *data,size_t n){
    raw(data,n);activePack=0;
    Loadout before[PACK_COUNT];memcpy(before,packs,sizeof before);
    assert(!packStorage(dir));assert(!storePacks());
    assert(!memcmp(before,packs,sizeof before)&&activePack==0);
    unchanged(data,n);
}
int main(void){
    char dir[]="/tmp/ghostline-packs-XXXXXX";
    assert(mkdtemp(dir));snprintf(path,sizeof path,"%s/%s",dir,packFilename);
    char missing[256];snprintf(missing,sizeof missing,"%s/missing",dir);
    char longPath[1050];memset(longPath,'a',sizeof longPath);longPath[0]='/';longPath[1049]=0;
    assert(packStorage(NULL)&&storePacks());
    assert(!packStorage("")&&!storePacks());assert(!packStorage("abc")&&!storePacks());
    assert(!packStorage(longPath)&&!storePacks());assert(!packStorage(missing)&&!storePacks());
    assert(packStorage(dir));assert(access(path,F_OK)&&errno==ENOENT);
    for(int i=0;i<PACK_COUNT;i++)packs[i]=(Loadout){"PACK 1",i%4,(i+1)%4,i%3,i%4,(3-i%4),i%4};
    strcpy(packs[0].name,"Z-1 ABCD09");activePack=4;
    assert(storePacks());assert(!packStorage(path)&&!storePacks());
    char slash[128];snprintf(slash,sizeof slash,"%s/",dir);
    assert(packStorage(slash));strcpy(packs[4].name,"ECHO");assert(storePacks());
    uint8_t valid[PACK_BYTES+1]={0},bad[PACK_BYTES+1];
    assert(packEncode(valid));unchanged(valid,PACK_BYTES);
    Loadout expected[PACK_COUNT];memcpy(expected,packs,sizeof packs);
    memset(packs,0,sizeof packs);activePack=0;
    assert(packStorage(dir));assert(activePack==4);
    for(int i=0;i<PACK_COUNT;i++){
        const Loadout *a=packs+i,*b=expected+i;
        assert(!strcmp(a->name,b->name)&&a->first==b->first&&a->second==b->second);
        assert(a->operatorId==b->operatorId&&a->perk==b->perk&&a->optic==b->optic&&a->skin==b->skin);
    }
    activePack=-1;assert(!storePacks());activePack=4;
    packs[1].first=256;assert(!storePacks());packs[1]=expected[1];
    memset(packs[1].name,'A',sizeof packs[1].name);assert(!storePacks());packs[1]=expected[1];
    failFlush=1;activePack=3;assert(!storePacks());failFlush=0;
    unchanged(valid,PACK_BYTES);
    assert(packStorage(NULL));activePack=0;assert(storePacks());unchanged(valid,PACK_BYTES);
    /* Preserve edits or corruption that arrive after a successful load. */
    assert(packStorage(dir));raw(valid,6);assert(!storePacks());unchanged(valid,6);
    for(int i=0;i<PACK_BYTES;i++)malformed(dir,valid,i);
    malformed(dir,valid,PACK_BYTES+1);
    for(int i=0;i<PACK_BYTES;i++){
        memcpy(bad,valid,sizeof bad);bad[i]^=1;malformed(dir,bad,PACK_BYTES);
    }
    const int edits[][2]={{0,'X'},{4,2},{5,4},{6,11},{7,5},{8,'a'},{9,0},
                          {18,4},{19,0},{20,3},{21,4},{22,4},{23,4},{PACK_BYTES-5,4}};
    for(size_t i=0;i<sizeof edits/sizeof edits[0];i++){
        memcpy(bad,valid,sizeof bad);bad[edits[i][0]]=edits[i][1];
        packSeal(bad);malformed(dir,bad,PACK_BYTES);
    }
    memcpy(bad,valid,sizeof bad);memset(bad+8,' ',NAME_LEN);packSeal(bad);
    malformed(dir,bad,PACK_BYTES);
    assert(!unlink(path));assert(packStorage(dir));
    assert(!symlink(missing,path));assert(!storePacks());assert(!packStorage(dir));
    assert(!storePacks());assert(access(missing,F_OK)&&errno==ENOENT);assert(!unlink(path));
    assert(!mkfifo(path,0600));assert(!packStorage(dir));assert(!storePacks());assert(!unlink(path));
    raw(valid,PACK_BYTES);assert(!link(path,missing));assert(!packStorage(dir));
    assert(!storePacks());unchanged(valid,PACK_BYTES);assert(!unlink(missing));
    assert(packStorage(dir));assert(!unlink(path));assert(!rmdir(dir));
    assert(!storePacks());assert(packStorage(NULL)&&storePacks());
    puts("Loadout storage tests passed");
    return 0;
}
