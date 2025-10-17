
CXX = clang++
FLAGS = -fPIC -O3 -funroll-loops -pipe -g -ggdb -march=native -fno-omit-frame-pointer -mno-omit-leaf-frame-pointer -flto -fno-delete-null-pointer-checks -fno-strict-overflow -fno-strict-aliasing -ftrivial-auto-var-init=zero
CXXFLAGS = -std=c++23 $(FLAGS)
WARNINGS = -fdiagnostics-color -fno-threadsafe-statics -fvisibility-inlines-hidden -Wall

default:  build

.PHONY: build
build:
	$(CXX) $(CXXFLAGS) $(WARNINGS) -flto -shared -lsqlite3 -o mumble-client-plugin-to-log-voice-events.so main.cpp

.PHONY: fmt
fmt:
	find . -type f \( -name \*.c -o -name \*.h -o -name \*.cpp -o -name \*.hpp \) | clang-format --files=/dev/stdin -i
