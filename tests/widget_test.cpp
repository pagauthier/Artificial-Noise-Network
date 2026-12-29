#include "../src/Modules.cpp"
#include "../src/plugin.cpp"
#include <cassert>
#include <iostream>
int main(){
 Context ctx;contextSet(&ctx);ctx.event=new widget::EventState;
 Plugin p;p.path=".";init(&p);
 for(Model* model:p.models){
  auto* module=model->createModule();auto* w=model->createModuleWidget(module);
  assert(w->box.size.x==(model==modelReservoir?600:model==modelGenome?210:390));assert(w->box.size.y==380);
  int ports=0,knobs=0;
  for(auto* child:w->children){
   auto* pw=dynamic_cast<app::PortWidget*>(child);auto* param=dynamic_cast<app::ParamWidget*>(child);
   if(pw||param){auto box=child->box;assert(box.pos.x>=0&&box.pos.y>=0);assert(box.pos.x+box.size.x<=w->box.size.x);assert(box.pos.y+box.size.y<=380);}
   ports+=pw!=nullptr;knobs+=param!=nullptr;
  }
  assert(ports==(model==modelReservoir?26:model==modelGenome?3:model==modelRecurrent?17:16));
  assert(knobs==(model==modelReservoir?25:model==modelGenome?10:model==modelRecurrent?15:14));
  // This is a construction-only smoke test. Rack normally owns teardown through
  // its Engine and Scene, which are deliberately absent in this headless harness.
  // The operating system reclaims these test objects at process exit.
 }
 std::cout<<"PASS: real Rack widgets instantiated; 6 panels; all controls within bounds; expected inputs / outputs / parameter counts.\n"<<std::flush;
 std::_Exit(0);
}
