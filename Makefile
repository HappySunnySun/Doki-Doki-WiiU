CXX      := g++
CXXFLAGS := -std=c++17 -Wall -Wextra -I.
SDL_FLAGS := $(shell sdl2-config --cflags --libs 2>/dev/null) -lSDL2_image -lSDL2_ttf -lSDL2_mixer

SRC_PARSER := source/parser/script_parser.cpp
SRC_VM     := source/vm/script_vm.cpp source/vm/expression_evaluator.cpp
SRC_RENDER := source/render/sdl2_renderer.cpp \
              source/render/game_screen.cpp \
              source/render/sprite_compositor.cpp
SRC_ALL    := $(SRC_PARSER) $(SRC_VM)

.PHONY: all clean test-parser test-vm game

all: test-parser test-vm

test-parser: tests/test_parser.cpp $(SRC_PARSER)
	$(CXX) $(CXXFLAGS) $^ -o test_parser

test-vm: tests/test_vm.cpp $(SRC_ALL)
	$(CXX) $(CXXFLAGS) $^ -o test_vm

game: main.cpp $(SRC_ALL) $(SRC_RENDER)
	$(CXX) $(CXXFLAGS) $^ $(SDL_FLAGS) -o game

run-parser: test-parser
	./test_parser $(FILE)

run-vm: test-vm
	./test_vm $(FILE)

run-game: game
	./game $(FILE) assets/

clean:
	rm -f test_parser test_vm game
