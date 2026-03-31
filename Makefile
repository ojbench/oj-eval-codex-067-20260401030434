CXX := g++
CXXFLAGS := -std=gnu++17 -O2 -pipe -static -s
LDFLAGS :=

all: code

code: main.cpp
	$(CXX) $(CXXFLAGS) -o $@ $< $(LDFLAGS)

.PHONY: clean
clean:
	rm -f code *.o

