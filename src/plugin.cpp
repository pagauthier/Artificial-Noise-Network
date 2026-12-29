#include "plugin.hpp"
Plugin* pluginInstance;
void init(Plugin* p){pluginInstance=p;p->addModel(modelSpectral);p->addModel(modelTemporal);p->addModel(modelFeature);p->addModel(modelRecurrent);p->addModel(modelGenome);p->addModel(modelReservoir);}
