.PHONY: build test clean

build:
	mkdir -p build
	javac -Xlint:all -d build src/main/java/hw3.java

test:
	mvn -B -ntp test

clean:
	rm -rf build
