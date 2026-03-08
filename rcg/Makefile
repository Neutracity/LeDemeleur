all: rcg.c
	gcc main.c rcg.c -Wall -Wextra -g -fsanitize=address `pkg-config --cflags --libs gtk+-3.0` -lm -o rcg

test: rcg_test.c
	gcc rcg_test.c -Wall -Wextra -Werror -g -fsanitize=address `pkg-config --cflags --libs gtk+-3.0` -lm -o rcg_test

clean:
	rm -f rcg a.out rcg_test letters/*
