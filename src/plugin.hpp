#pragma once
#include <rack.hpp>
#include "ANNCore.hpp"
using namespace rack;
extern Plugin* pluginInstance;
extern Model *modelSpectral,*modelTemporal,*modelFeature,*modelRecurrent,*modelGenome,*modelReservoir;
inline bool isANN(Model* m){return m==modelSpectral||m==modelTemporal||m==modelFeature||m==modelRecurrent||m==modelReservoir;}
struct StateMessage {int64_t source=-1;uint64_t serial=0;ann::Genome genes{};};
struct ControlMessage {int64_t destination=-1;uint64_t serial=0;float slew=.05f;ann::Genome genes{};};
