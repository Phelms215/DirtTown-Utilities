#!/bin/bash
# Tries all that knows nothing of the game (src/base, src/net, src/line), and then the whole mod in a made-up world (test/world). It wants the
# models: run ./build.sh first. What has not changed is not compiled again; the tests run side by side.
set -e; cd "$(dirname "$0")/.."; B=build-test; mkdir -p $B
[ -f build/dirttown_utilities/utilities_models/figures.toml ] || { echo "run ./build.sh first"; exit 1; }
cat > $B/Makefile <<'M'
F := -std=c++20 -O1 -g -Wall -Wextra -Wno-misleading-indentation -fsanitize=address,undefined -MMD -MP
G := $(F) -Itest/world -Ithird_party/imgui -Ithird_party/modloader -DIMGUI_USER_CONFIG='"imconfig_game.h"' -include test/world/windows.h -Wno-unused-function
PURE := $(patsubst src/%.cpp,build-test/%.o,$(wildcard src/base/*.cpp src/net/*.cpp src/line/*.cpp))
WORLD := $(patsubst %.cpp,build-test/w/%.o,$(filter-out src/escape.cpp,$(wildcard src/*.cpp)) $(wildcard test/world/*.cpp) $(wildcard third_party/imgui/*.cpp))
all: $(patsubst test/%.cpp,build-test/t_%,$(wildcard test/*.cpp)) build-test/t_play
build-test/%.o: src/%.cpp
	@mkdir -p $(dir $@)
	g++ $(F) -c $< -o $@
build-test/t_%.o: test/%.cpp
	g++ $(F) -c $< -o $@
build-test/w/third_party/%.o: third_party/%.cpp
	@mkdir -p $(dir $@)
	g++ -std=c++20 -O1 -w -Ithird_party/modloader -DIMGUI_USER_CONFIG='"imconfig_game.h"' -c $< -o $@
build-test/w/%.o: %.cpp
	@mkdir -p $(dir $@)
	g++ $(G) -c $< -o $@
build-test/t_play: $(WORLD) $(PURE)
	g++ -fsanitize=address,undefined $^ -o $@ -lpthread
build-test/t_%: build-test/t_%.o $(PURE)
	g++ -fsanitize=address,undefined $^ -o $@
.SECONDARY:
-include $(wildcard build-test/*.d build-test/*/*.d build-test/w/*/*.d build-test/w/*/*/*.d)
M
make -s -j8 -f $B/Makefile
names=(play); for t in test/*.cpp; do names+=("$(basename "$t" .cpp)"); done
export ASAN_OPTIONS=detect_leaks=0
pids=(); for n in "${names[@]}"; do $B/t_$n > $B/$n.txt 2>&1 & pids+=($!); done
bad=0; for p in "${pids[@]}"; do wait "$p" || bad=1; done
for n in "${names[@]}"; do echo "== $n"; cat $B/$n.txt; done; exit $bad
