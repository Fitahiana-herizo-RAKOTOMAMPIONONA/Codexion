GCC = cc
FLAGS = -Wall -Werror -Wextra -pthread
FILES = codexion.c
DIRECTORY = /coders

$(ALL):
	ls

all:
	$(GCC) $(FLAGS) -c $(FILES)

clean:
	rm -rf *.o

fclean: clean
	rm -rf *.out

bonus:
	echo ${DIRECTORY}

norminette:
	norminette ${FILES}

re: fclean all