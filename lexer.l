%{
#include "ast.h"
#include "parser.h"
#include "stack.h"

#define T_eof 0

extern int end;

int linenumber = 1; //Counting Lines

int curComments = 0; //Count of nested comments

int offside= 0; //Using offside rule if 1

int spaces= 0;	//Counting Spaces

int inside = 0; //Counting Autoends to send

void yyerror (const char *msg);

int sentAutoEnd();
char* regexString(char*);

%}

L [A-Za-z]
D [0-9]
W [ \t\r]
H [a-fA-F0-9]

%x COMMENT
%x SINGLECOMMENT
%x NEWLINE

%%

"and"	    { yylval.ln = linenumber; return T_and; }
"as"        { yylval.ln = linenumber; return T_as; }
"begin"     { if(offside==1){ yyerror("Using offside rule"); }else{ yylval.ln = linenumber; return T_begin; }}
"break"     { yylval.ln = linenumber; return T_break; }
"byte"      { yylval.ln = linenumber; return T_byte; }
"continue"  { yylval.ln = linenumber; return T_continue; }
"decl"      { yylval.ln = linenumber; return T_decl; }
"def"       { yylval.ln = linenumber; return T_def; }
"elif"	    { yylval.ln = linenumber; return T_elif; }
"else"      { yylval.ln = linenumber; return T_else; }
"end"       { if(offside==1){ yyerror("Using offside rule"); }else{ yylval.ln = linenumber; return T_end; }}
"exit"      { yylval.ln = linenumber; return T_exit; }
"false"     { yylval.ln = linenumber; return T_false; }
"if"        { yylval.ln = linenumber; return T_if; }
"is"        { yylval.ln = linenumber; return T_is; }
"int"       { yylval.ln = linenumber; return T_int; }
"loop"	    { yylval.ln = linenumber; return T_loop; }
"not"       { yylval.ln = linenumber; return T_not; }
"or"        { yylval.ln = linenumber; return T_or; }
"ref"       { yylval.ln = linenumber; return T_ref; }
"return"    { yylval.ln = linenumber; return T_return; }
"skip"      { yylval.ln = linenumber; return T_skip; }
"true"      { yylval.ln = linenumber; return T_true; }
"var"       { yylval.ln = linenumber; return T_var; }

{L}({L}|{D}|"_")*	{ yylval.id = malloc(sizeof(struct id_val)); yylval.id->ln = linenumber; yylval.id->s= malloc(sizeof(char)*(strlen(yytext)+1)); strcpy(yylval.id->s,yytext); yylval.id->s[strlen(yytext)] = '\0'; return T_id; }

{D}+          		{ yylval.n = atoi(yytext); return T_number; }


"(*"			{ curComments++; BEGIN(COMMENT); }

<COMMENT>"*)"       { curComments--; if(offside==1){spaces+=2;} if(curComments==0){ if(offside==1){ BEGIN(NEWLINE);}else{BEGIN(INITIAL);}} }

<COMMENT>"(*"       { if(offside==1) {spaces+=2;} curComments++; }

<COMMENT>"*"        { if(offside==1) {spaces++;}/* nothing */ }

<COMMENT>"("        { if(offside==1) {spaces++;}/* nothing */ }

<COMMENT>"\n"       { linenumber++; if(offside==1) {spaces=0;} }

<COMMENT>[^(*\n]+   { if(offside==1) {spaces+=(int)strlen(yytext);}/* nothing */ }


"#" 			{ BEGIN(SINGLECOMMENT); }

<SINGLECOMMENT>"\n" 	{ linenumber++; if(offside==1) BEGIN(NEWLINE);else BEGIN(INITIAL); }

<SINGLECOMMENT>[^\n]+	{ /* nothing */ }


\"("\\n"|"\\0"|"\\r"|"\\t"|"\\\\"|"\\'"|"\\\""|"\\x"{H}{H}|[^"\n])*\" { yytext[strlen(yytext)-1]='\0';yylval.s=regexString(&yytext[1]); return T_string; }

'\\n'			{ yylval.c='\n'; return T_const; }

'\\t'			{ yylval.c='\t'; return T_const; }

'\\r'			{ yylval.c='\r'; return T_const; }

'\\0'			{ yylval.c='\0'; return T_const; }

'\\\\'			{ yylval.c='\\'; return T_const; }

'\\''			{ yylval.c='\''; return T_const; }

'\\\"'			{ yylval.c='"'; return T_const; }

'\\x{H}{H}'		{ char h1= yytext[3], h2=yytext[4]; char s[2]; s[0] = h1; s[1] = h2; int x=strtol(s,NULL,16); yylval.c=(char)x; return T_const;   }

'.' 			{ yylval.c=yytext[1]; return T_const; /*return (char)yytext[1];*/ }

"<="			{ yylval.ln = linenumber; return T_lessEqual; }

">=" 			{ yylval.ln = linenumber; return T_greaterEqual; }

"<>"			{ yylval.ln = linenumber; return T_diff; }

":=" 			{ yylval.ln = linenumber; return T_assign; }

[\(\)\[\],:]		{ return yytext[0]; }

[+\-\*/%!&|=<>]		{ yylval.ln = linenumber; return yytext[0]; }

{W}+     		{ /* nothing */ }

\n 			{ linenumber++; if(offside==1) BEGIN(NEWLINE); }

<NEWLINE>"if"   { yyless(0); int x; if((x=sentAutoEnd())==-1){push(spaces);spaces=0;BEGIN(INITIAL);}else{return(x);}}
<NEWLINE>"elif" { yyless(0); int x; if((x=sentAutoEnd())==-1){push(spaces);spaces=0;BEGIN(INITIAL);}else{return(x);}}
<NEWLINE>"loop" { yyless(0); int x; if((x=sentAutoEnd())==-1){push(spaces);spaces=0;BEGIN(INITIAL);}else{return(x);}}
<NEWLINE>"def"  { yyless(0); int x; if((x=sentAutoEnd())==-1){push(spaces);spaces=0;BEGIN(INITIAL);}else{return(x);}}
<NEWLINE>"else" { yyless(0); int x; if((x=sentAutoEnd())==-1){push(spaces);spaces=0;BEGIN(INITIAL);}else{return(x);}}
<NEWLINE>"(*"   { spaces=2; curComments++; BEGIN(COMMENT); }
<NEWLINE>"#"    { spaces=0; BEGIN(SINGLECOMMENT); }
<NEWLINE>[ ]    { spaces++; }
<NEWLINE>"\t"   { spaces+= 4; }
<NEWLINE>"\n"   { spaces=0; linenumber++; }
<NEWLINE>[^ \t#\n]  { yyless(0); int x; if((x=sentAutoEnd())==-1){spaces=0;BEGIN(INITIAL);}else{return(x);}}

.			{ yyerror("Bad Character"); }

<<EOF>> 	{if(offside==1)
						{
							if(end>0){
								end--;
								return T_autoEnd;
							}else{
								return T_eof;
							}
						}
						else{
							return T_eof;
						}
					}

%%

int sentAutoEnd()
{
    if(spaces<=display())
    {
        while(!empty() && spaces<=display())
        {
            inside++;
            pop();
        };
        inside--;
        return T_autoEnd;
    }else
    {
        if(inside>0)
        {
            inside--;
            return T_autoEnd;
        }
        return -1;
    }
}

char* regexString(char *s)
{
    int len = strlen(s);
    char* new = malloc(2*len*sizeof(char));
    int j = 0;
    char next = s[0];
    for (int i=0;i<=len;i++)
    {
        next = s[i+1];
        int wasX = 0;
        if (s[i] == '\\')
        {
            switch(next)
            {
                case 'n' : new[j] = '\n'; break;
                case 't' : new[j] = '\t'; break;
                case 'r' : new[j] = '\r'; break;
                case '0' : new[j] = '\0'; break;
                case '\\': new[j] = '\\'; break;
                case '\'': new[j] = '\''; break;
                case '\"': new[j] = '\"'; break;
                case 'x' : wasX = 1; char h1= s[i+2], h2=s[i+3]; char newS[2]; newS[0] = h1; newS[1] = h2; int x=strtol(newS,NULL,16); new[j] = (char)x; break;
                default : {fprintf(stderr,"lexer: escape char, unmatched case\n"); exit(1);}
            }
            if(wasX)
            {
                i+=3;
            }
            else
            {
                i++;
            }
        }
        else
        {
            new[j] = s[i];
        }
        j++;
    }
    new[j] = '\0';
    j++;
    char* str_literal = malloc(j*sizeof(char));
    strcpy(str_literal,new);
    free(new);
    return str_literal;
}
