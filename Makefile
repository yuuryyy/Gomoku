NAME        = Gomoku

CXX         = c++
CXXFLAGS    = -std=c++17 -Wall -Wextra -Werror -O3
DEPFLAGS    = -MMD -MP

# ---------------------------------------------------------------------------
# Sources
# ---------------------------------------------------------------------------
SRC_DIR     = Mandatory/src
SRCS        = $(SRC_DIR)/main.cpp \
              $(SRC_DIR)/core/Board.cpp \
              $(SRC_DIR)/ai/Evaluator.cpp \
              $(SRC_DIR)/ai/MoveGen.cpp \
              $(SRC_DIR)/ai/Search.cpp \
              $(SRC_DIR)/ui/Audio.cpp \
              $(SRC_DIR)/ui/Game.cpp \
              $(SRC_DIR)/ui/Renderer.cpp \
              $(SRC_DIR)/ui/Theme.cpp

OBJ_DIR     = Mandatory/obj
OBJS        = $(SRCS:$(SRC_DIR)/%.cpp=$(OBJ_DIR)/%.o)
DEPS        = $(OBJS:.o=.d)

# ---------------------------------------------------------------------------
# raylib (graphics library)
#   1. on macOS               -> Homebrew's raylib (brew install raylib),
#                                because lib/raylib/lib holds Linux binaries
#   2. lib/raylib/lib exists  -> use the local copy (headers + library)
#   3. otherwise              -> `make` downloads and builds raylib 5.5 into
#                                lib/raylib (needs git and an internet access)
# ---------------------------------------------------------------------------
UNAME       := $(shell uname -s)
RAYLIB_LOCAL = lib/raylib
RAYLIB_REPO  = https://github.com/raysan5/raylib.git
RAYLIB_TAG   = 5.5

ifeq ($(UNAME),Darwin)
    RAYLIB = $(shell brew --prefix raylib 2>/dev/null)
endif
ifeq ($(RAYLIB),)
    ifneq ($(wildcard $(RAYLIB_LOCAL)/lib),)
        RAYLIB = $(RAYLIB_LOCAL)
    endif
endif
ifeq ($(RAYLIB),)
    RAYLIB     = $(RAYLIB_LOCAL)
    RAYLIB_DEP = $(RAYLIB_LOCAL)/lib/libraylib.a
endif

INCLUDES    = -IMandatory/include -I$(SRC_DIR) -isystem $(RAYLIB)/include

ifeq ($(UNAME),Darwin)
    LDLIBS  = -L$(RAYLIB)/lib -lraylib -framework OpenGL -framework Cocoa \
              -framework IOKit -framework CoreVideo -pthread
    RPATH   = -Wl,-rpath,$(RAYLIB)/lib
else
    LDLIBS  = -L$(RAYLIB)/lib -lraylib -lGL -lm -lpthread -ldl -lrt -lX11
    RPATH   = -Wl,-rpath,'$$ORIGIN/$(RAYLIB_LOCAL)/lib'
endif

# ---------------------------------------------------------------------------
# Rules
# ---------------------------------------------------------------------------
all: $(NAME)

$(NAME): $(OBJS)
	$(CXX) $(CXXFLAGS) $(OBJS) $(LDLIBS) $(RPATH) -o $(NAME)

# raylib must exist before compiling (order-only: never causes a rebuild).
$(OBJ_DIR)/%.o: $(SRC_DIR)/%.cpp | $(RAYLIB_DEP)
	@mkdir -p $(dir $@)
	$(CXX) $(CXXFLAGS) $(DEPFLAGS) $(INCLUDES) -c $< -o $@

$(RAYLIB_LOCAL)/lib/libraylib.a:
	@echo "raylib not found: building raylib $(RAYLIB_TAG) in $(RAYLIB_LOCAL)"
	rm -rf $(RAYLIB_LOCAL)/src-build
	git clone --depth 1 --branch $(RAYLIB_TAG) $(RAYLIB_REPO) $(RAYLIB_LOCAL)/src-build
	$(MAKE) -C $(RAYLIB_LOCAL)/src-build/src PLATFORM=PLATFORM_DESKTOP RAYLIB_LIBTYPE=STATIC
	mkdir -p $(RAYLIB_LOCAL)/lib $(RAYLIB_LOCAL)/include
	cp $(RAYLIB_LOCAL)/src-build/src/libraylib.a $(RAYLIB_LOCAL)/lib/
	cp $(RAYLIB_LOCAL)/src-build/src/raylib.h $(RAYLIB_LOCAL)/src-build/src/raymath.h \
	   $(RAYLIB_LOCAL)/src-build/src/rlgl.h $(RAYLIB_LOCAL)/include/
	rm -rf $(RAYLIB_LOCAL)/src-build

clean:
	rm -rf $(OBJ_DIR)

fclean: clean
	rm -f $(NAME)

re: fclean all

-include $(DEPS)

.PHONY: all clean fclean re
