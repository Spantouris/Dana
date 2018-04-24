.PHONY: clean distclean default

export PATH := /usr/local/opt/llvm/bin:$(PATH)

CFLAGS=-g -Wall `llvm-config --cflags`
LDFLAGS= `llvm-config --cxxflags --ldflags --system-libs --libs all`

default: zds

lexer.cpp: lexer.l
	flex -s -o lexer.cpp lexer.l

lexer.o: lexer.cpp parser.hpp

parser.hpp parser.cpp: parser.y
	bison -dv -o parser.cpp parser.y

*.o: *.cpp
	$(CXX) $(CFLAGS) -c $<

zds: lexer.o parser.o stack.o ast.o error.o general.o symbol.o
	$(CXX) $^ $(LDFLAGS) -o zds -lfl

clean:
	$(RM) lexer.cpp parser.cpp parser.hpp parser.output *.o

distclean: clean
	$(RM) zds
