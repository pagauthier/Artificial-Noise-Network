RACK_DIR ?= ../Rack-SDK
SOURCES += $(wildcard src/*.cpp)
DISTRIBUTABLES += res README.md ANN-Guide.html LICENSE
FLAGS += -std=c++11
include $(RACK_DIR)/plugin.mk
