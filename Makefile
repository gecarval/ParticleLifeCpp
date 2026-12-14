#
# Particle Life
#

# Compiler settings
CXX := g++
AR := gcc-ar
CXXFLAGS := -Wall -Werror -Wextra -g -O3 -march=native -ffast-math \
            -ftree-vectorize -fopenmp -flto -std=c++20

# Project settings
NAME := particlelife
BUILD_DIR := build
OBJ_DIR := $(BUILD_DIR)/obj
UI_LIB := $(BUILD_DIR)/libui.a

# Debugger
DEBUG := valgrind --leak-check=full --show-leak-kinds=all \
         --track-origins=yes -s

# Directories
SRC_DIR := src
LIB_DIR := lib
CLASS_DIR := classes
CORE_DIR := $(CLASS_DIR)/core
GAME_DIR := $(CLASS_DIR)/game
UI_DIR := $(CLASS_DIR)/ui
INCLUDE_DIR := include

# UI library sources (reusable: depends only on core/ and raylib)
UI_LIB_SRC := $(CORE_DIR)/Object.cpp \
              $(UI_DIR)/Focus.cpp \
              $(UI_DIR)/UI.cpp \
              $(UI_DIR)/Button.cpp \
              $(UI_DIR)/Slider.cpp \
              $(UI_DIR)/Dropdown.cpp \
              $(UI_DIR)/FlexBox.cpp \
              $(UI_DIR)/ContextMenu.cpp \
              $(UI_DIR)/TabBar.cpp

# Game sources
GAME_SRC := $(GAME_DIR)/AttractionPattern.cpp \
            $(GAME_DIR)/SimulationSettings.cpp \
            $(GAME_DIR)/DisplaySettings.cpp \
            $(GAME_DIR)/Particle.cpp \
            $(GAME_DIR)/ParticleSprites.cpp \
            $(GAME_DIR)/SpatialGrid.cpp \
            $(GAME_DIR)/World.cpp \
            $(GAME_DIR)/GLFunctions.cpp \
            $(GAME_DIR)/GpuSimulation.cpp \
            $(GAME_DIR)/AttractionMatrix.cpp \
            $(GAME_DIR)/PanelBuilder.cpp \
            $(GAME_DIR)/CameraController.cpp \
            $(GAME_DIR)/Interface.cpp

SRC := $(SRC_DIR)/main.cpp

# Project headers
HEADERS := $(INCLUDE_DIR)/json.hpp \
		   $(INCLUDE_DIR)/raylib-cpp.hpp \
		   $(INCLUDE_DIR)/raylib.h \
		   $(INCLUDE_DIR)/raymath.h \
		   $(INCLUDE_DIR)/rlgl.h \
		   $(CORE_DIR)/Object.hpp \
		   $(GAME_DIR)/AttractionPattern.hpp \
		   $(GAME_DIR)/SimulationSettings.hpp \
		   $(GAME_DIR)/DisplaySettings.hpp \
		   $(GAME_DIR)/Particle.hpp \
		   $(GAME_DIR)/ParticleSprites.hpp \
		   $(GAME_DIR)/SpatialGrid.hpp \
		   $(GAME_DIR)/World.hpp \
		   $(GAME_DIR)/GLFunctions.hpp \
		   $(GAME_DIR)/GpuShaders.hpp \
		   $(GAME_DIR)/GpuSimulation.hpp \
		   $(UI_DIR)/Focus.hpp \
		   $(UI_DIR)/UI.hpp \
		   $(UI_DIR)/Button.hpp \
		   $(UI_DIR)/Slider.hpp \
		   $(UI_DIR)/Dropdown.hpp \
		   $(UI_DIR)/FlexBox.hpp \
		   $(UI_DIR)/ContextMenu.hpp \
		   $(UI_DIR)/TabBar.hpp \
		   $(GAME_DIR)/AttractionMatrix.hpp \
		   $(GAME_DIR)/PanelBuilder.hpp \
		   $(GAME_DIR)/CameraController.hpp \
		   $(GAME_DIR)/Interface.hpp

# Include paths
INC_FLAGS := -I$(CORE_DIR) \
             -I$(GAME_DIR) \
             -I$(UI_DIR) \
             -I$(INCLUDE_DIR)

# Libraries
LIBS := $(LIB_DIR)/libraylib.a -lGL -lm -lpthread -ldl -lrt -lX11 -latomic

# Object files with build directory
UI_LIB_OBJ := $(UI_LIB_SRC:%.cpp=$(OBJ_DIR)/%.o)
GAME_OBJ := $(GAME_SRC:%.cpp=$(OBJ_DIR)/%.o)
OBJS := $(SRC:%.cpp=$(OBJ_DIR)/%.o)

# Colors for output
RED := \033[0;31m
GREEN := \033[0;32m
YELLOW := \033[0;33m
NC := \033[0m

ECHO = echo -e

# Default target
.DEFAULT_GOAL := all

# Main targets
all: $(NAME)
	@$(ECHO) "$(GREEN)✓ Build complete: $(NAME)$(NC)"

$(NAME): $(GAME_OBJ) $(OBJS) $(UI_LIB)
	@$(ECHO) "$(YELLOW)Linking $(NAME)...$(NC)"
	@$(CXX) $(CXXFLAGS) $(GAME_OBJ) $(OBJS) $(UI_LIB) -o $@ $(LIBS)

# UI static library
ui: $(UI_LIB)
	@$(ECHO) "$(GREEN)✓ Build complete: $(UI_LIB)$(NC)"

$(UI_LIB): $(UI_LIB_OBJ)
	@$(ECHO) "$(YELLOW)Archiving $(UI_LIB)...$(NC)"
	@mkdir -p $(dir $@)
	@rm -f $@
	@$(AR) rcs $@ $(UI_LIB_OBJ)

# Compile project sources
$(OBJ_DIR)/%.o: %.cpp $(HEADERS)
	@$(ECHO) "$(YELLOW)Compiling $<...$(NC)"
	@mkdir -p $(dir $@)
	@$(CXX) $(CXXFLAGS) $(INC_FLAGS) -c $< -o $@

# Clean targets
clean:
	@$(ECHO) "$(RED)Cleaning object files...$(NC)"
	@rm -rf $(BUILD_DIR)

fclean: clean
	@$(ECHO) "$(RED)Cleaning executable...$(NC)"
	@rm -f $(NAME)

re: fclean all

# Utility targets
run: all
	@$(ECHO) "$(GREEN)Running $(NAME)...$(NC)"
	@./$(NAME)

debug: all
	@$(ECHO) "$(GREEN)Running $(NAME) with valgrind...$(NC)"
	@$(DEBUG) ./$(NAME)

# Show compilation commands (for debugging makefile)
verbose: CXXFLAGS += -v
verbose: re

# Help target
help:
	@$(ECHO) "Available targets:"
	@$(ECHO) "  all     - Build the project (default)"
	@$(ECHO) "  ui      - Build the UI static library ($(UI_LIB))"
	@$(ECHO) "  clean   - Remove object files"
	@$(ECHO) "  fclean  - Remove object files and executable"
	@$(ECHO) "  re      - Rebuild everything"
	@$(ECHO) "  run     - Build and run the project"
	@$(ECHO) "  debug   - Run with valgrind"
	@$(ECHO) "  verbose - Build with verbose compiler output"
	@$(ECHO) "  help    - Show this help message"

.PHONY: all ui clean fclean re run debug verbose help
