src = src/unipiutil.cpp
obj = obj/unipiutil.o
targets = bin/unipiutil

all: $(targets)

rebuild: clean all

clean:
	rm -f $(targets) $(obj)

$(targets): bin/ $(obj)
	g++ $(obj) -o $(targets) -lpigpio -O3 -Wall

$(obj): obj/ $(src)
	g++ -c $(src) -o $(obj) -std=c++2a -O3 -Wall

obj/:
	mkdir -p obj

bin/:
	mkdir -p bin
