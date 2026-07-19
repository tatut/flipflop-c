debug: aoc.c aoc.h main.c
	cc $$(pkg-config raylib --cflags --libs) -DDEBUG -fsanitize=address -gdwarf -O0 -o debug main.c aoc.c -lm

example: aoc.c aoc.h main.c
	cc -fsanitize=address -gdwarf -O0 -DEXAMPLE -o example main.c aoc.c -lm

main: aoc.c aoc.h main.c
	cc -O3 -o main main.c aoc.c -lm
