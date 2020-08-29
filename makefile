src = src/unipimon.cpp
obj = obj/unipimon.o
targets = bin/unipimon

all: $(targets)

rebuild: clean all

clean:
	rm -f $(targets) $(obj)

$(targets): bin/ $(obj)
	g++ $(obj) -o $(targets) -lpigpio -O3

$(obj): obj/ $(src)
	g++ -c $(src) -o $(obj) -std=c++2a -O3

obj/:
	mkdir -p obj

bin/:
	mkdir -p bin
