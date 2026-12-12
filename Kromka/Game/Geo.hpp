#pragma once
#include <algorithm>
#include <array>
#include <cmath>
#include <cstdio>
#include <cstdint>
#include <functional>
#include <fstream>
#include <map>
#include <random>
#include <sstream>
#include <stdexcept>
#include <string>
#include <vector>
namespace kr {
using std::string;using std::vector;using std::min;using std::max;using std::abs;using std::to_string;using std::clamp;
using Fn=std::function<void()>;
constexpr float pi=3.14159265f, tau=2*pi;
inline float sat(float x){return clamp(x,0.f,1.f);}
inline float mix(float a,float b,float t){return a+(b-a)*t;}
inline float wrap(float x){return std::remainder(x,tau);}
inline float rnd(int i){uint32_t x=uint32_t(i)*2891336453u+1831565813u;x=(x^(x>>15))*2246822519u;return (x^(x>>13))/4294967296.f;}
inline string two(int x){return (x<10?"0":"")+to_string(x);}
inline int count(int v){int n=0;for(;v>0;v>>=1)n+=v&1;return n;}
struct V{
 float x=0,y=0,z=0;
 V operator+(V a)const{return {x+a.x,y+a.y,z+a.z};}
 V operator-(V a)const{return {x-a.x,y-a.y,z-a.z};}
 V operator*(float s)const{return {x*s,y*s,z*s};}
 V operator*(V s)const{return {x*s.x,y*s.y,z*s.z};}
 V& operator+=(V a){return *this=*this+a;}
 float len()const{return sqrtf(x*x+y*y+z*z);}
 float xz()const{return sqrtf(x*x+z*z);}
 V unit()const{return *this*(1.f/max(.000001f,len()));}
 V turn(float a)const{return {x*cosf(a)-z*sinf(a),y,x*sinf(a)+z*cosf(a)};}
};
const V up={0,1,0},white={1,1,1};
inline V cross(V a,V b){return {a.y*b.z-a.z*b.y,a.z*b.x-a.x*b.z,a.x*b.y-a.y*b.x};}
inline float dot(V a,V b){return a.x*b.x+a.y*b.y+a.z*b.z;}
inline V front(float a,float e=0){return {sinf(a)*cosf(e),sinf(e),-cosf(a)*cosf(e)};}
inline V rgb(int c){return V{float(c>>16&255),float(c>>8&255),float(c&255)}*(1.f/255.f);}
struct Mat {
 float m[16]{};
 Mat operator*(const Mat& b)const{
  Mat c; for(int j=0;j<4;j++)for(int i=0;i<4;i++)for(int k=0;k<4;k++)c.m[4*j+i]+=m[4*k+i]*b.m[4*j+k];return c;
 }
 static Mat view(V p,V f,float roll=0){
  V r=cross(f,up).unit(),u=cross(r,f),s=r*cosf(roll)+u*sinf(roll);u=cross(s,f);
  return {{s.x,u.x,-f.x,0, s.y,u.y,-f.y,0,s.z,u.z,-f.z,0,-dot(p,s),-dot(p,u),dot(p,f),1}};
 }
 static Mat perspective(float ratio,float t,float z=.028f,float end=680){
  return {{1/(ratio*t),0,0,0, 0,1/t,0,0, 0,0,(z+end)/(z-end),-1, 0,0,2*z*end/(z-end),0}};
 }
 static Mat ortho(float r,float d){return {{1/r,0,0,0,0,1/r,0,0,0,0,-1/d,0,0,0,0,1}};}
};
struct Rect{float x,y,w,h;bool has(float X,float Y)const{return X>=x&&X<=x+w&&Y>=y&&Y<=y+h;}};
inline vector<unsigned char> bytes(const string& path) {
 std::ifstream in(path,std::ios::binary|std::ios::ate);if(!in)throw std::runtime_error(path);
 vector<unsigned char> b((size_t)in.tellg());in.seekg(0);in.read((char*)b.data(),b.size());return b;
}
struct Camera {
 V eye={0,1.6f,2};float yaw=0,pitch=0,roll=0,tanFov=.56f;
 V forward()const{return front(yaw,pitch);}
 V right()const{return cross(forward(),up).unit();}
 V project(V p,float w,float h)const{
  V rel=p-eye,f=forward(),r=right(),u=cross(r,f);
  float q=dot(f,rel),s=h*.5f/tanFov/max(.05f,q);
  return {w*.5f+s*dot(r,rel),h*.5f-s*dot(u,rel),q};
 }
 void lookAt(V p){V v=p-eye;yaw=atan2f(v.x,-v.z);pitch=atan2f(v.y,v.xz());}
};
struct Services{
 std::function<void(string)> sound=[](string){};
 std::function<void(string,int)> say=[](string,int){};
 std::function<void(float)> buzz=[](float){};
 std::function<void(string,float)> loop=[](string,float){};
 std::function<void(string)> save=[](string){};
};
enum Age{Born,Crawl,Steps,Garden,School,College,Shift,City,Voyage,Wall,Beyond};
enum Material{Wood,Plaster,Brick,Boards,Grass,Tarmac,Stone,Snow,Ice,Water,Tin,Cloth,Carpet,Paper,Bark,Rust,Paint,Glass,Glow,Skin,Hair};
constexpr int ivory=0xf5ebd6,cedar=0xd6a065,iron=0x455565,coal=0x252c31,cream=0xffefc6,red=0xdd4427,navy=0x2d5a69;
struct Vertex{V p,n,c; float u,v,k;};
struct Basis{
 V origin{},X{1,0,0},Y=up,Z{0,0,1};float scale=1;
 V dir(V p)const{return X*p.x+Y*p.y+Z*p.z;}
 V at(V p)const{return origin+dir(p)*scale;}
};
struct Mesh{
 vector<Vertex> data;
 Basis b;float light=1;
 void reset(){data.clear();b={};light=1;}
 void place(V p={},float a=0,float scale=1){b={p,V{1,0,0}.turn(a),up,V{0,0,1}.turn(a),scale};}
 void aim(V pos,V facing,float scale=1){
  V Z=facing.unit(),X=cross(up,Z).unit();b={pos,X,cross(Z,X),Z,scale};
 }
 void point(V p,V n,V col,float u,float v,int k){
  data.push_back({b.at(p),b.dir(n),col*light,u,v,float(k)});
 }
 void face(V x,V y,V z,V w,V n,int c,int k=Paint,float s=1){
  float u=(y-x).len()/s,v=(w-x).len()/s;V col=rgb(c);
  point(x,n,col,0,v,k);point(y,n,col,u,v,k);point(z,n,col,u,0,k);
  point(z,n,col,u,0,k);point(w,n,col,0,0,k);point(x,n,col,0,v,k);
 }
 void box(V p,V d,int c,int k=Paint,float s=1){
  V l=p-d*.5f,X{d.x,0,0},Y{0,d.y,0},Z{0,0,d.z},m=l+Z;
  face(l,l+X,l+X+Y,l+Y,{0,0,-1},c,k,s);face(m,m+X,m+X+Y,m+Y,{0,0,1},c,k,s);
  face(m,l,l+Y,m+Y,{-1,0,0},c,k,s);face(l+X,m+X,m+X+Y,l+X+Y,{1,0,0},c,k,s);
  face(l+Y,l+Y+X,m+X+Y,m+Y,up,c,k,s);face(l,l+X,m+X,m,{0,-1,0},c,k,s);
 }
 void floor(float x,float z,float w,float h,float y,int c,int k=Paint,float s=1) {
  face({x-w/2,y,z+h/2},{x+w/2,y,z+h/2},{x+w/2,y,z-h/2},{x-w/2,y,z-h/2},up,c,k,s);
 }
 void rod(V p,V q,float r,float R,int c,int k=Paint,int N=9,bool caps=true){
  V ax=(q-p).unit(),u=cross(ax,abs(ax.y)>.95f?V{0,0,1}:up).unit(),v=cross(ax,u);
  V col=rgb(c);float h=(q-p).len();if(h<.00001f)return;
  for(int j=0;j<N;j++){
   float b0=tau*j/N,d=tau*(j+1)/N;
   V m=u*cosf(b0)+v*sinf(b0),n=u*cosf(d)+v*sinf(d),x=p+m*r,y=p+n*r,z=q+n*R,w=q+m*R;
   V A=(m+ax*((r-R)/h)).unit(),B=(n+ax*((r-R)/h)).unit();
   float u0=float(j)/N,u1=float(j+1)/N;
   point(x,A,col,u0,1,k);point(y,B,col,u1,1,k);point(z,B,col,u1,0,k);
   point(z,B,col,u1,0,k);point(w,A,col,u0,0,k);point(x,A,col,u0,1,k);
   if(caps){
    point(p,ax*-1,col,.5,.5,k);point(x,ax*-1,col,.1,.3,k);point(y,ax*-1,col,.3,.2,k);
    point(q,ax,col,.5,.5,k);point(w,ax,col,.1,.3,k);point(z,ax,col,.3,.2,k);
   }
  }
 }
 void pole(V p,float h,float r,int c,int k=Paint,int N=9){rod(p,p+up*h,r,r,c,k,N);}
 void oval(V p,V size,int c,int k=Paint,int N=10,int M=6){
  auto vert=[&](int i,int j){
   float u=float(i)/N,v=float(j)/M;V n=front(tau*u,pi*(.5f-v));
   point(p+n*size,V{n.x/size.x,n.y/size.y,n.z/size.z}.unit(),rgb(c),u,v,k);
  };
  for(int i=0;i<N;i++)for(int j=0;j<M;j++){
   vert(i,j);vert(i+1,j);vert(i+1,j+1);vert(i+1,j+1);vert(i,j+1);vert(i,j);
  }
 }
 void ring(V p,float radius,float r,int c,int n=24){
  for(int i=0;i<n;++i)rod(p+front(tau*i/n)*radius,p+front(tau*(i+1)/n)*radius,r,r,c,Paint,6,false);
 }
};
struct Block{float x,z,w,h;};
struct Terrain{
 Mesh m;vector<Block> blocks;
 float xmin=-10,xmax=10,zmin=-10,zmax=10;
 void stop(float x,float z,float w,float h){blocks.push_back({x,z,w*.5f,h*.5f});}
 void bounds(float w,float h){xmin=-w;xmax=w;zmin=-h;zmax=h;}
 V collide(V v,float r)const{
  v.x=clamp(v.x,xmin+r,xmax-r);v.z=clamp(v.z,zmin+r,zmax-r);
  for(auto b:blocks){
   float dx=v.x-b.x,dz=v.z-b.z,ox=b.w+r-abs(dx),oz=b.h+r-abs(dz);
   if(ox>0&&oz>0){if(ox<oz)v.x+=copysignf(ox,dx);else v.z+=copysignf(oz,dz);}
  }return v;
 }
};
} // namespace kr
