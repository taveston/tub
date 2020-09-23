src := $(wildcard src/*.cpp)
obj := $(src:src/%.cpp=obj/%.o)

release_flags := -O3
debug_flags := -g3

compile_flags := -std=c++2a -Wall -Wfatal-errors -Wno-attributes -I./include -MMD $(release_flags) -flto
link_flags := -lpigpio -lpthread $(release_flags) -flto

target := bin/unipiutil bin/tub bin/tubd

obj_except_target := $(filter-out $(target:bin/%=obj/%.o), $(obj))

build: $(target)

clean:
	rm -rf obj/ bin/

rebuild: clean build

install: build
	cp $(target) /usr/local/bin

bin/%: obj/%.o $(obj_except_target) | bin/
	g++ $(link_flags) -o $@ $< $(obj_except_target)

obj/%.o: src/%.cpp | obj/
	g++ $(compile_flags) -c $< -o $@ 

obj/:
	mkdir -p obj

bin/:
	mkdir -p bin
	
.PRECIOUS: $(obj)

include $(wildcard $(obj:%.o=%.d))
