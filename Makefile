CXX      := g++
CXXFLAGS := -std=c++17 -Wall -Wextra -Wno-switch -O2 -g
CPPFLAGS := -Iinclude -Iinclude/lexer -Iinclude/parser -Iinclude/parser/ASTNodes -Iinclude/semantic_analyzer -MMD -MP

TARGET   := compiler.exe

LIB_SRC  := src/lexer/lexer.cpp \
            src/parser/tokenParser.cpp \
            src/parser/tokenVector.cpp \
            src/parser/ASTNodes/BaseNode.cpp \
            src/parser/ASTNodes/BoolExprNodes.cpp \
            src/parser/ASTNodes/ExprNodes.cpp \
            src/parser/ASTNodes/StatementNodes.cpp \
            src/parser/ASTNodes/TopLevelNodes.cpp \
            src/parser/ASTNodes/TypeNodes.cpp \
            src/semantic_analyzer/analyzer.cpp

LIB_OBJ  := $(LIB_SRC:src/%.cpp=build/%.o)
MAIN_OBJ := build/main.o

# Пути к тестам
TEST_SRC   := tests/test.cpp
TEST_OBJ   := $(TEST_SRC:tests/%.cpp=build/tests/%.o)
TEST_BIN   := test.exe

# Файлы зависимостей (.d)
DEPS := $(MAIN_OBJ:.o=.d) $(LIB_OBJ:.o=.d) $(TEST_OBJ:.o=.d)

all: $(TARGET)

# Сборка основного компилятора
$(TARGET): $(MAIN_OBJ) $(LIB_OBJ)
	$(CXX) $^ -o $@

$(TEST_BIN): $(TEST_OBJ) $(LIB_OBJ)
	$(CXX) $^ -o $@

# Правила компиляции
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