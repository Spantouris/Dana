.PHONY: clean distclean default

CFLAGS=-Wall `llvm-config --cflags`
CXXFLAGS =-Wall -g -std=c++11 `llvm-config --cxxflags`
LDFLAGS=`llvm-config --ldflags --system-libs --libs all`

default: zds

lexer.c: lexer.l
	flex -s -o lexer.c lexer.l

lexer.o: lexer.c parser.h

parser.h parser.c: parser.y
	bison -dv -o parser.c parser.y

*.o: *.c
	$(CC) $(CFLAGS) -c $<

zds: lexer.o parser.o stack.o ast.o error.o general.o symbol.o
	$(CXX) $(CXXFLAGS) $(LDFLAGS) -o zds $^  -lfl

clean:
	$(RM) lexer.c parser.c parser.h parser.output *.o

distclean: clean
	$(RM) zds
