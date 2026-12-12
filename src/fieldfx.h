/* One depth-tested batch for contact shadows, equipment and glints.
   Drawn after terrain and vegetation, before opaque actor meshes. */
typedef struct { float x,y,z; uint8_t r,g,b,a; } FieldVertex;
static struct {
    GLuint shader,buffer;
    GLint eye,lens;
    int count;
    FieldVertex verts[1496*3];
} field;

static void fieldDestroy(void){
    if(field.buffer)glDeleteBuffers(1,&field.buffer);
    if(field.shader)glDeleteProgram(field.shader);
    field.buffer=field.shader=0;
}
static bool fieldInit(void){
    field.shader=linkGPU(
        "attribute vec3 pos;attribute vec4 col;uniform vec4 eye,lens;varying vec4 tint;"
        "void main(){vec3 v=pos-eye.xyz;float z=dot(v.xy,lens.xy);"
        "float x=dot(v.xy,vec2(-lens.y,lens.x));"
        "gl_Position=vec4(x*lens.z,v.z*lens.z*1.333333+z*lens.w,z*1.002-.110,z);tint=col;}",
        "varying vec4 tint;void main(){gl_FragColor=tint;}");
    if(!field.shader)return false;
    field.eye=glGetUniformLocation(field.shader,"eye");
    field.lens=glGetUniformLocation(field.shader,"lens");
    glGenBuffers(1,&field.buffer);
    glBindBuffer(GL_ARRAY_BUFFER,field.buffer);
    glBufferData(GL_ARRAY_BUFFER,sizeof field.verts,NULL,GL_DYNAMIC_DRAW);
    glBindBuffer(GL_ARRAY_BUFFER,0);
    if(!field.buffer||glGetError()!=GL_NO_ERROR){fieldDestroy();return false;}
    return true;
}
static inline FieldVertex fieldPoint(float x,float y,float z,unsigned c,int alpha){
    return (FieldVertex){x,y,z,c>>16,(c>>8)&255,c&255,alpha};
}
static inline void fieldTri(FieldVertex a,FieldVertex b,FieldVertex c){
    if(field.count+3>(int)COUNT(field.verts))return;
    field.verts[field.count++]=a;
    field.verts[field.count++]=b;
    field.verts[field.count++]=c;
}
/* Two axes in the plane of a soft, linearly feathered disc. */
static void fieldGlow(float x,float y,float z,float ax,float ay,float bx,float by,float bz,unsigned rgb,int alpha){
    static const float ring[]={1,.7071f,0,-.7071f,-1,-.7071f,0,.7071f,1,.7071f,0};
    FieldVertex mid=fieldPoint(x,y,z,rgb,alpha),last=fieldPoint(x+ax,y+ay,z,rgb,0);
    for(int k=1;k<=8;k++){
        float u=ring[k],v=ring[k+2];
        FieldVertex next=fieldPoint(x+ax*u+bx*v,y+ay*u+by*v,z+bz*v,rgb,0);
        fieldTri(mid,last,next);last=next;
    }
}
static void fieldCast(float x,float y,float dx,float dy,float width,int alpha){
    float r=width/sqrtf(dx*dx+dy*dy+.000001f);
    fieldGlow(x,y,.012f,dx,dy,-r*dy,r*dx,0,0x080f1c,alpha);
}
static void fieldShadow(Player *q,float distance){
    float x=q->x,y=q->y,u=cosf(q->a),v=sinf(q->a);
    float fade=cap((14.f-distance)*.25f,0,1);
    float brightness=ambientTable[level][(int)(y*16)*480+(int)(x*16)]/255.f;
    float strength=fade*(.58f+.42f*brightness);
    float phase=q->anim*2.15f*(TAU/8),stride=sinf(phase),lift=cosf(phase);
    /* March a footprint towards the shadow tip. Stop before closed cells,
       even low cover, so the silhouette can't reappear beyond a fence. */
    float reach=0,step=(level==1?.40f:.96f)/12.f;
    for(int j=1;j<=12;j++){
        float t=step*j;
        if(!canWalk(x-t,y+t))break;
        reach=t;
    }
    fieldCast(x,y,.39f*u,.39f*v,.32f,182*fade);
    for(int sign=-1;sign<=1;sign+=2){
        /* Match the forward step, ankle spacing and boot lift in operator.py. */
        float forward=.020f+.20f*stride*sign,across=sign*.097f+.016f*stride;
        float fx=u*forward-v*across,fy=v*forward+u*across;
        float raised=sq(cap(sign*lift,0,1));
        fieldCast(x+fx,y+fy,.18f*u,.18f*v,.083f,(215-127*raised)*fade);
        if(reach<.1f)continue;
        /* Project each leg between the boot and the projected pelvis. */
        float lx=-.25f*reach+.5f*fx,ly=.25f*reach+.5f*fy;
        fieldCast(x+lx,y+ly,lx-fx-.045f,ly-fy+.045f,.115f,172*strength);
        float arm=.60f*reach;
        fieldCast(x-arm+u*.11f-sign*v*.15f,y+arm+v*.11f+sign*u*.15f,
                  u*.15f+.09f,v*.15f-.09f,.094f,102*strength);
    }
    if(reach>=.1f){
        float t=.61f*reach,w=.23f*reach+.058f;
        fieldCast(x-t,y+t,-w,w,.242f,185*strength);
        fieldCast(x-.91f*reach+u*.07f,y+.91f*reach+v*.07f,-.103f,.103f,.128f,144*strength);
    }
}
static void fieldPanel(float x,float y,float z,float dx,float dy,float ex,float ey,float ez,unsigned c){
    FieldVertex a=fieldPoint(x,y,z,c,255),b=fieldPoint(x+dx,y+dy,z,c,255);
    FieldVertex d=fieldPoint(x+ex,y+ey,z+ez,c,255),e=fieldPoint(x+ex+dx,y+ey+dy,z+ez,c,255);
    fieldTri(a,b,d);fieldTri(d,b,e);
}
static void fieldCase(const Drop *d,const float *pos,const float *dir){
    static const unsigned trim[]={0xffdc90,0xe3f4ff,0xffcb78,0xfff9d6};
    unsigned stripe=trim[d->type&3];
    float x=d->x,y=d->y;
    /* The eye is always above the lid. Only emit the outward faces
       facing the camera, with inset lid, bumper rails and paired clasps. */
    for(int i=0;i<2;i++){
        float dx=i?0:.46f,dy=i?.30f:0;
        float px=x-dx*.5f+(pos[0]>x?.23f:-.23f)*i;
        float py=y-dy*.5f+(pos[1]>y?.15f:-.15f)*(1-i);
        if(i?fabsf(pos[0]-x)<.23f:fabsf(pos[1]-y)<.15f)continue;
        bool sun=(i?pos[0]>x:pos[1]<y)&&level!=1;
        fieldPanel(px,py,0,dx,dy,0,0,.208f,0x10151b);
        fieldPanel(px+dx*.055f,py+dy*.055f,.03f,dx*.89f,dy*.89f,0,0,.094f,sun?0x464e4a:0x2b3335);
        fieldPanel(px,py,.14f,dx,dy,0,0,.062f,sun?0x626959:0x424a48);
        fieldPanel(px+dx*.28f,py+dy*.28f,.147f,dx*.44f,dy*.44f,0,0,.035f,stripe);
        for(int k=0;k<2;k++){
            float s=k?.76f:.14f;
            fieldPanel(px+dx*s,py+dy*s,.064f,dx*.10f,dy*.10f,0,0,.14f,0x171d22);
            fieldPanel(px+dx*s,py+dy*s,.111f,dx*.10f,dy*.10f,0,0,.044f,0xc0c1ae);
        }
    }
    float a=x-.23f,b=y-.15f,h=.208f;
    fieldPanel(a,b,h,.46f,0,0,.30f,0,level==1?0x46525b:0x808672);
    fieldPanel(a+.018f,b+.018f,h,.424f,0,0,.264f,0,0x232e31);
    for(int k=0;k<2;k++){
        fieldPanel(a+.065f+k*.285f,b,h,.045f,0,0,.30f,0,stripe);
        fieldPanel(a+.15f,b+.085f+k*.09f,h,.16f,0,0,.04f,0,k?0x909688:stripe);
    }
    float glint=.5f+.5f*sinf(frame*.065f+x*3.f+y);
    float r=.19f+.08f*glint;
    fieldGlow(x,y,.238f,-dir[1]*r,dir[0]*r,0,0,.15f,stripe,42+70*glint);
}
static void fieldDraw(float *pos,float *dir){
    field.count=0;
    if(!field.shader||scenic)return;
    for(int i=1;i<total;i++){
        Player *q=p+i;
        float dx=q->x-pos[0],dy=q->y-pos[1],z=dx*dir[0]+dy*dir[1];
        if(q->dead||z< -1.6f||z>14||fabsf(dy*dir[0]-dx*dir[1])>z/dir[2]+2.4f)continue;
        if(sees(&me,q))fieldShadow(q,z);
    }
    /* No depth writes for translucent surfaces. Paint cases back-to-front.
       Worst case 7 x 72 + 16 x (8 + 32 + 12 + 8) = 1464 triangles. */
    int count=0,order[COUNT(drops)];
    float depth[COUNT(drops)];
    for(int i=0;!replaying&&i<(int)COUNT(drops);i++){
        const Drop *d=drops+i;
        if(d->ttl<=0||d->wait)continue;
        float x=d->x,y=d->y,dx=x-pos[0],dy=y-pos[1],z=dx*dir[0]+dy*dir[1];
        if(z<.1f||z>18||fabsf(dy*dir[0]-dx*dir[1])>z/dir[2]+.42f)continue;
        if(!visible(pos[0],pos[1],x,y))continue;
        fieldGlow(x-.044f,y+.044f,.012f,.46f,0,0,.31f,0,0x040a14,225);
        int j=count++;
        while(j>0&&depth[j-1]<z){depth[j]=depth[j-1];order[j]=order[j-1];j--;}
        order[j]=i;depth[j]=z;
    }
    for(int j=0;j<count;j++)fieldCase(drops+order[j],pos,dir);
    if(!field.count)return;
    glUseProgram(field.shader);
    glUniform4fv(field.eye,1,pos);glUniform4fv(field.lens,1,dir);
    glBindBuffer(GL_ARRAY_BUFFER,field.buffer);
    glBufferSubData(GL_ARRAY_BUFFER,0,field.count*sizeof(FieldVertex),field.verts);
    glVertexAttribPointer(0,3,GL_FLOAT,GL_FALSE,sizeof(FieldVertex),0);
    glDisableVertexAttribArray(1);
    glVertexAttribPointer(2,4,GL_UNSIGNED_BYTE,GL_TRUE,sizeof(FieldVertex),(void*)12);
    glDepthMask(GL_FALSE);glDepthFunc(GL_LEQUAL);
    glEnable(GL_BLEND);glBlendEquation(GL_FUNC_ADD);glBlendFunc(GL_SRC_ALPHA,GL_ONE_MINUS_SRC_ALPHA);
    glDrawArrays(GL_TRIANGLES,0,field.count);
    glDisable(GL_BLEND);glDepthMask(GL_TRUE);glDepthFunc(GL_LESS);
    glBindBuffer(GL_ARRAY_BUFFER,gfx.buf[0]);
    glVertexAttribPointer(0,3,GL_FLOAT,GL_FALSE,24,0);
    glEnableVertexAttribArray(1);
    glVertexAttribPointer(2,4,GL_UNSIGNED_BYTE,GL_TRUE,24,(void*)20);
    glUseProgram(gfx.plants);
}
