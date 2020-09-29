hardware_src := $(wildcard src/tub/hardware/*.cpp)
hardware_obj := $(hardware_src:src/%.cpp=obj/%.o)
cli_src := $(wildcard src/tub/cli/*.cpp)
cli_obj := $(cli_src:src/%.cpp=obj/%.o)
controller_src := $(wildcard src/tub/controller/*.cpp)
controller_obj := $(controller_src:src/%.cpp=obj/%.o)
service_src := $(wildcard src/tub/service/*.cpp)
service_obj := $(service_src:src/%.cpp=obj/%.o)

service_obj := $(patsubst src/%.cpp, obj/%.o, $(wildcard src/tub/service/*.cpp))

src := $(shell find src -name "*.cpp")
obj := $(src:src/%.cpp=obj/%.o)

CXX := g++
CPPFLAGS := -std=c++2a -Wall -Wfatal-errors -Wno-attributes -I./include -I./src -MMD -O3 -flto
LDFLAGS := -O3 -flto
LDLIBS := -lpigpio -lpthread

.PHONEY: build clean rebuild install tidy

build: bin/unipiutil bin/tub bin/tubd

clean:
	rm -rf obj/ bin/

rebuild: clean build

install: build
	cp $(target) /usr/local/bin

tidy:
	clang-tidy $(src) -fix -fix-errors -- $(CPPFLAGS)

bin/unipiutil: obj/unipiutil.o $(hardware_obj) | bin/
	$(CXX) $(LDFLAGS) $(LDLIBS) -o $@ $^

bin/tub: obj/tub.o $(cli_obj) $(service_obj) $(controller_obj) $(hardware_obj) | bin/
	$(CXX) $(LDFLAGS) $(LDLIBS) -o $@ $^

bin/tubd: obj/tubd.o $(service_obj) $(controller_obj) $(hardware_obj) | bin/
	$(CXX) $(LDFLAGS) $(LDLIBS) -o $@ $^

$(obj): obj/%.o: src/%.cpp
	$(CXX) $(CPPFLAGS) $(CXXFLAGS) -c $< -o $@

obj/%/:
	mkdir -p $(dir $@)

bin/:
	mkdir -p bin/

obj/:
	mkdir -p obj/

$(foreach obj,$(obj),$(eval $(obj): | $(dir $(obj))))

-include $(wildcard $(obj:%.o=%.d))
