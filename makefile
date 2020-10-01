hardware_src := $(wildcard cpp/tub/hardware/*.cpp)
hardware_obj := $(hardware_src:cpp/%.cpp=obj/%.o)
cli_src := $(wildcard cpp/tub/cli/*.cpp)
cli_obj := $(cli_src:cpp/%.cpp=obj/%.o)
controller_src := $(wildcard cpp/tub/controller/*.cpp)
controller_obj := $(controller_src:cpp/%.cpp=obj/%.o)
service_src := $(wildcard cpp/tub/service/*.cpp)
service_obj := $(service_src:cpp/%.cpp=obj/%.o)

service_obj := $(patsubst cpp/%.cpp, obj/%.o, $(wildcard cpp/tub/service/*.cpp))

src := $(shell find cpp -name "*.cpp")
obj := $(src:cpp/%.cpp=obj/%.o)

CXX := g++
CPPFLAGS := -std=c++2a -Wall -Wfatal-errors -Wno-attributes -I./include -I./cpp -MMD -O3 -flto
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

$(obj): obj/%.o: cpp/%.cpp
	$(CXX) $(CPPFLAGS) $(CXXFLAGS) -c $< -o $@

obj/%/:
	mkdir -p $(dir $@)

bin/:
	mkdir -p bin/

obj/:
	mkdir -p obj/

$(foreach obj,$(obj),$(eval $(obj): | $(dir $(obj))))

-include $(wildcard $(obj:%.o=%.d))
