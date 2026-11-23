# ============================================================================ #
#                                    NAME                                      #
# ============================================================================ #

NAME = woody_woodpacker

# ============================================================================ #
#                               COLOR / DEBUG                                  #
# ============================================================================ #

LCYAN  = \033[1;36m
GREEN  = \033[0;32m
LGREEN = \033[1;32m
LRED   = \033[1;31m
RESET  = \033[0m
GRAY   = \033[90m
PURPLE = \033[0;35m
INFO     = $(LCYAN)/INFO/$(RESET)
CLEANING = $(LRED)[DELETING]$(RESET)
SUCCESS  = $(LGREEN)[SUCCESS]$(RESET)

# ============================================================================ #
#                               COMPILER / TOOLS                               #
# ============================================================================ #

CC          = cc
CFLAGS      = -Wall -Wextra -Werror -Iinclude -IOctoLIB/include

ASM         = nasm
ASMFLAGS    = -f bin

# ============================================================================ #
#                               DIRECTORIES                                    #
# ============================================================================ #

SRC_DIR	= ./src
OBJ_DIR	= obj
LIB_DIR	= OctoLIB/

# ============================================================================ #
#                               SOURCE FILES                                   #
# ============================================================================ #

SRCS := $(shell find $(SRC_DIR) -name "*.c")
OBJS := $(patsubst $(SRC_DIR)/%.c, $(OBJ_DIR)/%.o, $(SRCS))

LIB = $(LIB_DIR)libft.a

# === STUB (payload asm injecté dans la cible) ===
STUB_SRC = $(SRC_DIR)/stub.s
STUB_BIN = $(OBJ_DIR)/stub.bin
STUB_HDR = include/stub.h

# ============================================================================ #
#                                  RULES                                       #
# ============================================================================ #

# === all ===
all: $(NAME)

$(OBJ_DIR)/%.o: src/%.c | $(STUB_HDR)
	@mkdir -p $(dir $@)
	@$(CC) $(CFLAGS) -c $< -o $@

# === STUB : stub.s -> flat binary -> header embarquable ===
$(STUB_BIN): $(STUB_SRC)
	@mkdir -p $(dir $@)
	@printf "$(INFO) $(GREEN)Assembling stub$(RESET)\n"
	@$(ASM) $(ASMFLAGS) $< -o $@

$(STUB_HDR): $(STUB_BIN)
	@printf "$(INFO) $(GREEN)Generating $(STUB_HDR)$(RESET)\n"
	@printf '#pragma once\n#include <stddef.h>\n\nstatic const unsigned char g_stub[] = {\n' > $@
	@xxd -i < $< >> $@
	@printf '};\nstatic const size_t g_stub_size = sizeof(g_stub);\n' >> $@

# === LIB ===
$(LIB):
	@if [ -d ./$(LIB_DIR) ]; then \
		printf "$(INFO)$(PURPLE) Updating OctoLIB$(RESET)\n"; \
		cd $(LIB_DIR) && git fetch -q origin && git reset -q --hard origin/main; \
		printf "$(GREEN)SUCCESS\n"; \
	else \
		printf "$(INFO)$(PURPLE) Cloning lib...$(RESET)\n"; \
		git clone https://github.com/mkaliszc/OctoLIB.git; \
	fi
	@printf "$(INFO)$(PURPLE) Making Lib$(RESET)\n"
	@$(MAKE) -sC $(LIB_DIR)

# === BINARIES ===
$(NAME): $(LIB) $(STUB_HDR) $(OBJS)
	@printf "$(INFO) $(GREEN)Creating $(NAME)$(RESET)\n"
	@$(CC) $(CFLAGS) -o $(NAME) $(OBJS) $(LIB)
	@printf "$(SUCCESS)\n"

# === CLEAN ===
clean:
	@printf "$(CLEANING) $(GRAY)$(OBJ_DIR) in $(LIB_DIR) and local dir$(RESET)\n"
	@$(MAKE) clean -sC $(LIB_DIR)
	rm -rf $(OBJ_DIR)
	rm -f $(STUB_HDR)

fclean: clean
	@printf "$(CLEANING) $(GRAY)$(NAME), and Lib in $(LIB_DIR)$(RESET)\n"
	@$(MAKE) fclean -sC $(LIB_DIR)
	rm -f $(NAME)

re: fclean all

.PHONY: all clean fclean re
