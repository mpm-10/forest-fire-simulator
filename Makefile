TARGET = forest-fire-simulator
CXX = g++
CXXFLAGS = -Wall -Wextra -pthread -lm -O2 -Iinclude -fconcepts

SRC_DIR = src
OBJ_DIR = build
BIN_DIR = bin

ifeq ($(OS),Windows_NT)
    RM = rmdir /S /Q
    MKDIR = mkdir
    EXE = .exe
else
    RM = rm -rf
    MKDIR = mkdir -p
    EXE =
endif

SRC = $(wildcard $(SRC_DIR)/*.cpp)
OBJ = $(patsubst $(SRC_DIR)/%.cpp,$(OBJ_DIR)/%.o,$(SRC))
OUT = $(BIN_DIR)/$(TARGET)$(EXE)

all: $(OUT)

$(OUT): $(OBJ)
	@$(MKDIR) $(BIN_DIR)
	@$(CXX) $(OBJ) -o $@

$(OBJ_DIR)/%.o: $(SRC_DIR)/%.cpp
	@$(MKDIR) $(OBJ_DIR)
	@$(CXX) $(CXXFLAGS) -c $< -o $@

clean:
	@$(RM) $(OBJ_DIR)
	@$(RM) $(BIN_DIR)

.PHONY: all clean
