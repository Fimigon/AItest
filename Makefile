# Windows: mingw32-make    Linux: make
CXX      = g++
CXXFLAGS = -std=c++17 -O2 -Wall -Wextra
SRC      = src/main.cpp
HDR      = $(wildcard src/*.h)

ifeq ($(OS),Windows_NT)
  BIN  = mochi.exe
  LIBS = -static -mwindows -lgdi32 -lwinmm
  RUN  = $(BIN)
  RM   = del /q
else
  BIN  = mochi
  LIBS = -pthread
  RUN  = ./$(BIN)
  RM   = rm -f
endif

$(BIN): $(SRC) $(HDR)
	$(CXX) $(CXXFLAGS) $(SRC) -o $(BIN) -s $(LIBS)

run: $(BIN)
	$(RUN)

# Checks the maps, then has a bot play the whole game from start to ending.
test: $(BIN)
	$(RUN) --check
	$(RUN) --bot

clean:
	$(RM) $(BIN)

.PHONY: run test clean
