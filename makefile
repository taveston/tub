hardware_src := $(wildcard src/tub/hardware/*.cpp)
hardware_obj := $(hardware_src:src/%.cpp=obj/%.o)
cli_src := $(wildcard src/tub/cli/*.cpp)
cli_obj := $(cli_src:src/%.cpp=obj/%.o)
controller_src := $(wildcard src/tub/controller/*.cpp)
controller_obj := $(controller_src:src/%.cpp=obj/%.o)
service_src := $(wildcard src/tub/service/*.cpp)
service_obj := $(service_src:src/%.cpp=obj/%.o)

src := $(shell find src -name "*.cpp")
obj := $(src:src/%.cpp=obj/%.o)

debug_flags := -g3

CXX := g++
CPPFLAGS := -std=c++2a -Wall -Wfatal-errors -Wno-attributes -I./include -I./src -MMD $(release_flags)
LDFLAGS := -O3 -flto
LDLIBS := -lpigpio -lpthread 

build: bin/unipiutil bin/tub bin/tubd

clean:
	rm -rf obj/ bin/

rebuild: clean build

install: build
	cp $(target) /usr/local/bin

bin/unipiutil: obj/unipiutil.o $(hardware_obj)
	mkdir -p $(dir $@)
	$(CXX) $(LDFLAGS) $(LDLIBS) -o $@ $^

bin/tub: obj/tub.o $(cli_obj) $(service_obj)
	mkdir -p $(dir $@)
	$(CXX) $(LDFLAGS) $(LDLIBS) -o $@ $^

bin/tubd: obj/tubd.o $(service_obj) $(controller_obj) $(hardware_obj)
	mkdir -p $(dir $@)
	$(CXX) $(LDFLAGS) $(LDLIBS) -o $@ $^

$(obj): obj/%.o: src/%.cpp
	mkdir -p $(dir $@)
	$(CXX) $(CPPFLAGS) $(CXXFLAGS) -c $< -o $@

include $(wildcard $(obj:%.o=%.d))

