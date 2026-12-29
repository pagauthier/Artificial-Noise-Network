#pragma once
// Framework-independent DSP. No allocation or locks in process().
#include <array>
#include <vector>
#include <cmath>
#include <algorithm>
#include <cstdint>
namespace ann {
constexpr int N=8, WEIGHTS=192, GENES=328;
constexpr float PI=3.14159265358979323846f;
inline float clip(float x,float a,float b){return std::max(a,std::min(b,x));}
inline float safe(float x){return std::isfinite(x)?clip(x,-64.f,64.f):0.f;}
inline float soft(float x){ x=safe(x); return x/(1.f+std::abs(x)); }
struct Random {
 uint32_t state=0x12345678;
 uint32_t next(){uint32_t x=state?state:1; x^=x<<13;x^=x>>17;x^=x<<5;return state=x;}
 float bipolar(){return float(next()>>8)*(2.f/16777215.f)-1.f;}
};
using Genome=std::array<float,GENES>;
inline Genome seedGenome(uint32_t seed){
 Random r;r.state=seed?seed:1; Genome g{};
 for(int l=0;l<3;l++)for(int j=0;j<8;j++)for(int i=0;i<8;i++)
  g[l*64+j*8+i]=.38f*r.bipolar()+(i==j?.65f:0.f);
 // Reservoir extension: feedback matrix, delay offsets, damping offsets.
 for(int i=216;i<280;i++){
  int bits=((i-216)/8)&(i%8);
  g[i]=(bits==1||bits==2||bits==4||bits==7)?-.35355339f:.35355339f;
 }
 for(int i=280;i<304;i++)g[i]=r.bipolar();
 // Zero biases by default: a feed-forward module stays silent at zero input.
 return g;
}
inline bool selected(int k,int target){
 if(target==7)return k>=192&&k<216;
 int layer=k<192?k/64:k<216?(k-192)/8:k<280?4:k<304?5:6;
 return target==3||target==layer;
}
inline void mutate(Genome& g,Random& r,float amount,float density,int target,int count=216){
 for(int k=0;k<count;k++){
  if(selected(k,target) && density>0 && (r.bipolar()+1.f)*.5f<=density)
   g[k]=clip(g[k]+r.bipolar()*amount*(k>=192&&k<216?.25f:1.f),-2.f,2.f);
 }
}
struct Lowpass {
 float a=0,y=0;
 void tune(float hz,float sr){a=1.f-std::exp(-2.f*PI*clip(hz,1.f,.45f*sr)/sr);}
 float process(float x){ y+=a*(x-y);return y; }
};
struct Bandpass {
 float b0=0,b2=0,a1=0,a2=0,z1=0,z2=0;
 void tune(float hz,float q,float sr){
  float w=2*PI*clip(hz,10.f,sr*.42f)/sr,al=std::sin(w)/(2*std::max(.2f,q)),d=1+al;
  b0=al/d;b2=-b0;a1=-2*std::cos(w)/d;a2=(1-al)/d;
 }
 float process(float x){float y=b0*x+z1;z1=-a1*y+z2;z2=b2*x-a2*y;return safe(y);}
};
struct DC {
 float x1=0,y1=0,r=.999f;
 void tune(float sr){r=std::exp(-2.f*PI*8.f/sr);}
 float process(float x){float y=x-x1+r*y1;x1=x;y1=std::abs(y)<1e-20f?0.f:safe(y);return y1;}
};
struct Delay {
 std::vector<float> data;size_t pos=0;
 explicit Delay(size_t n=0):data(n,0){}
 void write(float x){data[pos]=safe(x);}
 float read(float samples) const {
  samples=clip(samples,0.f,float(data.size()-2));
  double p=double(pos)-samples;if(p<0)p+=data.size();if(p>=data.size())p=0;
  size_t i=size_t(p),j=(i+1)%data.size();float f=p-i;
  return data[i]+f*(data[j]-data[i]);
 }
 void advance(){if(++pos==data.size())pos=0;}
 void clear(){std::fill(data.begin(),data.end(),0);pos=0;}
};
struct Allpass {
 float z=0,a=.4f;
 float process(float x){float y=-a*x+z;z=x+a*y;return safe(y);}
};
enum Kind{SPECTRAL,TEMPORAL,FEATURE,RECURRENT};
struct Controls {
 float drive=.3f,coupling=.6f,bias=0,mix=1;
 float a=.5f,b=.5f,c=0,d=.25f,mutation=.15f,output=.5f;
 int activation=0;
};
class Core {
public:
 Kind kind; Genome base{},current{},target{},weightStep{};Random rng;
 Controls p;float sr=48000;int weightRemaining=0;
 std::array<float,32> activity{};
 std::array<float,8> features{},wet{},outputs{},previous{};
 std::array<float,8> tapFractions{};
 float mono=0,feedback=0,envFast=0,envSlow=0,env=0,last=0;
 float envAttack=.01f,envRelease=.001f,transFast=.01f,transSlow=.001f;
 float diff=0,delayNow=1,timeTarget=1,warp=1,shift=1,spread=0,dampHz=4000;
 Bandpass bands[8],recon[8];Lowpass low,high,diffLP,fbLP[8];DC dc[8];Allpass ap[8];
 Delay memory;std::array<Delay,8> recDelay;
 explicit Core(Kind k):kind(k),memory(k==TEMPORAL?262144:k==FEATURE?32768:4){
  if(k==RECURRENT)for(auto& d:recDelay)d=Delay(65536);
  for(int i=0;i<8;i++)ap[i].a=.1f+.095f*i;
  reset(42);configure(48000,Controls{});
 }
 void reset(uint32_t seed){base=current=target=seedGenome(seed);weightStep.fill(0);weightRemaining=0;rng.state=seed?seed:1;}
 void clearState(){
  features.fill(0);wet.fill(0);outputs.fill(0);activity.fill(0);previous.fill(0);
  mono=feedback=envFast=envSlow=env=last=diff=0;
  low.y=high.y=diffLP.y=0;
  for(int i=0;i<8;i++){bands[i].z1=bands[i].z2=recon[i].z1=recon[i].z2=0;fbLP[i].y=0;dc[i].x1=dc[i].y1=0;ap[i].z=0;if(!recDelay[i].data.empty())recDelay[i].clear();}
  memory.clear();
 }
 void configure(float rate,const Controls& ctrl){
  sr=clip(rate,8000,192000);p=ctrl;
  float response=.001f*std::pow(100.f,p.a);
  envAttack=1-std::exp(-1/(sr*response));envRelease=1-std::exp(-1/(sr*response*8));
  transFast=1-std::exp(-1/(sr*.001f));transSlow=1-std::exp(-1/(sr*(.01f+.19f*p.b)));
  low.tune(250,sr);high.tune(2500,sr);diffLP.tune(7000,sr);
  shift=std::pow(2.f,(p.a-.5f)*4);float q=.55f+3.5f*(1-p.b);
  for(int i=0;i<8;i++){
   float hz=62.5f*float(1<<i)*shift;
   bands[i].tune(hz,q,sr);recon[i].tune(hz,q,sr);dc[i].tune(sr);
  }
  if(kind==TEMPORAL){timeTarget=sr*.00002f*std::pow(50000.f,p.a);warp=std::pow(4.f,(p.b-.5f)*2);dampHz=18000.f*std::pow(.02f,p.d);}
  if(kind==FEATURE)timeTarget=sr*.00002f*std::pow(5000.f,p.c);
  if(kind==RECURRENT){timeTarget=sr*.00002f*std::pow(12500.f,p.b);dampHz=18000.f*std::pow(.02f,p.c);}
  if(kind==TEMPORAL)for(int i=0;i<8;i++)tapFractions[i]=i==0?0.f:std::pow(i/7.f,warp);
  for(auto& f:fbLP)f.tune(dampHz,sr);
  spread=(kind==SPECTRAL||kind==FEATURE||kind==RECURRENT)?p.d:0;
 }
 void slewWeights(float seconds,int samples=32){
  float a=1-std::exp(-float(samples)/(sr*std::max(.002f,seconds)));
  for(int i=0;i<216;i++)weightStep[i]=a*(target[i]-current[i])/float(samples);
  weightRemaining=samples;
 }
 static float curve(float x,int mode){
  x=safe(x);
  switch(mode){
   case 1:return std::sin(x);
   case 2:{float t=x+1.f;t-=4.f*std::floor(t*.25f);return 1.f-std::abs(t-2.f);}
   case 3:return 2.f/(1.f+std::exp(-x))-1.f;
   case 4:return soft(x);
   case 5:return std::max(0.f,x);
   case 6:return clip(x,-1.f,1.f);
   default:x=clip(x,-3,3);return x*(27+x*x)/(27+9*x*x);
  }
 }
 float activation(float x)const{return curve(x,p.activation);}
 void process(float volts,float excite=0){
  if(weightRemaining>0){for(int i=0;i<216;i++)current[i]+=weightStep[i];--weightRemaining;}
  float x=safe(volts)*.2f;
  delayNow+=.002f*(timeTarget-delayNow);
  if(kind==SPECTRAL){for(int i=0;i<8;i++)features[i]=bands[i].process(x)*1.6f;}
  if(kind==FEATURE){
   float ax=std::abs(x);env+=(ax>env?envAttack:envRelease)*(ax-env);
   envFast+=transFast*(ax-envFast);envSlow+=transSlow*(ax-envSlow);
   diff=diffLP.process(x-last);last=x;
   float lo=low.process(x),hi=x-high.process(x);
   memory.write(x);
   features={{x,env*1.5f,(envFast-envSlow)*4.f,diff*3.f,lo,(x-lo-hi)*1.5f,hi*2.f,memory.read(delayNow)}};
   memory.advance();
  }
  if(kind==TEMPORAL){
   memory.write(x+soft(feedback)*p.c*1.7f);
   for(int i=0;i<8;i++)features[i]=memory.read(delayNow*tapFractions[i]);
   memory.advance();
  }
  if(kind==RECURRENT){
   float v[8];
   for(int i=0;i<8;i++)v[i]=soft(fbLP[i].process(recDelay[i].read(std::max(1.f,delayNow*(1.f+p.d*(i-3.5f)/4.f)))));
   // Orthogonal signed Walsh-Hadamard return matrix (unit row norm).
   for(int j=0;j<8;j++){
    float r=0;
    for(int i=0;i<8;i++){unsigned bits=unsigned(i&j);int parity=0;while(bits){parity^=1;bits&=bits-1;}r+=(parity?-1.f:1.f)*v[i];}
    features[j]=(x+excite)*(.7f+.07f*j)+r*.35355339f*p.a*2.5f;
   }
  }
  float in[8];for(int i=0;i<8;i++){in[i]=safe(features[i]);activity[i]=in[i];}
  float gain=.5f+5.5f*p.drive*p.drive;
  for(int l=0;l<3;l++){
   float out[8];
   for(int j=0;j<8;j++){
    float v=current[192+l*8+j]+p.bias*(l==2?.25f:.6f);
    for(int i=0;i<8;i++)v+=current[l*64+j*8+i]*in[i]*(i==j?1.f:p.coupling);
    out[j]=l<2?activation(v*gain):safe(v);
    activity[(l+1)*8+j]=out[j];
   }
   for(int i=0;i<8;i++)in[i]=out[i];
  }
  float fb=0;mono=0;
  for(int i=0;i<8;i++){
   wet[i]=soft(in[i]*1.4f)*1.8f;fb+=wet[i]*.125f;
   if(kind==RECURRENT){recDelay[i].write(wet[i]);recDelay[i].advance();}
   float w=wet[i];
   if(kind==SPECTRAL)w+=(recon[i].process(w)*2.f-w)*p.c;
   if(kind==FEATURE||kind==SPECTRAL)w+=(ap[i].process(w)-w)*spread;
   float clean=dc[i].process(w);
   float z=(x*(1-p.mix)+clean*p.mix)*(p.output*2.f);
   // Transparent below 8 V, asymptotic to 10 V above the knee.
   float v=z*5.f,a=std::abs(v);
   outputs[i]=a>8?std::copysign(8+2*(1-std::exp(-(a-8)*.5f)),v):v;
   outputs[i]=safe(outputs[i]);mono+=outputs[i]*.125f;
  }
  feedback=fbLP[0].process(fb);
 }
};
} // namespace ann
