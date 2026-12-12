/* OpenGL ES 2 / desktop GL 2.1. All scene buffers immutable except HUD. */
#ifdef __APPLE__
#define GL_SILENCE_DEPRECATION
#include <OpenGL/gl.h>
#define glBindFramebuffer glBindFramebufferEXT
#define glGenerateMipmap glGenerateMipmapEXT
#ifndef GL_FRAMEBUFFER
#define GL_FRAMEBUFFER GL_FRAMEBUFFER_EXT
#endif
#else
#include <GLES2/gl2.h>
#endif
static int loaded=-1;
static bool scenic;
static struct retro_hw_render_callback hw;
static bool hardware,gpuReady;
static int viewW=768,viewH=576;
static const char *shaderHead=
    "#ifdef GL_ES\nprecision highp float;\n#endif\n";
static const char *vsTown=
    "attribute vec3 pos;attribute vec2 uv;attribute vec4 col;"
    "uniform vec4 eye;uniform vec4 lens;uniform float sky;uniform float swell;"
    "varying vec2 coord;varying vec3 tint;varying float fog;"
    "varying vec2 gateXY;void main(){vec3 v=pos-eye.xyz*(1.-sky);"
    "float z=dot(v.xy,lens.xy);float x=dot(v.xy,vec2(-lens.y,lens.x));"
    "gl_Position=vec4(x*lens.z,v.z*lens.z*1.333333+z*lens.w,z*1.002-.110,z);"
    "coord=uv;tint=col.rgb*1.59375;fog=z*(1.-sky);"
    "if(sky>.5){vec2 ndc=uv*vec2(2.,-2.)+vec2(-1.,1.);"
    "float rx=ndc.x/lens.z,ry=(ndc.y-lens.w)*.75/lens.z;"
    "coord=vec2(eye.w+atan(rx)*.15915494,.67-ry*.55*inversesqrt(1.+rx*rx));"
    "if(swell>=0.&&coord.y>.70){float k=min(.19,coord.y-.70);"
    "float ph=coord.x*50.26548+coord.y*67.;"
    "coord.xy+=k*vec2(.007*sin(ph-swell),.021*sin(ph+swell)+.009*sin(ph*2.-swell));}"
    "gl_Position=vec4(ndc,.99995,1.);}gateXY=gl_Position.xy;}";
static const char *fsTown=
    "varying vec2 coord;varying vec3 tint;varying float fog;uniform sampler2D tex;"
    "uniform sampler2D detail;uniform float ground;uniform float glare;uniform vec4 wet;uniform vec4 air;uniform vec4 balance;varying vec2 gateXY;"
    "void main(){vec4 c=texture2D(tex,coord);"
    "vec3 paint=c.rgb*tint;vec2 p=gateXY*gl_FragCoord.w;"
    "if(ground>0.5){float grit=texture2D(detail,coord*vec2(19.,15.)).r;"
    "paint*=1.+(grit-.5)*.68*clamp(1.13-fog*.12,0.,1.);"
    "if(wet.z>0.){float r=dot(coord-vec2(.5,.5),wet.xy);"
    "float glint=clamp(.65+r+.65*(grit-.5),0.,1.);"
    "paint+=wet.z*glint*glint*vec3(.39,.55,.72)*smoothstep(.0,.48,paint.b);}}"
    "else if(fog>.01 && wet.w>0.)paint+=vec3(.012,.019,.025);"
    "float l=dot(paint,vec3(.22,.69,.09));"
    "float v=clamp(l,0.,1.);float hi=max(v-.62,0.);"
    "float low=max(1.-v*3.65,0.);"
    "float lum=l*1.155-.064+.091*low*low-.77*hi*hi;"
    "vec3 color=vec3(lum)+(paint-l)*balance.w*(.91-.27*wet.w);"
    "color*=balance.rgb*air.w;"
    "color+=vec3(-.013,.009,.037)*(1.-v)+vec3(.068,.022,-.031)*v*v;"
    "float horizon=1.-min(1.,p.y*p.y*2.35);"
    "float haze=clamp((fog-1.42)*(.019+.016*horizon),0.,.70);"
    "vec3 mist=mix(air.rgb,vec3(.99,.835,.615),glare*.78);"
    "vec3 scene=mix(color,mist,haze);"
    "float falloff=dot(p,p);"
    "scene*=1.019-.077*falloff;"
    "scene+=vec3(.092,.061,.022)*glare*horizon*max(0.,1.-p.x*p.x);"
    "gl_FragColor=vec4(scene,1.);}";
static const char *fsLeaves=
    "varying vec2 coord;varying vec3 tint;varying float fog;uniform sampler2D tex;"
    "void main(){vec4 c=texture2D(tex,coord);if(c.a<.32)discard;"
    "vec3 paint=c.rgb*tint;float l=dot(paint,vec3(.24,.67,.09));"
    "paint=mix(vec3(l),paint,.80)*1.145-vec3(.072,.050,.025);"
    "paint+=max(.19-l,0.)*vec3(.44,.38,.35);"
    "gl_FragColor=vec4(mix(paint,vec3(.65,.713,.73),clamp(fog*.026-.038,0.,.7)),1.);}";
static const char *vsActor=
    "attribute vec3 pos;attribute vec3 pose;attribute vec2 uv;attribute vec4 col;uniform vec4 eye;"
    "uniform vec4 lens;uniform vec4 actor;uniform vec4 status;uniform float shade;"
    "varying vec3 tint; varying vec2 coord;varying vec3 ambient;"
    "void main(){vec3 a=mix(pos,pose,status.x);"
    "mat2 r=mat2(actor.z,actor.w,-actor.w,actor.z);"
    "vec3 v=vec3(actor.xy+r*a.xy,a.z)-eye.xyz;"
    "float z=dot(v.xy,lens.xy);float x=dot(v.xy,vec2(-lens.y,lens.x));"
    "gl_Position=vec4(x*lens.z,v.z*lens.z*1.333333+z*lens.w,z*1.002-.110,z);"
    "vec3 n=col.rgb*2.-1.;n.xy=r*n.xy;"
    "float rim=clamp(1.+dot(n,normalize(v)),0.,1.);rim*=rim;rim*=rim;"
    "float key=max(0.,dot(n,vec3(.52,-.54,.66)));"
    "vec3 light=vec3(.73,.782,.84)+.21*n.z+key*vec3(.79,.70,.57);"
    "light*=mix(vec3(1.),vec3(.857,.912,1.055),status.w);"
    "tint=light*shade*col.w*1.59;"
    "tint*=mix(vec3(1.,.966,.94),vec3(.79,1.,1.10),status.y);"
    "float fog=clamp(z*.009-.02,0.,.31);"
    "ambient=vec3(.008,.015,.022)+fog*vec3(.59,.7,.76)*(1.-status.w*.55);"
    "ambient+=rim*(.135+.11*key)*vec3(.62,.77,.94)+status.z*vec3(1.,.79,.57);"
    "coord=uv;}";
static const char *fsActor=
    "varying vec3 tint; varying vec2 coord;varying vec3 ambient;uniform sampler2D tex;"
    "void main(){vec3 c=texture2D(tex,coord).rgb;"
    "gl_FragColor=vec4(clamp(c*1.19-.045,.016,.59)*tint+ambient,1.);}";
static const char *vsLayer=
    "attribute vec2 pos; uniform vec4 rect;varying vec2 coord;"
    "void main(){gl_Position=vec4((rect.xy+pos*rect.zw)*vec2(2.,-2.)+vec2(-1.,1.),0.,1.);coord=pos;}";
static const char *fsLayer=
    "varying vec2 coord;uniform sampler2D tex;uniform float kind;uniform vec4 color;"
    "void main(){vec4 c=texture2D(tex,coord);"
    "if(kind<0.5){c=c.bgra;vec2 p=coord*2.-1.;float v=dot(p,p);c.a+=(1.-c.a)*v*v*.069;}else if(kind>2.5){"
    "float l=dot(c.rgb,vec3(.22,.69,.09));"
    "float mask=smoothstep(.04,.19,l)*(1.-smoothstep(.53,.87,l));"
    "float low=coord.x+.28*coord.y;"
    "mask*=smoothstep(kind>6.? .48:.71,kind>6.? .58:.83,low);"
    "float dyeID=kind>6.?kind-4.:kind;"
    "vec3 dye=dyeID<3.5?vec3(.65,.78,.85):dyeID<4.5?vec3(.74,.396,.195):vec3(.13,.16,.205);"
    "c.rgb=mix(c.rgb,dye*(.13+l*1.35),mask*.79);"
    "}else if(kind>1.5)c=vec4(1.,1.,1.,c.a);"
    "gl_FragColor=c*color;}";
static GLuint compileGPU(GLenum type,const char *src){
    GLuint sh=glCreateShader(type);
    const char *body[]={shaderHead,src};
    glShaderSource(sh,2,body,NULL);glCompileShader(sh);
    GLint ok=0;glGetShaderiv(sh,GL_COMPILE_STATUS,&ok);
    if(!ok){char msg[2048]={0};glGetShaderInfoLog(sh,2047,NULL,msg);
        fprintf(stderr,"Shader: %s\n",msg);glDeleteShader(sh);return 0;}
    return sh;
}
static GLuint linkGPU(const char *vert,const char *frag){
    GLuint a=compileGPU(GL_VERTEX_SHADER,vert),b=compileGPU(GL_FRAGMENT_SHADER,frag);
    if(!a||!b)return 0;
    GLuint q=glCreateProgram();glAttachShader(q,a);glAttachShader(q,b);
    glBindAttribLocation(q,0,"pos");glBindAttribLocation(q,1,"uv");glBindAttribLocation(q,2,"col");glBindAttribLocation(q,3,"pose");
    glLinkProgram(q);glDeleteShader(a);glDeleteShader(b);
    GLint ok=0;glGetProgramiv(q,GL_LINK_STATUS,&ok);
    if(!ok){char msg[2048]={0};glGetProgramInfoLog(q,2047,NULL,msg);fprintf(stderr,"Program: %s\n",msg);glDeleteProgram(q);return 0;}
    return q;
}
typedef struct {
    GLuint world,actors,layer,plants,tex[23],buf[3];
    GLint swell,wet,balance,air,eye,lens,sky,ground,glare,peye,plens,psky,aeye,alens,actor,status,shade,rect,kind,color;
} GPU;
static GPU gfx;
enum { T_TOWN,T_SOIL,T_TREES,T_SKY,T_HIP,T_AIM,T_HUD,T_FIRE,T_SHADE,T_DETAIL,T_HERO,T_BRAND,T_CARD,T_UNIFORM=16 };
static void makeTexture(int i,int w,int h,const void *bytes,bool mip){
    glBindTexture(GL_TEXTURE_2D,gfx.tex[i]);
    glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MIN_FILTER,mip?GL_LINEAR_MIPMAP_NEAREST:GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MAG_FILTER,GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_WRAP_S,GL_CLAMP_TO_EDGE);
    glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_WRAP_T,GL_CLAMP_TO_EDGE);
    glTexImage2D(GL_TEXTURE_2D,0,GL_RGBA,w,h,0,GL_RGBA,GL_UNSIGNED_BYTE,bytes);
    if(mip)glGenerateMipmap(GL_TEXTURE_2D);
}
static bool fieldInit(void);
static void fieldDestroy(void);
static GLuint artSlot(int type,int aim){return type?17+(type-1)*2+aim:T_HIP+aim;}
static void gpuDestroy(void){
    fieldDestroy();
    glDeleteBuffers(3,gfx.buf);glDeleteTextures(23,gfx.tex);
    if(gfx.plants)glDeleteProgram(gfx.plants);
    if(gfx.world)glDeleteProgram(gfx.world);
    if(gfx.actors)glDeleteProgram(gfx.actors);
    if(gfx.layer)glDeleteProgram(gfx.layer);
    gfx=(GPU){0};gpuReady=false;
}
static void gpuInit(void){
    gpuReady=false;loaded=-1;gfx=(GPU){0};
    for(int i=0;i<8&&glGetError()!=GL_NO_ERROR;i++){}
    gfx.world=linkGPU(vsTown,fsTown);gfx.layer=linkGPU(vsLayer,fsLayer);
    gfx.plants=linkGPU(vsTown,fsLeaves);
    gfx.actors=linkGPU(vsActor,fsActor);
    if(!gfx.world||!gfx.layer||!gfx.actors||!gfx.plants)return;
#define LOC(M,N) gfx.N=glGetUniformLocation(gfx.M,#N)
    LOC(world,swell);LOC(world,wet);LOC(world,balance);LOC(world,air);LOC(world,eye);LOC(world,lens);LOC(world,sky);LOC(world,ground);LOC(world,glare);
    gfx.peye=glGetUniformLocation(gfx.plants,"eye");gfx.plens=glGetUniformLocation(gfx.plants,"lens");
    gfx.psky=glGetUniformLocation(gfx.plants,"sky");
    glUseProgram(gfx.world);glUniform1i(glGetUniformLocation(gfx.world,"detail"),1);glUseProgram(0);
    LOC(actors,actor);LOC(actors,status);LOC(actors,shade);
    gfx.aeye=glGetUniformLocation(gfx.actors,"eye");gfx.alens=glGetUniformLocation(gfx.actors,"lens");
    LOC(layer,rect);LOC(layer,kind);LOC(layer,color);
#undef LOC
    glGenTextures(23,gfx.tex);glActiveTexture(GL_TEXTURE0);
    makeTexture(T_UNIFORM,2048,1024,uniformGPU,1);

    makeTexture(T_HERO,1152,864,coverArtGPU,0);
    makeTexture(T_BRAND,1182,220,brandGPU,0);
    for(int i=0;i<4;i++)makeTexture(T_CARD+i,448,240,previewGPU[i],0);
    for(int k=0;k<4;k++)for(int j=0;j<2;j++)makeTexture(artSlot(k,j),960,720,viewSprites[k][j],0);
    makeTexture(T_HUD,W,H,NULL,0);makeTexture(T_FIRE,flashW,flashH,flashTex,0);
    uint8_t shadow[64*64*4]={0};
    for(int y=0;y<64;y++)for(int x=0;x<64;x++)shadow[(y*64+x)*4+3]=
        (int)(165*cap(1-sq((x-32)/32.f)-sq((y-32)/32.f),0,1));
    makeTexture(T_SHADE,64,64,shadow,0);
    uint8_t *detail=malloc(512*512*4);
    if(!detail)return;
    for(int i=0;i<512*512;i++){
        int lum=(groundTex[i]>>8)&255;
        detail[4*i]=iMin(255,iMax(0,128+(lum-123)*3));detail[4*i+1]=detail[4*i+2]=detail[4*i+3]=255;
    }
    makeTexture(T_DETAIL,512,512,detail,1);free(detail);
    glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_WRAP_S,GL_REPEAT);
    glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_WRAP_T,GL_REPEAT);
    glBindTexture(GL_TEXTURE_2D,0);glGenBuffers(3,gfx.buf);
    glBindBuffer(GL_ARRAY_BUFFER,gfx.buf[1]);glBufferData(GL_ARRAY_BUFFER,24*8*(poseVerts+lodVerts),playerMesh,GL_STATIC_DRAW);
    static const float strip[]={0,0,1,0,0,1,1,1};
    glBindBuffer(GL_ARRAY_BUFFER,gfx.buf[2]);glBufferData(GL_ARRAY_BUFFER,sizeof strip,strip,GL_STATIC_DRAW);
    glBindBuffer(GL_ARRAY_BUFFER,0);GLenum e=glGetError();gpuReady=e==0;
    if(gpuReady&&!fieldInit())fprintf(stderr,"Optional ground pass unavailable\n");
    fprintf(stderr,"Ghostline 1.2 %s GL error %u\n",glGetString(GL_RENDERER),e);
}
static void layers(void){
    glUseProgram(gfx.layer);glBindBuffer(GL_ARRAY_BUFFER,gfx.buf[2]);
    glVertexAttribPointer(0,2,GL_FLOAT,GL_FALSE,8,0);
    glEnableVertexAttribArray(0);glDisableVertexAttribArray(1);glDisableVertexAttribArray(2);glDisableVertexAttribArray(3);
    glDisable(GL_DEPTH_TEST);glEnable(GL_BLEND);
    glBlendEquation(GL_FUNC_ADD);glBlendFunc(GL_SRC_ALPHA,GL_ONE_MINUS_SRC_ALPHA);
}
static void layer(int tex,float x,float y,float w,float h,float mode,float light,float alpha){
    glBindTexture(GL_TEXTURE_2D,gfx.tex[tex]);
    glUniform4f(gfx.rect,x/W,y/H,w/W,h/H);
    glUniform4f(gfx.color,light,light,light,alpha);glUniform1f(gfx.kind,mode);
    glDrawArrays(GL_TRIANGLE_STRIP,0,4);
}

#include "fieldfx.h"

/* Do not allocate a new atlas while the old scene is still in flight. If
   full-size upload fails, halve the textures and try again, with no mipmaps. */
static bool sceneTexture(int id,int w,int h,const uint8_t *data,bool mip,bool reduced){
    if(reduced){
        int w2=w/2,h2=h/2;
        uint32_t *sm=malloc((size_t)w2*h2*4);
        if(!sm)return false;
        for(int j=0;j<h2;j++)for(int i=0;i<w2;i++)
            sm[j*w2+i]=((const uint32_t*)data)[2*j*w+2*i];
        makeTexture(id,w2,h2,sm,false);free(sm);
    }else makeTexture(id,w,h,data,mip);
    return glGetError()==GL_NO_ERROR;
}

static bool loadArena(void){
    const int *n=vertCounts[level];
    if(loaded==level)return true;
    glFinish();
    for(int k=0;k<8&&glGetError()!=GL_NO_ERROR;k++){}
    for(int attempt=0;attempt<2;attempt++){
        glDeleteTextures(4,gfx.tex);glGenTextures(4,gfx.tex);
        glDeleteBuffers(1,gfx.buf);glGenBuffers(1,gfx.buf);
        glBindBuffer(GL_ARRAY_BUFFER,gfx.buf[0]);
        glBufferData(GL_ARRAY_BUFFER,24*(n[0]+n[1]+n[2]+n[3]),meshGPU[level],GL_STATIC_DRAW);
        if(glGetError()!=GL_NO_ERROR)continue;
        int w=atlasSize[level];
        if(!sceneTexture(T_TOWN,w,w,townGPU[level],true,attempt))continue;
        if(!sceneTexture(T_SOIL,1024,1024,soilGPU[level],true,attempt))continue;
        if(n[2]&&!sceneTexture(T_TREES,2048,1024,treesGPU,true,attempt))continue;
        if(!sceneTexture(T_SKY,2048,512,skyGPU[level],false,attempt))continue;
        glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_WRAP_S,GL_REPEAT);
        if(glGetError()!=GL_NO_ERROR)continue;
        if(attempt)fprintf(stderr,"Ghostline: reduced map textures\n");
        loaded=level;return true;
    }
    loaded=-1;return false;
}
static void gpuArena(void){
    const int *ranges=vertCounts[level];
    const uint8_t *ambient=ambientTable[level];
    float alive=me.dead?cap((RESPAWN-me.dead)/29.f,0,1):0;
    float duck=sinf(slide*PI/26);
    float eye=.86f-.46f*alive+pace*.014f*sinf(walk)-.28f*duck;
    float horizon=180+pace*sinf(walk)*1.6f+recoil*3+duck*4;
    float f=277+zoom*lensPower(me.weapon)-19*sprintBlend-14*duck,ca=cosf(me.a),sa=sinf(me.a);
    float dir[4]={ca,sa,f/240.f,1.f-horizon/180};
    float pos[4]={me.x,me.y,eye,(me.a+.8f)/TAU+300.f/2048.f};
    glBindBuffer(GL_ARRAY_BUFFER,gfx.buf[0]);
    glVertexAttribPointer(0,3,GL_FLOAT,GL_FALSE,24,0);
    glVertexAttribPointer(1,2,GL_FLOAT,GL_FALSE,24,(void*)12);
    glVertexAttribPointer(2,4,GL_UNSIGNED_BYTE,GL_TRUE,24,(void*)20);
    glEnableVertexAttribArray(0);glEnableVertexAttribArray(1);glEnableVertexAttribArray(2);glDisableVertexAttribArray(3);
    glUseProgram(gfx.world);glUniform4fv(gfx.eye,1,pos);glUniform4fv(gfx.lens,1,dir);
    static const float air[][3]={{.537f,.63f,.641f},{.121f,.198f,.241f},{.668f,.71f,.72f},{.889f,.759f,.588f}};
    static const float balances[4][4]={{.91f,.96f,.99f,.67f},{.82f,.965f,1.08f,.75f},{1.0f,.998f,.973f,.76f},{1.06f,.971f,.88f,.77f}};
    glUniform1f(gfx.swell,level==1?(frame%240)*TAU/240.f:-1.f);
    glUniform4fv(gfx.balance,1,balances[level]);
    int storm=frame%679;
    float light=level==1?(.852f+(storm>=352&&storm<369?(369-storm)*.039f:0)):1.f;
    glUniform4f(gfx.wet,ca,sa,level==1?.37f:!level?.155f:0.f,level==1);
    glUniform4f(gfx.air,air[level][0],air[level][1],air[level][2],light);
    glUniform1f(gfx.glare,level==1?0:powf(cap((ca-sa)*.7071f,0,1),4.f));
    glEnable(GL_DEPTH_TEST);glDepthFunc(GL_LESS);
    glActiveTexture(GL_TEXTURE1);glBindTexture(GL_TEXTURE_2D,gfx.tex[T_DETAIL]);glActiveTexture(GL_TEXTURE0);
    int order[]={0,1,3},offsets[]={0,ranges[0],ranges[0]+ranges[1],ranges[0]+ranges[1]+ranges[2]};
    for(int j=0;j<3;j++){
        int i=order[j];
        glUniform1f(gfx.sky,i==3);glUniform1f(gfx.ground,i==1);glBindTexture(GL_TEXTURE_2D,gfx.tex[i]);
        glDrawArrays(GL_TRIANGLES,offsets[i],ranges[i]);
    }
    glActiveTexture(GL_TEXTURE1);glBindTexture(GL_TEXTURE_2D,0);glActiveTexture(GL_TEXTURE0);
    glUseProgram(gfx.plants);glUniform4fv(gfx.peye,1,pos);glUniform4fv(gfx.plens,1,dir);
    glUniform1f(gfx.psky,0);glBindTexture(GL_TEXTURE_2D,gfx.tex[T_TREES]);
    if(ranges[2])glDrawArrays(GL_TRIANGLES,offsets[2],ranges[2]);
    fieldDraw(pos,dir);
    glUseProgram(gfx.actors);glUniform4fv(gfx.aeye,1,pos);glUniform4fv(gfx.alens,1,dir);
    glBindBuffer(GL_ARRAY_BUFFER,gfx.buf[1]);glEnableVertexAttribArray(3);
    glBindTexture(GL_TEXTURE_2D,gfx.tex[T_UNIFORM]);
    float sx[MAXP]={0},sy[MAXP],scale[MAXP];
    for(int i=1;i<total;i++){
        Player *q=p+i;
        float dx=q->x-me.x,dy=q->y-me.y,z=dx*ca+dy*sa,u=dy*ca-dx*sa;
        scale[i]=0;
        if(q->dead||z<.10f||fabsf(u)>z*240/f+.64f||!sees(&me,q))continue;
        float anim=q->anim*2.15f;
        int n=(int)anim,far=z>6.7f+2.f*zoom;
        int count=far?lodVerts:poseVerts;
        uintptr_t base=far?8*poseVerts*24:0;
        uintptr_t off=base+(n%8)*count*24;
        glVertexAttribPointer(0,3,GL_FLOAT,GL_FALSE,24,(void*)off);
        glVertexAttribPointer(1,2,GL_FLOAT,GL_FALSE,24,(void*)(off+12));
        glVertexAttribPointer(2,4,GL_UNSIGNED_BYTE,GL_TRUE,24,(void*)(off+20));
        glVertexAttribPointer(3,3,GL_FLOAT,GL_FALSE,24,(void*)(base+((n+1)%8)*count*24));
        glUniform4f(gfx.actor,q->x,q->y,cosf(q->a),sinf(q->a));
        glUniform4f(gfx.status,anim-n,friendly(0,i),q->hurt>174?.58f:q->shield?.15f:0,level==1);
        glUniform1f(gfx.shade,(level==1?.59f:.74f)+ambient[(int)(q->y*16)*480+(int)(q->x*16)]*.002f);
        glDrawArrays(GL_TRIANGLES,0,count);
        scale[i]=f/z;sx[i]=240+u*scale[i];sy[i]=horizon+eye*scale[i];
    }
    layers();
    atmosphere(ca,sa,f,horizon,eye);
    if(scenic)return;
    for(int i=1;i<total;i++)if(scale[i]>0){
        float s=scale[i],x=sx[i],y=sy[i];
        if(!field.shader)layer(T_SHADE,x-.44f*s,y-.072f*s,.88f*s,.15f*s,1,1,.92f);
        if(p[i].flash){
            float r=s*.47f;
            layer(T_FIRE,x-r/2,y-.8f*s-r/2,r,r,0,1,p[i].flash*.24f);
        }
        if(!replaying&&s>18&&x>3&&x<477&&(friendly(0,i)||p[i].hurt>147||pulse||p[i].shield)){
            Color c=friendly(0,i)?BLUE:p[i].shield?WHITE:RED;
            int y0=(int)(y-1.18f*s);
            box((int)x-6,y0,13,3,INK,186);box((int)x-5,y0+1,1+(int)(p[i].hp*.1f),1,c,256);
            if(friendly(0,i))center(0,(int)x,y0-3,BLUE,names[i]);
        }
    }
    for(int i=0;!replaying&&i<COUNT(sparks);i++)if(sparks[i].left){
        Spark *s=sparks+i;float x=s->x-me.x,y=s->y-me.y,dist=x*ca+y*sa;
        if(dist<.22f||!visible(me.x,me.y,s->x,s->y))continue;
        float k=f/dist;int u=240+(y*ca-x*sa)*k,v=horizon+(eye-s->h)*k;
        if((unsigned)u>=W||(unsigned)v>=H)continue;
        int l=(int)cap(k,0,120);
        line(u,v,u-(int)((s->vy*ca-s->vx*sa)*l),v+(int)(s->vh*l),s->left>5?0xffbe5b:ORANGE);
    }
    if(!replaying&&!me.dead&&state==PLAY)groundMarkers(ca,sa,f,horizon,eye);
    if(team==2&&!replaying&&!me.dead&&state==PLAY)zoneMarker(ca,sa,f,horizon,eye);
    if(!me.dead&&state==PLAY){
        bool ads=zoom>.62f;
        float lift=reload?sinf((reloadTime()-reload)*PI/reloadTime()):swapTimer?sinf(swapTimer*PI/15.f):0;
        float dx=ads?0:pace*6*sinf(walk*.5f)-lift*42-zoom*31;
        float dy=ads?recoil*2+14*(1-zoom):6*pace*fabsf(cosf(walk))+7*recoil+102*lift+3*zoom+33*sprintBlend+15*duck;
        if(me.flash){
            float r=ads?68:122;
            layer(T_FIRE,(ads?240:289+dx)-r/2,(ads?180:236+dy)-r/2,r,r,0,1,me.flash*(ads?.095f:.25f));
        }
        int k=(int)(me.y*16)*480+(int)(me.x*16);
        float flash=me.flash*.042f;
        float sway=ads?0:cap(turnVel*1.72f,-5.f,5.f);
        int model=ads&&me.weapon==primary?sightArt(primary,optic):me.weapon;
        layer(artSlot(model,ads),dx-sway,dy,W,H,skin&&me.weapon==primary&&!replaying?(ads?6:2)+skin:1,(level==1?.51f:.64f)+ambient[k]*.00145f+flash,1);
    }
}
static void playTape(void){
    /* Snapshot the live state only for this render. No game tick runs here. */
    Player live[MAXP];memcpy(live,p,sizeof live);
    int progress=RESPAWN-me.dead;
    int pos=iMin(recorded-1,progress*recorded/(RESPAWN-14));
    int index=(writeHead+HISTORY-recorded+pos)%HISTORY;
    memcpy(p,tape[index],sizeof p);
    Player victim=me;me=p[killer];p[killer]=victim;
    float z=zoom,pa=pace,re=recoil,turn=turnVel,sp=sprintBlend;
    int sw=swapTimer,rl=reload,sl=slide;
    zoom=pace=turnVel=sprintBlend=0;recoil=me.flash*.23f;
    swapTimer=reload=slide=0;replaying=true;
    gpuArena();replayHUD(live[0].dead);
    replaying=false;zoom=z;pace=pa;recoil=re;turnVel=turn;sprintBlend=sp;
    swapTimer=sw;reload=rl;slide=sl;memcpy(p,live,sizeof p);
}
static void gpuRender(GLuint target,int w,int h){
    glBindFramebuffer(GL_FRAMEBUFFER,target);glViewport(0,0,w,h);
    glActiveTexture(GL_TEXTURE0);glDisable(GL_SCISSOR_TEST);glDisable(GL_CULL_FACE);
    glDisable(GL_BLEND);glDisable(GL_DEPTH_TEST);glDisable(GL_STENCIL_TEST);
    glColorMask(GL_TRUE,GL_TRUE,GL_TRUE,GL_TRUE);glDepthMask(GL_TRUE);
    glClearColor(.55f,.64f,.71f,1);glClear(GL_COLOR_BUFFER_BIT|GL_DEPTH_BUFFER_BIT);
    memset(fb,0,sizeof fb);hudBlit=true;
    if(state<PLAY){
        layers();
        layer(T_HERO,0,0,W,H,1,state==HOME?1.f:.31f,1);
        if(state==HOME){
            layer(T_BRAND,24,28,246,46,2,.97f,1);
            home();
        }else if(state==GUIDE)guide();
        else if(state==MAPS){
            for(int i=0;i<4;i++)layer(T_CARD+i,22+(i%2)*222,65+(i/2)*126,214,115,1,i==selected?1:.80f,1);
            chooseMap();
        }else if(state==OPTIONS)options();
        else if(state==ARMORY){
            layer(artSlot(selected,0),75,-12,386,269,1,1,1);armory();
        }else if(state==LOADOUTS||state==EDIT_PACK){
            const Loadout *q=state==LOADOUTS?&packs[packChoice]:&draft;
            int preview=state==EDIT_PACK&&packRow==1?q->second:q->first;
            bool glass=state==EDIT_PACK&&packRow==2;
            if(glass){
                layer(T_CARD+level,214,78,243,156,1,.78f,1);
                layer(artSlot(sightArt(q->first,q->optic),1),192,48,288,216,q->skin?6+q->skin:1,.91f,1);
            }else{
                layer(artSlot(preview,0),94,-26,368,276,q->skin&&preview==q->first?2+q->skin:1,1,1);
            }
            packMenu();
        }else if(state==NAME_PACK)nameMenu();
        else kits();
    }else if(!loadArena()){
        state=HOME;menu=0;layers();box(0,0,W,H,INK,256);
        center(3,240,172,WHITE,"MAP LOAD FAILED");
        center(1,240,200,GOLD,"PRESS A TO RETRY");
    }else if(state==PLAY&&me.dead&&recorded>8&&!skipReplay&&!(pad&SELECT)&&!scenic){
        playTape();
    }else{
        gpuArena();
        if(!scenic){
            if(state==PAUSE)pauseMenu();else if(state==RESULTS)results(true);else HUD();
        }
    }
    hudBlit=false;
    glBindTexture(GL_TEXTURE_2D,gfx.tex[T_HUD]);
    glTexSubImage2D(GL_TEXTURE_2D,0,0,0,W,H,GL_RGBA,GL_UNSIGNED_BYTE,fb);
    glBlendFunc(GL_ONE,GL_ONE_MINUS_SRC_ALPHA);
    layer(T_HUD,0,0,W,H,0,1,1);
    glDisable(GL_BLEND);glBindTexture(GL_TEXTURE_2D,0);glDisableVertexAttribArray(0);
    glBindBuffer(GL_ARRAY_BUFFER,0);glUseProgram(0);
    glBindFramebuffer(GL_FRAMEBUFFER,0);
}
