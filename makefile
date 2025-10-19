# **************************************************************************** #
#                                                                              #
#                                                         :::      ::::::::    #
#    makefile                                           :+:      :+:    :+:    #
#                                                     +:+ +:+         +:+      #
#    By: yuliano <yuliano@student.42.fr>            +#+  +:+       +#+         #
#                                                 +#+#+#+#+#+   +#+            #
#    Created: 2025/10/18 12:51:33 by yuliano           #+#    #+#              #
#    Updated: 2025/10/19 00:47:22 by yuliano          ###   ########.fr        #
#                                                                              #
# **************************************************************************** #

NAME = exe
OBJ_DIR = ./obj
SRC_DIR = ./src
CFLAGS = -Wall -Wextra -Werror -I./ -I./mlx
LIBS = ./mlx/libmlx.a -lX11 -lXext -lm

OBJS = $(OBJ_DIR)/frame.o

all: libs $(NAME)
	
# Compila o recompila la libft
libs:
	@make -C mlx

# Compila el programa principal
$(NAME): $(OBJS)
	gcc $(CFLAGS) $(OBJS) $(LIBS) -o $(NAME)
	@echo "✅ DONE"

# Compila los archivos .c a .o
$(OBJ_DIR)/%.o: $(SRC_DIR)/%.c
	@mkdir -p $(OBJ_DIR)
	gcc -c $(CFLAGS) $< -o $@

# Limpieza de archivos objeto
clean:
	@make clean -C mlx
	rm -fr $(OBJ_DIR)

fclean: clean
	@make clean -C mlx
	rm -f mlx/libmlx.a
	rm -f $(NAME)
	@echo "✅ CLEAN DONE"


# Reconstrucción completa
re: fclean all

.PHONY: all clean fclean