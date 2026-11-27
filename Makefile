CXX      ?= g++
CXXFLAGS ?= -std=c++17 -Wall -Wextra -O2 -Iinclude
SRC      := $(wildcard src/*.cpp)
BIN      := alf_ewg

all: $(BIN)
$(BIN): $(SRC) $(wildcard include/*.h)
	$(CXX) $(CXXFLAGS) $(SRC) -o $(BIN)
run: all
	./$(BIN)
clean:
	rm -f $(BIN) *.bin stations.txt
