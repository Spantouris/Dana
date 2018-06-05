#ifndef __AST_H__
#define __AST_H__

#include "symbol.h"
#include <llvm-c/Core.h>


typedef enum
{
	AND,BREAK,CONTINUE,DECL,DEF,ELIF,EXIT,IF,LOOP,IDSEQ,
	NOT,OR,RETURN,VAR,ID,NUMBER,CONSTANT,STRING,LE,GE,NE,ASSI,
	LT,GT,EQ,PLUS,MINUS,MULT,DIV,MOD,SEQ,LAND,LOR,LNOT,UMIN,UPL,
	ARRAY,TYPE,HEADER,FPAR,FTYPE,FUNCCALL,PROCCALL,KOMMA,ARRAYL
} Command;

typedef struct id_val
{
	char* s;
	int ln;
} *idSt;

typedef struct listOfRefs
{
  LLVMValueRef value;
  struct listOfRefs* prev;
}*loRefs;

typedef struct callprocLLVM
{
  LLVMValueRef value;

  struct callprocLLVM *next;
}*CallLLVM;

typedef struct ast_node
{
	Command k;
	int linenumber;
	union{
		struct
		{
			int num;
			Type t;
		}number;

		struct
		{
			int num;
			struct ast_node *right;
		}array;

		struct
		{
			Type t;
			struct ast_node *right;
		}type;

		struct
		{
			char ch;
			Type t;
		}constant;

		struct
		{
			char* st;
			Type t;
		}string,ucontinue,ubreak;

		struct
		{
			char* id;
			Type t;
			struct ast_node *right;
		}idseq,decl;

		struct
		{
			char* id;
			Type t;
		}identifier;

		struct
		{
			Type t;
			struct ast_node *left, *right;
		}arrayl;

		struct
		{
			Type t;
			struct ast_node *left, *right;
			int isRef;
		}block;

		struct
		{
			Type t;
			int ref;
			struct ast_node *ty,*right;
		}ftype;

		struct
		{
			struct ast_node *cond,*block,*elseif,*elseb;
		}uif;

		struct
		{
			char* id;
			struct ast_node* block;
		}loop,proccall;

		struct
		{
			struct ast_node *cond,*block,*next;
		}elif;

		struct
		{
			char* s;
			Type t;
			int numVars;
			struct ast_node *header,*local,*block;
		}def;

		struct
		{
			struct ast_node *right;
		}ret;

		struct
		{
			char* s;
			Type t;
			struct ast_node *fpar;
		}header,funccall;

	}u;
} *ast;

ast ast_fdef(ast header,ast local, ast block,int line);
ast ast_decl(ast header, int line);
ast ast_header(idSt s,Type t,ast fpar);
ast ast_fpar(ast l,ast r);
ast ast_ftype(ast ty,int ref,Type t,ast r);
ast ast_funccall(idSt s,ast r);
ast ast_proccall(idSt s,ast r);
ast ast_kommaexpr(ast l,ast r);
ast ast_return(ast r,int line);

ast ast_op(Command op,ast l,ast r,int line);

ast ast_number(int n,Type t);
ast ast_const(char c,Type t);
ast ast_string(char* s);
ast ast_arrayl(ast l,ast r);
ast ast_id(idSt s);

ast ast_seq(ast l, ast r);
ast ast_var(ast l, ast r,int line);
ast ast_type(Type t,ast r);
ast ast_idseq(idSt s,ast r);
ast ast_array(int n,ast r);

ast ast_loop(idSt s, ast block,int line);
ast ast_break(idSt s,int line);
ast ast_continue(idSt s,int line);
ast ast_if (ast cond, ast block, ast elseif, ast elseb,int line);
ast ast_elif(ast cond,ast block, ast nexts,int line);
ast ast_assign (ast l, ast r,int line);
ast ast_exit(int line);

SymbolEntry * lookup(char * s);
SymbolEntry * lookupFunc(char * s);
int ast_run(ast t);
void ast_sem(ast t,SymbolEntry* currentParameter,SymbolEntry* lastParameter);
LLVMValueRef ast_compile(ast t, LLVMBasicBlockRef afterBlock, LLVMBasicBlockRef elseBlock, loRefs prevArray, CallLLVM func_args);
void ast_llvm(ast t);

#endif
