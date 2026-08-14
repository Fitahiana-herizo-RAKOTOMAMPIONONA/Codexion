CC        = cc
CFLAGS    = -Wall -Wextra -Werror
# CFLAGS += -pthread

NAME      = codexion.out

SRCS      = coders/codexion.c \
			coders/flag/parsing_flag.c \
			coders/utils/ft_str_tolower.c
OBJS      = $(SRCS:.c=.o)

DIRECTORY ?= .

all: $(NAME)

$(NAME): $(OBJS)
	$(CC) $(CFLAGS) $(OBJS) -o $(NAME)

%.o: %.c
	$(CC) $(CFLAGS) -c $< -o $@

clean:
	rm -f $(OBJS)

fclean: clean
	rm -f $(NAME)

re: fclean all

norminette:
	norminette $(SRCS)

.PHONY: all clean fclean re bonus norminette
