src := $(wildcard src/*.cpp)
obj := $(src:src/%.cpp=obj/%.o)

compile_flags := -std=c++2a -O3 -Wall -Wno-attributes -I./include -MMD 
link_flags := -lpigpio

target := bin/unipiutil bin/tubctl

obj_except_target := $(filter-out $(target:bin/%=obj/%.o), $(obj))

build: $(target)

clean:
	rm -rf obj/ bin/

rebuild: clean build

bin/%: obj/%.o $(obj_except_target) | bin/
	g++ $(link_flags) -o $@ $< $(obj_except_target)

obj/%.o: src/%.cpp | obj/
	g++ $(compile_flags) -c $< -o $@ 

obj/:
	mkdir -p obj

bin/:
	mkdir -p bin
	
include $(wildcard $(obj:%.o=%.d))
