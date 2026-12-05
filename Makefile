ARGS := $(wordlist 2,$(words $(MAKECMDGOALS)),$(MAKECMDGOALS))


NAME      = Gomoku

CXX       = c++
CXXFLAGS  = -std=c++17 -Wall -Wextra -Werror -O3
DEPFLAGS  = -MMD -MP

RAYLIB    ?= $(if $(wildcard lib/raylib/include/raylib.h),lib/raylib,$(shell brew --prefix raylib 2>/dev/null))

INCLUDES  = -IMandatory/include -IMandatory/src -IMandatory/src/stub -isystem $(RAYLIB)/include
LDFLAGS = -L$(RAYLIB)/lib -Wl,-rpath,'$$ORIGIN/lib/raylib/lib' -lraylib -lGL -lm -lpthread -ldl -lrt -lX11
SRCS      = Mandatory/src/main.cpp \
            Mandatory/include/Types.cpp \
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



commit:
	@if [ -z "$(ARGS)" ]; then echo "Error: Missing commit message. Usage: make commit 'your message'"; exit 1; fi
	cp .env .env.example || true
	git add .
	git status
	@printf "Do you want to commit? [y/N] " && read ans && [ $${ans:-N} = y ]
	git commit -m "$(ARGS)"

push: commit
	@printf "Do you want to push? [y/N] " && read ans && [ $${ans:-N} = y ]
	git push




.PHONY: all clean fclean re