src := src/eeprom_24c02c.cpp src/mcp23008.cpp src/mcp3422.cpp src/unipi.cpp
obj := $(src:src/%.cpp=obj/%.o)

compile_flags := -std=c++2a -O3 -Wall -I./include -MMD 
link_flags = -L./lib -lpigpio -ltub 

lib := lib/libtub.a
exe := bin/unipiutil

build: $(lib) $(exe)

clean:
	rm -rf obj/ lib/ bin/

rebuild: clean build
	
$(lib): $(obj) | lib/
	ar crf $(lib) $(obj)

bin/%: obj/%.o $(lib) | bin/
	g++ $(link_flags) -o $@ $< 

obj/%.o: src/%.cpp | obj/
	g++ $(compile_flags) -c $< -o $@ 

obj/:
	mkdir -p obj

bin/:
	mkdir -p bin

lib/:
	mkdir -p lib
	
.PRECIOUS: obj/%.o
include $(wildcard obj/*.d)
