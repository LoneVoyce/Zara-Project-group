CXX      = g++
CXXFLAGS = -std=c++17 -Wall -Wextra -O2

all: demo tests

demo: demo.cpp symbol_table.cpp symbol_table.hpp
	$(CXX) $(CXXFLAGS) demo.cpp symbol_table.cpp -o demo

tests: tests.cpp symbol_table.cpp symbol_table.hpp
	$(CXX) $(CXXFLAGS) tests.cpp symbol_table.cpp -o tests

run: demo
	./demo sample.zara

test: tests
	./tests

clean:
	rm -f demo tests
