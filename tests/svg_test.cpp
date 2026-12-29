#include <rack.hpp>
#include <cassert>
#include <iostream>
int main(){
 for(auto name:{"SPECTRAL","TEMPORAL","FEATURE","RECURRENT","GENOME","RESERVOIR","Knob","Port","Button0","Button1"}){
  rack::window::Svg svg;svg.loadFile(std::string("res/")+name+".svg");
  assert(svg.handle&&svg.getNumPaths()>0);
  auto size=svg.getSize();
  if(std::string(name)=="GENOME"){assert(size.x==210&&size.y==380);}
  else if(std::string(name)=="RESERVOIR")assert(size.x==600&&size.y==380);
  else if(std::string(name)=="Knob")assert(size.x==17);
  else if(std::string(name)=="Port")assert(size.x==16);
  else if(std::string(name).find("Button")==0)assert(size.x==8);
  else {assert(size.x==390&&size.y==380);}
 }
 std::cout<<"PASS: all ten SVGs loaded by Rack's actual SVG loader; panel sizes match grid (40 HP / 26 HP / 14 HP).\n";
}
