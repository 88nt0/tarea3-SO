CXX = g++
CXXFLAGS = -Wall -Wextra -std=c++17

simulador: simulador.cpp
	$(CXX) $(CXXFLAGS) simulador.cpp -o simulador -lpthread

clean:
	rm -f simulador

.PHONY: clean
