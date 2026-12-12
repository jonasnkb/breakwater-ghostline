/* Local atmospheric light and carried particles. All positions are in the
   arena's right-handed grid. No particle state or gameplay RNG is consumed. */
typedef struct {
    float x,y,h;
    unsigned char kind;
} WxLamp;
typedef struct {
    float x,y,size;
    int amount,kind;
} WxSpot;

enum { WX_COOL, WX_WARM, WX_RED, WX_DAY, WX_BROW };
static const Color wxTones[]={0x99dbff,0xffbb60,0xff4025,0xffdeb1,0xace7ff};
/* Centres of the actual floodlights, work lights and navigation lamps from
   tools/harbour.py. Keep the overhead lamps separate from wall sconces. */
static const WxLamp wxShip[]={
    {6.08,7,1.65,WX_COOL},{6.08,9,1.65,WX_COOL},{6.08,15,1.65,WX_COOL},{6.08,17,1.65,WX_COOL},
    {4.66,10.4,1.54,WX_WARM},{4.66,12.1,1.54,WX_WARM},{4.66,13.66,1.54,WX_WARM},
    {6.28,6.5,2.95,WX_WARM},{6.28,12.5,2.95,WX_WARM},
    {6.52,7.61,4.96,WX_BROW},{6.52,9.81,4.96,WX_BROW},{6.52,12.01,4.96,WX_BROW},
    {6.52,14.21,4.96,WX_BROW},{6.52,16.41,4.96,WX_BROW},
    {3,9.5,6.84,WX_RED},{3,14.5,6.84,WX_RED},{3,10,8.04,WX_RED},{3,14,8.04,WX_RED},
    {3,10.68,9.24,WX_RED},{3,13.32,9.24,WX_RED},
    {24.92,4.18,3.89,WX_COOL},{24.92,19.18,3.89,WX_COOL},
    {8.4,4.27,3.94,WX_WARM},{14.6,3.07,3.94,WX_COOL},{16.43,18.3,3.94,WX_COOL},
    {8.4,4.27,2.06,WX_WARM},{14.6,3.07,2.06,WX_WARM},{11.09,17.4,2.06,WX_WARM},
    {19.36,11.23,2.06,WX_COOL},{21.5,16.3,2.06,WX_COOL},{13.37,10.4,2.06,WX_WARM},
    {16.43,18.3,3.62,WX_COOL},{25.3,17.8,2.06,WX_COOL},
    {4,.87,2.56,WX_COOL},{11,.87,2.56,WX_WARM},{18,.87,2.56,WX_COOL},{25,.87,2.56,WX_WARM},
    {4,23.13,2.56,WX_COOL},{11,23.13,2.56,WX_WARM},{18,23.13,2.56,WX_COOL},{25,23.13,2.56,WX_WARM},
    {.84,4,1.83,WX_RED},{.84,10,1.83,WX_RED},{.84,14,1.83,WX_RED},{.84,20,1.83,WX_RED},
    {29.16,4,1.83,WX_RED},{29.16,10,1.83,WX_RED},{29.16,14,1.83,WX_RED},{29.16,20,1.83,WX_RED},
    {4,.87,.79,WX_RED},{11,.87,.79,WX_RED},{18,.87,.79,WX_RED},{25,.87,.79,WX_RED},
    {4,23.13,.79,WX_RED},{11,23.13,.79,WX_RED},{18,23.13,.79,WX_RED},{25,23.13,.79,WX_RED},
    {14,15.5,1.41,WX_COOL},{16,15.5,1.41,WX_COOL},
    {.84,9,7.79,WX_RED},{.84,15,7.79,WX_RED}
};
static const WxLamp wxQuay[]={
    {3.72,3,3.97,WX_DAY},{3.72,12,3.97,WX_DAY},{3.72,21,3.97,WX_DAY},
    {26.28,3,3.97,WX_DAY},{26.28,12,3.97,WX_DAY},{26.28,21,3.97,WX_DAY},
    {17,9.5,1.41,WX_COOL},{19,9.5,1.41,WX_COOL},
    {11,14.5,1.41,WX_COOL},{13,14.5,1.41,WX_COOL},
    {14,3.5,1.41,WX_COOL},{16,19.5,1.41,WX_COOL},
    {5.5,13,1.41,WX_COOL},{24.5,11,1.41,WX_COOL}
};

static inline float wxRoof(int x,int y){
    if(level==1){
        if(x<6&&y>=6&&y<18)return 1.68f;
        if(x>=13&&x<18&&y==15)return 1.5f;
    }else if(!level){
        if((x>=16&&x<20&&y==9)||(x>=10&&x<14&&y==14)||
           (x>=13&&x<17&&(y==3||y==19))||
           ((x==5||x==24)&&y>=10&&y<14))return 1.5f;
    }
    return 0;
}
/* Trace both the entry and exit height in each traversed cell. The bridge
   and container tunnels have overhead structure even on walkable cells. */
static bool wxClear(float dx,float dy,float eye,float z){
    int x=(int)me.x,y=(int)me.y,sx=dx<0?-1:1,sy=dy<0?-1:1;
    float ux=1.f/(fabsf(dx)+1.e-8f),uy=1.f/(fabsf(dy)+1.e-8f);
    float tx=ux*(sx>0?x+1-me.x:me.x-x),ty=uy*(sy>0?y+1-me.y:me.y-y);
    float t=0;
    for(int steps=0;steps<NX+NY;steps++){
        if((unsigned)x>=NX||(unsigned)y>=NY)return true;
        float end=tx<ty?tx:ty;
        if(end>1.f)end=1.f;
        float base=height[y*NX+x],roof=wxRoof(x,y);
        if(level==1&&(x==0||x==NX-1||y==0||y==NY-1))base=.69f;
        if(!level&&(x<4||x>=26||y<2||y>=22))base=.49f;
        if(level==1&&x<6&&y>=6&&y<18&&base>2)base=5.17f;
        float lo=eye+(z-eye)*(z>=eye?t:end),hi=eye+(z-eye)*(z>=eye?end:t);
        if(lo<base-.025f)return false;
        if(roof>0&&hi>roof&&lo<(roof>1.6f?5.18f:3.13f))return false;
        if(level==1&&x==6&&y>=6&&y<18&&((lo<1.87f&&hi>1.68f)||(lo<3.53f&&hi>3.39f))){
            float edge=me.x+dx*((lo<1.87f?1.77f:3.46f)-eye)/(z-eye+1.e-6f);
            if(edge<6.4f)return false;
        }
        if(end>=1.f)return true;
        t=end;
        if(tx<ty){x+=sx;tx+=ux;}else{y+=sy;ty+=uy;}
    }
    return false;
}

/* HDR-like small lights on the premultiplied overlay. Lowering just the
   coverage lets the illuminated background remain visible through the halo. */
static inline void wxLight(int x,int y,Color c,int a,int *budget){
    if(a<=1||*budget<=0||(unsigned)x>=W||(unsigned)y>=H)return;
    (*budget)--;
    Color old=fb[y][x],paint=mix(old,c,(unsigned)iMin(a,231));
    unsigned alpha=(old>>24)+(((paint>>24)-(old>>24))>>2);
    fb[y][x]=(paint&0xffffffu)|(alpha<<24);
}
static void wxBloom(int u,int v,int rx,int ry,Color col,int amount,int *budget){
    float iy=1.f/(ry*ry),ix=1.f/(rx*rx);
    for(int j=iMax(-v,-ry);j<=ry&&j+v<H&&*budget>0;j++){
        float row=1.f-(j*j)*iy;
        for(int i=iMax(-u,-rx);i<=rx&&i+u<W;i++){
            float r=row-i*i*ix;
            if(r>0.f){
                float k=r*r;
                wxLight(i+u,j+v,col,(int)(amount*k*(.28f+.72f*k*k)),budget);
            }
        }
    }
}
static void wxDeck(float ca,float sa,float f,float horizon,float eye){
    const WxLamp *lamps=level==1?wxShip:wxQuay;
    int count=level==1?COUNT(wxShip):COUNT(wxQuay);
    WxSpot lights[COUNT(wxShip)+COUNT(wxQuay)];
    int n=0;
    float area=0;
    for(int i=0;i<count;i++){
        const WxLamp *s=lamps+i;
        float dx=s->x-me.x,dy=s->y-me.y,z=ca*dx+sa*dy;
        if(z<.38f)continue;
        float scale=f/z,u=W*.5f+(ca*dy-sa*dx)*scale,v=horizon+(eye-s->h)*scale;
        if(!(u>=-30&&u<W+30&&v>=-36&&v<H))continue;
        if(!wxClear(dx,dy,eye,s->h))continue;
        bool nav=s->kind==WX_RED;
        float rad=cap(scale*(nav?.36f:.69f),nav?4:8,nav?11:25);
        int amount=level==0?55:nav?128:112;
        if(s->kind==WX_BROW)amount=81;
        lights[n++]=(WxSpot){u,v,rad,amount,s->kind};
        area+=rad*rad;
    }
    int budget=level==1?7780:3800;
    float fit=area>budget*.29f?sqrtf(budget*.29f/area):1;
    for(int j=0;j<n;j++){
        WxSpot *s=lights+j;
        int u=(int)(s->x+.5f),v=(int)(s->y+.5f);
        int r=iMax(3,(int)(s->size*fit));
        int a=s->amount;
        Color col=wxTones[s->kind];
        wxBloom(u,v,r,r,col,a,&budget);
        if(s->kind==WX_RED)continue;
        wxBloom(u,v,2*r,2,col,a/3,&budget);
        /* Faint tapered rain shaft and glow where the shaft meets mist. */
        if(level==1&&s->kind!=WX_BROW){
            for(int y=1;y<2*r&&budget>0;y++){
                int w=2+y/5;
                int tail=21*(2*r-y)/(2*r);
                for(int x=-w;x<=w;x++)
                    wxLight(u+x,v+y,col,tail*(w-abs(x))/w,&budget);
            }
        }
    }
    if(level==0){
        /* Match the azimuth and elevation encoded in 0-sky.png. */
        const float ax=.6967067f,ay=-.7173561f;
        float az=ca*ax+sa*ay;
        if(az>.55f&&wxClear(ax*18,ay*18,eye,eye+6.075f)){
            int u=(int)(240+f*(ca*ay-sa*ax)/az);
            int v=(int)(horizon-f*.3375f/az);
            int sunBudget=6300;
            wxBloom(u,v,46,36,0xffd184,65,&sunBudget);
            wxBloom(u,v,103,4,0xffe6ba,26,&sunBudget);
        }
    }
}

/* A wrapping 3D volume follows the player but the individual motes stay in
   world space. Only the particles reaching its distant faces wrap around. */
static inline float wxCycle(float x,float period){
    return x-period*floorf(x/period);
}
static inline unsigned wxHash(unsigned x){
    x^=x>>16;x*=0x7feb352du;x^=x>>15;x*=0x846ca68bu;return x^(x>>16);
}
static void atmosphere(float ca,float sa,float f,float horizon,float eye){
    if((unsigned)level>=4||!isfinite(ca+sa+f+horizon+eye+me.x+me.y)||f<1||f>640)return;
    if(level<2)wxDeck(ca,sa,f,horizon,eye);
    const bool wet=level==1,sand=level==3,leaf=level==2;
    const int count=wet?1050:sand?478:leaf?167:217;
    int budget=wet?4010:sand?10160:leaf?3600:1620;
    float time=(float)frame/60.f;
    float wind=sinf(time*.73f)*.11f;
    float breeze=wet?1.26f:sand?1.41f:leaf?.26f:.35f;
    float crossWind=wet?-.78f:sand?-.39f:leaf?.11f:-.15f;
    float rainLight=wet&&frame%679>=352&&frame%679<369?1.34f:1;
    float roof=wxRoof((int)me.x,(int)me.y);
    for(int i=0;i<count&&budget>0;i++){
        unsigned h=wxHash(62561u+(unsigned)i*24967u);
        float speed=.77f+(h>>24)*.00184f;
        float dx=wxCycle((h&2047)*(8.f/2048.f)+breeze*time*speed+wind-me.x,8)-4;
        float dy=wxCycle(((h>>11)&2047)*(8.f/2048.f)+crossWind*time*speed-me.y,8)-4;
        float z=ca*dx+sa*dy,across=ca*dy-sa*dx;
        if(z<.47f||z>3.97f||fabsf(across)*f>z*263.f)continue;
        bool ember=!level&&(h&7u)==0;
        bool falling=leaf&&(h&3u)==0;
        float phase=(float)(wxHash(h)>>16)/65536.f;
        float fall=wet?5.65f:ember?-.30f:falling?.395f:leaf?.13f:.06f;
        float altitude=wxCycle(phase*3.1f-time*fall*speed,3.1f);
        if(!wet){
            altitude+=.095f*sinf(time*1.93f+phase*47);
            if(sand)altitude*=.56f;
        }
        float scale=f/z;
        float px=240+scale*across,py=horizon+(eye-altitude)*scale;
        if(!(altitude>=.01f&&py>=-16&&py<=H+17&&px>-32&&px<W+32))continue;
        if(wet&&wxRoof((int)(me.x+dx),(int)(me.y+dy)))continue;
        if(!wxClear(dx,dy,eye,altitude))continue;
        int x=(int)px,y=(int)py;
        float fade=cap((4-z)*1.32f,0,1)*cap((z-.47f)*2.1f,0,1);
        if(y>219&&x>161)fade*=.44f;
        if(wet){
            float vz=breeze*ca+crossWind*sa;
            float drift=(ca*crossWind-sa*breeze)-across*vz/z;
            float rate=cap(fall+(altitude-eye)*vz/z,1.f,9.f);
            int len=(int)cap(scale*rate*speed*.017f,4,19);
            int alpha=(int)((105.f+(h&31u))*rainLight*fade*(roof?.57f:1));
            if(alpha<3)continue;
            for(int j=0;j<len;j++){
                float u=px-j*drift/rate;
                int col=(int)floorf(u);
                int a=alpha*(len-j)/len;
                int b=(int)(a*(u-col));
                wxLight(col,y-j,0xb9dcec,a-b,&budget);
                wxLight(col+1,y-j,0xb9dcec,b,&budget);
            }
            if(altitude<.07f&&y>horizon){
                wxLight(x-2,y-1,0xe2f8ff,alpha/2,&budget);
                wxLight(x+2,y,0xe2f8ff,alpha/2,&budget);
            }
        }else if(sand&&i%13==0&&altitude<.84f){
            int r=(int)cap(scale*.35f,14,54);
            wxBloom(x,y,r,r/4,0xf2bc74,(int)(18*fade),&budget);
        }else if(falling){
            float spin=sinf(phase*17+time*3.2f);
            int w=(int)cap(scale*.019f,1,4),sign=spin<0?-1:1;
            Color leafCol=spin>0?0xc38d42:0x75613b;
            for(int j=-w;j<=w;j++){
                int v=y+sign*j/2;
                if((unsigned)(x+j)<W&&(unsigned)v<H){
                    fb[v][x+j]=mix(fb[v][x+j],leafCol,(int)(142*fade));
                    budget--;
                }
                wxLight(x+j,v+1,0xfad980,(int)(48*fade),&budget);
            }
        }else{
            int a=(int)(fade*((h&31u)+(ember?101:leaf?53:sand?28:40)));
            Color c=ember?0xff842e:sand?0xffca85:0xffe3af;
            wxLight(x,y,c,a,&budget);
            wxLight(x+1,y,c,a/2,&budget);
            if(ember)wxBloom(x,y,3,3,0xff6e1d,a/3,&budget);
            if(sand)wxLight(x+2,y,c,a/3,&budget);
        }
    }
}
