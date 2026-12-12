/* Offscreen context for tests only. Never open a second display window. */
#ifdef __APPLE__
#define GL_SILENCE_DEPRECATION
#include <OpenGL/OpenGL.h>
#include <OpenGL/gl.h>
static CGLContextObj ctx;
static GLuint fbo,colorbuf,depthbuf;
static int context(int w,int h){
    CGLPixelFormatObj fmt;
    CGLPixelFormatAttribute attr[]={kCGLPFAAllowOfflineRenderers,0};
    GLint count=0;
    if(CGLChoosePixelFormat(attr,&fmt,&count)!=kCGLNoError||!count)return 0;
    if(CGLCreateContext(fmt,NULL,&ctx)!=kCGLNoError)return 0;
    CGLReleasePixelFormat(fmt);CGLSetCurrentContext(ctx);
    glGenFramebuffersEXT(1,&fbo);glBindFramebufferEXT(GL_FRAMEBUFFER_EXT,fbo);
    glGenRenderbuffersEXT(1,&colorbuf);glBindRenderbufferEXT(GL_RENDERBUFFER_EXT,colorbuf);
    glRenderbufferStorageEXT(GL_RENDERBUFFER_EXT,GL_RGBA8,w,h);
    glFramebufferRenderbufferEXT(GL_FRAMEBUFFER_EXT,GL_COLOR_ATTACHMENT0_EXT,GL_RENDERBUFFER_EXT,colorbuf);
    glGenRenderbuffersEXT(1,&depthbuf);glBindRenderbufferEXT(GL_RENDERBUFFER_EXT,depthbuf);
    glRenderbufferStorageEXT(GL_RENDERBUFFER_EXT,GL_DEPTH_COMPONENT24,w,h);
    glFramebufferRenderbufferEXT(GL_FRAMEBUFFER_EXT,GL_DEPTH_ATTACHMENT_EXT,GL_RENDERBUFFER_EXT,depthbuf);
    return glCheckFramebufferStatusEXT(GL_FRAMEBUFFER_EXT)==GL_FRAMEBUFFER_COMPLETE_EXT;
}
static void releaseContext(void){
    glDeleteRenderbuffersEXT(1,&colorbuf);glDeleteRenderbuffersEXT(1,&depthbuf);
    glDeleteFramebuffersEXT(1,&fbo);CGLSetCurrentContext(NULL);CGLReleaseContext(ctx);
}
#else
#include <GLES2/gl2.h>
typedef void *E;
extern E eglGetDisplay(E);
extern unsigned eglInitialize(E,int *,int *);
extern unsigned eglChooseConfig(E,const int *,E *,int,int *);
extern E eglCreatePbufferSurface(E,E,const int *);
extern E eglCreateContext(E,E,E,const int *);
extern unsigned eglMakeCurrent(E,E,E,E);
extern unsigned eglDestroySurface(E,E);
extern unsigned eglDestroyContext(E,E);
extern unsigned eglTerminate(E);
extern unsigned eglGetError(void);
static E device,ctx,surfaceObj;
static GLuint fbo;
static int context(int w,int h){
    int cfg[]={0x3033,1,0x3040,4,0x3025,16,0x3024,8,0x3023,8,0x3022,8,0x3038};
    int pb[]={0x3057,w,0x3056,h,0x3038},api[]={0x3098,2,0x3038};
    E config;int n,major,minor;
    if(!(device=eglGetDisplay(NULL))||!eglInitialize(device,&major,&minor))return 0;
    if(!eglChooseConfig(device,cfg,&config,1,&n)||!n)return 0;
    if(!(surfaceObj=eglCreatePbufferSurface(device,config,pb)))return 0;
    if(!(ctx=eglCreateContext(device,config,NULL,api)))return 0;
    return eglMakeCurrent(device,surfaceObj,surfaceObj,ctx);
}
static void releaseContext(void){
    eglMakeCurrent(device,NULL,NULL,NULL);eglDestroyContext(device,ctx);
    eglDestroySurface(device,surfaceObj);eglTerminate(device);
}
#endif
