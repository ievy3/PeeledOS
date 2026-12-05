#define _GNU_SOURCE
#include <EGL/egl.h>
#include <EGL/eglext.h>
#include <GLES3/gl31.h>
#include <dlfcn.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#define FN(ret,n,args) static ret (*n##_p) args
FN(EGLDisplay,eglGetPlatformDisplay,(EGLenum,void*,const EGLAttrib*));
FN(EGLBoolean,eglInitialize,(EGLDisplay,EGLint*,EGLint*));
FN(EGLBoolean,eglBindAPI,(EGLenum));
FN(EGLBoolean,eglChooseConfig,(EGLDisplay,const EGLint*,EGLConfig*,EGLint,EGLint*));
FN(EGLSurface,eglCreatePbufferSurface,(EGLDisplay,EGLConfig,const EGLint*));
FN(EGLContext,eglCreateContext,(EGLDisplay,EGLConfig,EGLContext,const EGLint*));
FN(EGLBoolean,eglMakeCurrent,(EGLDisplay,EGLSurface,EGLSurface,EGLContext));
FN(void*,eglGetProcAddress,(const char*));
FN(const GLubyte*,glGetString,(GLenum));FN(GLenum,glGetError,(void));
FN(GLuint,glCreateShader,(GLenum));FN(void,glShaderSource,(GLuint,GLsizei,const GLchar*const*,const GLint*));
FN(void,glCompileShader,(GLuint));FN(void,glGetShaderiv,(GLuint,GLenum,GLint*));
FN(void,glGetShaderInfoLog,(GLuint,GLsizei,GLsizei*,GLchar*));
FN(GLuint,glCreateProgram,(void));FN(void,glAttachShader,(GLuint,GLuint));FN(void,glLinkProgram,(GLuint));
FN(void,glGetProgramiv,(GLuint,GLenum,GLint*));FN(void,glUseProgram,(GLuint));
FN(GLint,glGetUniformLocation,(GLuint,const GLchar*));FN(void,glUniform1i,(GLint,GLint));
FN(void,glUniform1f,(GLint,GLfloat));FN(void,glUniform4f,(GLint,GLfloat,GLfloat,GLfloat,GLfloat));
FN(void,glGenTextures,(GLsizei,GLuint*));FN(void,glBindTexture,(GLenum,GLuint));
FN(void,glTexParameteri,(GLenum,GLenum,GLint));FN(void,glTexImage2D,(GLenum,GLint,GLint,GLsizei,GLsizei,GLint,GLenum,GLenum,const void*));
FN(void,glViewport,(GLint,GLint,GLsizei,GLsizei));FN(void,glDrawArrays,(GLenum,GLint,GLsizei));
FN(void,glFinish,(void));FN(void,glDisable,(GLenum));
FN(void,glReadPixels,(GLint,GLint,GLsizei,GLsizei,GLenum,GLenum,void*));
static void fail(const char*s){fprintf(stderr,"FAIL: %s\n",s);exit(1);}
#define CHECK(x) do{if(!(x))fail(#x);}while(0)
#define E(n) do{n##_p=dlsym(egl,#n);CHECK(n##_p);}while(0)
#define G(n) do{n##_p=dlsym(gl,#n);if(!n##_p)n##_p=eglGetProcAddress_p(#n);CHECK(n##_p);}while(0)
static double now(void){struct timespec t;clock_gettime(CLOCK_MONOTONIC,&t);return t.tv_sec+t.tv_nsec*1e-9;}
static char*readfile(const char*p){FILE*f=fopen(p,"rb");CHECK(f);fseek(f,0,SEEK_END);long n=ftell(f);rewind(f);char*b=calloc(n+1,1);CHECK(b);CHECK(fread(b,1,n,f)==(size_t)n);fclose(f);return b;}
static GLuint shader(GLenum type,const char*s){GLuint id=glCreateShader_p(type);glShaderSource_p(id,1,&s,NULL);glCompileShader_p(id);GLint ok;glGetShaderiv_p(id,GL_COMPILE_STATUS,&ok);if(!ok){char log[8192];glGetShaderInfoLog_p(id,sizeof(log),NULL,log);fprintf(stderr,"%s\n",log);fail("shader compile");}return id;}
static GLuint program(const char*frag){
    const char*vs="#version 310 es\nprecision highp float;layout(location=0)out vec2 frag_tex_coord;uniform vec4 source_area;void main(){vec2 uv=vec2((gl_VertexID<<1)&2,gl_VertexID&2);frag_tex_coord=mix(source_area.xy,source_area.zw,uv);gl_Position=vec4(uv*2.0-1.0,0,1);}";
    GLuint p=glCreateProgram_p();glAttachShader_p(p,shader(GL_VERTEX_SHADER,vs));glAttachShader_p(p,shader(GL_FRAGMENT_SHADER,frag));glLinkProgram_p(p);GLint ok;glGetProgramiv_p(p,GL_LINK_STATUS,&ok);CHECK(ok);return p;
}
static unsigned char pixels[800*480*4],baseline[800*480*4],input[400*240*4];
static void uniforms(GLuint p,int enabled,float sharp,int w,int h,int crop){
    glUseProgram_p(p);glUniform1i_p(glGetUniformLocation_p(p,"color_texture"),0);
    glUniform1i_p(glGetUniformLocation_p(p,"sgsr_enabled"),enabled);
    glUniform1f_p(glGetUniformLocation_p(p,"edge_sharpness"),sharp);
    glUniform4f_p(glGetUniformLocation_p(p,"o_resolution"),w,h,1.0f/w,1.0f/h);
    float l=crop?.25f:0,r=crop?.75f:1;
    glUniform4f_p(glGetUniformLocation_p(p,"screen_area"),l,l,r,r);
    glUniform4f_p(glGetUniformLocation_p(p,"source_area"),l,l,r,r);
    glViewport_p(0,0,w,h);
}
static void draw(int w,int h){glDrawArrays_p(GL_TRIANGLES,0,3);glFinish_p();glReadPixels_p(0,0,w,h,GL_RGBA,GL_UNSIGNED_BYTE,pixels);CHECK(glGetError_p()==GL_NO_ERROR);}
static void save(const char*name,int w,int h){FILE*f=fopen(name,"wb");CHECK(f);CHECK(fwrite(pixels,4,(size_t)w*h,f)==(size_t)w*h);fclose(f);}
static void texture(void){glTexImage2D_p(GL_TEXTURE_2D,0,GL_RGBA8,400,240,0,GL_RGBA,GL_UNSIGNED_BYTE,input);}
int main(int argc,char**argv){
    CHECK(argc>=2);setvbuf(stdout,NULL,_IOLBF,0);
    void*egl=dlopen("libEGL.so.1",RTLD_NOW|RTLD_GLOBAL),*gl=dlopen("libGLESv2.so.2",RTLD_NOW|RTLD_GLOBAL);CHECK(egl&&gl);
    E(eglGetPlatformDisplay);E(eglInitialize);E(eglBindAPI);E(eglChooseConfig);E(eglCreatePbufferSurface);E(eglCreateContext);E(eglMakeCurrent);E(eglGetProcAddress);
    EGLDisplay d=eglGetPlatformDisplay_p(EGL_PLATFORM_SURFACELESS_MESA,EGL_DEFAULT_DISPLAY,NULL);CHECK(eglInitialize_p(d,NULL,NULL));CHECK(eglBindAPI_p(EGL_OPENGL_ES_API));
    EGLint attrs[]={EGL_SURFACE_TYPE,EGL_PBUFFER_BIT,EGL_RENDERABLE_TYPE,EGL_OPENGL_ES3_BIT,EGL_RED_SIZE,8,EGL_GREEN_SIZE,8,EGL_BLUE_SIZE,8,EGL_ALPHA_SIZE,8,EGL_NONE};EGLConfig cfg;EGLint n;CHECK(eglChooseConfig_p(d,attrs,&cfg,1,&n)&&n);
    EGLint size[]={EGL_WIDTH,800,EGL_HEIGHT,480,EGL_NONE},v[]={EGL_CONTEXT_CLIENT_VERSION,3,EGL_NONE};
    EGLSurface surf=eglCreatePbufferSurface_p(d,cfg,size);EGLContext ctx=eglCreateContext_p(d,cfg,EGL_NO_CONTEXT,v);CHECK(eglMakeCurrent_p(d,surf,surf,ctx));
    G(glGetString);G(glGetError);G(glCreateShader);G(glShaderSource);G(glCompileShader);G(glGetShaderiv);G(glGetShaderInfoLog);G(glCreateProgram);G(glAttachShader);G(glLinkProgram);G(glGetProgramiv);G(glUseProgram);G(glGetUniformLocation);G(glUniform1i);G(glUniform1f);G(glUniform4f);G(glGenTextures);G(glBindTexture);G(glTexParameteri);G(glTexImage2D);G(glViewport);G(glDrawArrays);G(glFinish);G(glDisable);G(glReadPixels);
    printf("Renderer: %s\nVersion: %s\n",glGetString_p(GL_RENDERER),glGetString_p(GL_VERSION));
    char*body=readfile(argv[1]);char*fs=malloc(strlen(body)+256);CHECK(fs);
    sprintf(fs,"#version 310 es\nprecision highp float;precision highp int;\n%s",body);GLuint plain=program(fs);
    sprintf(fs,"#version 310 es\nprecision highp float;precision highp int;\n#define EDGE_DIRECTION\n%s",body);GLuint edge=program(fs);
    GLuint bilinear=program("#version 310 es\nprecision highp float;layout(location=0)in vec2 frag_tex_coord;layout(location=0)out vec4 color_out;uniform sampler2D color_texture;void main(){color_out=vec4(textureLod(color_texture,frag_tex_coord,0.0).rgb,1.0);}");
    GLuint tex;glGenTextures_p(1,&tex);glBindTexture_p(GL_TEXTURE_2D,tex);glTexParameteri_p(GL_TEXTURE_2D,GL_TEXTURE_MIN_FILTER,GL_LINEAR);glTexParameteri_p(GL_TEXTURE_2D,GL_TEXTURE_MAG_FILTER,GL_LINEAR);glTexParameteri_p(GL_TEXTURE_2D,GL_TEXTURE_WRAP_S,GL_CLAMP_TO_EDGE);glTexParameteri_p(GL_TEXTURE_2D,GL_TEXTURE_WRAP_T,GL_CLAMP_TO_EDGE);glDisable_p(GL_DITHER);
    // Exact uniform-color preservation, including black/white and a mixed RGB value.
    for(int c=0;c<3;c++){
        unsigned char rgb[3]={c==0?0:c==1?255:37,c==0?0:c==1?255:122,c==0?0:c==1?255:214};
        for(int i=0;i<400*240;i++){memcpy(input+i*4,rgb,3);input[i*4+3]=255;}texture();
        for(int mode=0;mode<2;mode++){uniforms(mode?edge:plain,1,2,800,480,0);draw(800,480);for(int i=0;i<800*480;i++)CHECK(!memcmp(pixels+i*4,rgb,3));}
    }puts("PASS uniform color preservation in both variants");
    // Low/high-contrast edges, checkerboard, colored regions and thin diagonals.
    for(int y=0;y<240;y++)for(int x=0;x<400;x++){int i=(y*400+x)*4;input[i]=(x+y)%19<3?245:35;input[i+1]=((x/8+y/8)&1)?131:120;input[i+2]=x<200?45:210;input[i+3]=255;}
    texture();
    uniforms(bilinear,0,1,800,480,0);draw(800,480);memcpy(baseline,pixels,sizeof(pixels));save("pattern-bilinear.rgba",800,480);
    uniforms(plain,0,1,800,480,0);draw(800,480);CHECK(!memcmp(baseline,pixels,sizeof(pixels)));puts("PASS disabled SGSR matches bilinear exactly");
    for(int mode=0;mode<2;mode++){uniforms(mode?edge:plain,1,1,800,480,0);draw(800,480);CHECK(memcmp(baseline,pixels,sizeof(pixels)));save(mode?"pattern-edge.rgba":"pattern-sgsr.rgba",800,480);}
    uniforms(bilinear,0,1,400,240,0);draw(400,240);memcpy(baseline,pixels,400*240*4);
    uniforms(plain,1,1,400,240,0);draw(400,240);CHECK(!memcmp(baseline,pixels,400*240*4));puts("PASS native-size bypass is exact");
    // Isolate a constant subrectangle surrounded by contrasting atlas pixels.
    for(int y=0;y<240;y++)for(int x=0;x<400;x++){int i=(y*400+x)*4;int inside=x>=100&&x<300&&y>=60&&y<180;input[i]=inside?25:255;input[i+1]=inside?140:0;input[i+2]=inside?70:255;input[i+3]=255;}
    texture();
    uniforms(plain,1,2,800,480,1);draw(800,480);for(int y=8;y<472;y++)for(int x=8;x<792;x++){int i=(y*800+x)*4;CHECK(pixels[i]==25&&pixels[i+1]==140&&pixels[i+2]==70);}puts("PASS atlas neighbors do not contaminate interior");
    if(argc>2){FILE*f=fopen(argv[2],"rb");CHECK(f);CHECK(fread(input,1,sizeof(input),f)==sizeof(input));fclose(f);texture();
        GLuint progs[]={bilinear,plain,edge};const char*names[]={"scene-bilinear.rgba","scene-sgsr.rgba","scene-edge.rgba"};
        for(int m=0;m<3;m++){uniforms(progs[m],m!=0,1,800,480,0);draw(800,480);save(names[m],800,480);for(int i=0;i<5;i++){glDrawArrays_p(GL_TRIANGLES,0,3);glFinish_p();}double t=now();for(int i=0;i<60;i++){glDrawArrays_p(GL_TRIANGLES,0,3);glFinish_p();}printf("MEASURE %s %.4f ms/draw (serial wall time, includes CPU/driver)\n",names[m],(now()-t)*1000/60);}
    }
    CHECK(glGetError_p()==GL_NO_ERROR);puts("ALL SGSR FIXTURES PASSED");return 0;
}
