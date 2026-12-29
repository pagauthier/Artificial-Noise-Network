#include "plugin.hpp"
#include <atomic>
#include <cstring>

namespace {
json_t* genesJSON(const ann::Genome& g){json_t* a=json_array();for(float x:g)json_array_append_new(a,json_real(x));return a;}
bool loadGenes(json_t* a,ann::Genome& g,float bound=2.f){
 if(!json_is_array(a)||(json_array_size(a)!=ann::GENES&&json_array_size(a)!=216))return false;
 ann::Genome tmp=g;for(size_t i=0;i<json_array_size(a);i++){json_t* v=json_array_get(a,i);if(!json_is_number(v))return false;double x=json_number_value(v);if(!std::isfinite(x))return false;tmp[i]=ann::clip(float(x),-bound,bound);}g=tmp;return true;
}
const char* names[4]={"SPECTRAL","TEMPORAL","FEATURE","RECURRENT"};
const char* specific[4][4]={{"Shift","Width","Recon","Spread"},{"Time","Warp","Feedback","Damp"},{"Response","Transient","Memory","Spread"},{"Recur","Memory","Damp","Spread"}};
}

static const char* const functions[]={"Tanh","Sine","Fold","Sigmoid ±","Softsign","ReLU","Hard clip"};
constexpr int modes=sizeof(functions)/sizeof(*functions);
struct ANNModule:Module {
 enum ParamIds{DRIVE,COUPLING,BIAS,MIX,A,B,C,D,MUTATION,OUTPUT,ACT,SEED,MUTATE,RESET,EXCITE,NUM_PARAMS};
 enum InputIds{AUDIO,CV_DRIVE,CV_COUPLING,CV_BIAS,CV_MUTATE,CV_A,CV_D,TRIGGER,NUM_INPUTS};
 enum OutputIds{OUT_1,OUT_2,OUT_3,OUT_4,OUT_5,OUT_6,OUT_7,OUT_8,SUM,NUM_OUTPUTS};
 ann::Core core;ann::Kind kind;ControlMessage controls[2];
 dsp::SchmittTrigger actTrig,seedTrig,mutTrig,resetTrig,exciteTrig;
 dsp::ClockDivider controlClock,displayClock;
 std::array<std::atomic<float>,32> meters;
 std::atomic<bool> displayEnabled{true};
 std::atomic<float> weights[192];
 std::atomic<int> activation{0};uint32_t seed=42;uint64_t serial=0;int64_t neighbor=-1;
 bool remote=false;float remoteSlew=.05f;
 explicit ANNModule(ann::Kind k,bool tank=false):core(k),kind(k){
  if(tank){
   rightExpander.producerMessage=&controls[0];rightExpander.consumerMessage=&controls[1];
   for(auto& m:meters)m.store(0);
   for(auto& w:weights)w.store(0);
   return;
  }
  config(NUM_PARAMS,NUM_INPUTS,NUM_OUTPUTS,0);
  configParam(DRIVE,0,1,.3f,"Drive");configParam(COUPLING,0,1,.6f,"Coupling");
  configParam(BIAS,-1,1,0,"Bias");configParam(MIX,0,1,1,"Dry / wet","%",0,100);
  for(int i=0;i<4;i++)configParam(A+i,0,1,i<2?.5f:i==3?.25f:0.f,specific[k][i]);
  configParam(MUTATION,0,1,.15f,"Mutation amount");configParam(OUTPUT,0,1,.5f,"Output gain","%",0,200);
  for(int p=ACT;p<NUM_PARAMS;p++)configButton(p,p==ACT?"Cycle activation (right-click panel for list)":p==SEED?"New seed":p==MUTATE?"Mutate weights":p==RESET?"Restore initial weights":"Excite");
  configInput(AUDIO,"Mono audio (first polyphonic channel)");
  const char* cv[]={"Drive CV","Coupling CV","Bias CV","Mutate trigger","Primary feature CV","Spread / damp CV","Excite trigger"};
  for(int i=1;i<NUM_INPUTS;i++)configInput(i,cv[i-1]);
  for(int i=0;i<8;i++){configOutput(i,"Spatial "+std::to_string(i+1));configBypass(AUDIO,i);}
  configOutput(SUM,"Mono mean of eight final outputs");configBypass(AUDIO,SUM);
  rightExpander.producerMessage=&controls[0];rightExpander.consumerMessage=&controls[1];
  controlClock.setDivision(32);displayClock.setDivision(256);for(auto& m:meters)m.store(0);
  for(auto& v:weights)v.store(0);
 }
 float cv(int param,int input,float scale=.1f){return ann::clip(params[param].getValue()+inputs[input].getVoltage()*scale,param==BIAS?-1.f:0.f,1.f);}
 void process(const ProcessArgs& args) override {
  if(actTrig.process(params[ACT].getValue()))activation=(activation+1)%modes;
  bool attached=rightExpander.module&&rightExpander.module->model==modelGenome;
  int64_t other=attached?rightExpander.module->id:-1;
  if(other!=neighbor){neighbor=other;remote=false;}
  if(seedTrig.process(params[SEED].getValue())){seed=core.rng.next();core.base=core.target=ann::seedGenome(seed);}
  if(resetTrig.process(params[RESET].getValue()))core.target=core.base;
  if(mutTrig.process(params[MUTATE].getValue()+inputs[CV_MUTATE].getVoltage()))ann::mutate(core.target,core.rng,params[MUTATION].getValue(),1,3);
  if(controlClock.process()){
   if(attached){
    auto* msg=static_cast<ControlMessage*>(rightExpander.consumerMessage);
    if(msg&&msg->destination==id&&msg->serial){core.target=msg->genes;remoteSlew=msg->slew;remote=true;}
    auto* state=static_cast<StateMessage*>(rightExpander.module->leftExpander.producerMessage);
    if(state){state->source=id;state->genes=core.target;state->serial=++serial;rightExpander.module->leftExpander.messageFlipRequested=true;}
   }else remote=false;
   ann::Controls p;
   p.drive=cv(DRIVE,CV_DRIVE);p.coupling=cv(COUPLING,CV_COUPLING);p.bias=cv(BIAS,CV_BIAS,.2f);p.mix=params[MIX].getValue();
   p.a=cv(A,CV_A);p.b=params[B].getValue();p.c=params[C].getValue();p.d=cv(D,CV_D);p.mutation=params[MUTATION].getValue();p.output=params[OUTPUT].getValue();p.activation=activation;
   core.configure(args.sampleRate,p);core.slewWeights(remote?remoteSlew:.02f);
  }
  float ex=exciteTrig.process(params[EXCITE].getValue()+inputs[TRIGGER].getVoltage())?1.f:0.f;
  core.process(inputs[AUDIO].getVoltage(),kind==ann::RECURRENT?ex:0);
  for(int i=0;i<8;i++)outputs[i].setVoltage(core.outputs[i]);
  outputs[SUM].setVoltage(core.mono);
  if(displayClock.process()&&displayEnabled.load(std::memory_order_relaxed)){
   for(int i=0;i<32;i++)meters[i].store(core.activity[i],std::memory_order_relaxed);
   // Values actually used by the three dense products, after slew and coupling.
   for(int k=0;k<192;k++)weights[k].store(core.current[k]*((k%8)==((k/8)%8)?1.f:core.p.coupling),std::memory_order_relaxed);
  }
 }
 void onReset(const ResetEvent& e) override {Module::onReset(e);seed=42;activation=0;core.reset(seed);core.clearState();remote=false;}
 json_t* dataToJson() override {
  json_t* r=json_object();json_object_set_new(r,"schema",json_integer(1));json_object_set_new(r,"seed",json_integer(seed));json_object_set_new(r,"rng",json_integer(core.rng.state));json_object_set_new(r,"activation",json_integer(activation));
  json_object_set_new(r,"base",genesJSON(core.base));json_object_set_new(r,"target",genesJSON(core.target));json_object_set_new(r,"current",genesJSON(core.current));return r;
 }
 void dataFromJson(json_t* r) override {
  json_t* n=json_object_get(r,"seed");if(json_is_integer(n))seed=uint32_t(json_integer_value(n));
  n=json_object_get(r,"activation");if(json_is_integer(n))activation=std::max(0,std::min(modes-1,int(json_integer_value(n))));
  core.reset(seed);n=json_object_get(r,"rng");if(json_is_integer(n))core.rng.state=uint32_t(json_integer_value(n));loadGenes(json_object_get(r,"base"),core.base);loadGenes(json_object_get(r,"target"),core.target);core.current=core.target;loadGenes(json_object_get(r,"current"),core.current);
 }
};
struct Spectral:ANNModule{Spectral():ANNModule(ann::SPECTRAL){}};
struct Temporal:ANNModule{Temporal():ANNModule(ann::TEMPORAL){}};
struct Feature:ANNModule{Feature():ANNModule(ann::FEATURE){}};
struct Recurrent:ANNModule{Recurrent():ANNModule(ann::RECURRENT){}};

struct Genome:Module {
 enum ParamIds{MORPH,AMOUNT,SLEW,DENSITY,TARGET,CAP_A,CAP_B,MUTATE,SEED,RESTORE,NUM_PARAMS};
 enum InputIds{MORPH_CV,AMOUNT_CV,MUTATE_TRIG,NUM_INPUTS};
 enum LightIds{CONNECTED,NUM_LIGHTS};
 StateMessage states[2];ann::Genome bankA{},bankB{},offset{},genes{};ann::Random rng;
 dsp::SchmittTrigger aTrig,bTrig,mutTrig,seedTrig,restoreTrig;
 dsp::ClockDivider clock;
 std::atomic<int64_t> link{-1};bool valid=false;int64_t mother=-1;uint64_t serial=0;
 Genome(){
  config(NUM_PARAMS,NUM_INPUTS,0,NUM_LIGHTS);
  configParam(MORPH,0,1,0,"Morph A to B");configParam(AMOUNT,0,1,.15f,"Mutation amount");
  configParam(SLEW,0,1,.35f,"Transition time (2 ms to 5 s)");configParam(DENSITY,0,1,.25f,"Fraction of genes mutated");
  configSwitch(TARGET,0,7,3,"Mutation target",{"Hidden 1","Hidden 2","Output","All","Feedback (Reservoir)","Delays (Reservoir)","Damping (Reservoir)","Biases"});
  for(int i=CAP_A;i<NUM_PARAMS;i++)configButton(i,i==CAP_A?"Capture current target into A":i==CAP_B?"Capture current target into B":i==MUTATE?"Mutate":i==SEED?"New seed in selected layers":"Restore captured A");
  configInput(MORPH_CV,"Morph CV");configInput(AMOUNT_CV,"Mutation amount CV");configInput(MUTATE_TRIG,"Mutate trigger");
  configLight(CONNECTED,"Compatible ANN module immediately to the left");
  leftExpander.producerMessage=&states[0];leftExpander.consumerMessage=&states[1];clock.setDivision(32);
 }
 void process(const ProcessArgs&) override {
  bool attached=leftExpander.module&&isANN(leftExpander.module->model);
  int64_t idLeft=attached?leftExpander.module->id:-1;
  mother=idLeft;
  auto* state=static_cast<StateMessage*>(leftExpander.consumerMessage);
  bool ready=attached&&state&&state->source==mother&&state->serial;
  link.store(ready?mother:-1);
  lights[CONNECTED].setBrightness(ready?1.f:0.f);
  // Consume all edge detectors even while disconnected, so held buttons do not fire on attach.
  bool ca=aTrig.process(params[CAP_A].getValue()),cb=bTrig.process(params[CAP_B].getValue());
  bool mu=mutTrig.process(params[MUTATE].getValue()+inputs[MUTATE_TRIG].getVoltage());
  bool se=seedTrig.process(params[SEED].getValue()),re=restoreTrig.process(params[RESTORE].getValue());
  if(!ready)return;
  bool tank=leftExpander.module->model==modelReservoir;
  int count=tank?ann::GENES:216;
  if(!valid){bankA=bankB=state->genes;offset.fill(0);valid=true;}
  if(ca){bankA=state->genes;offset.fill(0);params[MORPH].setValue(0);}
  if(cb){bankB=state->genes;offset.fill(0);params[MORPH].setValue(1);}
  float morph=ann::clip(params[MORPH].getValue()+inputs[MORPH_CV].getVoltage()*.1f,0,1);
  float amount=ann::clip(params[AMOUNT].getValue()+inputs[AMOUNT_CV].getVoltage()*.1f,0,1);
  int layer=int(params[TARGET].getValue());
  if(mu)ann::mutate(offset,rng,amount,params[DENSITY].getValue(),layer,count);
  if(se){
   auto fresh=ann::seedGenome(rng.next());
   for(int k=192;k<count;k++)if(k>=304||(k>=216&&k<280))fresh[k]=rng.bipolar()*(k<216?.2f:k<280?.55f:1.f);
   for(int k=0;k<count;k++)if(ann::selected(k,layer))offset[k]=fresh[k]-(bankA[k]*(1-morph)+bankB[k]*morph);
  }
  if(re){offset.fill(0);params[MORPH].setValue(0);morph=0;}
  if(clock.process()){
   for(int k=0;k<ann::GENES;k++)genes[k]=ann::clip(bankA[k]*(1-morph)+bankB[k]*morph+offset[k],-2,2);
   auto* out=static_cast<ControlMessage*>(leftExpander.module->rightExpander.producerMessage);
   if(out){out->destination=mother;out->genes=genes;out->slew=.002f*std::pow(2500.f,params[SLEW].getValue());out->serial=++serial;leftExpander.module->rightExpander.messageFlipRequested=true;}
  }
 }
 void onReset(const ResetEvent& e) override {Module::onReset(e);valid=false;offset.fill(0);}
 json_t* dataToJson() override {json_t* r=json_object();json_object_set_new(r,"valid",json_boolean(valid));json_object_set_new(r,"A",genesJSON(bankA));json_object_set_new(r,"B",genesJSON(bankB));json_object_set_new(r,"offset",genesJSON(offset));json_object_set_new(r,"rng",json_integer(rng.state));return r;}
 void dataFromJson(json_t* r) override {bankA=bankB=ann::seedGenome(42);bool a=loadGenes(json_object_get(r,"A"),bankA),b=loadGenes(json_object_get(r,"B"),bankB);valid=a&&b&&json_is_true(json_object_get(r,"valid"));loadGenes(json_object_get(r,"offset"),offset,4.f);json_t* n=json_object_get(r,"rng");if(json_is_integer(n))rng.state=uint32_t(json_integer_value(n));}
};

struct SmallKnob:app::SvgKnob {
 SmallKnob(){minAngle=-.83f*M_PI;maxAngle=.83f*M_PI;setSvg(Svg::load(asset::plugin(pluginInstance,"res/Knob.svg")));}
};
struct ANNButton:app::SvgSwitch {
 ANNButton(){momentary=true;addFrame(Svg::load(asset::plugin(pluginInstance,"res/Button0.svg")));addFrame(Svg::load(asset::plugin(pluginInstance,"res/Button1.svg")));}
};
struct ANNPort:app::SvgPort {ANNPort(){setSvg(Svg::load(asset::plugin(pluginInstance,"res/Port.svg")));}};
// UI-only lookup. GENOME mirrors the processor on its left, including ACT.
struct View {
 ANNModule* local=nullptr;
 Genome* expander=nullptr;
 ANNModule* active() const {
  if(local)return local;
  if(!expander)return nullptr;
  int64_t id=expander->link.load();
  if(id<0||!APP||!APP->engine)return nullptr;
  return dynamic_cast<ANNModule*>(APP->engine->getModule(id));
 }
};
struct NetworkDisplay:widget::Widget {
 View source;
 NVGcolor accent;
 void drawLayer(const DrawArgs& args,int layer) override {
  if(layer!=1)return;
  auto* m=source.active();
  bool compact=box.size.x<130;
  float w=box.size.x,dx=(w-20)/3,dy=compact?18:20;
  auto* vg=args.vg;
  auto stroke=[&](float x,float y,float u,float v,NVGcolor c,float width){
   nvgBeginPath(vg);nvgMoveTo(vg,x,y);nvgLineTo(vg,u,v);nvgStrokeColor(vg,c);nvgStrokeWidth(vg,width);nvgStroke(vg);
  };
  auto label=[&](float y,const char* s,float size){
   nvgFontFaceId(vg,APP->window->uiFont->handle);nvgFontSize(vg,size);nvgTextAlign(vg,NVG_ALIGN_CENTER|NVG_ALIGN_MIDDLE);
   nvgFillColor(vg,accent);nvgText(vg,w/2,y,s,nullptr);
  };
  if(!m&&source.expander){label(80,"NO LINK",12);label(101,"ANN ON LEFT",9);return;}
  bool show=!m||m->displayEnabled.load();
  static const auto demo=ann::seedGenome(42);
  if(show){
   // Draw stronger connections last. The UI only reads atomic snapshots.
   for(int pass=0;pass<2;pass++)for(int k=0;k<192;k++){
    int l=k/64,i=k%8,j=(k/8)%8;
    float value=m?m->weights[k].load(std::memory_order_relaxed):demo[k];
    float a=std::abs(value);
    if(a<.001f||(a>.33f)!=bool(pass))continue;
    NVGcolor c=value<0?nvgRGB(139,151,166):accent;
    float signal=m?std::min(1.f,std::abs(m->meters[8*l+i].load())):.5f;
    c.a=std::min(.97f,.055f+.78f*a)*(.65f+.35f*signal);
    stroke(10+l*dx,10+i*dy,10+(l+1)*dx,10+j*dy,c,.25f+1.85f*a);
   }
   for(int l=0;l<4;l++)for(int i=0;i<8;i++){
    float a=m?std::min(1.f,std::abs(m->meters[l*8+i].load())):.5f;
    nvgBeginPath(vg);nvgCircle(vg,10+l*dx,10+i*dy,2.4f+a);
    nvgFillColor(vg,nvgRGB(25,30,37));nvgFill(vg);
    auto c=accent;c.a=.22f+.78f*a;nvgFillColor(vg,c);nvgFill(vg);
   }
  }else label(78,"DISPLAY OFF",10);
  int mode=m?m->activation.load():0;
  float cy=compact?212:227,h=compact?26:29;
  label(cy-h-15,functions[mode],compact?12:15);
  auto grey=nvgRGB(69,79,92);
  stroke(7,cy,w-7,cy,grey,.7f);stroke(w/2,cy-h,w/2,cy+h,grey,.7f);
  nvgBeginPath(vg);
  for(int i=0;i<=160;i++){
   float t=i/160.f,x=7+(w-14)*t;
   float y=cy-h*ann::Core::curve(8*t-4,mode)/(mode==5?4.f:1.1f);
   if(i)nvgLineTo(vg,x,y);else nvgMoveTo(vg,x,y);
  }
  nvgStrokeWidth(vg,1.65f);nvgStrokeColor(vg,accent);nvgStroke(vg);
 }
};
struct WideWidget:ModuleWidget {
 View view;
 void screen(float x,float y,float width,const char* colorHex){
  auto* d=new NetworkDisplay;d->box.pos=Vec(x,y);d->box.size=Vec(width,265);
  d->source=view;d->accent=color::fromHexString(colorHex);addChild(d);
 }
 void appendContextMenu(Menu* menu) override {
  View v=view;
  if(!v.active())return;
  menu->addChild(new MenuSeparator);
  menu->addChild(createSubmenuItem("Activation",functions[v.active()->activation.load()],[v](Menu* sub){
   for(int i=0;i<modes;i++)sub->addChild(createCheckMenuItem(functions[i],"",[v,i](){
    auto* m=v.active();return m&&m->activation.load()==i;
   },[v,i](){if(auto* m=v.active())m->activation.store(i);}));
  }));
  menu->addChild(createCheckMenuItem("Show neural activity","",[v](){auto* m=v.active();return m&&m->displayEnabled.load();},[v](){if(auto* m=v.active())m->displayEnabled.store(!m->displayEnabled.load());}));
 }
};
struct ANNWidget:WideWidget {
 ANNWidget(ANNModule* m,ann::Kind k){
  setModule(m);view.local=m;
  setPanel(createPanel(asset::plugin(pluginInstance,std::string("res/")+names[k]+".svg")));
  for(int i=0;i<10;i++)addParam(createParamCentered<SmallKnob>(Vec(201+53*(i%4),45+47*(i/4)),m,i));
  for(int i=0;i<4;i++)addParam(createParamCentered<ANNButton>(Vec(201+i*53,181),m,ANNModule::ACT+i));
  for(int i=0;i<6;i++)addInput(createInputCentered<ANNPort>(Vec(193+i*35,227),m,ANNModule::CV_DRIVE+i));
  addInput(createInputCentered<ANNPort>(Vec(198,283),m,ANNModule::AUDIO));
  for(int i=0;i<8;i++)addOutput(createOutputCentered<ANNPort>(Vec(239+i%4*41,283+i/4*48),m,i));
  addOutput(createOutputCentered<ANNPort>(Vec(198,331),m,ANNModule::SUM));
  if(k==ann::RECURRENT){
   addParam(createParamCentered<ANNButton>(Vec(307,139),m,ANNModule::EXCITE));
   addInput(createInputCentered<ANNPort>(Vec(360,139),m,ANNModule::TRIGGER));
  }
  const char* colors[]={"#f05c64","#edb361","#72d3b2","#ba9af0"};
  screen(10,65,150,colors[k]);
 }
};
struct SpectralWidget:ANNWidget{SpectralWidget(Spectral* m):ANNWidget(m,ann::SPECTRAL){}};
struct TemporalWidget:ANNWidget{TemporalWidget(Temporal* m):ANNWidget(m,ann::TEMPORAL){}};
struct FeatureWidget:ANNWidget{FeatureWidget(Feature* m):ANNWidget(m,ann::FEATURE){}};
struct RecurrentWidget:ANNWidget{RecurrentWidget(Recurrent* m):ANNWidget(m,ann::RECURRENT){}};
struct GenomeWidget:WideWidget {
 GenomeWidget(Genome* m){
  setModule(m);view.expander=m;setPanel(createPanel(asset::plugin(pluginInstance,"res/GENOME.svg")));
  screen(6,68,92,"#e4e8ef");
  for(int i=0;i<5;i++)addParam(createParamCentered<SmallKnob>(Vec(131+i%2*51,49+i/2*53),m,i));
  for(int i=0;i<5;i++)addParam(createParamCentered<ANNButton>(Vec(131+i%2*51,210+i/2*37),m,Genome::CAP_A+i));
  for(int i=0;i<3;i++)addInput(createInputCentered<ANNPort>(Vec(121+i*34,333),m,i));
  addChild(createLightCentered<SmallLight<GreenLight>>(Vec(182,155),m,Genome::CONNECTED));
 }
};
Model* modelSpectral=createModel<Spectral,SpectralWidget>("Spectral");
Model* modelTemporal=createModel<Temporal,TemporalWidget>("Temporal");
Model* modelFeature=createModel<Feature,FeatureWidget>("Feature");
Model* modelRecurrent=createModel<Recurrent,RecurrentWidget>("Recurrent");
Model* modelGenome=createModel<Genome,GenomeWidget>("Genome");

#include "Reservoir.hpp"
