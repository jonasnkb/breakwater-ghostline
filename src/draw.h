/* Premultiplied transparent HUD at 480 x 360. */
enum { W=480,H=360 };
typedef uint32_t Color;
static Color fb[H][W];
static bool hudBlit;

static inline Color mix(Color a,Color b,unsigned t){
    unsigned s=256-t;
    return (hudBlit?((255u-(((255u-(a>>24))*s)>>8))<<24):0)|(((((a&0xff00ff)*s+(b&0xff00ff)*t)&0xff00ff00)|
        (((a&0xff00)*s+(b&0xff00)*t)&0x00ff0000))>>8);
}
static inline void pix(int x,int y,Color c){
    if((unsigned)x<W&&(unsigned)y<H)fb[y][x]=c|0xff000000u;
}
static void box(int x,int y,int w,int h,Color c,int opacity){
    int x0=iMax(0,x),x1=iMin(x+w,W),y1=iMin(y+h,H);
    for(int j=iMax(0,y);j<y1;j++){
        if(opacity==256)for(int i=x0;i<x1;i++)fb[j][i]=c|0xff000000u;
        else for(int i=x0;i<x1;i++)fb[j][i]=mix(fb[j][i],c,opacity);
    }
}
static void line(int x,int y,int x1,int y1,Color c){
    int dx=abs(x1-x),sx=x<x1?1:-1,dy=-abs(y1-y),sy=y<y1?1:-1,e=dx+dy;
    for(;;){pix(x,y,c); if(x==x1&&y==y1)break;
        int e2=2*e;if(e2>=dy){e+=dy;x+=sx;}if(e2<=dx){e+=dx;y+=sy;}}
}
static const int *glyph(int f,const char **s){
    unsigned ch=(uint8_t)*(*s)++;
    if(ch==195&&**s)ch=64+(uint8_t)*(*s)++;
    return glyphs[f][ch];
}
static int width(int f,const char *s){
    int w=0;while(*s)w+=glyph(f,&s)[5];return w;
}
static int text(int f,int x,int y,Color col,const char *s){
    while(*s){
        const int *g=glyph(f,&s);
        const uint8_t *m=fonts[f]+g[0];
        for(int j=0;j<g[4];j++){
            int py=y+g[2]+j;
            for(int i=0;i<g[3];i++,m++){
                int px=x+g[1]+i;
                if((unsigned)px<W&&(unsigned)py<H&&*m)fb[py][px]=mix(fb[py][px],col,*m);
            }
        }
        x+=g[5];
    }
    return x;
}
static void center(int f,int x,int y,Color c,const char *s){text(f,x-width(f,s)/2,y,c,s);}
static void right(int f,int x,int y,Color c,const char *s){text(f,x-width(f,s),y,c,s);}
static void shadeText(int f,int x,int y,Color c,const char *s){
    text(f,x+1,y+1,0x03101b,s);text(f,x,y,c,s);
}
