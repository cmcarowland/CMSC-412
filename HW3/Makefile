# Raymond Rowland
# CMSC 412
# Spring 2027
# Homework 3: Threads in Java.

.PHONY: build test clean all

build:
	mkdir -p build
	javac -Xlint:all -d build src/main/java/hw3.java

test: build
	mvn -B -ntp test

clean:
	rm -rf build

all: build test
