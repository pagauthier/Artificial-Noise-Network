// Compile with the Rack SDK; exercises the real Module API and expander buffers.
#include "../src/Modules.cpp"
#include "../src/plugin.cpp"
#include <cassert>
#include <iostream>
void flip(rack::engine::Module::Expander& e){if(e.messageFlipRequested){std::swap(e.producerMessage,e.consumerMessage);e.messageFlipRequested=false;}}
void frame(ANNModule& a,Genome& g,int i,bool reverse=false){
 Module::ProcessArgs args;args.sampleRate=48000;args.sampleTime=1.f/48000;args.frame=i;
 a.inputs[ANNModule::AUDIO].setVoltage(3.f*std::sin(ann::PI*2*177*i/48000));
 if(reverse){g.process(args);a.process(args);}else{a.process(args);g.process(args);}
 flip(a.rightExpander);flip(g.leftExpander);
}
int main(){
 {
  Reservoir a;Module::ProcessArgs pa{};pa.sampleRate=48000;pa.sampleTime=1.f/48000;
  for(int i=0;i<3*7*4;i++){
   a.mode=i%3;a.activation=(i/3)%7;a.distribution=i/21;a.freeBias=i%2;
   for(int j=0;j<18;j++)a.params[j].setValue(((i+1)*(j+3)%17)/16.f);
   for(int k=0;k<1536;k++){
    pa.frame=i*1536+k;a.inputs[0].setVoltage(10*std::sin(k*.02f));
    a.inputs[Reservoir::FreezeIn].setVoltage(k>800?10:0);
    a.params[Reservoir::Mut].setValue(k==10);
    a.process(pa);assert(a.hold==(k>800));
    for(int j=0;j<11;j++)assert(std::abs(a.outputs[j].getVoltage())<=10);
   }
  }
  std::cout<<"PASS: Reservoir 84 matrix, activation and delay law combinations with freeze and mutation.\n";
 }
 for(int rev=0;rev<2;rev++){
  Reservoir a;Genome g;a.model=modelReservoir;g.model=modelGenome;a.id=7;g.id=8;
  a.rightExpander.module=&g;g.leftExpander.module=&a;
  for(int i=0;i<500;i++)frame(a,g,i,rev);
  assert(g.valid&&a.remote);
  for(int t=4;t<=7;t++){
   auto old=a.core.target;float d=a.cell[1].goal;
   g.params[Genome::TARGET].setValue(t);g.params[Genome::DENSITY].setValue(1);g.params[Genome::AMOUNT].setValue(.8f);
   for(int i=0;i<800;i++){g.params[Genome::MUTATE].setValue(i==0);frame(a,g,i,rev);}
   assert(old!=a.core.target);if(t==5)assert(d!=a.cell[1].goal);
   for(int i=0;i<328;i++)if(!ann::selected(i,t))assert(old[i]==a.core.target[i]);
  }
  auto* json=a.dataToJson();Reservoir copy;copy.dataFromJson(json);assert(copy.core.target==a.core.target);
  for(auto key:{"target","current","base"}){auto* arr=json_object_get(json,key);while(json_array_size(arr)>216)json_array_remove(arr,216);}
  copy.dataFromJson(json);for(int i=0;i<216;i++)assert(copy.core.target[i]==a.core.target[i]);json_decref(json);
 }
 for(int rate:{44100,48000,96000}){
  Reservoir a;Module::ProcessArgs pa{};pa.sampleRate=rate;pa.sampleTime=1.f/rate;
  float tail=0;
  for(int i=0;i<rate;i++){
   pa.frame=i;a.inputs[0].setVoltage(i==0?5:0);a.params[Reservoir::Clear].setValue(i==rate/2);
   a.process(pa);
   for(int k=0;k<8;k++){
    float v=a.outputs[k+3].getVoltage();assert(std::isfinite(v)&&std::abs(v)<=10);
    assert(a.outputs[11].getVoltage(k)==v);
    if(i>rate/6&&i<rate/2)tail+=std::abs(v);
    if(i>rate/2+256)assert(v==0);
   }
  }
  assert(tail>.001f);std::cout<<"Reservoir impulse tail at "<<rate<<" Hz, absolute sum "<<tail<<"\n";
 }
 for(int reverse=0;reverse<2;reverse++){
  Feature a;Genome g;a.model=modelFeature;g.model=modelGenome;a.id=7;g.id=8;
  a.rightExpander.module=&g;g.leftExpander.module=&a;
  for(int i=0;i<500;i++)frame(a,g,i,reverse);
  assert(g.valid&&a.remote);assert(g.lights[Genome::CONNECTED].getBrightness()>0);
  auto old=a.core.target;
  g.params[Genome::TARGET].setValue(2);g.params[Genome::DENSITY].setValue(1);g.params[Genome::AMOUNT].setValue(.8f);g.params[Genome::MUTATE].setValue(1);
  for(int i=500;i<800;i++)frame(a,g,i,reverse);
  assert(a.core.target!=old);for(int k=0;k<128;k++)assert(a.core.target[k]==old[k]);
  g.params[Genome::MUTATE].setValue(0);g.params[Genome::CAP_B].setValue(1);
  for(int i=800;i<1000;i++)frame(a,g,i,reverse);
  auto b=g.bankB;
  assert(b!=g.bankA);
  g.params[Genome::CAP_B].setValue(0);g.params[Genome::MORPH].setValue(0);
  for(int i=1000;i<1200;i++)frame(a,g,i,reverse);
  assert(a.core.target==g.bankA);
  g.params[Genome::MORPH].setValue(.5f);
  for(int i=1200;i<1400;i++)frame(a,g,i,reverse);
  for(int k=0;k<ann::GENES;k++)assert(std::abs(a.core.target[k]-(g.bankA[k]+g.bankB[k])*.5f)<1e-6f);
  json_t* saved=a.dataToJson();Feature restored;restored.dataFromJson(saved);json_decref(saved);assert(restored.core.target==a.core.target);
  g.offset[0]=3.f;saved=g.dataToJson();Genome restoredG;restoredG.dataFromJson(saved);json_decref(saved);assert(restoredG.valid&&restoredG.bankB==b);assert(restoredG.offset[0]==3.f);
  json_t* bad=json_pack("{s:[f]}","target",.4);restored.dataFromJson(bad);json_decref(bad);assert(restored.core.target==ann::seedGenome(42));
  a.rightExpander.module=nullptr;g.leftExpander.module=nullptr;
  for(int i=1200;i<1400;i++)frame(a,g,i,reverse);assert(!a.remote);assert(g.lights[Genome::CONNECTED].getBrightness()==0);
 }
 Feature test;
 for(int i=0;i<modes;i++){
  json_t* legacy=json_pack("{s:i}","activation",i);
  test.dataFromJson(legacy);json_decref(legacy);
  assert(test.activation.load()==i);
  auto* saved=test.dataToJson();Feature copy;copy.dataFromJson(saved);json_decref(saved);
  assert(copy.activation.load()==i);
 }
 Module::ProcessArgs args;args.sampleRate=48000;args.sampleTime=1.f/48000;
 for(float coupling:{0.f,1.f}){
  test.params[ANNModule::COUPLING].setValue(coupling);
  for(int f=0;f<512;f++){args.frame=f;test.process(args);}
  for(int i=0;i<192;i++)assert(test.weights[i].load()==test.core.current[i]*(i%8==(i/8)%8?1.f:coupling));
 }
 std::cout<<"PASS: activation recall 0-6 and 192 effective display weights at coupling 0 and 1.\n";
 Plugin p;init(&p);assert(p.models.size()==6);
 json_error_t error;json_t* manifest=json_load_file("plugin.json",0,&error);
 if(!manifest)manifest=json_load_file("ANN-Rack/plugin.json",0,&error);
 assert(manifest);p.fromJson(manifest);p.modulesFromJson(json_object_get(manifest,"modules"));json_decref(manifest);
 for(Model* m:p.models){auto* instance=m->createModule();assert(instance->outputs.size()==(m==modelGenome?0:m==modelReservoir?12:9));
  Module::ProcessArgs args;args.sampleRate=48000;args.sampleTime=1.f/48000;
  for(int i=0;i<256;i++){args.frame=i;instance->process(args);}
  delete instance;}
 std::cout<<"PASS: six real Rack models; adjacent expander handshake in both processing orders; mutation layer isolation; captures; morph; disconnect; JSON recall and malformed JSON.\n";
 // Plugin owns its Model pointers; avoid automatic teardown with process-global references.
 p.models.clear();
}
