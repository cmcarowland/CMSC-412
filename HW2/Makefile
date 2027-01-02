# Raymond Rowland
# CMSC 412
# Spring 2027
# Homework 2: Forking processes in C.

.PHONY: build tree test clean

build:
	mkdir -p build
	gcc -Wall -g src/hw2.c -o build/hw2

tree:
	mkdir -p build
	gcc -Wall -g src/hw2_tree.c -o build/hw2_tree

test: build
	gcc -Wall -shared -fPIC tests/spy.c -o build/spy.so
	g++ -Wall tests/hw2_test.cpp -o build/hw2_test -lgtest -lgtest_main -pthread
	./build/hw2_test

clean:
	rm -rf build
