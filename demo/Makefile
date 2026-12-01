# Savage 2000 S3TL test demo
# MinGW / MinGW-w64 (32-bit) build:
#   make
# Cross-build from Linux (example):
#   make CXX=i686-w64-mingw32-g++

CXX      ?= g++
CXXFLAGS ?= -O2 -Wall -std=c++98
LDFLAGS  ?= -mwindows -static-libgcc -lopengl32 -lgdi32 -luser32

SRC = src/main.cpp src/app.cpp src/hud.cpp src/render.cpp src/scene.cpp src/tl_sw.cpp
OBJ = $(SRC:.cpp=.o)

all: tl_test.exe

tl_test.exe: $(OBJ)
	$(CXX) $(OBJ) -o $@ $(LDFLAGS)

%.o: %.cpp
	$(CXX) $(CXXFLAGS) -c $< -o $@

clean:
	-$(RM) $(OBJ) tl_test.exe

.PHONY: all clean
