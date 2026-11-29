NAME      = Gomoku

CXX       = c++
CXXFLAGS  = -std=c++17 -Wall -Wextra -Werror -O3
DEPFLAGS  = -MMD -MP

RAYLIB    ?= $(shell brew --prefix raylib 2>/dev/null)
INCLUDES  = -Iinclude -Isrc -Isrc/stub -isystem $(RAYLIB)/include
LDFLAGS   = -L$(RAYLIB)/lib -lraylib -pthread

SRCS      = src/main.cpp \
            src/ui/Game.cpp \
            src/ui/Renderer.cpp

SRCS     += $(wildcard src/core/*.cpp)
ifeq ($(wildcard src/core/Board.cpp),)
SRCS     += src/stub/core/Board.cpp
endif
ifeq ($(wildcard src/ai/Search.cpp),)
SRCS     += src/stub/ai/Search.cpp
endif

OBJ_DIR   = obj
OBJS      = $(SRCS:%.cpp=$(OBJ_DIR)/%.o)
DEPS      = $(OBJS:.o=.d)

all: $(NAME)

$(NAME): $(OBJS)
	$(CXX) $(CXXFLAGS) $(OBJS) $(LDFLAGS) -o $(NAME)

$(OBJ_DIR)/%.o: %.cpp
	@mkdir -p $(dir $@)
	$(CXX) $(CXXFLAGS) $(DEPFLAGS) $(INCLUDES) -c $< -o $@

clean:
	rm -rf $(OBJ_DIR)

fclean: clean
	rm -f $(NAME)

re: fclean all

-include $(DEPS)

.PHONY: all clean fclean re
