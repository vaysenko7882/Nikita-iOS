#pragma once
#include "GL3.h"
#include <fstream>
#include <stdexcept>
#include <vector>
extern "C" {
void* eglGetDisplay(void*);unsigned eglInitialize(void*,int*,int*);unsigned eglBindAPI(unsigned);
unsigned eglChooseConfig(void*,int*,void**,int,int*);void* eglCreatePbufferSurface(void*,void*,int*);
void* eglCreateContext(void*,void*,void*,int*);unsigned eglMakeCurrent(void*,void*,void*,void*);
}
inline void initGL(int w,int h){
 void* d=eglGetDisplay(nullptr);int n=0;if(!eglInitialize(d,nullptr,nullptr))throw std::runtime_error("EGL_PLATFORM=surfaceless required");
 eglBindAPI(0x30a0);int p[]={0x3033,1,0x3040,64,0x3024,8,0x3023,8,0x3022,8,0x3025,24,0x3038};
 void* cfg=nullptr;eglChooseConfig(d,p,&cfg,1,&n);
 int size[]={0x3057,w,0x3056,h,0x3038};void* surf=eglCreatePbufferSurface(d,cfg,size);
 int attrs[]={0x3098,3,0x3038};void* ctx=eglCreateContext(d,cfg,nullptr,attrs);
 if(!ctx||!surf||!eglMakeCurrent(d,surf,surf,ctx))throw std::runtime_error("EGL ES3 unavailable");
}
inline void snap(std::string path,int w,int h){
 std::vector<char> pixels(w*h*4);glReadPixels(0,0,w,h,GL_RGBA,GL_UNSIGNED_BYTE,pixels.data());
 if(int e=glGetError())throw std::runtime_error("GLES "+std::to_string(e));
 std::ofstream out(path+".ppm",std::ios::binary);out<<"P6\n"<<w<<" "<<h<<"\n255\n";
 for(int y=h-1;y>=0;y--)for(int x=0;x<w;x++)out.write(pixels.data()+(y*w+x)*4,3);
}
