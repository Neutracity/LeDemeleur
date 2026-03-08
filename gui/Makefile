CC = gcc
CFLAGS = -Wall -Wextra -Wno-unused   $(shell pkg-config --cflags gtk+-3.0) -O3
SRC = main.c ../lr/network.c ../lr/matrix.c ../lr/letter_recognition.c ../preprocessing/preprocessing.c ../rcg/rcg.c ../solver/solver.c
LIBS   = $(shell pkg-config --libs gtk+-3.0) -lm
OBJ = $(SRC:.c=.o)
EXEC = main

all : $(EXEC)

$(EXEC) : $(OBJ)
	$(CC) $(CFLAGS) -o $@ $^ $(LIBS)

clean:
	rm -f $(OBJ) $(EXEC)

re : clean all
