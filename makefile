hardware_src := $(wildcard src/tub/hardware/%.cpp)
hardware_obj := $(hardware_src:src/%.cpp=src/%.o)

cli_src := $(wildcard src/tub/cli/%.cpp)
cli_obj := $(cli_src:src/%.cpp=src/%.o)

controller_src := $(wildcard src/tub/controller/%.cpp)
controller_obj := $(controller_src:src/%.cpp=src/%.o)

service_src := $(wildcard src/tub/service/%.cpp)
service_obj := $(service_src:src/%.cpp=src/%.o)

utils_src := $(wildcard src/tub/utils/%.cpp)
utils_obj := $(utils_src:src/%.cpp=src/%.o)

release_flags := -O3 -flto
debug_flags := -g3

compile_flags := -std=c++2a -Wall -Wfatal-errors -Wno-attributes -I./include -MMD $(release_flags)
link_flags := -lpigpio -lpthread $(release_flags)

build: bin/unipiutil bin/tub bin/tubd

clean:
	rm -rf obj/ bin/

rebuild: clean build

install: build
	cp $(target) /usr/local/bin

bin/unipiutil: obj/unipiutil.o $(hardware_obj) $(utils_obj)
	g++ $(link_flags) -o $@ $^

bin/tub: obj/tub.o $(cli_obj) $(service_obj) $(utils_obj)
	g++ $(link_flags) -o $@ $^

bin/tubd: obj/tubd.o $(service_obj) $(utils_obj) $(controller_obj) $(hardware_obj)
	g++ $(link_flags) -o $@ $^

obj/%.o: src/%.cpp | $(dir $<)
	g++ $(compile_flags) -c $< -o $@

obj/%/:
	mkdir -p $<

obj/:
	mkdir -p obj

bin/:
	mkdir -p bin

.PRECIOUS: $(obj)

include $(wildcard $(obj:%.o=%.d))

