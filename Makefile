.PHONY: clean distclean default

CC=gcc
CFLAGS=-Wall

default: zds

lexer.c: lexer.l
	flex -s -o lexer.c lexer.l

lexer.o: lexer.c parser.h

parser.h parser.c: parser.y
	bison -dv -o parser.c parser.y

zds: lexer.o parser.o stack.o ast.o error.o general.o symbol.o
	$(CC) $(CFLAGS) -o zds $^ -lfl

clean:
	$(RM) lexer.c parser.c parser.h parser.output *.o

distclean: clean
	$(RM) zds
