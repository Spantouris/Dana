#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "ast.h"
#include "symbol.h"
#include "error.h"

static ast ast_make (Command k, Type t, char* s,char ch, int n, ast l, ast r,int line) {
  ast p;
  if ((p = malloc(sizeof(struct ast_node))) == NULL)
    exit(1);

  switch (k) {
    case STRING:
      p->u.string.st = s;
      // printf("%s\n", s);
      p->u.string.t = typeArray(strlen(s),typeChar);
      break;
    case CONSTANT:
      p->u.constant.ch = ch;
      p->u.constant.t = t;
      break;
    case NUMBER:
      p->u.number.num = n;
      p->u.number.t = t;
      break;
    case LOOP:
      p->u.loop.id = s;
      p->u.loop.block = l;
      break;
    case CONTINUE:
      p->u.ucontinue.st = s;
      break;
    case BREAK:
      p->u.ubreak.st = s;
      break;
    case ID:
      p->u.identifier.id = s;
      break;
    case IDSEQ:
      p->u.idseq.id = s;
      p->u.idseq.right = r;
      p->u.idseq.t = NULL;
      break;
    case ARRAY:
      p->u.array.num = n;
      p->u.array.right = r;
      break;
    case ARRAYL:
      p->u.arrayl.left = l;
      p->u.arrayl.right = r;
      break;
    case TYPE:
      p->u.type.t = t;
      p->u.type.right = r;
      break;
    case HEADER:
      p->u.header.s = s;
      p->u.header.t = t;
      p->u.header.fpar = l;
      break;
    case FTYPE:
      p->u.ftype.t = t;
      p->u.ftype.ref = n;
      p->u.ftype.ty = l;
      p->u.ftype.right = r;
      break;
    case DECL:
      p->u.decl.right = r;
      break;
    case FUNCCALL:
      p->u.funccall.s = s;
      p->u.funccall.fpar = l;
      break;
    case PROCCALL:
      p->u.proccall.id = s;
      p->u.proccall.block = l;
      break;
    case RETURN:
      p->u.ret.right = r;
      break;
    default:
      p->u.block.left = l;
      p->u.block.right = r;
      break;
  }
  p->k = k;
  p->linenumber = line;
  return p;
}

ast ast_fdef(ast header,ast local,ast block,int line)
{
  ast p;
  if ((p = malloc(sizeof(struct ast_node))) == NULL)
    exit(1);

  p->k = DEF;
  p->u.def.header = header;
  p->u.def.local = local;
  p->u.def.block = block;
  p->linenumber = line;

  return p;
}

ast ast_decl(ast header,int line)
{
  return ast_make(DECL,NULL,'\0','\0',0,NULL,header,line);
}

ast ast_header(idSt s, Type t, ast fpar)
{
  return ast_make(HEADER,t,s->s,'\0',0,fpar,NULL,0);
}

ast ast_fpar(ast l, ast r)
{
  return ast_make(FPAR,NULL,'\0','\0',0,l,r,0);
}

ast ast_ftype(ast ty,int ref,Type t, ast r)
{
  return ast_make(FTYPE,t,'\0','\0',ref,ty,r,0);
}

ast ast_funccall(idSt s, ast r)
{
  return ast_make(FUNCCALL,NULL,s->s,'\0',0,r,NULL,s->ln);
}

ast ast_proccall(idSt s, ast r)
{
  return ast_make(PROCCALL,NULL,s->s,'\0',0,r,NULL,s->ln);
}

ast ast_kommaexpr(ast l, ast r)
{
  return ast_make(KOMMA,NULL,'\0','\0',0,l,r,0);
}

ast ast_return(ast r,int line)
{
  return ast_make(RETURN,NULL,NULL,'\0',0,NULL,r,line);
}

ast ast_op(Command op,ast l, ast r,int line)
{
	return ast_make(op,NULL,'\0','\0',0,l,r,line);
}

ast ast_number(int n,Type t)
{
	return ast_make(NUMBER,t,'\0','\0',n,NULL,NULL,0);
}

ast ast_string(char* s)
{
	return ast_make(STRING,NULL,s,'\0',0,NULL,NULL,0);
}

ast ast_const(char c,Type t)
{
	return ast_make(CONSTANT,t,'\0',c,0,NULL,NULL,0);
}

ast ast_seq( ast l, ast r)
{
  return ast_make(SEQ,NULL,'\0','\0',0,l,r,0);
}

ast ast_var( ast l, ast r,int line)
{
	return ast_make(VAR,NULL,'\0','\0',0,l,r,line);
}

ast ast_idseq(idSt s,ast r)
{
  return ast_make(IDSEQ,NULL,s->s,'\0',0,NULL,r,0);
}

ast ast_exit(int line)
{
  return ast_make(EXIT,NULL,'\0','\0',0,NULL,NULL,line);
}

ast ast_id(idSt s)
{
  return ast_make(ID,NULL,s->s,'\0',0,NULL,NULL,s->ln);
}

ast ast_type(Type t,ast r)
{
  return ast_make(TYPE,t,'\0','\0',0,NULL,r,0);
}

ast ast_array(int n,ast r)
{
  return ast_make(ARRAY,NULL,'\0','\0',n,NULL,r,0);
}

ast ast_arrayl(ast l,ast r)
{
  return ast_make(ARRAYL,NULL,'\0','\0',0,l,r,0);
}

ast ast_continue(idSt s,int line)
{
  if(s==NULL)
  {
    return ast_make(CONTINUE,NULL,NULL,'\0',0,NULL,NULL,line);
  }else
  {
    return ast_make(CONTINUE,NULL,s->s,'\0',0,NULL,NULL,line);
  }
}

ast ast_break(idSt s,int line)
{
  if(s==NULL)
  {
    return ast_make(BREAK,NULL,NULL,'\0',0,NULL,NULL,line);
  }else
  {
    return ast_make(BREAK,NULL,s->s,'\0',0,NULL,NULL,line);
  }
}

ast ast_loop(idSt s, ast block,int line)
{
  if(s==NULL)
  {
    return ast_make(LOOP,NULL,NULL,'\0',0,block,NULL,line);
  }else
  {
    return ast_make(LOOP,NULL,s->s,'\0',0,block,NULL,line);
  }
}

ast ast_elif(ast cond,ast block,ast next,int line)
{
  ast p;
  if ((p = malloc(sizeof(struct ast_node))) == NULL)
    exit(1);

  p->k = ELIF;
  p->u.elif.cond = cond;
  p->u.elif.block = block;
  p->u.elif.next = next;
  p->linenumber = line;
  return p;
}

ast ast_if (ast cond, ast block, ast elseif, ast elseb,int line) {
  ast p;
  if ((p = malloc(sizeof(struct ast_node))) == NULL)
    exit(1);

  p->k = IF;
  p->u.uif.cond = cond;
  p->u.uif.block = block;
  p->u.uif.elseif = elseif;
  p->u.uif.elseb = elseb;
  p->linenumber = line;
  return p;
}

ast ast_assign (ast l,ast r,int line)
{
  return ast_make(ASSI,NULL,'\0','\0',0,l,r,line);
}

SymbolEntry * lookup(char * s) {
  return lookupEntry(s, LOOKUP_ALL_SCOPES, true);
}

SymbolEntry* libraryReturn(char *s)
{
  // Write Functions
  if(strcmp(s,"writeInteger")==0)
  {
    SymbolEntry *e = malloc(sizeof(struct SymbolEntry_tag));
    e->id = "writeInteger";
    e->nestingLevel = 1;
    e->u.eFunction.isForward = true;
    e->u.eFunction.resultType = typeVoid;

    SymbolEntry *param = malloc(sizeof(struct SymbolEntry_tag)); 
    param->id = "n";
    param->u.eParameter.type = typeInteger;
    param->u.eParameter.next = NULL;
    param->u.eParameter.mode = PASS_BY_VALUE;

    e->u.eFunction.firstArgument = param;
    e->u.eFunction.lastArgument = param;
    return e;
  }
  else if(strcmp(s,"writeChar") == 0)
  {
    SymbolEntry *e = malloc(sizeof(struct SymbolEntry_tag));
    e->id = "writeChar";
    e->nestingLevel = 1;
    e->u.eFunction.isForward = true;
    e->u.eFunction.resultType = typeVoid;

    SymbolEntry *param = malloc(sizeof(struct SymbolEntry_tag)); 
    param->id = "b";
    param->u.eParameter.type = typeChar;
    param->u.eParameter.next = NULL;
    param->u.eParameter.mode = PASS_BY_VALUE;

    e->u.eFunction.firstArgument = param;
    e->u.eFunction.lastArgument = param;
    return e;
  }
  else if(strcmp(s,"writeByte") == 0)
  {
    SymbolEntry *e = malloc(sizeof(struct SymbolEntry_tag));
    e->id = "writeByte";
    e->nestingLevel = 1;
    e->u.eFunction.isForward = true;
    e->u.eFunction.resultType = typeVoid;

    SymbolEntry *param = malloc(sizeof(struct SymbolEntry_tag)); 
    param->id = "b";
    param->u.eParameter.type = typeChar;
    param->u.eParameter.next = NULL;
    param->u.eParameter.mode = PASS_BY_VALUE;

    e->u.eFunction.firstArgument = param;
    e->u.eFunction.lastArgument = param;
    return e;
  }
  else if(strcmp(s,"writeString") == 0)
  {
    SymbolEntry *e = malloc(sizeof(struct SymbolEntry_tag));
    e->id = "writeString";
    e->nestingLevel = 1;
    e->u.eFunction.isForward = true;
    e->u.eFunction.resultType = typeVoid;

    SymbolEntry *param = malloc(sizeof(struct SymbolEntry_tag)); 
    param->id = "s";
    param->u.eParameter.type = typeIArray(typeChar);
    param->u.eParameter.next = NULL;
    param->u.eParameter.mode = PASS_BY_REFERENCE;

    e->u.eFunction.firstArgument = param;
    e->u.eFunction.lastArgument = param;
    return e;
  }
  else if(strcmp(s,"readInteger")==0)
  {
    SymbolEntry *e = malloc(sizeof(struct SymbolEntry_tag));
    e->id = "readInteger";
    e->nestingLevel = 1;
    e->u.eFunction.isForward = true;
    e->u.eFunction.resultType = typeInteger;
    e->u.eFunction.firstArgument = NULL;

    return e;
  }
  else if(strcmp(s,"readChar")==0)
  {
    SymbolEntry *e = malloc(sizeof(struct SymbolEntry_tag));
    e->id = "readChar";
    e->nestingLevel = 1;
    e->u.eFunction.isForward = true;
    e->u.eFunction.resultType = typeChar;
    e->u.eFunction.firstArgument = NULL;

    return e;
  }
  else if(strcmp(s,"readByte")==0)
  {
    SymbolEntry *e = malloc(sizeof(struct SymbolEntry_tag));
    e->id = "readByte";
    e->nestingLevel = 1;
    e->u.eFunction.isForward = true;
    e->u.eFunction.resultType = typeChar;
    e->u.eFunction.firstArgument = NULL;

    return e;
  }
  else if(strcmp(s,"readString") == 0)
  {
    SymbolEntry *e = malloc(sizeof(struct SymbolEntry_tag));
    e->id = "readString";
    e->nestingLevel = 1;
    e->u.eFunction.isForward = true;
    e->u.eFunction.resultType = typeVoid;

    SymbolEntry *param = malloc(sizeof(struct SymbolEntry_tag)); 
    SymbolEntry *param2 = malloc(sizeof(struct SymbolEntry_tag)); 

    param->id = "n";
    param->u.eParameter.type = typeInteger;
    param->u.eParameter.next = param2;
    param->u.eParameter.mode = PASS_BY_VALUE;

    param2->id = "s";
    param2->u.eParameter.type = typeIArray(typeChar);
    param2->u.eParameter.next = NULL;
    param2->u.eParameter.mode = PASS_BY_REFERENCE;

    e->u.eFunction.firstArgument = param;
    e->u.eFunction.lastArgument = param2;
    return e;
  }
  else if(strcmp(s,"strlen") == 0)
  {
    SymbolEntry *e = malloc(sizeof(struct SymbolEntry_tag));
    e->id = "strlen";
    e->nestingLevel = 1;
    e->u.eFunction.isForward = true;
    e->u.eFunction.resultType = typeInteger;

    SymbolEntry *param = malloc(sizeof(struct SymbolEntry_tag)); 
    param->id = "s";
    param->u.eParameter.type = typeIArray(typeChar);
    param->u.eParameter.next = NULL;
    param->u.eParameter.mode = PASS_BY_REFERENCE;

    e->u.eFunction.firstArgument = param;
    e->u.eFunction.lastArgument = param;
    return e;
  }
  else if(strcmp(s,"strcmp") == 0)
  {
    SymbolEntry *e = malloc(sizeof(struct SymbolEntry_tag));
    e->id = "strcmp";
    e->nestingLevel = 1;
    e->u.eFunction.isForward = true;
    e->u.eFunction.resultType = typeInteger;

    SymbolEntry *param = malloc(sizeof(struct SymbolEntry_tag)); 
    SymbolEntry *param2 = malloc(sizeof(struct SymbolEntry_tag)); 

    param->id = "s1";
    param->u.eParameter.type = typeIArray(typeChar);
    param->u.eParameter.next = param2;
    param->u.eParameter.mode = PASS_BY_REFERENCE;

    param2->id = "s2";
    param2->u.eParameter.type = typeIArray(typeChar);
    param2->u.eParameter.next = NULL;
    param2->u.eParameter.mode = PASS_BY_REFERENCE;

    e->u.eFunction.firstArgument = param;
    e->u.eFunction.lastArgument = param2;
    return e;
  }
  else if(strcmp(s,"strcpy") == 0)
  {
    SymbolEntry *e = malloc(sizeof(struct SymbolEntry_tag));
    e->id = "strcpy";
    e->nestingLevel = 1;
    e->u.eFunction.isForward = true;
    e->u.eFunction.resultType = typeVoid;

    SymbolEntry *param = malloc(sizeof(struct SymbolEntry_tag)); 
    SymbolEntry *param2 = malloc(sizeof(struct SymbolEntry_tag)); 

    param->id = "s1";
    param->u.eParameter.type = typeIArray(typeChar);
    param->u.eParameter.next = param2;
    param->u.eParameter.mode = PASS_BY_REFERENCE;

    param2->id = "s2";
    param2->u.eParameter.type = typeIArray(typeChar);
    param2->u.eParameter.next = NULL;
    param2->u.eParameter.mode = PASS_BY_REFERENCE;

    e->u.eFunction.firstArgument = param;
    e->u.eFunction.lastArgument = param2;
    return e;
  }
  else if(strcmp(s,"strcat") == 0)
  {
    SymbolEntry *e = malloc(sizeof(struct SymbolEntry_tag));
    e->id = "strcat";
    e->nestingLevel = 1;
    e->u.eFunction.isForward = true;
    e->u.eFunction.resultType = typeVoid;

    SymbolEntry *param = malloc(sizeof(struct SymbolEntry_tag)); 
    SymbolEntry *param2 = malloc(sizeof(struct SymbolEntry_tag)); 

    param->id = "s1";
    param->u.eParameter.type = typeIArray(typeChar);
    param->u.eParameter.next = param2;
    param->u.eParameter.mode = PASS_BY_REFERENCE;

    param2->id = "s2";
    param2->u.eParameter.type = typeIArray(typeChar);
    param2->u.eParameter.next = NULL;
    param2->u.eParameter.mode = PASS_BY_REFERENCE;

    e->u.eFunction.firstArgument = param;
    e->u.eFunction.lastArgument = param2;
    return e;
  }
  else if(strcmp(s,"extend") == 0)
  {
    SymbolEntry *e = malloc(sizeof(struct SymbolEntry_tag));
    e->id = "extend";
    e->nestingLevel = 1;
    e->u.eFunction.isForward = true;
    e->u.eFunction.resultType = typeInteger;

    SymbolEntry *param = malloc(sizeof(struct SymbolEntry_tag)); 
    param->id = "b";
    param->u.eParameter.type = typeChar;
    param->u.eParameter.next = NULL;
    param->u.eParameter.mode = PASS_BY_VALUE;

    e->u.eFunction.firstArgument = param;
    e->u.eFunction.lastArgument = param;
    return e;
  }
  else if(strcmp(s,"shrink") == 0)
  {
    SymbolEntry *e = malloc(sizeof(struct SymbolEntry_tag));
    e->id = "shrink";
    e->nestingLevel = 1;
    e->u.eFunction.isForward = true;
    e->u.eFunction.resultType = typeChar;

    SymbolEntry *param = malloc(sizeof(struct SymbolEntry_tag)); 
    param->id = "i";
    param->u.eParameter.type = typeInteger;
    param->u.eParameter.next = NULL;
    param->u.eParameter.mode = PASS_BY_VALUE;

    e->u.eFunction.firstArgument = param;
    e->u.eFunction.lastArgument = param;
    return e;
  }

  return NULL;
}

SymbolEntry * lookupFunc(char * s) {
  SymbolEntry *e = lookupEntry(s, LOOKUP_ALL_SCOPES, false);
  if(e==NULL)
  {
    e = libraryReturn(s);
    if(e==NULL)
      error("Function with name %s doesn't exist",s);
    return e;
  }
  else
  {
    return e;
  }
  return NULL;
}

Type getType(ast t)
{
  switch(t->k)
  {
    case NUMBER:
      return t->u.number.t;
    case CONSTANT:
      return t->u.constant.t;
    case ID:
      return t->u.identifier.t;
    case FUNCCALL:
      return t->u.funccall.t;
    case ARRAYL:
      return t->u.arrayl.t;
    case STRING:
      return t->u.string.t;
    default:
      if(t->u.block.t)
        return t->u.block.t;
      else
        return NULL;
  }
}

void parameterMismatch(Type typicalPar, ast realPar, const char* msg)
{
  Type right = getType(realPar);
  if(typicalPar->kind == TYPE_IARRAY)
  {
    if(right->kind!=TYPE_ARRAY)
    {
      if(right->kind==TYPE_IARRAY)
      {
        if(!equalType(right->refType,typicalPar->refType))
        {
          error(msg);
        }
      }
      else
      {
        error(msg);
      }
    }
    else
    {
      if (typicalPar->refType->kind != TYPE_ARRAY)
      {   
        if(!equalType(right->refType,typicalPar->refType))
        {
          error(msg);
        }        
      }
      else
      {
        if(!equalType(right->refType,typicalPar->refType->refType))
        {
          error(msg);
          
        }
        else if (right->dimensions != typicalPar->dimensions)
        {
          error(msg);
        }
      }
    }    
  }
  else if(equalType(typicalPar, typeChar) && equalType(right,typeBoolean))
  {
    return;
  }
  else if (!equalType(typicalPar, right))
  {
    error(msg);
  }
}

void returnMismatch(Type funcReturn, ast retValue, const char* msg)
{
  Type right = getType(retValue);
  if(right == typeBoolean && funcReturn == typeChar)
  {
    return;
  }
  if (!equalType(funcReturn, right))
  {
    error(msg);
  }
}

void exitMismatch(Type funcReturn, const char* msg)
{  
  if (!equalType(funcReturn, typeVoid))
  {
    error(msg);
  }
}

Type checkMismatch(ast l, ast r, int isCond, const char* msg )
{
  Type left,right;
  left = getType(l);
  right = getType(r);   
  if (equalType(left, typeInteger) && equalType(right, typeInteger))
  {
    if (isCond==1) return typeBoolean;
    else  return typeInteger;
  }
  else if (equalType(left, typeChar) && equalType(right, typeChar))
  {
    if (isCond==1) return typeBoolean;
    else  return typeChar;
  }
  else if(equalType(right ,typeBoolean) && equalType(left,typeChar))
  {
    if (isCond==1) return typeBoolean;
    else  return typeChar;
  }
  else
  {
    error(msg);
    return NULL;
  }
}

Type logicalMismatch(ast l, ast r, const char* msg )
{
  Type left,right;
  left = getType(l);
  right = getType(r);
  if (equalType(left, typeChar) && equalType(right, typeChar))
  {
    return typeBoolean;
  }
  else if(equalType(left, typeBoolean) && equalType(right, typeChar))
  {
    return typeBoolean;
  }
  else if(equalType(left, typeChar) && equalType(right, typeBoolean))
  {
    return typeBoolean;
  }
  else if(equalType(left, typeBoolean) && equalType(right, typeBoolean))
  {
    return typeBoolean;
  }
  else
  {
    error(msg);
    return NULL;
  }
}

Type condMismatch(ast l, ast r, const char* msg )
{
  Type left,right;
  left = getType(l);
  right = getType(r);
  if (equalType(left, typeBoolean) && equalType(right, typeBoolean))
  {
    return typeBoolean;
  }
  else
  {
    error(msg);
    return NULL;
  }
}

Type tid;
int currentDims = 0; //Dimensions for arrays
SymbolEntry *currentVariable = NULL;

int ref = 0;
int arraySize = 0;
int functionParam = 0;

typedef struct functions
{
  SymbolEntry *e;
  char * name;
  struct functions *prev;
}*Func;

typedef struct loops
{
  char* id;
  struct loops *next;
}*Loop;

Loop currentLoops = NULL;
Func currentFunctions = NULL;

nDims currentSizeDimensions = NULL;

int linecount = 0;
int loopnumber = 0;
int hasReturn = 0;
int hasexit = 0;
int isCall = 0;

void ast_sem(ast t,SymbolEntry* currentParameter, SymbolEntry* lastParameter)
{
  if (t==NULL){
    return;
  }
  switch (t->k){
  case SEQ:
  {
    ast_sem(t->u.block.left,NULL,NULL);
    ast_sem(t->u.block.right,NULL,NULL);
    return;
  }
  case HEADER:
    // printf("%s\n",t->u.header.s);
    ast_sem(t->u.header.fpar,NULL,NULL);
    return;
  case DEF:
  {
    t->u.def.s = t->u.def.header->u.header.s;
    t->u.def.t = t->u.def.header->u.header.t;
    linecount = t->linenumber;    
    Func cF = currentFunctions;
    while(cF!=NULL && strcmp(cF->name,t->u.def.s))
    {
      cF = cF->prev;
    }
    if(cF!=NULL)
    {
      error("Same function name");
    }
    if(currentScope==NULL)
    {
      openScope();
      // printf("Def: %s with nesting: %d\n",t->u.def.s,currentScope->nestingLevel);
      Func f = malloc(sizeof(struct functions));
      f->e = NULL;
      f->prev = currentFunctions;
      f->name = t->u.def.s;
      currentFunctions = f;
      ast_sem(t->u.def.local,NULL,NULL);
      ast_sem(t->u.def.block,NULL,NULL);
      t->u.def.numVars=currentScope->negOffset;
      closeScope();
      free(f);
    }
    else
    {
      SymbolEntry *e = newFunction(t->u.def.s);
      openScope();
      // printf("Def: %s with nesting: %d\n",t->u.def.s,currentScope->nestingLevel);
      Func f = malloc(sizeof(struct functions));
      f->e = e;
      f->prev = currentFunctions;
      f->name = t->u.def.s;
      currentFunctions = f;
      functionParam=1;
      ast_sem(t->u.def.header,NULL,NULL);
      functionParam=0;
      endFunctionHeader(e,t->u.def.t);
      ast_sem(t->u.def.local,NULL,NULL);
      ast_sem(t->u.def.block,NULL,NULL);
      t->u.def.numVars = currentScope->negOffset;
      closeScope();
      if(t->u.def.t != typeVoid && hasReturn==0)
      {
        linecount = t->linenumber;
        error("No return in function");
      }
      hasReturn = 0;
      hasexit = 0;
      Func x = currentFunctions;
      currentFunctions = x->prev;
      free(x);
    }
    return;
  }
  case DECL:
  {
    t->u.decl.id = t->u.decl.right->u.header.s;
    t->u.decl.t = t->u.decl.right->u.header.t;
    linecount = t->linenumber;    
    SymbolEntry *e = newFunction(t->u.decl.id);
    forwardFunction(e);
    openScope();
    // printf("Decl: %s with nesting: %d\n",t->u.decl.id,currentScope->nestingLevel);
    Func f = malloc(sizeof(struct functions));
    f->e = e;
    f->prev = currentFunctions;
    f->name = t->u.decl.id;
    currentFunctions = f;
    functionParam=1;
    ast_sem(t->u.decl.right,NULL,NULL);
    functionParam=0;
    endFunctionHeader(f->e,t->u.decl.t);
    closeScope();
    Func x = currentFunctions;
    currentFunctions = x->prev;
    free(x);
    return;
  }
  case FPAR:
    ast_sem(t->u.block.left,NULL,NULL);
    ast_sem(t->u.block.right,NULL,NULL);
    return;
  case FTYPE:
  {
    if(t->u.ftype.ty != NULL)
    {
      ast_sem(t->u.ftype.ty,NULL,NULL);
    }
    else if(t->u.ftype.ref !=0)
    {
      ref = 1;
      tid = t->u.ftype.t;
    }
    else
    {
      ref=1;
      tid = t->u.ftype.t;
      ast_sem(t->u.ftype.right,NULL,NULL);
      if(arraySize!=0)
      {
        Type temp = typeArray(arraySize,t->u.ftype.t);
        tid = typeIArray(temp);
        tid->dimensions = currentDims+1;
        tid->size_dims = currentSizeDimensions;
      }else
      {
        tid = typeIArray(t->u.ftype.t);
        tid->dimensions = 1;
      }
    }
    return;
  }
  case VAR:
  {
    linecount = t->linenumber;
    ast_sem(t->u.block.right,NULL,NULL);
    ast_sem(t->u.block.left,NULL,NULL);
    currentSizeDimensions = NULL;
    arraySize = 0;
    ref = 0;
    currentDims = 0;
    return;
  }    
  case ARRAY:
    if(arraySize != 0)
    {
      //Added the size to the dims
      nDims temp = malloc(sizeof(struct number_dims));
      temp->size= t->u.array.num;
      temp->prev=currentSizeDimensions;
      nDims mul = currentSizeDimensions;
      while(mul!=NULL)
      {
        mul->size *=t->u.array.num;
        mul=mul->prev;
      }
      currentSizeDimensions=temp;
      if(t->u.array.num==0)
      {
        error("Zero Dimension");
      }
      arraySize *= t->u.array.num;
    }
    else
    {
      //Create the dims
      currentSizeDimensions = malloc(sizeof(struct number_dims));
      currentSizeDimensions->size= t->u.array.num;
      currentSizeDimensions->prev=NULL;
      arraySize += t->u.array.num;
      if(arraySize==0)
      {
        error("First Dimension zero");
      }
    }
    currentDims++;
    ast_sem(t->u.array.right,NULL,NULL);
    return;
  case TYPE:
    ast_sem(t->u.type.right,NULL,NULL);
    if(arraySize!=0)
    {
      ref=1;
      tid = typeArray(arraySize,t->u.type.t);
      tid->dimensions = currentDims;
      tid->size_dims = currentSizeDimensions;
    }else{
      tid = t->u.type.t;
    }

    return;
  case IDSEQ:
    t->u.idseq.t = tid;
    if(functionParam)
    {
      if(ref == 1)
      {
        newParameter(t->u.idseq.id,tid,PASS_BY_REFERENCE,currentFunctions->e);
      }
      else
      {
        newParameter(t->u.idseq.id,tid,PASS_BY_VALUE,currentFunctions->e);
      }
    }
    else
    {
      newVariable(t->u.idseq.id , tid);
    }
    ast_sem(t->u.idseq.right,NULL,NULL);
    return;
  case ID:
  {
    linecount = t->linenumber;
    SymbolEntry *e = lookup(t->u.identifier.id);
    t->u.identifier.t = e->u.eVariable.type;
    currentVariable=e;
    if(e->entryType == ENTRY_VARIABLE)
    {
      if(e->u.eVariable.type->kind == TYPE_ARRAY)
      {
        if(currentDims != e->u.eVariable.type->dimensions)
        {
          if(isCall && currentDims !=0)
            error("Dimensions mismatch");
        }
      }
      else if(e->u.eVariable.type->kind == TYPE_IARRAY)
      {
        if(currentDims != e->u.eVariable.type->dimensions)
        {
          if(isCall && currentDims !=0)
            error("Dimensions mismatch");
        }
      }
      else if(currentDims!=0)
      {
          error("Variable is not an array");
      }
    }
    else if(e->entryType == ENTRY_PARAMETER)
    {
      if(e->u.eParameter.type->kind == TYPE_ARRAY)
      {
        if(currentDims != e->u.eParameter.type->dimensions)
        {
          if(isCall && currentDims ==0)
            ;
          else
            error("Dimensions mismatch");
        }
      }
      else if(e->u.eParameter.type->kind == TYPE_IARRAY)
      {
        if(currentDims != e->u.eParameter.type->dimensions)
        {
          if(isCall && currentDims ==0)
            ;
          else
            error("Dimensions mismatch");
        }
      }
      else if(currentDims!=0)
      {
          error("Variable is not an array");
      }
    }
    else
    {
      error("Function in assignment");
    }
    
    currentDims = 0;
    return;
  }
  case ARRAYL:
    currentDims++;
    ast_sem(t->u.arrayl.left,NULL,NULL);
    if (t->u.arrayl.left->k == STRING)
    {
      if (currentDims > 1)
      {
        error("Strings have to be onedimensional");
      }
      else
      {
        t->u.arrayl.t = typeChar;
        currentDims--;
      }
    }
    else
    {
      //Me auto edw lunoume to provlima me ta emfoleumena arrays kai me tis metavlites eswterika
      //Prepei na treksoume prwta to left meta ama to left einai to id na epistrefoume ton tupo
      //Gia epomenea arrayl pernoume to arrayl tou proigoumenou

      if(t->u.arrayl.left->k == ID)
      {
        if(currentVariable->entryType == ENTRY_VARIABLE)
        {
          if(currentVariable->u.eVariable.type->kind==TYPE_IARRAY)
          {
            t->u.arrayl.t = currentVariable->u.eVariable.type->refType->refType;
          }
          else
          {
            t->u.arrayl.t = currentVariable->u.eVariable.type->refType;
          }          
        }
        else if(currentVariable->entryType == ENTRY_PARAMETER)
        {
          if(currentVariable->u.eParameter.type->kind==TYPE_IARRAY)
          {
            if(currentVariable->u.eParameter.type->refType->refType == NULL)
            {
              t->u.arrayl.t = currentVariable->u.eParameter.type->refType;
            }
            else
            {
              t->u.arrayl.t = currentVariable->u.eParameter.type->refType->refType;
            }
          }
          else
          {
            t->u.arrayl.t = currentVariable->u.eParameter.type->refType;
          }
        }
      }
      else
      {
        t->u.arrayl.t = t->u.arrayl.left->u.arrayl.t;
      }
    }
    ast_sem(t->u.arrayl.right,NULL,NULL);
    Type right = getType(t->u.arrayl.right);
    if (!equalType(right, typeInteger))
    {
      error("Dimension has to be an integer");
    }
    return;
    
  case PLUS:
    linecount = t->linenumber;
    ast_sem(t->u.block.left,NULL,NULL);
    ast_sem(t->u.block.right,NULL,NULL);
    t->u.block.t = checkMismatch(t->u.block.left, t->u.block.right,0,"operator mismatch in +");
    return;
  case MINUS:
    linecount = t->linenumber;
    ast_sem(t->u.block.left,NULL,NULL);
    ast_sem(t->u.block.right,NULL,NULL);
    t->u.block.t = checkMismatch(t->u.block.left, t->u.block.right,0,"operator mismatch in -");
    return;
  case DIV:
    linecount = t->linenumber;
    ast_sem(t->u.block.left,NULL,NULL);
    ast_sem(t->u.block.right,NULL,NULL);
    t->u.block.t = checkMismatch(t->u.block.left, t->u.block.right,0,"operator mismatch in /");
    return;
  case MULT:
    linecount = t->linenumber;
    ast_sem(t->u.block.left,NULL,NULL);
    ast_sem(t->u.block.right,NULL,NULL);
    t->u.block.t = checkMismatch(t->u.block.left, t->u.block.right,0,"operator mismatch in *");
    return;
  case MOD:
    linecount = t->linenumber;
    ast_sem(t->u.block.left,NULL,NULL);
    ast_sem(t->u.block.right,NULL,NULL);
    t->u.block.t = checkMismatch(t->u.block.left, t->u.block.right,0,"operator mismatch in %");
    return;
  case EQ:
    linecount = t->linenumber;
    ast_sem(t->u.block.left,NULL,NULL);
    ast_sem(t->u.block.right,NULL,NULL);
    t->u.block.t = checkMismatch(t->u.block.left, t->u.block.right,1,"operator mismatch in =");
    return;
  case LT:
    linecount = t->linenumber;
    ast_sem(t->u.block.left,NULL,NULL);
    ast_sem(t->u.block.right,NULL,NULL);
    t->u.block.t = checkMismatch(t->u.block.left, t->u.block.right,1,"operator mismatch in <");
    return;
  case GT:
    linecount = t->linenumber;
    ast_sem(t->u.block.left,NULL,NULL);
    ast_sem(t->u.block.right,NULL,NULL);
    t->u.block.t = checkMismatch(t->u.block.left, t->u.block.right,1,"operator mismatch in >");
    return;
  case GE:
    linecount = t->linenumber;
    ast_sem(t->u.block.left,NULL,NULL);
    ast_sem(t->u.block.right,NULL,NULL);
    t->u.block.t = checkMismatch(t->u.block.left, t->u.block.right,1,"operator mismatch in >=");
    return;
  case LE:
    linecount = t->linenumber;
    ast_sem(t->u.block.left,NULL,NULL);
    ast_sem(t->u.block.right,NULL,NULL);
    t->u.block.t = checkMismatch(t->u.block.left, t->u.block.right,1,"operator mismatch in <=");
    return;
  case NE:
    linecount = t->linenumber;
    ast_sem(t->u.block.left,NULL,NULL);
    ast_sem(t->u.block.right,NULL,NULL);
    t->u.block.t = checkMismatch(t->u.block.left, t->u.block.right,1,"operator mismatch in <>");
    return;
  case UMIN:
    linecount = t->linenumber;
    ast_sem(t->u.block.left,NULL,NULL);
    ast_sem(t->u.block.right,NULL,NULL);
    t->u.block.t = checkMismatch(t->u.block.left, t->u.block.right,0,"operator mismatch in -");
    return;
  case UPL:
    linecount = t->linenumber;
    ast_sem(t->u.block.left,NULL,NULL);
    ast_sem(t->u.block.right,NULL,NULL);
    t->u.block.t = checkMismatch(t->u.block.left, t->u.block.right,0,"operator mismatch in +");
    return;
  case IF:
    linecount = t->linenumber;
    ast_sem(t->u.uif.cond,NULL,NULL);
    ast_sem(t->u.uif.block,NULL,NULL);
    ast_sem(t->u.uif.elseif,NULL,NULL);
    ast_sem(t->u.uif.elseb,NULL,NULL);
    return;
  case ELIF:
    linecount = t->linenumber;
    ast_sem(t->u.elif.cond,NULL,NULL);
    ast_sem(t->u.elif.block,NULL,NULL);
    ast_sem(t->u.elif.next,NULL,NULL);
    return;
  case LOOP:
  {
    loopnumber++;
    Loop te = malloc(sizeof(struct loops));
    te->id = t->u.loop.id;
    te->next = currentLoops;
    currentLoops = te;
    ast_sem(t->u.loop.block,NULL,NULL);
    loopnumber--;
    te = currentLoops;
    currentLoops = te->next;
    free (te);
    return;
  }
  case BREAK:
  {
    if (loopnumber>0)
    {
      if (t->u.ubreak.st != NULL)
      {
        Loop te = currentLoops;
        while (te!=NULL)
        {
          if (te->id==NULL)
          {
            te=te->next;
          }
          else if(strcmp(te->id,t->u.ubreak.st)!=0)
          {
            te=te->next;
          }
          else
          {
            return;
          }
        }
        linecount = t->linenumber;
        error("Loop name %s not found",t->u.ubreak.st);
      }
      else return;
    }
    else
    {
      linecount = t->linenumber;
      error("Break witout a loop");
    }
    return;
  }
  case CONTINUE:
  {
    if (loopnumber>0)
    {
      if (t->u.ucontinue.st != NULL)
      {
        Loop te = currentLoops;
        while (te!=NULL)
        {
          if (te->id==NULL)
          {
            te=te->next;
          }
          else if(strcmp(te->id,t->u.ucontinue.st)!=0)
          {
            te=te->next;
          }
          else
          {
            return;
          }
        }
        linecount = t->linenumber;
        error("Loop name %s not found",t->u.ucontinue.st);
      }
      else return;
    }
    else
    {
      linecount = t->linenumber;
      error("Continue witout a loop");
    }
    return;
  }
  case ASSI:
    linecount = t->linenumber;
    ast_sem(t->u.block.left,NULL,NULL);
    ast_sem(t->u.block.right,NULL,NULL);
    t->u.block.t = checkMismatch(t->u.block.left, t->u.block.right,0,"mismatch in assignment");
    return;
  case AND:
    linecount = t->linenumber;
    ast_sem(t->u.block.left,NULL,NULL);
    ast_sem(t->u.block.right,NULL,NULL);
    t->u.block.t = condMismatch(t->u.block.left, t->u.block.right,"and mismatch");
    return;
  case OR:
    linecount = t->linenumber;
    ast_sem(t->u.block.left,NULL,NULL);
    ast_sem(t->u.block.right,NULL,NULL);
    t->u.block.t = condMismatch(t->u.block.left, t->u.block.right,"or mismatch");
    return;
  case LOR:
    linecount = t->linenumber;
    ast_sem(t->u.block.left,NULL,NULL);
    ast_sem(t->u.block.right,NULL,NULL);
    t->u.block.t = logicalMismatch(t->u.block.left, t->u.block.right,"Lor mismatch");
    return;
  case LAND:
    linecount = t->linenumber;
    ast_sem(t->u.block.left,NULL,NULL);
    ast_sem(t->u.block.right,NULL,NULL);
    t->u.block.t = logicalMismatch(t->u.block.left, t->u.block.right,"Land mismatch");
    return;
   case LNOT:{
    linecount = t->linenumber;
    ast_sem(t->u.block.left,NULL,NULL);
    Type left = getType(t->u.block.left);
    if (equalType(left, typeChar))
    {
      t->u.block.t = typeBoolean;
    }
    else if(equalType(left,typeBoolean))
    {
      t->u.block.t = typeBoolean;
    }
    else
    {
      error("Logical not(!) mismatch");
    }
    return;
  }
  case NOT:{
    linecount = t->linenumber;
    ast_sem(t->u.block.left,NULL,NULL);
    Type left = getType(t->u.block.left);
    if (equalType(left, typeBoolean))
    {
      t->u.block.t = typeBoolean;
    }
    else if (equalType(left, typeChar))
    {
      t->u.block.t = typeBoolean;
    }
    else
    {
      error("not mismatch");
    }
    return;
  }
  case KOMMA:{
    isCall = 1;
    ast_sem(t->u.block.left,NULL,NULL);
    isCall = 0;
    // printf("Heelo\n");
    if(currentParameter!=NULL)
    {
      // printf("%d\n", currentParameter->u.eParameter.type);
      if(currentParameter == lastParameter && t->u.block.right!=NULL)
      {
          error("Different number of parameters");
      }
      parameterMismatch(currentParameter->u.eParameter.type, t->u.block.left,"Parameter mismatch");
      if (currentParameter->u.eParameter.mode == PASS_BY_REFERENCE)
      {
        if (currentParameter->u.eParameter.type->kind != TYPE_ARRAY || currentParameter->u.eParameter.type->kind != TYPE_IARRAY)
        {
          t->u.block.isRef = 1;
        }
      }
      currentParameter = currentParameter->u.eParameter.next;

    }
    ast_sem(t->u.block.right,currentParameter,lastParameter);
    return;
  }
  case FUNCCALL:{
    linecount = t->linenumber;
    SymbolEntry *e = lookupFunc(t->u.funccall.s);
    t->u.funccall.t = e->u.eFunction.resultType;
    SymbolEntry* currentPar = e->u.eFunction.firstArgument;
    if (currentPar !=NULL && t->u.funccall.fpar == NULL) 
    {
      error ("Different number of parameters");
    }
    else if (currentPar ==NULL && t->u.funccall.fpar != NULL)
    {
      error ("Different number of parameters");
    }
    SymbolEntry* lastPar = e->u.eFunction.lastArgument;
    // printf("Func Call with name %s\n",t->u.funccall.s);
    ast_sem(t->u.funccall.fpar,currentPar,lastPar);
    return;
  }
  case PROCCALL:{
    linecount = t->linenumber;
    SymbolEntry *e = lookupFunc(t->u.proccall.id);
    if(e->u.eFunction.resultType!=typeVoid)
    {
      linecount = t->linenumber;
      error("Procedure call with return type");
    }
    SymbolEntry* currentPar = e->u.eFunction.firstArgument;
    if (currentPar !=NULL && t->u.proccall.block == NULL) 
    {
      error ("Different number of parameters");
    }
    else if (currentPar ==NULL && t->u.proccall.block != NULL)
    {
      error ("Different number of parameters");
    }
    SymbolEntry* lastPar = e->u.eFunction.lastArgument;
    // printf("Proc Call with name %s\n",t->u.proccall.id);
    ast_sem(t->u.proccall.block,currentPar,lastPar);
    return;
  }
  case RETURN:
  {
    hasReturn +=1;
    ast_sem(t->u.ret.right,NULL,NULL);
    linecount = t->linenumber;
    if (currentFunctions != NULL && currentFunctions->e != NULL)
    {
      returnMismatch(currentFunctions->e->u.eFunction.resultType,t->u.ret.right,"Return mismatch");
    }
    else
    {
      error("Return mismatch");
    }
    return;
  }
  case STRING:
  {
    return;
  }  
  case NUMBER:
    return;
  case CONSTANT:
    return;  
  case EXIT:
  {
    hasexit +=1;
    linecount = t->linenumber;
    if (currentFunctions != NULL && currentFunctions->e != NULL)
    {
      exitMismatch(currentFunctions->e->u.eFunction.resultType, "Exit mismatch");
    }
    else if(currentFunctions == NULL)
    {
      error("Exit mismatch");
    }
    return;
  }   
  }
}
