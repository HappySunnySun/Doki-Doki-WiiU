CXX := g++
CXXFLAGS := -std=c++17 -Wall -Wextra -I.

SRC_PARSER := source/parser/script_parser.cpp
SRC_VM := $(wildcard source/vm/*.cpp)

TEST_PARSER_SRC := tests/test_parser.cpp
TEST_PARSER_BIN := test_parser

.PHONY: all clean test test-parser

all: test-parser

# Compile et lance le test du parser sur script.rpy (doit être présent à la racine)
test-parser: $(TEST_PARSER_BIN)
	./$(TEST_PARSER_BIN) script.rpy

$(TEST_PARSER_BIN): $(TEST_PARSER_SRC) $(SRC_PARSER)
	$(CXX) $(CXXFLAGS) $^ -o $@

# Lance le binaire sur n'importe quel fichier : make run FILE=chemin/vers/script-ch0.rpy
run: $(TEST_PARSER_BIN)
	./$(TEST_PARSER_BIN) $(FILE)

clean:
	rm -f $(TEST_PARSER_BIN)
