#ifndef GHOSTLINE_SOUND_H
#define GHOSTLINE_SOUND_H

/* GHOSTLINE | original stereo score and procedural stereo soundstage at 44.1 kHz.
   Call sound_init once before audio starts. Serialize sound_play with
   sound_mix_stereo. count is the frame count, not the sample count.
   No allocations and no filesystem access in the game loop. */
#include <math.h>
#include <stdint.h>
#include <string.h>

enum {
    S_FIRE, S_ENEMY, S_HIT, S_KILL, S_HURT, S_DEATH, S_RELOAD, S_EMPTY,
    S_STEP, S_SELECT, S_START, S_WIN, S_LOSE, S_STREAK, S_BEEP,
    S_SURGE, S_HORN, S_GULL, S_BIRD, S_CHURCH, S_DUST, S_GUST,
    S_RUSH,S_TREBLE,S_ECLIPSE, BW_SFX_COUNT
};

void sound_init(void);
void sound_play(int effect, float volume);
void sound_play_pan(int effect,float volume,float pan);
void sound_mix_stereo(int16_t *out,int count,int isMenu,int map);

#define BW_FRAMES(ms) ((ms) * 441 / 10)
#define BW_VOICES 16

typedef struct {
    int16_t *pcm;
    int frames;
} BWClip;

typedef struct {
    int id, pos, step, gain, pan, lastL, lastR;
} BWVoice;

static int16_t bw_bank[BW_FRAMES(32000)];
static BWClip bw_clips[BW_SFX_COUNT];
static BWVoice bw_voices[BW_VOICES];
static uint32_t bw_seed;

typedef struct {
    float wind, low, rain, water, drop, splash, clap;
    float echo[8192];
} BWBus;
static struct {
    int tailL, tailR, index, activeWorld, nextEvent;
    unsigned eventNumber, feet;
    unsigned cursor;
    float music, duck, bed, gust, phase;
    BWBus bus[2];
} bw_spatial;
static BWClip bw_work;

static uint32_t bw_random(void) {
    bw_seed ^= bw_seed << 13;
    bw_seed ^= bw_seed >> 17;
    bw_seed ^= bw_seed << 5;
    return bw_seed;
}

static int16_t bw_store(float x) {
    return (int16_t)(x < -32767 ? -32767 : x > 32767 ? 32767 : x);
}

/* Times in ms. For a tone, a and b are the initial and final frequencies.
   For a noise layer they bound a pair of one-pole filters. */
static void bw_layer(int at, int ms, float rise, float gain, float a, float b, int noise) {
    int base = BW_FRAMES(at), n = BW_FRAMES(ms);
    if (base + n > bw_work.frames) n = bw_work.frames - base;
    if (n <= 0) return;
    float rad = 6.283185307f / 44100.f;
    float fast = 1.f - expf(-b*rad), slow = 1.f - expf(-a*rad);
    float attack = fmaxf(5.f, fminf(rise*44.1f, n*.9f));
    float decay = expf(-5.f/(n-attack)), bend = expf(-7.f/n);
    float phase = 0, pitch = (a-b)*rad, low = 0, mid = 0, env = gain*8192.f;
    for (int i=0; i<n; i++) {
        float s;
        if (noise) {
            float white = (float)(bw_random() >> 8) * (1.f/8388608.f) - 1.f;
            low += fast*(white-low);
            mid += slow*(low-mid);
            s = low-mid;
        } else {
            phase += b*rad + pitch;
            if (phase > 6.283185307f) phase -= 6.283185307f;
            pitch *= bend;
            s = sinf(phase);
        }
        if (i < attack) s *= i/attack;
        else env *= decay;
        if (n-i < 64) s *= (n-i)/64.f;
        int16_t *p = bw_work.pcm + base + i;
        *p = bw_store(*p + s*env);
    }
}

#define BW_TONE(at,len,rise,gain,start,end) bw_layer(at,len,rise,gain,start,end,0)
#define BW_AIR(at,len,rise,gain,low,high) bw_layer(at,len,rise,gain,low,high,1)

static void bw_echo(int ms, float gain) {
    int d = BW_FRAMES(ms);
    for (int i=d; i<bw_work.frames; i++) {
        int16_t *p = bw_work.pcm + i;
        *p = bw_store(*p + p[-d]*gain);
    }
}

static void bw_click(int at, float pitch, float g) {
    BW_AIR(at, 52, .2f, 1.2f*g, 930, 8200);
    BW_TONE(at, 31, .2f, .52f*g, 1.8f*pitch, pitch);
    BW_TONE(at+2, 55, .4f, .31f*g, 2.71f*pitch, 2.66f*pitch);
    BW_AIR(at+6, 74, .7f, 1.5f*g, 120, 1150);
}

/* The confirmation chimes and the two results cues share the same bell. */
static void bw_bell(int at, int ms, float hz, float g) {
    BW_TONE(at, ms, 4, g, hz*1.011f, hz);
    BW_TONE(at, ms/2, 1, .40f*g, hz*2.013f, hz*2.008f);
    BW_TONE(at, ms/3, 1, .24f*g, hz*3.93f, hz*3.93f);
}

static void bw_synthesize(int id) {
    switch (id) {
    case S_RUSH:
        BW_AIR(0,39,.2f,1.8f,1880,9320);
        BW_AIR(2,89,.3f,2.1f,360,3100);
        BW_TONE(1,60,1,.92f,910,121);
        BW_TONE(1,87,1,.69f,207,104);
        BW_AIR(19,131,1.1f,1.3f,171,1700);
        bw_echo(33,.13f);
        break;
    case S_TREBLE:
        BW_AIR(0,33,.3f,2.6f,735,6130);
        BW_TONE(1,87,.2f,1.03f,428,89);
        BW_AIR(5,174,.7f,2.5f,136,1350);
        BW_TONE(9,115,2,.37f,2428,1680);
        BW_AIR(82,163,3,.8f,66,1190);
        bw_echo(47,.17f);
        break;
    case S_ECLIPSE:
        BW_AIR(0,69,.15f,3.8f,630,9610);
        BW_TONE(0,110,.25f,1.4f,1070,137);
        BW_TONE(2,230,1,1.75f,236,63);
        BW_AIR(9,435,2,4.1f,85,1570);
        BW_AIR(111,565,4,1.4f,113,679);
        BW_TONE(103,265,1,.5f,2570,2330);
        bw_echo(121,.28f);
        bw_echo(257,.17f);
        break;
    case S_FIRE:
        BW_AIR(0, 40, .15f, 1.35f, 1100, 9000);
        BW_AIR(1, 142, .6f, 2.95f, 190, 3600);
        BW_AIR(8, 205, 2, 2.45f, 75, 970);
        BW_TONE(0, 73, .4f, .58f, 1960, 360);
        BW_TONE(1, 117, .7f, 1.13f, 460, 103);
        BW_TONE(13, 156, 1, .36f, 190, 78);
        BW_TONE(6, 95, 1, .25f, 1110, 595);
        /* Deep drum transient, distinct from the dry UI tick. */
        BW_AIR(10, 326, 7, 2.45f, 85, 740);
        BW_TONE(6, 185, 2, 1.17f, 209, 79);
        BW_AIR(44, 315, 4, .54f, 640, 2160);
        BW_AIR(110, 340, 5, .61f, 124, 1120);
        bw_echo(52, .16f);
        bw_echo(83, .09f);
        break;
    case S_ENEMY:
        BW_AIR(0, 75, .3f, 1.7f, 415, 4900);
        BW_AIR(4, 205, 1, 2.9f, 140, 1800);
        BW_TONE(1, 142, 1, .85f, 535, 155);
        BW_TONE(1, 100, .3f, .57f, 1470, 282);
        BW_AIR(72, 348, 9, 1.11f, 90, 750);
        BW_AIR(22, 425, 3, 1.22f, 185, 1200);
        bw_echo(69, .28f);
        bw_echo(94, .17f);
        break;
    case S_HIT:
        BW_AIR(0, 19, .12f, .95f, 1800, 8700);
        BW_TONE(0, 34, .2f, .8f, 1750, 1040);
        BW_AIR(1, 84, .45f, 1.6f, 310, 2200);
        BW_TONE(8, 92, 1, .95f, 534, 127);
        BW_TONE(14, 54, .3f, .91f, 2400, 1880);
        BW_TONE(15, 69, .4f, .4f, 940, 930);
        break;
    case S_KILL:
        BW_TONE(1, 221, 1, 1.34f, 338, 83);
        BW_AIR(0, 180, 1, 1.55f, 170, 1440);
        bw_click(0, 580, .62f);
        bw_bell(2, 149, 587, .68f);
        bw_bell(53, 223, 880, .69f);
        bw_bell(53, 285, 440, .39f);
        bw_echo(76, .13f);
        break;
    case S_HURT:
        BW_AIR(0, 72, .3f, 1.7f, 480, 5850);
        BW_AIR(2, 223, 2, 3.2f, 58, 1240);
        BW_TONE(0, 193, .8f, 1.3f, 266, 74);
        BW_TONE(6, 224, 2, .53f, 384, 118);
        BW_TONE(18, 251, 4, .45f, 187, 61);
        break;
    case S_DEATH:
        BW_AIR(0, 653, 5, 3.5f, 55, 1680);
        BW_TONE(0, 610, 3, 1.2f, 165, 56);
        BW_AIR(9, 825, 35, 3.13f, 90, 350);
        BW_TONE(11, 928, 35, .37f, 110, 67);
        BW_TONE(264, 872, 8, .68f, 113, 56);
        bw_echo(118, .22f);
        break;
    case S_RELOAD:
        bw_click(0, 660, 1.f);
        bw_click(45, 490, .81f);
        BW_AIR(83, 360, 28, .74f, 421, 4100);
        bw_click(391, 359, .90f);
        bw_click(438, 285, 1.35f);
        BW_TONE(435, 187, .5f, .92f, 308, 121);
        BW_AIR(460, 412, 12, 1.4f, 189, 823);
        BW_AIR(520, 425, 256, .73f, 710, 4370);
        bw_click(871, 756, 1.18f);
        bw_click(931, 515, 1.34f);
        BW_TONE(952, 187, 1, .52f, 391, 172);
        BW_AIR(947, 219, .5f, 1.2f, 60, 950);
        bw_echo(59, .11f);
        break;
    case S_EMPTY:
        bw_click(0, 393, .94f);
        BW_TONE(23, 100, .7f, .39f, 272, 217);
        BW_TONE(23, 86, .7f, .23f, 831, 641);
        break;
    case S_STEP:
        BW_AIR(0, 169, 3, 2.1f, 70, 800);
        BW_TONE(0, 132, 2, .55f, 155, 74);
        BW_AIR(14, 107, 3, .46f, 561, 5400);
        BW_AIR(46, 151, 9, 1.2f, 117, 1560);
        break;
    case S_SELECT:
        bw_click(0, 975, .38f);
        BW_TONE(4, 140, 1, .93f, 420, 190);
        BW_AIR(1, 175, 2, 1.17f, 90, 1330);
        BW_TONE(10, 132, 1, .22f, 1174, 1174);
        break;
    case S_START:
        BW_AIR(3, 430, 121, 1.4f, 60, 1700);
        BW_TONE(2, 569, 23, .79f, 139, 73);
        BW_TONE(21, 390, 58, .38f, 212, 220);
        BW_TONE(155, 640, 52, .23f, 293, 294);
        BW_AIR(139, 483, 1, 1.8f, 62, 680);
        bw_click(164, 751, .7f);
        BW_TONE(169, 434, 3, .86f, 268, 110);
        BW_AIR(169, 397, 12, 1.f, 245, 4900);
        bw_echo(108, .18f);
        break;
    case S_WIN: case S_LOSE: {
        /* A compressed answer to the menu's D-A-E-F theme. */
        static const float notes[2][4] = {
            {293.665f,220.f,329.628f,369.994f},
            {293.665f,220.f,207.652f,146.832f}
        };
        static const int times[4]={0,246,460,662};
        int win=id==S_WIN;
        for(int i=0;i<4;i++){
            int at=times[i];
            float hz=notes[!win][i];
            int len=i==3?1160:695;
            BW_TONE(at,len,11,.59f,hz*1.003f,hz);
            BW_TONE(at+19,len-20,28,.32f,hz*.996f,hz*.997f);
            BW_TONE(at,len/2,4,.27f,hz*2.00f,hz*2.006f);
            BW_TONE(at+2,len/2,9,.15f,hz*3.00f,hz*3.01f);
            if(i==0||i==3){
                BW_TONE(at+3,654,3,1.05f,187,57);
                BW_AIR(at,607,2,2.4f,70,900);
                BW_AIR(at+19,561,3,.43f,530,4010);
            }
        }
        BW_TONE(16,1231,154,.55f,73,73.41f);
        BW_TONE(345,1240,260,.43f,110.3f,110.f);
        BW_TONE(618,1075,103,.51f,146.8f,146.8f);
        BW_TONE(623,1026,110,.37f,win?220.4f:174.6f,win?220.f:174.6f);
        BW_AIR(116,1420,406,1.43f,75,997);
        bw_echo(159,.18f);
        break;
    }
    case S_STREAK:
        bw_bell(0, 218, 660, .79f);
        bw_bell(70, 218, 880, .79f);
        bw_bell(140, 218, 1108.73f, .79f);
        bw_bell(210, 426, 1320, .87f);
        BW_TONE(210, 519, 7, .56f, 395, 330);
        bw_echo(112, .15f);
        break;
    case S_BEEP:
        bw_bell(0, 152, 880, .88f);
        break;
    case S_SURGE: /* Three rolling peals, each one softer and lower. */
        BW_AIR(0, 728, 45, 1.13f, 240, 2200);
        BW_AIR(30, 1430, 82, 4.85f, 61, 688);
        BW_AIR(140, 2010, 84, 7.6f, 30, 220);
        BW_AIR(520, 2080, 160, 5.7f, 47, 300);
        BW_AIR(971, 2420, 292, 5.7f, 42, 195);
        BW_AIR(2150, 3070, 190, 4.11f, 34, 207);
        BW_TONE(51, 690, 107, .24f, 121, 41);
        bw_echo(108, .22f);bw_echo(159, .21f);
        break;
    case S_HORN:
        for(int h=1;h<=5;h++){
            BW_TONE(3, 2620, 333, 1.2f/h, 114*h,111*h);
            BW_TONE(105, 2120, 407, .64f/h, 149*h,147*h);
        }
        BW_AIR(5, 2835, 319, 1.4f, 80, 660);
        bw_echo(304,.27f);
        break;
    case S_GULL:
        for(int h=1;h<=3;h++){
            BW_TONE(0, 495, 63, .85f/h, 677*h,968*h);
            BW_TONE(123, 584, 76, .9f/h, 1072*h,601*h);
            BW_TONE(638, 389, 38, .77f/h, 943*h,669*h);
        }
        bw_echo(218,.14f);
        break;
    case S_BIRD:
        BW_TONE(0, 172, 23, .63f, 2060,3318);
        BW_TONE(114, 191, 24, .81f, 3020,2120);
        BW_TONE(312, 124, 11, .59f, 2225,2600);
        BW_TONE(410, 187, 14, .75f, 2297,3026);
        BW_TONE(666, 210, 14, .6f, 2801,1740);
        bw_echo(172,.16f);
        break;
    case S_CHURCH:
        for(int i=0;i<2;i++){
            int t=i*975;
            bw_bell(t,2135,391,.71f);
            BW_TONE(t+15,1860,20,.60f,467,466);
            BW_TONE(t+8,1739,13,.37f,196,196);
            BW_TONE(t+2,550,11,.22f,1011,1011);
        }
        bw_echo(224,.23f);
        break;
    case S_DUST:
        BW_AIR(2, 2210, 680, 3.92f, 39, 421);
        BW_AIR(130, 1950, 560, 1.08f, 540, 3230);
        BW_TONE(138, 1440, 550, .25f, 319, 423);
        BW_TONE(740, 1520, 310, .19f, 472, 314);
        break;
    case S_GUST:
        BW_AIR(0, 2650, 455, 3.57f, 60, 362);
        BW_AIR(350, 2200, 855, 1.54f, 270, 1991);
        BW_AIR(546, 1260, 510, .55f, 1750, 6448);
        break;
    }
}

void sound_init(void) {
    static const int ms[] = {475,498,118,370,310,1180,1210,132,205,186,850,1980,1890,770,160,
                             5400,3030,1250,1120,3350,2450,2770,203,284,731};
    static const int peak[] = {
        21900,14400,18000,21400,19200,20700,17300,13600,
        12500,12900,19800,20500,19000,18800,12900,
        24900,14900,12200,11200,13800,16800,16800,17600,19800,23700
    };
    typedef char bw_ms_check[(sizeof ms/sizeof *ms==BW_SFX_COUNT && sizeof peak/sizeof *peak==BW_SFX_COUNT)?1:-1];
    (void)sizeof(bw_ms_check);
    memset(bw_bank, 0, sizeof bw_bank);
    memset(bw_voices, 0, sizeof bw_voices);
    bw_seed = UINT32_C(0xd0c90009);
    memset(&bw_spatial, 0, sizeof bw_spatial);
    bw_spatial.activeWorld=-1;
    bw_spatial.duck=1.f;
    int offset = 0;
    for (int id=0; id<BW_SFX_COUNT; id++) {
        bw_work.pcm = bw_bank + offset;
        bw_work.frames = BW_FRAMES(ms[id]);
        if(offset+bw_work.frames+1>(int)(sizeof bw_bank/sizeof bw_bank[0]))return;
        bw_clips[id] = bw_work;
        offset += bw_work.frames+1; /* guard sample for interpolation */
        bw_synthesize(id);
        int top = 1;
        for (int i=0; i<bw_work.frames; i++) {
            int p = bw_work.pcm[i];
            if (p < 0) p = -p;
            if (p > top) top = p;
        }
        for (int i=0; i<bw_work.frames; i++) {
            float s = (float)bw_work.pcm[i]/top;
            float fade = bw_work.frames-i < 512 ? (bw_work.frames-i)/512.f : 1.f;
            bw_work.pcm[i] = bw_store(peak[id]*fade*s*1.58f/(1.f+.58f*fabsf(s)));
        }
    }
}

void sound_play_pan(int effect, float volume, float pan) {
    if ((unsigned)effect >= BW_SFX_COUNT || !(volume > 0) || !bw_clips[effect].frames) return;
    int gain = volume >= 1 ? 2048 : (int)(volume*2048);
    if (!gain) return;
    if(!(pan>=-1.f&&pan<=1.f))pan=pan<0.f?-1.f:pan>0.f?1.f:0.f;
    if(effect==S_SELECT)bw_spatial.duck=.74f;
    if(effect==S_START||effect==S_WIN||effect==S_LOSE)bw_spatial.duck=.30f;
    int max = effect == S_ENEMY ? 4 : effect == S_FIRE ? 3 :
              effect == S_HIT || effect == S_HURT ? 2 : 1;
    int copies = 0, cost = 65536;
    BWVoice *old = NULL, *slot = NULL;
    for (int i=0; i<BW_VOICES; i++) {
        BWVoice *v = bw_voices+i;
        if (!v->gain) { slot=v; cost=0; continue; }
        if (effect == v->id) {
            if (!v->pos && (effect!=S_ENEMY||fabsf(v->pan/1024.f-pan)<.45f)){
                if (gain>v->gain){v->gain=gain;v->pan=(int)(pan*1024.f);}
                return;
            }
            copies++;
            if (!old || v->pos > old->pos) old = v;
        }
        int tail = bw_clips[v->id].frames - (v->pos>>12);
        int value = v->gain + (tail < 10000 ? tail : 10000);
        if (v->id == S_STEP || v->id == S_ENEMY) value /= 3;
        if (value < cost) { slot=v; cost=value; }
    }
    if (copies >= max) slot = old;
    if(!slot)return;
    bw_spatial.tailL+=slot->lastL;bw_spatial.tailR+=slot->lastR;
    int spread = effect == S_STEP ? 408 : effect == S_ENEMY ? 239 :
                 effect == S_FIRE ? 104 : effect == S_HURT ? 186 : effect>=S_SURGE?368:0;
    slot->step = 4096 + (int)(bw_random()%(2*spread+1)) - spread;
    slot->id = effect;
    slot->gain = gain;
    slot->pan=(int)(pan*1024.f);
    slot->lastL=slot->lastR=slot->pos=0;
}

void sound_play(int effect,float volume){
    float pan=0;
    if(effect==S_STEP)pan=(++bw_spatial.feet&1)?.13f:-.13f;
    if(effect==S_RELOAD)pan=.14f;
    if(effect==S_ENEMY)pan=((int)(bw_random()>>23)-256)*(1.f/432.f);
    sound_play_pan(effect,volume,pan);
}

static void sound_arcade(int id){
    static const int clip[]={S_FIRE,S_RUSH,S_TREBLE,S_ECLIPSE};
    sound_play(clip[id&3],.84f);
}
static inline float bw_noise(void){
    return (bw_random()>>8)*(1.f/8388608.f)-1.f;
}

/* Distant events originate around the listener. Day docks, night ferry,
   country lane and dry streets have independent event palettes. */
static void bw_weather(int map,int count){
    if(bw_spatial.activeWorld!=map){
        bw_spatial.activeWorld=map;
        bw_spatial.nextEvent=map==1?68000:33000;
        bw_spatial.eventNumber=0;
    }
    bw_spatial.nextEvent-=count;
    if(bw_spatial.nextEvent<=0){
        unsigned n=bw_spatial.eventNumber++;
        float pan=bw_noise()*.77f;
        int id=S_GUST,gap=5;
        float gain=.20f;
        if(map==0){
            id=n%3==1?S_HORN:S_GULL;
            gain=id==S_HORN?.16f:.125f;
        }else if(map==1){
            id=n%2?S_GUST:S_SURGE;
            gain=id==S_SURGE?.63f:.32f;gap=4;
            if(id==S_SURGE)pan*=.66f;
        }else if(map==2){
            id=n%4==2?S_CHURCH:S_BIRD;
            gain=id==S_CHURCH?.088f:.096f;gap=3;
        }else{
            id=n%3?S_GUST:S_DUST;
            gain=.195f;
        }
        sound_play_pan(id,gain,pan);
        bw_spatial.nextEvent=gap*44100+(int)(bw_random()%147000);
    }
    bw_spatial.phase+=count*.0000216f;
    if(bw_spatial.phase>6.2831853f)bw_spatial.phase-=6.2831853f;
    bw_spatial.gust+=.05f*(bw_noise()-bw_spatial.gust);
}

static inline float bw_air(BWBus *b,int map,float broad,float gust){
    float n=bw_noise(),w=bw_noise();
    b->wind+=.031f*(.57f*broad+.43f*n-b->wind);
    b->low+=.0052f*(b->wind-b->low);
    b->water+=.116f*(w-b->water);
    b->rain+=.53f*(n-b->rain);
    float air=b->wind-b->low;
    if(map==1){
        /* Surface patter and individual droplets against a correlated gust. */
        if(w>.9983f)b->drop=.55f+n*.4f;
        if(n>.99961f)b->splash=.58f;
        b->drop*=.991f;
        b->splash*=.9986f;
        b->clap+=.273f*(b->splash*n-b->clap);
        return (5320*air+2120*b->water+980*b->rain)*gust
               +4080*b->drop*b->rain+3200*b->clap;
    }
    if(map==2)return (1270*air+365*b->water+91*b->rain)*gust;
    if(map==3)return (2620*air+427*b->water+133*b->rain)*gust;
    return (3240*air+1020*b->water+177*b->rain)*gust;
}

static inline int16_t bw_limit(float v){
    if(v>21100.f)v=31900.f-116640000.f/(v-10300.f);
    else if(v< -21100.f)v=-31900.f-116640000.f/(v+10300.f);
    return (int16_t)v;
}

void sound_mix_stereo(int16_t *out,int count,int isMenu,int map){
    if(!out||count<=0)return;
    map=map>=0&&map<=3?map:0;
    if(!isMenu)bw_weather(map,count);
    float gust=.93f+.23f*sinf(bw_spatial.phase)+bw_spatial.gust*.52f;
    const float room=map==0?.122f:map==1?.17f:map==2?.077f:.159f;
    BWBus *left=&bw_spatial.bus[0],*right=&bw_spatial.bus[1];
    while(count>0){
        int n=count>128?128:count;
        float l[128]={0},r[128]={0};
        for(int k=0;k<BW_VOICES;k++){
            BWVoice *v=bw_voices+k;
            if(!v->gain)continue;
            BWClip clip=bw_clips[v->id];
            int pos=v->pos;
            int lg=v->pan>0?1024-v->pan*7/8:1024-v->pan/8;
            int rg=v->pan<0?1024+v->pan*7/8:1024+v->pan/8;
            for(int i=0;i<n;i++){
                int index=pos>>12;
                if(index>=clip.frames){
                    v->gain=v->lastL=v->lastR=0;
                    break;
                }
                int a=clip.pcm[index],b=clip.pcm[index+1];
                int s=(a+((b-a)*(pos&4095)>>12))*v->gain/2048;
                v->lastL=s*lg/1024;v->lastR=s*rg/1024;
                l[i]+=v->lastL;r[i]+=v->lastR;
                pos+=v->step;
            }
            v->pos=pos;
        }
        for(int i=0;i<n;i++){
            int idx=bw_spatial.index;
            float a=l[i]+bw_spatial.tailL,b=r[i]+bw_spatial.tailR;
            bw_spatial.tailL=bw_spatial.tailL*63/64;
            bw_spatial.tailR=bw_spatial.tailR*63/64;
            /* Cross-feed the opposite wall after one reflection. */
            float rl=left->echo[(idx+8192-1417)&8191]+.58f*right->echo[(idx+8192-3833)&8191];
            float rr=right->echo[(idx+8192-1793)&8191]+.58f*left->echo[(idx+8192-4513)&8191];
            left->echo[idx]=(a+.475f*rl)*room;
            right->echo[idx]=(b+.475f*rr)*room;
            bw_spatial.index=(idx+1)&8191;
            a+=rl;b+=rr;
            if(isMenu){
                if(bw_spatial.music<1.f)bw_spatial.music+=.00039f;
                if(bw_spatial.bed>0.f)bw_spatial.bed-=.000132f;
            }else{
                if(bw_spatial.music>0.f)bw_spatial.music-=.000125f;
                if(bw_spatial.bed<1.f)bw_spatial.bed+=.000155f;
            }
            if(bw_spatial.bed>0.f){
                float broad=bw_noise();
                a+=bw_spatial.bed*bw_air(left,map,broad,gust);
                b+=bw_spatial.bed*bw_air(right,map,broad,gust);
            }
#ifdef MUSIC_FRAMES
            if(bw_spatial.music>0.f){
                unsigned p=bw_spatial.cursor;
                unsigned next=p+1u;
                if(next>=MUSIC_FRAMES*2u)next=0;
                const int16_t *from=musicPCM+(p&~1u);
                const int16_t *to=musicPCM+(next&~1u);
                if(bw_spatial.duck<1.f)bw_spatial.duck+=.000035f;
                float gain=.327f*bw_spatial.music*bw_spatial.duck;
                a+=(from[0]+to[0])*gain;
                b+=(from[1]+to[1])*gain;
                bw_spatial.cursor=next;
            }
#endif
            *out++=bw_limit(a);
            *out++=bw_limit(b);
        }
        count-=n;
    }
}

#undef BW_FRAMES
#undef BW_VOICES
#undef BW_TONE
#undef BW_AIR
#endif
