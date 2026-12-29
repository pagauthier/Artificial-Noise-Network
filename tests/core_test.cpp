#include "../src/ANNCore.hpp"
#include <cassert>
#include <iostream>
#include <chrono>
#include <limits>
#include <cstdlib>
static bool prohibitAllocation=false;
void* operator new(std::size_t n){if(prohibitAllocation)std::abort();void* p=std::malloc(n);if(!p)throw std::bad_alloc();return p;}
void operator delete(void* p)noexcept{std::free(p);}
int main(){
 using namespace ann;
 assert(seedGenome(42)==seedGenome(42));assert(seedGenome(42)!=seedGenome(43));
 Core interpolation{FEATURE};
 auto before=interpolation.current;interpolation.target=seedGenome(77);
 interpolation.slewWeights(.02f);assert(interpolation.current==before);
 interpolation.process(0);assert(interpolation.current!=before);assert(interpolation.current!=interpolation.target);
 Genome g=seedGenome(42),old=g;Random r;mutate(g,r,1,1,2);
 for(int i=0;i<128;i++)assert(g[i]==old[i]);
 assert(g!=old);
 for(int k=0;k<4;k++){
  Core core{Kind(k)};
  for(float sr:{44100.f,48000.f,96000.f,192000.f})for(int act=0;act<7;act++){
   Controls p;p.activation=act;p.drive=1;p.coupling=1;p.a=1;p.b=1;p.c=1;p.d=1;p.bias=.9f;
   core.configure(sr,p);core.target=seedGenome(33);double energy=0,difference=0;
   prohibitAllocation=true;
   for(int i=0;i<16000;i++){
    if(i%32==0)core.slewWeights(.02f);
    float in=4*std::sin(2*PI*117*i/sr)+(i%1111==0?3.f:0.f);
    if(i==123)in=std::numeric_limits<float>::infinity();
    if(i==124)in=std::numeric_limits<float>::quiet_NaN();
    core.process(in,i==0?1.f:0.f);
    float sum=0;
    for(float v:core.outputs){assert(std::isfinite(v));assert(std::abs(v)<=10.001f);sum+=v;energy+=v*v;}
    assert(std::abs(core.mono-sum/8)<.0001f);difference+=std::abs(core.outputs[0]-core.outputs[7]);
   }
   prohibitAllocation=false;assert(energy>1);assert(difference>1);
  }
  // Exact dry route at unity, below the output protection knee.
  Core dry{Kind(k)};Controls p;p.mix=0;dry.configure(48000,p);dry.process(3);
  for(float v:dry.outputs)assert(std::abs(v-3)<1e-5);
  // Feedforward initial state remains silent with no signal.
  Core silence{Kind(k)};silence.process(0);for(float v:silence.outputs)assert(std::abs(v)<1e-7);
  Core bench{Kind(k)};p=Controls{};bench.configure(48000,p);
  auto start=std::chrono::steady_clock::now();volatile float sink=0;
  for(int i=0;i<240000;i++){if(i%32==0){bench.configure(48000,p);bench.slewWeights(.02f);}bench.process(.5f);sink+=bench.mono;}
  double secs=std::chrono::duration<double>(std::chrono::steady_clock::now()-start).count();
  std::cout<<"module "<<k<<": 5 audio seconds / "<<secs<<" wall seconds (single core synthetic benchmark)\n";
 }
 std::cout<<"PASS: finite bounded output, mean sum, dry unity, silence, determinism, targeted mutation, no process allocation; 112 stress configurations.\n";
}
