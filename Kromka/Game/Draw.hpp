#pragma once
#include "Geo.hpp"
#ifdef __APPLE__
#include <OpenGLES/ES3/gl.h>
#else
#include "../Tests/GL3.h"
#endif
namespace kr {
inline GLuint program(const char* vs,const char* fs){
 GLuint pg=glCreateProgram();
 for(int i=0;i<2;i++){
  GLuint s=glCreateShader(i==0?GL_VERTEX_SHADER:GL_FRAGMENT_SHADER);
  const char* t=i==0?vs:fs;glShaderSource(s,1,&t,nullptr);glCompileShader(s);
  GLint ok;glGetShaderiv(s,GL_COMPILE_STATUS,&ok);
  if(!ok){char b[2048]={};glGetShaderInfoLog(s,sizeof b,nullptr,b);throw std::runtime_error(b);}
  glAttachShader(pg,s);glDeleteShader(s);
 }
 glLinkProgram(pg);GLint ok;glGetProgramiv(pg,GL_LINK_STATUS,&ok);
 if(!ok){char b[2048]={};glGetProgramInfoLog(pg,sizeof b,nullptr,b);throw std::runtime_error(b);}
 return pg;
}
inline void bindTexture(GLuint id,int unit=0,GLenum target=GL_TEXTURE_2D){glActiveTexture(GL_TEXTURE0+unit);glBindTexture(target,id);}
constexpr auto worldVert=R"(#version 300 es
layout(location=0) in vec3 p;
layout(location=1) in vec3 n;
layout(location=2) in vec3 c;
layout(location=3) in vec3 uvw;
uniform mat4 vp,light;
out vec3 P,N,C,T,S;
void main(){
 P=p;N=n;C=c;T=uvw;S=(light*vec4(p,1.)).xyz*.5+.5;
 gl_Position=vp*vec4(p,1.);
})";
constexpr auto worldFrag=R"(#version 300 es
precision highp float;
precision highp sampler2DArray;
precision highp sampler2DShadow;
in vec3 P,N,C,T,S;
uniform sampler2DArray matter;
uniform sampler2DShadow shade;
uniform vec3 sun,eye,fog;
uniform float time,night,haze,room,polar;
out vec4 outColor;
void main(){
 vec3 n=normalize(N),e=normalize(eye-P);
 float d=distance(eye,P),k=floor(T.z+.5);vec3 a=C;
 float rough=.82;
 if(k<15.5){
  vec2 uv=T.xy;
  if(k==9.)uv+=vec2(.012,.036)*time+sin(P.xz*.7+time)*.025;
  vec3 tex=texture(matter,vec3(uv,k)).rgb;
  if(k==4.||k==5.||k==7.||k==8.||k==9.)tex*=.86+.25*texture(matter,vec3(uv*.277+vec2(.22,.0),k)).rgb;
  a*=tex*1.065;
  if(k==0.||k==8.)rough=.4;
  if(k==9.){
    n=normalize(n+vec3(sin(uv.y*64.+time)*.14,.0,sin(uv.x*38.+time)*.16));
    rough=.21;a=mix(a,fog,.32*(1.-abs(n.y*e.y)));
  }
 }
 if(k==17.){
  float refl=clamp(.65-e.y*.45,.09,.93);
  a=mix(C,fog,(.32+.25*sin(5.*e.x+2.*e.z))*refl);rough=.15;
 }
 float L=max(dot(sun,n),0.),m=1.;
 if(S.x>.002&&S.x<.998&&S.y>.002&&S.y<.998&&S.z<.999&&L>0.){
  vec3 sp=S-vec3(0.,0.,.00024+.00045*(1.-L));
  vec2 o=vec2(.00039,.00039);
  float st=(texture(shade,sp+vec3(o,0.))+texture(shade,sp-vec3(o,0.))+texture(shade,sp+vec3(o.x,-o.y,0.))+texture(shade,sp+vec3(-o.x,o.y,0.)))*.25;
  m=mix(st,1.,smoothstep(.43,.5,max(abs(S.x-.5),abs(S.y-.5))));
 }
 float ao=.74+.26*smoothstep(.0,.48,P.y+.45*n.y);
 vec3 amb=mix(vec3(.58,.65,.76),vec3(.31,.44,.62),night)+vec3(.08)*n.y;
 vec3 direct=mix(vec3(.68,.56,.39),vec3(.19,.24,.31),night);
 if(room>.5){
   float power=1.-smoothstep(-2.,4.,P.x);
   amb=(vec3(.53,.57,.6)+vec3(.1)*n.y+vec3(.18,.12,.065)*power)*(1.-.38*night);
   direct=vec3(.73,.58,.38);
   ao*=.83+.17*smoothstep(0.,.64,min(abs(abs(P.z)-3.48),abs(abs(P.x)-3.85)));
   if(k==19.||k==20.){
     m=max(m,.58);ao=1.;amb+=vec3(.14,.125,.11);L=max(0.,(dot(n,sun)+.38)*.74);
     rough=k==20.?.42:.57;
   }
 }
 float spc=pow(max(0.,dot(n,normalize(sun+e))),mix(110.,7.,rough));
 vec3 col=a*(amb*ao+direct*m*L);
 col+=spc*direct*m*(1.-rough)*.65;
 if(k==17.)col+=.12*a;
 if(room>.5)col+=vec3(.12,.084,.053)*a/(1.+.045*dot(P.xz,P.xz));
 if(k==18.)col=C*1.16;
 if(k==21.){
  float facing=clamp(dot(n,e),0.,1.);
  col=vec3(.92,.258,.108)*(.48+.39*n.y+.37*max(dot(n,normalize(vec3(-.69,.55,.47))),0.)+.34*(1.-facing));
  col+=vec3(.56,.31,.19)*pow(max(0.,dot(n,normalize(vec3(-.43,.57,.79)))),18.);
  col*=.972+.028*cos(100.53*T.x);
 }
 if(k==19.)col+=vec3(.13,.04,.019)*pow(1.-clamp(dot(n,e),0.,1.),3.);
 float f=1.-exp(-haze*d*(.42+.012*d));
 col=mix(col,fog,min(f,1.));
 col+=vec3(.15,.089,.03)*pow(max(0.,dot(-e,sun)),6.)*(1.-night);
 float grain=fract(52.982*fract(dot(gl_FragCoord.xy,vec2(.06711,.005837))));
 col=mix(col,.84+.16*(1.-exp(-max(vec3(0.),col-.84)*5.)),smoothstep(.8,1.04,col));
 outColor=vec4(clamp((col-.42)*1.055+.42+(grain-.5)*.021,0.,1.),1.);
})";
constexpr auto skyVert=R"(#version 300 es
out vec2 uv;
void main(){uv=vec2((gl_VertexID==1)?3.:-1.,(gl_VertexID==2)?3.:-1.);gl_Position=vec4(uv,.99999,1.);})";
constexpr auto skyFrag=R"(#version 300 es
precision highp float;
precision highp sampler2DArray;
in vec2 uv;out vec4 o;
uniform sampler2DArray matter;
uniform vec3 f,r,u,fog;
uniform float dark,clockSec;
void main(){
 vec3 ray=normalize(f+uv.x*r+uv.y*u);
 float y=max(0.,ray.y);
 vec3 sun=normalize(vec3(-.44,.27,-1.));
 float a=max(0.,dot(sun,ray));
 vec2 p=ray.xz/(y+.15)*.126+vec2(.001,.00073)*clockSec;
 float l=texture(matter,vec3(p,16.)).r;
 vec3 col=mix(fog,mix(vec3(.138,.392,.61),vec3(.018,.075,.16),dark),smoothstep(.0,.93,y));
 col=mix(col,mix(vec3(1.,.945,.84),vec3(.19,.33,.41),dark),smoothstep(.38,.93,l)*.86*smoothstep(0.,.28,y));
 col+=vec3(.74,.46,.17)*(pow(a,9.)*.58+pow(a,140.)+pow(a,1200.))*(1.-dark);
 col+=dark*vec3(.04,.44,.35)*smoothstep(.48,.78,texture(matter,vec3(p.x*.78,p.y*.17,16.)).r)*smoothstep(.08,.4,y);
 o=vec4(col,1.);
})";
struct Buffer{
 GLuint vao=0,vbo=0;int n=0;
 void setup(){
  glGenVertexArrays(1,&vao);glBindVertexArray(vao);glGenBuffers(1,&vbo);glBindBuffer(GL_ARRAY_BUFFER,vbo);
  for(unsigned i=0;i<4;i++){glEnableVertexAttribArray(i);glVertexAttribPointer(i,3,GL_FLOAT,GL_FALSE,sizeof(Vertex),(const void*)(uintptr_t(i)*12));}
 }
 void set(const Mesh& m,bool dyn){n=int(m.data.size());glBindBuffer(GL_ARRAY_BUFFER,vbo);glBufferData(GL_ARRAY_BUFFER,n*sizeof(Vertex),m.data.data(),dyn?GL_STREAM_DRAW:GL_STATIC_DRAW);}
 void draw(){glBindVertexArray(vao);glDrawArrays(GL_TRIANGLES,0,n);}
 void release(){glDeleteBuffers(1,&vbo);glDeleteVertexArrays(1,&vao);}
};
struct Renderer {
 GLuint world=0,shadow=0,sky=0,matter=0,fbo=0,depth=0;
 Buffer fixed,moving;
 static constexpr int shadowSize=1536;
 void start(const string& base){
  world=program(worldVert,worldFrag);
  shadow=program("#version 300 es\nlayout(location=0) in vec3 p; uniform mat4 vp;void main(){gl_Position=vp*vec4(p,1.);}","#version 300 es\nprecision mediump float; void main(){}");
  sky=program(skyVert,skyFrag);fixed.setup();moving.setup();
  auto d=bytes(base+"matter.bin");if(d.size()!=512*512*17*3)throw std::runtime_error("matter.bin");
  glGenTextures(1,&matter);bindTexture(matter,0,GL_TEXTURE_2D_ARRAY);
  glTexImage3D(GL_TEXTURE_2D_ARRAY,0,GL_RGB8,512,512,17,0,GL_RGB,GL_UNSIGNED_BYTE,d.data());
  glGenerateMipmap(GL_TEXTURE_2D_ARRAY);
  for(auto p:{GL_TEXTURE_WRAP_S,GL_TEXTURE_WRAP_T})glTexParameteri(GL_TEXTURE_2D_ARRAY,p,GL_REPEAT);
  glTexParameteri(GL_TEXTURE_2D_ARRAY,GL_TEXTURE_MIN_FILTER,GL_LINEAR_MIPMAP_LINEAR);
  GLint prev;glGetIntegerv(GL_FRAMEBUFFER_BINDING,&prev);
  glGenTextures(1,&depth);bindTexture(depth);
  glTexImage2D(GL_TEXTURE_2D,0,GL_DEPTH_COMPONENT24,shadowSize,shadowSize,0,GL_DEPTH_COMPONENT,GL_UNSIGNED_INT,nullptr);
  for(auto i:{GL_TEXTURE_WRAP_S,GL_TEXTURE_WRAP_T})glTexParameteri(GL_TEXTURE_2D,i,GL_CLAMP_TO_EDGE);
  for(auto i:{GL_TEXTURE_MIN_FILTER,GL_TEXTURE_MAG_FILTER})glTexParameteri(GL_TEXTURE_2D,i,GL_LINEAR);
  glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_COMPARE_MODE,GL_COMPARE_REF_TO_TEXTURE);
  glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_COMPARE_FUNC,GL_LEQUAL);
  glGenFramebuffers(1,&fbo);glBindFramebuffer(GL_FRAMEBUFFER,fbo);
  glFramebufferTexture2D(GL_FRAMEBUFFER,GL_DEPTH_ATTACHMENT,GL_TEXTURE_2D,depth,0);
  GLenum none=GL_NONE;glDrawBuffers(1,&none);glReadBuffer(GL_NONE);
  if(glCheckFramebufferStatus(GL_FRAMEBUFFER)!=GL_FRAMEBUFFER_COMPLETE)throw std::runtime_error("Depth framebuffer");
  glBindFramebuffer(GL_FRAMEBUFFER,prev);
 }
 void paint(Camera cam,int w,int h,float t,float dark,bool room,bool trip,bool nursery=false){
  GLint dest;glGetIntegerv(GL_FRAMEBUFFER_BINDING,&dest);
  V dir=cam.forward(),Rt=cam.right(),U=cross(Rt,dir),r=Rt*cosf(cam.roll)+U*sinf(cam.roll);
  V sun=room?V{-1,.44f,-.21f}.unit():V{-.79f,.76f-.32f*dark,-.48f}.unit();
  V fog=rgb(0xede0ca)*(1-dark)+rgb(0x53738b)*dark;
  float span=nursery?3:room?9:trip?52:30;
  V center=cam.eye+dir*(room?1:span*.5f);
  Mat sm=Mat::ortho(span,room?9:120)*Mat::view(center,sun*-1);
  Mat vp=Mat::perspective(float(w)/h,cam.tanFov)*Mat::view(cam.eye,dir,cam.roll);
  GLuint active=shadow;
  auto loc=[&](const char* name){return glGetUniformLocation(active,name);};
  auto vec=[&](const char* name,V v){glUniform3f(loc(name),v.x,v.y,v.z);};
  glDisable(GL_BLEND);glEnable(GL_DEPTH_TEST);glDepthMask(GL_TRUE);
  glBindFramebuffer(GL_FRAMEBUFFER,fbo);glViewport(0,0,shadowSize,shadowSize);glClear(GL_DEPTH_BUFFER_BIT);
  glUseProgram(shadow);glUniformMatrix4fv(loc("vp"),1,GL_FALSE,sm.m);
  glEnable(GL_POLYGON_OFFSET_FILL);glPolygonOffset(1.35f,1.6f);fixed.draw();moving.draw();glDisable(GL_POLYGON_OFFSET_FILL);
  glBindFramebuffer(GL_FRAMEBUFFER,dest);glViewport(0,0,w,h);glClear(GL_COLOR_BUFFER_BIT|GL_DEPTH_BUFFER_BIT);
  glDisable(GL_DEPTH_TEST);active=sky;glUseProgram(sky);
  bindTexture(matter,0,GL_TEXTURE_2D_ARRAY);glUniform1i(loc("matter"),0);glUniform1f(loc("clockSec"),t);glUniform1f(loc("dark"),dark);
  vec("f",dir);vec("r",r*(cam.tanFov*w/h));vec("u",cross(r,dir)*cam.tanFov);vec("fog",fog);
  glDrawArrays(GL_TRIANGLES,0,3);
  glEnable(GL_DEPTH_TEST);active=world;glUseProgram(world);
  glUniformMatrix4fv(loc("vp"),1,GL_FALSE,vp.m);glUniformMatrix4fv(loc("light"),1,GL_FALSE,sm.m);
  vec("sun",sun);vec("eye",cam.eye);vec("fog",fog);
  glUniform1f(loc("time"),t);glUniform1f(loc("room"),room);
  glUniform1f(loc("night"),dark);glUniform1f(loc("haze"),room?.002f:trip?.0019f:.0068f);
  glUniform1i(loc("matter"),0);bindTexture(depth,1);glUniform1i(loc("shade"),1);
  fixed.draw();moving.draw();glDisable(GL_DEPTH_TEST);glBindVertexArray(0);
 }
 void release(){fixed.release();moving.release();glDeleteFramebuffers(1,&fbo);GLuint list[]={depth,matter};glDeleteTextures(2,list);for(auto id:{world,shadow,sky})glDeleteProgram(id);}
};
} // namespace kr
