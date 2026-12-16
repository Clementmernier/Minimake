hello = gcc
all: minimake.c
	gcc minimake.c -o minimake -Wall -Wextra -fsanitize=address -g

