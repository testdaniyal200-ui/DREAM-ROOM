#pragma once
#include <array>
#include <vector>
#include <cmath>
#include <algorithm>
#include <cstddef>
namespace dream {
constexpr float pi=3.14159265358979323846f;
enum Param { Dream, Size, Decay, Pre, Damp, Chorus, Drift, Width, Mix, Tone, Low, High, Output, Depth, Bypass, Count };
struct Spec {const char* id; const char* name; float lo,hi,step,def; const char* unit;};
inline constexpr std::array<Spec,Count> specs{{
 {"dream","Dream",0,100,.1f,65,"%"},{"size","Room Size",0,100,.1f,72,"%"},{"decay","Decay",.2f,20,.01f,4.2f,"s"},{"pre","Pre-Delay",0,250,.1f,24,"ms"},{"damp","Damp",0,100,.1f,58,"%"},{"chorus","Chorus",0,100,.1f,46,"%"},{"drift","Drift",0,100,.1f,32,"%"},{"width","Width",0,150,.1f,120,"%"},{"mix","Mix",0,100,.1f,70,"%"},{"tone","Tone",-9,9,.1f,0,"dB"},{"low","Low Cut",20,1200,1,120,"Hz"},{"high","High Cut",1500,20000,1,14500,"Hz"},{"output","Output",-24,12,.1f,0,"dB"},{"depth","Depth",0,100,.1f,35,"%"},{"bypass","Bypass",0,1,1,0,""}}};
using Values=std::array<float,Count>;
inline Values defaults(){Values v{}; for(size_t i=0;i<v.size();++i)v[i]=specs[i].def;return v;}
struct Delay { std::vector<float> z; size_t w=0; void prepare(size_t n){z.assign(n,0);w=0;} void clear(){std::fill(z.begin(),z.end(),0);w=0;} float read(float d) const {d=std::clamp(d,1.f,float(z.size()-2));float p=float(w)-d;if(p<0)p+=float(z.size());size_t i=size_t(p);float f=p-float(i);return z[i]+f*(z[(i+1)%z.size()]-z[i]);} void push(float x){z[w]=x;if(++w==z.size())w=0;} };
struct Filter {float s=0; float lp(float x,float a){s+=(x-s)*a;return s;} };
class Engine {
 double sr=48000; float smooth=0.001f; Values p=defaults(),target=defaults(); std::array<Delay,8> lines; std::array<Delay,2> pre,mod; std::array<Filter,8> damp; std::array<Filter,2> hp,lp,tilt; std::array<float,8> phase{}; float lfo=0,slow=0; float bypass=0; unsigned tick=0; float lowA=0,highA=0,tiltA=0,dampA=0,toneGain=1,outGain=1; std::array<float,8> fb{};
 static constexpr std::array<float,8> times{{.0297f,.0371f,.0411f,.0437f,.0533f,.0593f,.0677f,.0719f}};
 static float clean(float x){return std::isfinite(x)?std::clamp(x,-32.f,32.f):0.f;}
 float coef(float hz) const {return 1.f-std::exp(-2*pi*std::min(hz,float(sr)*.45f)/float(sr));}
 void coeff(){lowA=coef(p[Low]);highA=coef(p[High]);tiltA=coef(950);dampA=coef(16000.f*std::pow(.075f,p[Damp]*.01f));toneGain=std::pow(10.f,p[Tone]/40.f);outGain=std::pow(10.f,p[Output]/20.f);float scale=.55f+1.65f*p[Size]*.01f;float decay=std::min(25.f,p[Decay]*(.65f+.7f*p[Dream]*.01f));for(size_t i=0;i<8;i++)fb[i]=std::min(.998f,std::pow(10.f,-3.f*times[i]*scale/decay));}
 public:
 void prepare(double rate){sr=std::clamp(rate,8000.,384000.);smooth=1-std::exp(-1.f/(.025f*float(sr)));for(auto& d:lines)d.prepare(size_t(sr*.25)+8);for(auto& d:pre)d.prepare(size_t(sr*.26)+8);for(auto& d:mod)d.prepare(size_t(sr*.08)+8);reset();}
 void reset(){for(auto& d:lines)d.clear();for(auto& d:pre)d.clear();for(auto& d:mod)d.clear();damp={};hp={};lp={};tilt={};for(size_t i=0;i<8;i++)phase[i]=float(i)*.78f;lfo=slow=0;p=target;bypass=p[Bypass];tick=0;coeff();}
 void set(const Values& v){for(size_t i=0;i<v.size();i++)target[i]=std::isfinite(v[i])?std::clamp(v[i],specs[i].lo,specs[i].hi):specs[i].def;}
 void snap(){p=target;bypass=p[Bypass];coeff();}
 float modulation() const{return std::sin(lfo)*p[Depth]*.01f;}
 void process(float& left,float& right){
  const float inL=clean(left),inR=clean(right);for(size_t i=0;i<p.size();i++)p[i]+=(target[i]-p[i])*smooth;
  if((tick++&31u)==0)coeff();float dream=p[Dream]*.01f, depth=p[Depth]*.01f, scale=.55f+1.65f*p[Size]*.01f;
  lfo+=2*pi*(.18f+.13f*dream)/float(sr);if(lfo>2*pi)lfo-=2*pi;slow+=2*pi*.083f/float(sr);if(slow>2*pi)slow-=2*pi;
  float wetIn[2]{}, dry[2]{inL,inR};
  for(int c=0;c<2;c++){float x=dry[c];pre[c].push(x);float pd=p[Pre]*.001f*float(sr);float delayed=pre[c].read(std::max(1.f,pd+1.f));x=pd<1?x+(delayed-x)*pd:delayed;mod[c].push(x);float ch=p[Chorus]*.01f*depth*(.35f+.65f*dream);float dr=p[Drift]*.01f*depth*(.5f+.5f*dream);float osc=std::sin(lfo+c*1.57f), drift=std::sin(slow+c*.8f);float a=mod[c].read(float(sr)*(.014f+.005f*ch*osc+.004f*dr*drift));float b=mod[c].read(float(sr)*(.023f+.006f*ch*std::sin(lfo*1.f+c*2.1f+2.f)-.003f*dr*drift));wetIn[c]=x*(1-.5f*ch-.3f*dr)+(a+b)*(.25f*ch+.15f*dr);}
  std::array<float,8> y{},h{};float sumL=0,sumR=0;
  for(size_t i=0;i<8;i++){phase[i]+=2*pi*(.11f+.037f*float(i))/float(sr);if(phase[i]>2*pi)phase[i]-=2*pi;float movement=(.00012f+.0013f*p[Drift]*.01f)*depth*dream*std::sin(phase[i]);y[i]=lines[i].read(float(sr)*(times[i]*scale+movement));h[i]=damp[i].lp(y[i],dampA);sumL+=y[i]*((i&1)?-1.f:1.f);sumR+=y[i]*((i&2)?-1.f:1.f);}
  // Orthogonal normalized Hadamard feedback matrix; bounded loop gains.
  for(size_t stride=1;stride<8;stride*=2)for(size_t base=0;base<8;base+=stride*2)for(size_t j=0;j<stride;j++){float a=h[base+j],b=h[base+j+stride];h[base+j]=a+b;h[base+j+stride]=a-b;}
  for(size_t i=0;i<8;i++){float inject=((i&1)?-wetIn[0]:wetIn[0])+((i&2)?-wetIn[1]:wetIn[1]);lines[i].push(clean(inject*.19f+h[i]*.35355339f*fb[i]));}
  float w[2]{sumL*.25f+wetIn[0]*.15f,sumR*.25f+wetIn[1]*.15f};float mid=(w[0]+w[1])*.5f,side=(w[0]-w[1])*.5f*p[Width]*.01f;w[0]=mid+side;w[1]=mid-side;
  bypass+=(target[Bypass]-bypass)*smooth;float mix=p[Mix]*.01f;
  for(int c=0;c<2;c++){float x=w[c];x-=hp[c].lp(x,lowA);x=lp[c].lp(x,highA);float lo=tilt[c].lp(x,tiltA);x=lo/toneGain+(x-lo)*toneGain;float out=(dry[c]*(1-mix)+x*mix)*outGain;out=out+(dry[c]-out)*bypass;if(c==0)left=clean(out);else right=clean(out);}
 }
};
}
