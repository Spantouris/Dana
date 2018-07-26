%{
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "stack.h"
#include "ast.h"
#include "symbol.h"

void yyerror (const char *msg);
int yylex(void);

extern int linenumber;

extern int offside;

ast t;
%}

%union{
	ast a;
	int n;
	char c;
	char* s;
	Type t;
	int ln;
	idSt id;
}

%token<ln> T_and "and"
%token<ln> T_as "as"
%token<ln> T_begin "begin"
%token<ln> T_break "break"
%token<ln> T_byte "byte"
%token<ln> T_continue "continue"
%token<ln> T_decl "decl"
%token<ln> T_def "def"
%token<ln> T_elif "elif"
%token<ln> T_else "else"
%token<ln> T_end "end"
%token<ln> T_exit "exit"
%token<ln> T_false "false"
%token<ln> T_if "if"
%token<ln> T_is "is"
%token<ln> T_int "int"
%token<ln> T_loop "loop"
%token<ln> T_not "not"
%token<ln> T_or "or"
%token<ln> T_ref "ref"
%token<ln> T_return "return"
%token<ln> T_skip "skip"
%token<ln> T_true "true"
%token<ln> T_var "var"
%token<id> T_id
%token<n> T_number
%token<c> T_const
%token<s> T_string
%token<ln> T_lessEqual
%token<ln> T_greaterEqual
%token<ln> T_diff
%token<ln> T_assign
%token T_autoEnd "auto_end"

%token<ln> '+'
%token<ln> '-'
%token<ln> '*'
%token<ln> '/'
%token<ln> '%'
%token<ln> '!'
%token<ln> '&'
%token<ln> '|'
%token<ln> '<'
%token<ln> '>'
%token<ln> '='

%left "or"
%left "and"
%nonassoc "not"
%nonassoc '=' T_diff T_lessEqual '<' '>' T_greaterEqual
%left '+' '-' '|'
%left '*' '/' '%' '&'
%nonassoc UMINUS UPLUS UNOT

%expect 1

%type<a> program
%type<a> func-def
%type<a> block
%type<a> statements
%type<a> stmt
%type<a> expr
%type<a> cond
%type<a> l-value
%type<a> elseif
%type<a> elseblock
%type<a> local-def
%type<a> local
%type<a> var-def
%type<t> data-type
%type<a> mulId
%type<a> type
%type<a> intconst
%type<a> header
%type<a> fpar
%type<a> fpar-def
%type<a> func-decl
%type<a> fpar-type
%type<a> func-call
%type<a> proc-call
%type<a> kommaexpr

%%

program:
	func-def 						{t = $$ = $1;}
;

func-def:
	"def" header local-def block	{$$ = ast_fdef($2,$3,$4,$1);}
;

header:
	T_id										{$$ = ast_header($1,typeVoid,NULL);}
	| T_id "is" data-type		{$$ = ast_header($1,$3,NULL);}
	| T_id "is" data-type ':' fpar		{$$ = ast_header($1,$3,$5);}
	| T_id ':' fpar					{$$ = ast_header($1,typeVoid,$3);}
;

fpar:
	fpar-def 								{$$ = ast_fpar($1,NULL);}
	| fpar-def ',' fpar			{$$ = ast_fpar($1,$3);}
;

fpar-def:
	mulId "as" fpar-type		{$$ = ast_var($1,$3,$2);}
;

mulId:
	T_id 						{$$ = ast_idseq($1,NULL);}
	| T_id mulId		{$$ = ast_idseq($1,$2);}
;

data-type:
	"int"						{$$ = typeInteger; }
	| "byte"				{$$ = typeChar; }
;

type:
	data-type intconst	{$$ = ast_type($1,$2);}
;

intconst:
	%empty							{$$ = NULL; }
	| '[' T_number ']' intconst		{$$ = ast_array($2,$4);}
;

fpar-type:
	type						{$$ = ast_ftype($1,0,NULL,NULL);}
	| "ref" data-type  {$$ = ast_ftype(NULL,1,$2,NULL);}
	| data-type '[' ']' intconst	{$$ = ast_ftype(NULL,0,$1,$4);}
;

local-def:
	%empty							{$$ = NULL;}
	| local local-def		{$$ = ast_seq($1,$2);}
;

local:
	func-def 						{$$ = $1;}
	| func-decl					{$$ = $1;}
	| var-def						{$$ = $1;}

func-decl:
	"decl" header				{$$ = ast_decl($2, $1);}
;

var-def:
	"var" mulId "is" type 	{$$ = ast_var($2,$4,$1);}
;

stmt:
	"skip"											{$$ = NULL;}
	| l-value T_assign expr			{$$ = ast_assign($1, $3,$2);}
	| proc-call								{$$=$1;}
	| "exit"									{$$ = ast_exit($1);}
	| "return" ':' expr				{$$ = ast_return($3,$1);}
	| "if" cond ':' block elseif elseblock {$$ = ast_if($2,$4,$5,$6,$1);}
	| "loop" ':' block				{ $$ = ast_loop(NULL,$3,$1); }
	| "loop" T_id ':' block		{ $$ = ast_loop($2,$4,$1); }
	| "break"									{ $$ = ast_break(NULL,$1); }
	| "break" ':' T_id				{ $$ = ast_break($3,$1); }
	| "continue"							{ $$ = ast_continue(NULL,$1); }
	| "continue" ':' T_id			{ $$ = ast_continue($3,$1); }
;

elseif:
	%empty														{ $$ = NULL; }
	| "elif" cond ':' block elseif		{ $$ = ast_elif($2,$4,$5,$1); }
;

elseblock:
	%empty														{ $$ = NULL; }
	| "else" ':' block								{ $$ = $3; }
;

statements:
	stmt 										{$$ = $1;}
	| stmt statements				{$$ = ast_seq($1 , $2);}
;

block:
	"begin" statements "end"		{$$ = $2;}
	| statements "auto_end"			{$$ = $1;}
;

proc-call:
	T_id										{ $$=ast_proccall($1,NULL);}
	| T_id ':' kommaexpr		{ $$=ast_proccall($1,$3);}
;

kommaexpr:
	expr										{$$ = ast_kommaexpr($1,NULL);}
	|expr ',' kommaexpr			{$$ = ast_kommaexpr($1,$3);}
;

func-call:
	T_id '(' ')'							{ $$=ast_funccall($1,NULL);}
	| T_id '(' kommaexpr ')' 	{ $$=ast_funccall($1,$3);}
;

l-value:
	T_id 					{ $$= ast_id($1);}
	| T_string 		{ $$= ast_string($1); }
	| l-value '[' expr ']' {$$ = ast_arrayl($1,$3); }
;

expr:
	T_number			{ $$=ast_number($1,typeInteger); }
	| T_const			{ $$=ast_const($1,typeChar); }
	| l-value			{ $$= $1; }
	| '(' expr ')'		{ $$=$2; }
	| func-call				{ $$ = $1; }
	| expr '+' expr		{$$=ast_op(PLUS,$1,$3,$2);}
	| expr '-' expr		{$$=ast_op(MINUS,$1,$3,$2);}
	| expr '*' expr		{$$=ast_op(MULT,$1,$3,$2);}
	| expr '/' expr		{$$=ast_op(DIV,$1,$3,$2);}
	| expr '%' expr		{$$=ast_op(MOD,$1,$3,$2);}
	| "true"					{$$=ast_const('\x01',typeBoolean);}
	| "false"					{$$=ast_const('\0',typeBoolean);}
	| expr '&' expr		{$$=ast_op(LAND,$1,$3,$2);}
	| expr '|' expr		{$$=ast_op(LOR,$1,$3,$2);}
	| '-' expr  %prec UMINUS  { $$ = ast_op(UMIN,ast_number(0,typeInteger),$2,$1); }
	| '+' expr  %prec UPLUS { $$ = ast_op(UPL,ast_number(0,typeInteger),$2,$1); }
	| '!' expr  %prec UNOT  { $$ = ast_op(LNOT,$2,NULL,$1); }
;

cond:
	expr { $$ = $1; }
	| '(' cond ')'  { $$ = $2; }
	| "not" cond   { $$ = ast_op(NOT,$2,NULL,$1); }
	| cond "and" cond { $$ = ast_op(AND,$1,$3,$2); }
	| cond "or" cond { $$ = ast_op(OR,$1,$3,$2); }
	| expr '=' expr  { $$ = ast_op(EQ,$1,$3,$2); }
	| expr '<' expr		{$$=ast_op(LT,$1,$3,$2);}
	| expr '>' expr  { $$ = ast_op(GT,$1,$3,$2); }
	| expr T_greaterEqual expr  { $$ = ast_op(GE,$1,$3,$2); }
	| expr T_lessEqual expr { $$ = ast_op(LE,$1,$3,$2); }
	| expr T_diff expr  { $$ = ast_op(NE,$1,$3,$2); }
;


%%

void yyerror (const char *msg) {
  fprintf(stderr, "Zds error: %s\n", msg);
  fprintf(stderr, "Aborting, I've had enough with line %d...\n",linenumber);
  exit(1);
}

// const char * filename;

int main(int argc, char *argv[])
{
	// filename = malloc(sizeof(strlen(argv[0])));

	// printf("%s",argv[2]);

	// strcpy(filename,argv[0]);

	init();
	push(0);

	for(int i=1;i<argc; i++)
	{
		if(strcmp(argv[i],"-l")==0)
		{
			offside = 1;
		}
	}

	if (yyparse()) return 1;
	// printf("Parsing was successful.\n");
	initSymbolTable(997);
	ast_sem(t,NULL,NULL);
	// printf("Semantic was successful.\n");
	ast_llvm(t);
	//ast_run(t);
	destroySymbolTable();
	// printf("LLVM was successful.\n");
	return 0;
}
