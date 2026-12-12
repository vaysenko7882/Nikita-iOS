// GLES3 declarations for the Linux offscreen test executable only.
#pragma once
#include <stddef.h>
using GLenum=unsigned;using GLuint=unsigned;using GLint=int;using GLsizei=int;
enum {
 GL_NONE=0,GL_FALSE=0,GL_TRUE=1,GL_VERTEX_SHADER=0x8B31,GL_FRAGMENT_SHADER=0x8B30,
 GL_COMPILE_STATUS=0x8B81,GL_LINK_STATUS=0x8B82,GL_TEXTURE_2D=0xDE1,GL_TEXTURE0=0x84C0,
 GL_TEXTURE_MIN_FILTER=0x2801,GL_TEXTURE_MAG_FILTER=0x2800,GL_LINEAR=0x2601,GL_LINEAR_MIPMAP_LINEAR=0x2703,
 GL_TEXTURE_WRAP_S=0x2802,GL_TEXTURE_WRAP_T=0x2803,GL_CLAMP_TO_EDGE=0x812f,GL_REPEAT=0x2901,
 GL_UNPACK_ALIGNMENT=0xCF5,GL_RGB=0x1907,GL_RGBA=0x1908,GL_RED=0x1903,GL_UNSIGNED_BYTE=0x1401,GL_UNSIGNED_INT=0x1405,
 GL_R8=0x8229,GL_RGB8=0x8051,GL_FLOAT=0x1406,GL_ARRAY_BUFFER=0x8892,GL_STREAM_DRAW=0x88e0,GL_STATIC_DRAW=0x88e4,
 GL_TRIANGLES=4,GL_TEXTURE_2D_ARRAY=0x8C1A,GL_FRAMEBUFFER_BINDING=0x8ca6,GL_DEPTH_COMPONENT=0x1902,
 GL_DEPTH_COMPONENT24=0x81A6,GL_TEXTURE_COMPARE_MODE=0x884C,GL_COMPARE_REF_TO_TEXTURE=0x884E,GL_TEXTURE_COMPARE_FUNC=0x884D,
 GL_LEQUAL=0x203,GL_FRAMEBUFFER=0x8d40,GL_DEPTH_ATTACHMENT=0x8D00,GL_FRAMEBUFFER_COMPLETE=0x8cd5,
 GL_BLEND=0xBE2,GL_DEPTH_TEST=0xB71,GL_DEPTH_BUFFER_BIT=256,GL_COLOR_BUFFER_BIT=16384,
 GL_POLYGON_OFFSET_FILL=0x8037,GL_SRC_ALPHA=0x302,GL_ONE_MINUS_SRC_ALPHA=0x303
};
extern "C" {
unsigned glCreateShader(unsigned);unsigned glCreateProgram();void glShaderSource(unsigned,int,const char*const*,int*);
void glAttachShader(unsigned,unsigned);void glCompileShader(unsigned);void glDeleteShader(unsigned);
void glGetShaderiv(unsigned,unsigned,int*);void glGetProgramiv(unsigned,unsigned,int*);
void glLinkProgram(unsigned);void glUseProgram(unsigned);void glDeleteProgram(unsigned);
void glGetShaderInfoLog(unsigned,int,int*,char*);void glGetProgramInfoLog(unsigned,int,int*,char*);
void glActiveTexture(unsigned);void glGenTextures(int,unsigned*);void glDeleteTextures(int,const unsigned*);
void glBindTexture(unsigned,unsigned);void glPixelStorei(unsigned,int);void glGenerateMipmap(unsigned);
void glTexImage2D(unsigned,int,int,int,int,int,unsigned,unsigned,const void*);
void glTexImage3D(unsigned,int,int,int,int,int,int,unsigned,unsigned,const void*);
void glTexParameteri(unsigned,unsigned,int);void glGenVertexArrays(int,unsigned*);void glBindVertexArray(unsigned);
void glGenBuffers(int,unsigned*);void glBindBuffer(unsigned,unsigned);void glEnableVertexAttribArray(unsigned);
void glVertexAttribPointer(unsigned,int,unsigned,unsigned char,int,const void*);
void glBufferData(unsigned,ptrdiff_t,const void*,unsigned);void glDrawArrays(unsigned,int,int);
void glDeleteBuffers(int,const unsigned*);void glDeleteVertexArrays(int,const unsigned*);void glGetIntegerv(unsigned,int*);
void glGenFramebuffers(int,unsigned*);void glDeleteFramebuffers(int,const unsigned*);void glBindFramebuffer(unsigned,unsigned);
void glFramebufferTexture2D(unsigned,unsigned,unsigned,unsigned,int);void glDrawBuffers(int,const unsigned*);void glReadBuffer(unsigned);
unsigned glCheckFramebufferStatus(unsigned);void glViewport(int,int,int,int);void glClear(unsigned);void glClearColor(float,float,float,float);
void glEnable(unsigned);void glDisable(unsigned);void glBlendFunc(unsigned,unsigned);void glDepthMask(unsigned char);
void glPolygonOffset(float,float);int glGetUniformLocation(unsigned,const char*);
void glUniformMatrix4fv(int,int,unsigned char,const float*);void glUniform1i(int,int);void glUniform1f(int,float);
void glUniform3f(int,float,float,float);void glUniform2f(int,float,float);unsigned glGetError();
void glReadPixels(int,int,int,int,unsigned,unsigned,void*);
}
