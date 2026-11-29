SRC := $(filter-out test.c, $(wildcard *.c))
OBJ := $(SRC:.c=.o)

s2html: $(OBJ)
	gcc -o $@ $^

clean:
	rm -f *.exe *.o s2html