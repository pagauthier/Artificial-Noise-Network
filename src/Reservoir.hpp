// Included in Modules.cpp after the shared ANN panel, serialization and expander types.
struct Reservoir:ANNModule {
 enum {Mean,Spread,Drift,Rate,Decay,Regen,Damp,Low,Drive,Nonlin,Bias,Coupling,Diffusion,Mutation,Depth,Rotate,Mix,Level,Act,WSeed,DSeed,Mut,Freeze,Excite,Clear};
 enum {Left,Right,MeanCV,SpreadCV,DecayCV,RegenCV,DriveCV,NonCV,DiffCV,MutIn,FreezeIn,ExciteIn,ClearIn,DampCV};
 struct Cell {
  ann::Delay delay{192004};
  int valid=0;
  float samples=1,goal=1,phase=0,speed=0,loss=1,lp=0,bass=0,k=1,energy=0;
  void clear(){valid=0;lp=bass=energy=0;}
  float step(float x,float low,float bassK,bool hold){
   auto& d=delay;
   float n=hold?std::round(samples):samples;
   float v=valid>=std::ceil(n)?d.read(n):0;
   if(hold)x=v;
   d.write(x);d.advance();if(valid<192003)++valid;
   if(!hold){
    lp+=k*(v-lp);bass+=bassK*(lp-bass);
    v=(lp-low*bass)*loss;
   }
   energy+=.001f*(v*v-energy);
   return ann::safe(v);
  }
 } cell[24];
 float p[18]={},matrix[256]={},last[8]={},values[24]={},sr=48000,rt=3,mean=.03f,bassK=0,fade=1;
 unsigned tick=0;int clearLeft=0;
 bool hold=false,first=true;
 ann::Random geometry;
 dsp::SchmittTrigger edge[7],external[3];
 std::atomic<int> mode{1},distribution{0},graph{0};
 std::atomic<bool> freeBias{false};
 std::atomic<float> delays[24],energy[24],readout[3],history[128],activity[3][128];
 std::atomic<int> cursor{0};
 float peak=0,layerPeak[3]={};int frames=0;
 Reservoir():ANNModule(ann::SPECTRAL,true){
  config(25,14,12,2);
  const char* labels[]={"Mean delay","Spread","Drift","Drift rate","Nominal RT60","Regeneration","Damping","Low loss","Drive","Nonlinearity","Bias","Neural coupling","Diffusion","Mutation","Listening depth","Rotation","Dry / wet","Output level"};
  float defaults[]={.669716f,.66f,0,.32f,.577485f,.5f,.17f,.04f,.32f,.45f,.5f,.24f,1,.15f,1,0,1,.5f};
  for(int i=0;i<18;i++){
   p[i]=defaults[i];
   if(i==Mean)configParam(i,0,1,p[i],labels[i]," ms",5000,.1f);
   else if(i==Decay)configParam(i,0,1,p[i],labels[i]," s",1200,.05f);
   else if(i==Regen||i==Level||i==Bias)configParam(i,0,1,p[i],labels[i],"",0,2,i==Bias?-1:0);
   else configParam(i,0,1,p[i],labels[i],"%",0,100);
  }
  const char* buttons[]={"Cycle activation","New weight seed","New delay seed","Mutate","Latch freeze","Excite","Clear memory"};
  for(int i=0;i<7;i++)configButton(Act+i,buttons[i]);
  const char* ports[]={"Left / mono","Right","Mean CV","Spread CV","Decay CV","Regeneration CV","Drive CV","Nonlinearity CV","Diffusion CV","Mutation trigger","Freeze gate","Excitation trigger","Clear trigger","Damping CV"};
  for(int i=0;i<14;i++)configInput(i,ports[i]);
  for(int i=0;i<12;i++)configOutput(i,i==0?"Left":i==1?"Right":i==2?"Mono mean":i==11?"Eight channels":"Spatial "+std::to_string(i-2));
  configLight(0,"Frozen");configLight(1,"Genome connected");
  geometry.state=12345;
  for(int i=0;i<24;i++){cell[i].phase=i*2.39996f;delays[i]=0;energy[i]=0;}
  for(auto& x:readout)x=0;
  for(auto& x:history)x=0;
  for(auto& row:activity)for(auto& x:row)x=0;
 }
 void wipe(){
  for(auto& d:cell)d.clear();
  for(auto& v:last)v=0;
  for(auto& f:core.dc)f.x1=f.y1=0;
  fade=0;
 }
 // Orthogonal diffusion from a sequence of plane rotations. A normalized
 // random matrix can be blended in; the residual path is bounded per cell.
 void mixMatrix(int l,int style){
  float* q=matrix+64*l;
  int start=l==3?216:l*64;
  auto& g=core.current;
  for(int j=0;j<64;j++)q[j]=j%9==0;
  for(int i=0;i<7;i++)for(int j=i+1;j<8;j++){
   float angle=p[Diffusion]*(l==3?ann::PI*.25f:1.7f*(g[start+8*i+j]-.75f*g[start+8*j+i]+.15f*g[start+9*i]));
   if(l==3&&((i^j)!=1&&(i^j)!=2&&(i^j)!=4))continue;
   float a=std::cos(angle),b=std::sin(angle);
   for(int k=0;k<8;k++){float u=q[8*i+k],v=q[8*j+k];q[8*i+k]=a*u+b*v;q[8*j+k]=a*v-b*u;}
  }
  float c=style==0?0:style==2?1:p[Coupling];
  for(int i=0;i<8;i++){
   float norm=0;
   for(int j=0;j<8;j++){float w=g[start+8*i+j];norm+=w*w;}
   float scale=style==2?1:1/std::sqrt(std::max(.001f,norm));
   for(int j=0;j<8;j++){int k=8*i+j;q[k]+=c*(scale*g[start+k]-q[k]);}
  }
 }
 void update(bool frozen){
  for(int i=0;i<18;i++)p[i]=params[i].getValue();
  const int ids[]={Mean,Spread,Decay,Regen,Drive,Nonlin,Diffusion,Damp};
  for(int i=0;i<8;i++)p[ids[i]]=ann::clip(p[ids[i]]+.1f*inputs[i==7?DampCV:MeanCV+i].getVoltage(),0,1);
  auto* g=rightExpander.module;
  remote=g&&g->model==modelGenome&&!g->isBypassed();
  if(remote){
   auto* msg=static_cast<ControlMessage*>(rightExpander.consumerMessage);
   if(msg&&msg->destination==id&&msg->serial){core.target=msg->genes;remoteSlew=msg->slew;}
   auto* back=static_cast<StateMessage*>(g->leftExpander.producerMessage);
   if(back){back->source=id;back->genes=core.target;back->serial=++serial;g->leftExpander.requestMessageFlip();}
  }
  lights[1].setBrightness(remote);
  float a=1-std::exp(-32/(sr*(remote?remoteSlew:.025f)));
  for(int k=0;k<ann::GENES;k++)core.current[k]+=a*(core.target[k]-core.current[k]);
  for(int i=0;i<4;i++)mixMatrix(i,mode.load());
  mean=.0001f*std::pow(5000.f,p[Mean]);rt=.05f*std::pow(1200.f,p[Decay]);
  float z[24],avg=0,span=.000001f;
  int law=distribution.load();
  for(int i=0;i<24;i++){
   float u=ann::clip(core.current[280+i],-1,1);
   z[i]=law==1?std::copysign(u*u,u):law==2?std::exp(2*u):law==3?std::tanh(6*u):u;
   avg+=z[i]/24;
  }
  for(float v:z)span=std::max(span,std::abs(v-avg));
  bassK=1-std::exp(-2*ann::PI*160/sr);
  for(int i=0;i<24;i++){
   Cell& d=cell[i];
   float seconds=mean*(1+.98f*p[Spread]*(z[i]-avg)/span);
   if(!frozen){
    d.speed=2*ann::PI*.01f*std::pow(500.f,p[Rate])*(.68f+.029f*i)/sr;
    d.phase=std::fmod(d.phase+32*d.speed,2*ann::PI);
    d.goal=ann::clip(sr*seconds*(1+.06f*p[Drift]*std::sin(d.phase)),1,192000);
    if(first)d.samples=d.goal;
   }
   d.loss=std::exp(-6.907755f*d.samples/(sr*rt));
   float damp=ann::clip(p[Damp]+.5f*core.current[304+i],0,1);
   d.k=damp==0?1:1-std::exp(-2*ann::PI*20000*std::pow(.0125f,damp)/sr);
  }
  for(auto& f:core.dc)f.tune(sr);
  first=false;
 }
 bool latch=false;
 void process(const ProcessArgs& args) override {
  sr=args.sampleRate;
  bool hit[7];
  for(int i=0;i<7;i++)hit[i]=edge[i].process(params[Act+i].getValue());
  hit[3]|=external[0].process(inputs[MutIn].getVoltage());
  hit[5]|=external[1].process(inputs[ExciteIn].getVoltage());
  hit[6]|=external[2].process(inputs[ClearIn].getVoltage());
  if(hit[0])activation=(activation+1)%modes;
  if(hit[1]&&!remote){
   seed=core.rng.next();auto fresh=ann::seedGenome(seed);
   for(int k=0;k<280;k++)core.target[k]=core.base[k]=k>=216?.55f*core.rng.bipolar():k>=192?.2f*core.rng.bipolar():fresh[k];
  }
  if(hit[2]&&!remote)for(int k=280;k<304;k++)core.target[k]=core.base[k]=geometry.bipolar();
  if(hit[3]&&!remote)ann::mutate(core.target,core.rng,p[Mutation],.25f,3,ann::GENES);
  if(hit[4])latch=!latch;
  if(hit[6])clearLeft=128;
  if(clearLeft){fade*=float(clearLeft-1)/clearLeft;if(!--clearLeft)wipe();}
  else fade=std::min(1.f,fade+1.f/128);
  hold=latch||inputs[FreezeIn].getVoltage()>1;
  lights[0].setBrightness(hold);
  if((tick++&31)==0||first)update(hold);
  float left=ann::safe(inputs[Left].getVoltage())*.2f,right=ann::safe(inputs[Right].getNormalVoltage(5*left))*.2f;
  float x[8],wet[8],gain=std::pow(16.f,p[Drive]),bias=2*p[Bias]-1;
  int fn=activation.load();bool free=freeBias.load();
  for(int i=0;i<8;i++){
   float v=0;
   for(int j=0;j<8;j++)v+=matrix[192+8*i+j]*last[j];
   x[i]=2*p[Regen]*v+((i&1?right:left)+(hit[5]?1:0))*(i%3==2?-.48f:.48f);
  }
  for(int l=0;l<3;l++){
   float* out=values+l*8;
   for(int i=0;i<8;i++){
    int k=l*8+i;auto& d=cell[k];
    if(!hold)d.samples+=(d.goal-d.samples)*std::min(1.f,100/sr);
    float v=0;
    for(int j=0;j<8;j++)v+=matrix[k*8+j]*x[j];
    float b=bias+core.current[192+k];
    float y=(ann::Core::curve((v+b)*gain,fn)-(free?0:ann::Core::curve(b*gain,fn)))/gain;
    v+=p[Nonlin]*(y-v);
    if(std::abs(v)>2)v=std::copysign(2+ann::soft(std::abs(v)-2),v);
    out[i]=d.step(v,p[Low],bassK,hold);
    if(l==2)last[i]=out[i];
    layerPeak[l]=std::max(layerPeak[l],std::abs(out[i]));
   }
   std::copy(out,out+8,x);
  }
  float depth=p[Depth]*2;int row=std::min(1,int(depth));
  for(int i=0;i<8;i++)wet[i]=values[8*row+i]*(1-depth+row)+values[8*row+8+i]*(depth-row);
  float sum[2]={};
  outputs[11].setChannels(8);
  for(int i=0;i<8;i++){
   float pos=i+8*p[Rotate];int j=int(pos);float t=pos-j;
   float w=core.dc[i].process((1-t)*wet[j%8]+t*wet[(j+1)%8]);
   peak=std::max(peak,std::abs(w));
   float v=ann::clip(10*p[Level]*((1-p[Mix])*(i%2?right:left)+p[Mix]*w*fade),-10,10);
   sum[i%2]+=v*.25f;outputs[3+i].setVoltage(v);outputs[11].setVoltage(v,i);
  }
  outputs[0].setVoltage(sum[0]);outputs[1].setVoltage(sum[1]);outputs[2].setVoltage(.5f*(sum[0]+sum[1]));
  if(++frames>=sr*.01f){
   if(displayEnabled){
    for(int i=0;i<32;i++)meters[i]=i<8?std::abs(i%2?right:left):std::abs(values[i-8]);
    for(int k=0;k<192;k++)weights[k]=matrix[k];
    for(int k=0;k<24;k++){delays[k]=cell[k].samples*1000/sr;energy[k]=std::sqrt(cell[k].energy);}
    readout[0]=mean*1000;readout[1]=rt;readout[2]=2*p[Regen];
    int n=cursor;history[n]=peak;for(int l=0;l<3;l++)activity[l][n]=layerPeak[l];cursor=(n+1)%128;
   }
   frames=0;peak=0;for(float& v:layerPeak)v=0;
  }
 }
 void onReset(const ResetEvent& e) override{
  ANNModule::onReset(e);geometry.state=12345;latch=false;mode=1;distribution=graph=0;freeBias=false;wipe();first=true;
 }
 json_t* dataToJson() override{
  auto* r=ANNModule::dataToJson();
  json_object_set_new(r,"geometry",json_integer(geometry.state));
  json_object_set_new(r,"mode",json_integer(mode));json_object_set_new(r,"law",json_integer(distribution));
  json_object_set_new(r,"graph",json_integer(graph));json_object_set_new(r,"freeBias",json_boolean(freeBias));
  return r;
 }
 void dataFromJson(json_t* r) override{
  ANNModule::dataFromJson(r);
  auto get=[&](const char* k,int limit){return std::max(0,std::min(limit,int(json_integer_value(json_object_get(r,k)))));};
  mode=get("mode",2);distribution=get("law",3);graph=get("graph",3);
  geometry.state=uint32_t(json_integer_value(json_object_get(r,"geometry")));
  freeBias=json_is_true(json_object_get(r,"freeBias"));first=true;wipe();latch=false;
 }
};
struct TankDisplay:widget::Widget{
 Reservoir* m=nullptr;
 void onButton(const event::Button& e) override{
  if(m&&e.action==GLFW_PRESS&&e.button==GLFW_MOUSE_BUTTON_LEFT&&e.pos.y>=250&&e.pos.y<325){m->graph=(m->graph+1)%4;e.consume(this);}
 }
 void drawLayer(const DrawArgs& args,int layer)override{
  if(layer!=1||(m&&!m->displayEnabled))return;
  auto* vg=args.vg;
  NVGcolor cyan=nvgRGB(112,221,217),orange=nvgRGB(255,177,109),white=nvgRGB(232,236,242);
  auto line=[&](float x,float y,float u,float v,NVGcolor c,float w){
   nvgBeginPath(vg);nvgMoveTo(vg,x,y);nvgLineTo(vg,u,v);nvgStrokeColor(vg,c);nvgStrokeWidth(vg,w);nvgStroke(vg);
  };
  auto label=[&](float x,float y,std::string s,float size,NVGcolor c){
   nvgFontFaceId(vg,APP->window->uiFont->handle);nvgFontSize(vg,size);nvgTextAlign(vg,NVG_ALIGN_LEFT|NVG_ALIGN_BASELINE);nvgFillColor(vg,c);nvgText(vg,x,y,s.c_str(),NULL);
  };
  float top=1;
  for(int k=0;k<24;k++){
   top=std::max(top,m?m->delays[k].load():48.f);
   int x=52+k/8*66,y=81+k%8*20;
   if(k<8){line(24,y,52,y,cyan,.6);line(184,y,212,y,cyan,.6);continue;}
   for(int j=0;j<8;j++){
    float w=m?m->weights[8*k+j].load():.4f*std::sin(k*7+j);
    float amp=m?m->energy[k-8-k%8+j].load():.1f;
    auto c=w>0?cyan:white;c.a=std::min(.92f,.12f+.45f*std::abs(w)+amp);
    line(x-66,81+j*20,x,y,c,.22f+1.4f*std::abs(w));
   }
  }
  int g=m?m->graph.load():0;
  const char* titles[]={"DELAY MAP","WET PEAK","WET PEAK / dB","LAYER PEAKS"};
  label(23,263,titles[g],8,cyan);label(148,263,g?"1.28 s":string::f("%.1f ms",top),8,white);
  NVGcolor colors[]={cyan,white,orange};
  for(int i=0;i<24;i++){
   float d=(m?m->delays[i].load():12.f+i*1.5f)/top;
   float x=52+i/8*66,y=81+i%8*20,r=2+5*d,e=m?std::min(1.f,3*m->energy[i].load()):.4f;
   nvgBeginPath(vg);nvgCircle(vg,x,y,r);nvgFillColor(vg,nvgRGB(12,44,54));nvgFill(vg);nvgStrokeWidth(vg,.8);nvgStrokeColor(vg,cyan);nvgStroke(vg);
   nvgBeginPath(vg);nvgCircle(vg,x,y,r*e);nvgFillColor(vg,cyan);nvgFill(vg);
   nvgBeginPath(vg);nvgArc(vg,x,y,r+1.5,-1.57f,-1.57f+6.28f*e,NVG_CW);nvgStrokeColor(vg,orange);nvgStroke(vg);
   if(!g)line(25+d*185,273+13*(i/8),25+d*185,281+13*(i/8),colors[i/8],1.6);
  }
  if(g&&m){
   int n=m->cursor;
   for(int l=0;l<(g==3?3:1);l++)for(int i=0;i<128;i++){
    int j=(n+i)%128;float v=g==3?m->activity[l][j].load():m->history[j].load();
    if(g==2)v=1+std::log10(v+1e-6f)/4;
    float x=25+1.45f*i;line(x,314,x,314-43*ann::clip(v,0,1),colors[l],1);
   }
  }
  int f=m?m->activation.load():0;
  label(125,241,string::f("RETURN x %.2f",m?m->readout[2].load():1),7,orange);
  label(15,341,functions[f],10,cyan);
  label(132,341,string::f("%.1f ms",m?m->readout[0].load():30),9,white);
  label(191,341,string::f("%.2f s",m?m->readout[1].load():3),9,white);
  for(int i=-25;i<25;i++){
   auto y=[&](int j){return 346-10*ann::clip(ann::Core::curve(.12f*j,f),-1,1);};
   line(96+i,y(i),97+i,y(i+1),cyan,1.2);
  }
 }
};
struct ReservoirWidget:WideWidget{
 ReservoirWidget(Reservoir* m){
  setModule(m);view.local=m;setPanel(createPanel(asset::plugin(pluginInstance,"res/RESERVOIR.svg")));
  auto* d=new TankDisplay;d->m=m;d->box.size=Vec(235,380);addChild(d);
  for(int i=0;i<18;i++)addParam(createParamCentered<SmallKnob>(i<16?Vec(320+i%4*60,34+i/4*47):Vec(566,34+(i-16)*47),m,i));
  for(int i=0;i<7;i++)addParam(createParamCentered<ANNButton>(Vec(267+43*i,212),m,18+i));
  for(int i=0;i<14;i++)addInput(createInputCentered<ANNPort>(i==13?Vec(566,212):Vec(258+i*26.2,261),m,i));
  for(int i=0;i<12;i++)addOutput(createOutputCentered<ANNPort>(Vec(258+i*28.8,330),m,i));
  for(int i=0;i<2;i++)addChild(createLightCentered<SmallLight<GreenLight>>(Vec(566,128+i*47),m,i));
 }
 void appendContextMenu(Menu* menu)override{
  WideWidget::appendContextMenu(menu);
  auto* m=dynamic_cast<Reservoir*>(module);if(!m)return;
  auto choice=[&](const char* title,std::atomic<int>* v,std::vector<std::string> names){
   menu->addChild(createIndexSubmenuItem(title,names,[v](){return size_t(v->load());},[v](size_t n){v->store(n);}));
  };
  choice("Matrices",&m->mode,{"Orthogonal","Hybrid","Free"});
  choice("Delay distribution",&m->distribution,{"Uniform","Central","Exponential","Two clusters"});
  choice("Monitor",&m->graph,{"Delay map","Wet peak","Wet peak in dB","Layer peaks"});
  menu->addChild(createCheckMenuItem("Uncompensated bias","",[m](){return m->freeBias.load();},[m](){m->freeBias=!m->freeBias;}));
 }
};
Model* modelReservoir=createModel<Reservoir,ReservoirWidget>("Reservoir");
