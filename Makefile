CC        = cc
CFLAGS    = -Wall -Wextra -Werror
CFLAGS	+= -pthread

NAME      = codexion.out

SRCS      = coders/codexion.c \
			coders/parsing/parsing_flag.c coders/parsing/parsing_flag_help.c \
			coders/utils/ft_str_tolower.c coders/utils/ft_print_format.c coders/utils/time.c coders/utils/calloc.c \
			coders/coders/init_coders.c coders/coders/action_coders.c coders/coders/action_coders2.c coders/coders/destroy_coders_mutex.c \
			coders/scheduler/scheduler.c coders/scheduler/heap.c coders/scheduler/heap2.c coders/scheduler/request.c coders/scheduler/scheduler_help.c \
			coders/simulation/simulation.c coders/simulation/simulation_help.c\
			coders/monitor/monitor.c \
			coders/dongle/dongle.c
			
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

valgrind-datares:
	valgrind --tool=helgrind ./codexion.out 4 2 3 4 5 6 7 fifo

test:
	valgrind --track-origins=yes --leak-check=full -s ./codexion.out 4 800 200 200 200 3 50 fifo

.PHONY: all clean fclean re bonus norminette
