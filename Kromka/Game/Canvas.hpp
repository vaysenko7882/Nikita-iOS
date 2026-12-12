#pragma once
#include "Draw.hpp"
namespace kr {
constexpr int ink=0x0b1c26,deep=0x07141c,pale=0xf5f2e7,mist=0xb8cbd0,gold=0xffbc62,orange=0xff784d,mint=0x8de4cc;
struct Glyph {float sz,x,y,w,h,l,t,adv;};
struct Dot {float x,y,u,v;V col;float alpha,mode;};
struct Canvas {
 float W=896,H=414,L=32,R=864,B=398;
 vector<Dot> dots;
 GLuint shader=0,vao=0,vbo=0,atlas=0;
 std::map<int,Glyph> type;
 void setup(const string& base){
  auto b=bytes(base+"glyphs.raw");
  if(b.size()!=2048*2048)throw std::runtime_error("glyphs.raw");
  glGenTextures(1,&atlas);bindTexture(atlas);
  glTexImage2D(GL_TEXTURE_2D,0,GL_R8,2048,2048,0,GL_RED,GL_UNSIGNED_BYTE,b.data());glGenerateMipmap(GL_TEXTURE_2D);
  glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MIN_FILTER,GL_LINEAR_MIPMAP_LINEAR);glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MAG_FILTER,GL_LINEAR);
  std::ifstream in(base+"glyphs.txt");Glyph g;int f,id;
  while(in>>f>>id>>g.sz>>g.x>>g.y>>g.w>>g.h>>g.l>>g.t>>g.adv)type[id+65536*f]=g;
  if(type.size()<400)throw std::runtime_error("glyphs.txt");
  shader=program(R"(#version 300 es
layout(location=0) in vec4 xyuv;
layout(location=1) in vec4 col;
layout(location=2) in float kind;
out vec2 uv;out vec4 c;flat out int mode;
uniform vec2 size;
void main(){
 gl_Position=vec4((xyuv.xy/size*2.-1.)*vec2(1.,-1.),0.,1.);
 mode=int(kind);uv=xyuv.zw;c=col;
})",R"(#version 300 es
precision highp float;
in vec2 uv;in vec4 c;flat in int mode;out vec4 pixel;
uniform sampler2D fontT;
void main(){
 vec4 v=c;
 if(mode==1)v.a*=texture(fontT,uv).r;
 if(mode==5)v.a*=smoothstep(.19,.85,length(uv-.5));
 if(mode==6)v.a*=1.-smoothstep(.0,.5,length(uv-.5));
 pixel=v;
})");
  glGenVertexArrays(1,&vao);glBindVertexArray(vao);glGenBuffers(1,&vbo);glBindBuffer(GL_ARRAY_BUFFER,vbo);
  for(unsigned i=0;i<3;i++){glEnableVertexAttribArray(i);glVertexAttribPointer(i,i==2?1:4,GL_FLOAT,GL_FALSE,sizeof(Dot),(void*)(uintptr_t(i)*16));}
 }
 void flush(){
  glBindVertexArray(vao);glBindBuffer(GL_ARRAY_BUFFER,vbo);glBufferData(GL_ARRAY_BUFFER,dots.size()*sizeof(Dot),dots.data(),GL_STREAM_DRAW);
  glDisable(GL_DEPTH_TEST);glEnable(GL_BLEND);glBlendFunc(GL_SRC_ALPHA,GL_ONE_MINUS_SRC_ALPHA);glUseProgram(shader);
  glUniform2f(glGetUniformLocation(shader,"size"),W,H);bindTexture(atlas);glUniform1i(glGetUniformLocation(shader,"fontT"),0);
  glDrawArrays(GL_TRIANGLES,0,(GLsizei)dots.size());glBindVertexArray(0);dots.clear();
 }
 void release(){glDeleteProgram(shader);glDeleteBuffers(1,&vbo);glDeleteVertexArrays(1,&vao);glDeleteTextures(1,&atlas);}
 void quad(float x,float y,float w,float h,int c,float alpha,float mode=0,float u=0,float v=0,float du=1,float dv=1,float fade=-1,int grad=0){
  V col=rgb(c);float a=fade<0?alpha:fade;
  Dot q{x,y,u,v,col,alpha,mode},r{x+w,y,u+du,v,col,grad?a:alpha,mode},s{x+w,y+h,u+du,v+dv,col,a,mode},t{x,y+h,u,v+dv,col,grad?alpha:a,mode};
  dots.insert(dots.end(),{q,r,s,q,s,t});
 }
 void rect(float x,float y,float w,float h,int c,float a=1){quad(x,y,w,h,c,a);}
 void wash(int c,float a){rect(0,0,W,H,c,a);}
 void glow(float x,float y,float r,int c,float a=1){quad(x-r,y-r,2*r,2*r,c,a,6);}
 void tri(float x,float y,float x1,float y1,float x2,float y2,int c,float a=1){
  V col=rgb(c);dots.insert(dots.end(),{{x,y,0,0,col,a,0},{x1,y1,0,0,col,a,0},{x2,y2,0,0,col,a,0}});
 }
 void line(float x,float y,float u,float v,float l,int c,float a=1){
  float z=.5f*l/max(.0001f,hypotf(u-x,v-y));float p=(v-y)*z,q=(x-u)*z;
  tri(x+p,y+q,x-p,y-q,u+p,v+q,c,a);tri(u+p,v+q,x-p,y-q,u-p,v-q,c,a);
 }
 void ring(float x,float y,float rad,int col,float alpha=1,float thick=1,float portion=1,float angle=-pi/2){
  int n=max(10,int(rad*1.6f));float a=angle;
  for(int i=1;i<=n;i++){float b=angle+tau*portion*i/n;
   line(x+rad*cosf(a),y+rad*sinf(a),x+rad*cosf(b),y+rad*sinf(b),thick,col,alpha);a=b;}
 }
 void disc(float x,float y,float r,int c,float alpha=1,float start=0,float end=tau){
  int n=max(6,int((end-start)*max(2.f,r*.27f)));float a=start;
  for(int i=1;i<=n;i++){
   float b=start+(end-start)*i/n;
   tri(x,y,x+r*cosf(a),y+r*sinf(a),x+r*cosf(b),y+r*sinf(b),c,alpha);a=b;
  }
 }
 void panel(float x,float y,float w,float h,int c=ink,float a=.9f,float r=9){
  r=min(r,min(w,h)*.5f);rect(x+r,y,w-2*r,h,c,a);rect(x,y+r,r,h-2*r,c,a);rect(x+w-r,y+r,r,h-2*r,c,a);
  for(int i=0;i<4;i++)disc(x+((i==0||i==3)?w-r:r),y+(i<2?h-r:r),r,c,a,i*pi/2,(i+1)*pi/2);
 }
 static int next(const string& str,size_t& pos){
  unsigned c=(unsigned char)str[pos++];if(c<128)return c;
  int p=c<224?1:c<240?2:3;c&=127>>(p+1);
  while(p-->0&&pos<str.size())c=c*64+(str[pos++]&63);return c;
 }
 float measure(const string& s,float sz,int f=0,float ls=0){
  float w=0;for(size_t i=0;i<s.size();){auto it=type.find(next(s,i)+65536*f);if(it!=type.end())w+=it->second.adv*sz/it->second.sz+ls;}
  return max(0.f,w-ls);
 }
 void text(const string& s,float x,float y,float sz,int c=pale,int f=0,float align=0,float limit=5000,float ls=0,float a=1){
  float w=measure(s,sz,f,ls);
  if(w>limit){float h=limit/w;sz*=h;ls*=h;w=limit;}
  x-=w*align;y+=sz*(f==2?.4f:.36f);
  for(size_t i=0;i<s.size();){
   int id=next(s,i);auto it=type.find(id+65536*f);if(it==type.end())continue;const auto& g=it->second;
   float t=sz/g.sz;
   if(id!=32)quad(x+g.l*t,y+g.t*t,g.w*t,g.h*t,c,a,1,g.x/2048,g.y/2048,g.w/2048,g.h/2048);
   x+=g.adv*t+ls;
  }
 }
 float paragraph(string message,float x,float y,float w,float sz=15,int c=pale,float step=1.48f,int f=0){
  std::istringstream input(message);string word,row;
  while(input>>word){
   string s=row.empty()?word:row+" "+word;
   if(measure(s,sz,f)>w&&!row.empty()){text(row,x,y,sz,c,f);row=word;y+=step*sz;}else row=s;
  }
  if(!row.empty())text(row,x,y,sz,c,f,0,w);
  return y+step*sz;
 }
};
} // namespace kr
