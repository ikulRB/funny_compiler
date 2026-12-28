CXX      := g++
CXXFLAGS := -std=c++20 -Wall -Wextra -Wno-switch -O2 -g
CPPFLAGS := -Iinclude -Iinclude/lexer -Iinclude/parser -Iinclude/parser/ASTNodes \
            -Iinclude/semantic_analyzer -Iinclude/IR -Iinclude/codegen \
            -Iexternal/cppasm/include -MMD -MP
LDLIBS   := external/cppasm/lib/libcppasm.a

TARGET   := compiler.exe

LIB_SRC  := src/lexer/lexer.cpp \
            src/parser/tokenParser.cpp \
            src/parser/tokenVector.cpp \
            src/parser/dumper.cpp \
            src/parser/ASTNodes/BaseNode.cpp \
            src/parser/ASTNodes/BoolExprNodes.cpp \
            src/parser/ASTNodes/ExprNodes.cpp \
            src/parser/ASTNodes/StatementNodes.cpp \
            src/parser/ASTNodes/TopLevelNodes.cpp \
            src/parser/ASTNodes/TypeNodes.cpp \
            src/semantic_analyzer/analyzer.cpp \
            src/semantic_analyzer/errors.cpp \
            src/semantic_analyzer/symbolTable.cpp \
            src/semantic_analyzer/slotTable.cpp \
            src/IR/IR_translator.cpp \
            src/IR/optimizer.cpp \
            src/codegen/jvm.cpp

LIB_OBJ  := $(LIB_SRC:src/%.cpp=build/%.o)
MAIN_OBJ := build/main.o

TEST_SRC   := tests/test.cpp
TEST_OBJ   := $(TEST_SRC:tests/%.cpp=build/tests/%.o)
TEST_BIN   := test.exe

DEPS := $(MAIN_OBJ:.o=.d) $(LIB_OBJ:.o=.d) $(TEST_OBJ:.o=.d)

all: $(TARGET)

$(TARGET): $(MAIN_OBJ) $(LIB_OBJ)
	$(CXX) $^ $(LDLIBS) -o $@

$(TEST_BIN): $(TEST_OBJ) $(LIB_OBJ)
	$(CXX) $^ $(LDLIBS) -o $@

build/%.o: src/%.cpp
	@mkdir -p $(dir $@)
	$(CXX) $(CXXFLAGS) $(CPPFLAGS) -c $< -o $@

build/tests/%.o: tests/%.cpp
	@mkdir -p $(dir $@)
	$(CXX) $(CXXFLAGS) $(CPPFLAGS) -c $< -o $@

test: $(TEST_BIN)
	./$(TEST_BIN)

clean:
	rm -rf build $(TARGET) $(TEST_BIN)

-include $(DEPS)

.PHONY: all clean test