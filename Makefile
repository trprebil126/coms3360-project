raytracer: src/main.cpp
	g++ -std=c++17 -O2 -pthread src/main.cpp -o raytracer

clean:
	rm -f raytracer raytracer.exe

.PHONY: clean
