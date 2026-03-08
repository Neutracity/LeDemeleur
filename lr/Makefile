CC = gcc
CFLAGS = -Wall -Wextra -Wno-unused -lm -fsanitize=address -g $(shell pkg-config --cflags gdk-pixbuf-2.0) -O3 
SRC = letter_recognition.c network.c matrix.c main.c
LIBS   = $(shell pkg-config --libs gdk-pixbuf-2.0)
OBJ = $(SRC:.c=.o)
EXEC = letter_recognition

all : $(EXEC)

$(EXEC) : $(OBJ)
	$(CC) $(CFLAGS) -o $@ $^ $(LIBS)

clean:
	rm -f $(OBJ) $(EXEC)

re : clean all
