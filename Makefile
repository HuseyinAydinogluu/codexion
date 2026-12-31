NAME	= codexion
CC		= cc
CFLAGS	= -Wall -Wextra -Werror -pthread -Iheader

SRCS	= src/main.c \
		  src/parser.c \
		  src/time.c \
		  src/heap_utils.c \
		  src/heap.c \
		  src/init.c \
		  src/log.c \
		  src/dongle.c \
		  src/monitoring.c \
		  src/coder.c

OBJS	= $(SRCS:.c=.o)

all: $(NAME)

$(NAME): $(OBJS)
	$(CC) $(CFLAGS) $(OBJS) -o $(NAME)

src/%.o: src/%.c header/codexion.h
	$(CC) $(CFLAGS) -c $< -o $@

clean:
	rm -f $(OBJS)

fclean: clean
	rm -f $(NAME)

re: fclean all

.PHONY: all clean fclean re
