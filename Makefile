NAME      = Gomoku

CXX       = c++
CXXFLAGS  = -std=c++17 -Wall -Wextra -Werror -O3
DEPFLAGS  = -MMD -MP

# Use local bundled raylib first; fall back to Homebrew if available
RAYLIB    ?= $(if $(wildcard lib/raylib/include/raylib.h),lib/raylib,$(shell brew --prefix raylib 2>/dev/null))

INCLUDES  = -IMandatory/include -IMandatory/src -IMandatory/src/stub -isystem $(RAYLIB)/include
LDFLAGS = -L$(RAYLIB)/lib -Wl,-rpath,'$$ORIGIN/lib/raylib/lib' -lraylib -lGL -lm -lpthread -ldl -lrt -lX11
SRCS      = Mandatory/src/main.cpp \
            Mandatory/src/ui/Game.cpp \
            Mandatory/src/ui/Renderer.cpp

ifeq ($(wildcard Mandatory/src/core/Board.cpp),)
SRCS     += Mandatory/src/stub/core/Board.cpp
else
SRCS     += Mandatory/src/core/Board.cpp
endif

ifeq ($(wildcard Mandatory/src/ai/Search.cpp),)
SRCS     += Mandatory/src/stub/ai/Search.cpp
else
SRCS     += Mandatory/src/ai/Search.cpp
endif

OBJ_DIR   = Mandatory/obj
OBJS      = $(SRCS:%.cpp=$(OBJ_DIR)/%.o)
DEPS      = $(OBJS:.o=.d)

all: $(NAME)

$(NAME): $(OBJS)
	@echo "Linking..."
	@$(CXX) $(CXXFLAGS) $(OBJS) $(LDFLAGS) -o $(NAME)

$(OBJ_DIR)/%.o: %.cpp
	@echo "Compiling $<..."
	@mkdir -p $(dir $@)
	@$(CXX) $(CXXFLAGS) $(DEPFLAGS) $(INCLUDES) -c $< -o $@

clean:
	@echo "deleting object files..."
	@rm -rf $(OBJ_DIR)
	@echo "Done."

fclean: clean
	@echo "fully cleaning..."
	@rm -f $(NAME)
	@echo "Done."

re: fclean all

-include $(DEPS)

.PHONY: all clean fclean re