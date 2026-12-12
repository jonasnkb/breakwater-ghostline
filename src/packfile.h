/* Private v1 loadout file. No struct padding, native integer sizes or
   endianness on disk. A failed read never changes the in-memory presets. */
#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>
#include <errno.h>
#include <fcntl.h>
#include <unistd.h>
#include <sys/stat.h>

enum { PACK_BYTES=8+PACK_COUNT*(NAME_LEN+6)+4 };
static const char packFilename[]="ghostline-loadouts.bin";
static struct {
    char dir[1024];
    dev_t device;
    ino_t inode;
    bool blocked,present;
    uint8_t previous[PACK_BYTES];
} packDisk;

static uint32_t packCRC(const uint8_t *data){
    uint32_t sum=UINT32_MAX;
    for(int i=0;i<PACK_BYTES-4;i++){
        sum^=data[i];
        for(int j=0;j<8;j++)sum=(sum>>1)^((sum&1)?0xedb88320u:0);
    }
    return ~sum;
}
static void packSeal(uint8_t *data){
    uint32_t sum=packCRC(data);
    for(int j=0;j<4;j++)data[PACK_BYTES-4+j]=(uint8_t)(sum>>(8*j));
}
static bool packValid(const Loadout *q){
    if((unsigned)q->first>=GEAR_COUNT||(unsigned)q->second>=GEAR_COUNT||
       q->first==q->second||(unsigned)q->operatorId>=3||(unsigned)q->perk>=PERK_COUNT||(unsigned)q->optic>=4||(unsigned)q->skin>=4)return false;
    bool text=false;
    for(int j=0;j<=NAME_LEN;j++){
        if(!q->name[j])return text;
        if(!strchr(PACK_CHARS,q->name[j]))return false;
        if(q->name[j]!=' ')text=true;
    }
    return false;
}
static bool packEncode(uint8_t *out){
    if((unsigned)activePack>=PACK_COUNT)return false;
    memset(out,0,PACK_BYTES);
    memcpy(out,"GLPK",4);out[4]=1;out[5]=PACK_COUNT;out[6]=NAME_LEN;out[7]=activePack;
    int k=8;
    for(int i=0;i<PACK_COUNT;i++){
        const Loadout *q=&packs[i];
        if(!packValid(q))return false;
        memcpy(out+k,q->name,strlen(q->name));k+=NAME_LEN;
        out[k++]=q->first;out[k++]=q->second;out[k++]=q->operatorId;out[k++]=q->perk;out[k++]=q->optic;out[k++]=q->skin;
    }
    packSeal(out);return true;
}
static bool packDecode(const uint8_t *in){
    if(memcmp(in,"GLPK",4)||in[4]!=1||in[5]!=PACK_COUNT||in[6]!=NAME_LEN||in[7]>=PACK_COUNT)return false;
    uint32_t sum=packCRC(in);
    for(int j=0;j<4;j++)if(in[PACK_BYTES-4+j]!=(uint8_t)(sum>>(8*j)))return false;
    Loadout saved[PACK_COUNT]={0};
    int k=8;
    for(int i=0;i<PACK_COUNT;i++){
        Loadout *q=&saved[i];
        memcpy(q->name,in+k,NAME_LEN);k+=NAME_LEN;
        for(int j=1;j<NAME_LEN;j++)if(!q->name[j-1]&&q->name[j])return false;
        q->first=in[k++];q->second=in[k++];q->operatorId=in[k++];q->perk=in[k++];q->optic=in[k++];q->skin=in[k++];
        if(!packValid(q))return false;
    }
    memcpy(packs,saved,sizeof saved);activePack=in[7];return true;
}
static int packFolder(struct stat *st){
    int fd=open(packDisk.dir,O_RDONLY|O_CLOEXEC|O_NOFOLLOW|O_DIRECTORY);
    if(fd>=0&&fstat(fd,st)){close(fd);return -1;}
    return fd;
}
/* Return 1 for an exact regular file, 0 for no file, -1 otherwise.
   Reject links and special files before opening, then check the open fd. */
static int packRead(int dir,uint8_t *out){
    struct stat st;
    if(fstatat(dir,packFilename,&st,AT_SYMLINK_NOFOLLOW))return errno==ENOENT?0:-1;
    if(!S_ISREG(st.st_mode)||st.st_nlink!=1||st.st_size!=PACK_BYTES)return -1;
    int fd=openat(dir,packFilename,O_RDONLY|O_CLOEXEC|O_NOFOLLOW|O_NONBLOCK);
    if(fd<0)return -1;
    int result=-1;
    if(!fstat(fd,&st)&&S_ISREG(st.st_mode)&&st.st_nlink==1&&st.st_size==PACK_BYTES){
        size_t used=0;
        while(used<PACK_BYTES){
            ssize_t n=read(fd,out+used,PACK_BYTES-used);
            if(n<0&&errno==EINTR)continue;
            if(n<=0)break;
            used+=(size_t)n;
        }
        uint8_t tail;
        if(used==PACK_BYTES&&read(fd,&tail,1)==0)result=1;
    }
    return close(fd)?-1:result;
}
static bool packStorage(const char *directory){
    memset(&packDisk,0,sizeof packDisk);
    if(!directory)return true;
    packDisk.blocked=true;
    if(directory[0]!='/')return false;
    size_t n=strnlen(directory,sizeof packDisk.dir);
    if(n>=sizeof packDisk.dir)return false;
    while(n>1&&directory[n-1]=='/')n--;
    memcpy(packDisk.dir,directory,n);
    struct stat st;
    int dir=packFolder(&st);
    if(dir<0)return false;
    int result=packRead(dir,packDisk.previous);
    if(close(dir)||result<0||(result&&!packDecode(packDisk.previous)))return false;
    packDisk.device=st.st_dev;packDisk.inode=st.st_ino;
    packDisk.present=result!=0;packDisk.blocked=false;return true;
}
static bool storePacks(void){
    if(packDisk.blocked)return false;
    if(!packDisk.dir[0])return true;
    uint8_t data[PACK_BYTES],old[PACK_BYTES];
    if(!packEncode(data))return false;
    struct stat st;
    int dir=packFolder(&st);
    if(dir<0)return false;
    bool ok=false;
    if(st.st_dev!=packDisk.device||st.st_ino!=packDisk.inode)goto done;
    char tmp[64];
    int fd=-1;
    for(int j=0;j<16;j++){
        snprintf(tmp,sizeof tmp,".ghostline-%ld-%d.tmp",(long)getpid(),j);
        fd=openat(dir,tmp,O_WRONLY|O_CREAT|O_EXCL|O_NOFOLLOW|O_CLOEXEC,0600);
        if(fd>=0)break;
        if(errno!=EEXIST)goto done;
    }
    if(fd<0)goto done;
    size_t used=0;
    while(used<sizeof data){
        ssize_t n=write(fd,data+used,sizeof data-used);
        if(n<0&&errno==EINTR)continue;
        if(n<=0)break;
        used+=(size_t)n;
    }
    ok=used==sizeof data&&!fsync(fd);
    if(close(fd))ok=false;
    /* Don't replace a damaged, newly appeared or externally edited file. */
    if(ok)ok=packRead(dir,old)==(int)packDisk.present&&
             (!packDisk.present||!memcmp(old,packDisk.previous,sizeof old));
    if(ok)ok=renameat(dir,tmp,dir,packFilename)==0;
    if(!ok)unlinkat(dir,tmp,0);
    else{
        memcpy(packDisk.previous,data,sizeof data);packDisk.present=true;
        if(fsync(dir)&&errno!=EINVAL&&errno!=ENOTSUP)ok=false;
    }
done:
    if(close(dir))ok=false;
    return ok;
}
