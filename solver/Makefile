CC = gcc
CFLAGS = -Wall -Wextra -Wno-unused -fsanitize=address -lpthread
SRC = solver.c
OBJ = $(SRC:.c=.o)
EXEC = solver

all : $(EXEC)

$(EXEC) : $(OBJ)
	$(CC) $(CFLAGS) -o $@ $^

clean:
	rm -f $(OBJ) $(EXEC)

re : clean all
