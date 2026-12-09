# **************************************************************************** #
#                                                                              #
#                                                         :::      ::::::::    #
#    Makefile                                           :+:      :+:    :+:    #
#                                                     +:+ +:+         +:+      #
#    By: malhassa <malhassa@student.42.fr>          +#+  +:+       +#+         #
#                                                 +#+#+#+#+#+   +#+            #
#    Created: 2026/07/25 00:00:00 by mohamed           #+#    #+#              #
#    Updated: 2026/09/16 14:17:48 by malhassa         ###   ########.fr        #
#                                                                              #
# **************************************************************************** #

NAME = cub3D
BUILD_DIR = obj/cmake
CMAKE ?= cmake

all:
	@command -v $(CMAKE) >/dev/null || { echo "CMake is required. See README.md for setup." >&2; exit 1; }
	$(CMAKE) -S . -B $(BUILD_DIR) $(CMAKE_ARGS)
	+$(CMAKE) --build $(BUILD_DIR) --target $(NAME)
	cp $(BUILD_DIR)/$(NAME) $(NAME)

clean:
	@if [ -f "$(BUILD_DIR)/CMakeCache.txt" ]; then $(CMAKE) --build $(BUILD_DIR) --target clean; fi

fclean: clean
	rm -f $(NAME)

re: fclean
	+$(MAKE) all

.PHONY: all clean fclean re
