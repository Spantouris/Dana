#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "ast.h"
#include "symbol.h"
#include "error.h"

#include <llvm-c/Core.h>
#include <llvm-c/ExecutionEngine.h>
#include <llvm-c/Target.h>
#include <llvm-c/Analysis.h>
#include <llvm-c/BitWriter.h>


static ast ast_make (Command k, Type t, char* s,char ch, int n, ast l, ast r,int line) {
  ast p;
  if ((p = malloc(sizeof(struct ast_node))) == NULL)
    exit(1);

  switch (k) {
    case STRING:
      p->u.string.st = s;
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

ast ast_fdef(ast header,ast local,ast block)
{
  ast p;
  if ((p = malloc(sizeof(struct ast_node))) == NULL)
    exit(1);

  p->k = DEF;
  p->u.def.header = header;
  p->u.def.local = local;
  p->u.def.block = block;

  return p;
}

ast ast_decl(ast header)
{
  return ast_make(DECL,NULL,'\0','\0',0,NULL,header,0);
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

ast ast_exit()
{
  return ast_make(EXIT,NULL,'\0','\0',0,NULL,NULL,0);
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

SymbolEntry * lookupFunc(char * s) {
  SymbolEntry *e = lookupEntry(s, LOOKUP_ALL_SCOPES, false);
  if(e==NULL)
  {
    //error("Function with name %s doesn't exist",s);
    if(strcmp("writeString",s) == 0)
    {
      printf("Na ginei implement\n");
    }
    return NULL;
  }else
  {
    return e;
  }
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
  if (!equalType(typicalPar, right))
  {
    error(msg);
  }
}

void returnMismatch(Type funcReturn, ast retValue, const char* msg)
{
  Type right = getType(retValue);
  if (!equalType(funcReturn, right))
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
SymbolEntry *currentParameter = NULL;
SymbolEntry *lastParameter = NULL;

int linecount = 0;
int loopnumber = 0;

void ast_sem(ast t)
{
  if (t==NULL){
    return;
  }
  switch (t->k){
  case SEQ:
  {
    ast_sem(t->u.block.left);
    // if(loopBreak || loopContinue)
    //   return;
    ast_sem(t->u.block.right);
    return;
  }
  case HEADER:
    //printf("%d\n",currentFunctions->e);
    ast_sem(t->u.header.fpar);
    return;
  case DEF:
  {
    t->u.def.s = t->u.def.header->u.header.s;
    t->u.def.t = t->u.def.header->u.header.t;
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
      printf("Def: %s with nesting: %d and type: %d\n",t->u.def.s,currentScope->nestingLevel,t->u.def.t);
      Func f = malloc(sizeof(struct functions));
      f->e = NULL;
      f->prev = currentFunctions;
      f->name = t->u.def.s;
      currentFunctions = f;
      ast_sem(t->u.def.local);
      ast_sem(t->u.def.block);
      t->u.def.numVars=currentScope->negOffset;
      closeScope();
      free(f);
    }
    else
    {
      SymbolEntry *e = newFunction(t->u.def.s);
      openScope();
      printf("Def: %s with nesting: %d and type: %d\n",t->u.def.s,currentScope->nestingLevel,t->u.def.t);
      Func f = malloc(sizeof(struct functions));
      f->e = e;
      f->prev = currentFunctions;
      f->name = t->u.def.s;
      currentFunctions = f;
      functionParam=1;
      ast_sem(t->u.def.header);
      functionParam=0;
      endFunctionHeader(e,t->u.def.t);
      ast_sem(t->u.def.local);
      ast_sem(t->u.def.block);
      t->u.def.numVars = currentScope->negOffset;
      closeScope();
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
    SymbolEntry *e = newFunction(t->u.decl.id);
    forwardFunction(e);
    openScope();
    printf("Decl: %s with nesting: %d and type: %d\n",t->u.decl.id,currentScope->nestingLevel,t->u.decl.t);
    Func f = malloc(sizeof(struct functions));
    f->e = e;
    f->prev = currentFunctions;
    f->name = t->u.decl.id;
    currentFunctions = f;
    functionParam=1;
    ast_sem(t->u.decl.right);
    functionParam=0;
    endFunctionHeader(f->e,t->u.decl.t);
    closeScope();
    Func x = currentFunctions;
    currentFunctions = x->prev;
    free(x);
    return;
  }
  case FPAR:
    ast_sem(t->u.block.left);
    ast_sem(t->u.block.right);
    return;
  case FTYPE:
    if(t->u.ftype.ty != NULL)
    {
      ast_sem(t->u.ftype.ty);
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
      ast_sem(t->u.ftype.right);
      if(arraySize!=0)
      {
        Type temp = typeArray(arraySize,t->u.ftype.t);
        tid = typeIArray(temp);
        tid->dimensions = currentDims;
      }else
      {
        tid = typeIArray(t->u.ftype.t);
      }
    }
    return;
  case NUMBER:
    return;
  case CONSTANT:
    return;
  case VAR:
    linecount = t->linenumber;
    ast_sem(t->u.block.right);
    ast_sem(t->u.block.left);
    arraySize = 0;
    ref = 0;
    currentDims = 0;
    return;
  case ARRAY:
    if(arraySize != 0)
    {
      if(t->u.array.num==0)
      {
        error("Zero Dimension");
      }
      arraySize *= t->u.array.num;
    }
    else
    {
      arraySize += t->u.array.num;
      if(arraySize==0)
      {
        error("First Dimension zero");
      }
    }
    currentDims++;
    ast_sem(t->u.array.right);
    return;
  case TYPE:
    ast_sem(t->u.type.right);
    if(arraySize!=0)
    {
      ref=1;
      tid = typeArray(arraySize,t->u.type.t);
      tid->dimensions = currentDims;
    }else{
      tid = t->u.type.t;
    }

    return;
  case IDSEQ:
    //printf("%d size\n", arraySize);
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
    ast_sem(t->u.idseq.right);
    return;
  case ID:
  {
    linecount = t->linenumber;
    SymbolEntry *e = lookup(t->u.identifier.id);
    t->u.identifier.t = e->u.eVariable.type;
    currentVariable=e;
    if(e->u.eVariable.type->kind == TYPE_ARRAY)
    {
      if(currentDims != e->u.eVariable.type->dimensions)
      {
        error("Dimensions mismatch");
      }
    }else if(currentDims!=0)
    {
        error("Variable is not an array");
    }
    currentDims = 0;
    return;
  }
  case PLUS:
    linecount = t->linenumber;
    ast_sem(t->u.block.left);
    ast_sem(t->u.block.right);
    t->u.block.t = checkMismatch(t->u.block.left, t->u.block.right,0,"operator mismatch in +");
    return;
  case MINUS:
    linecount = t->linenumber;
    ast_sem(t->u.block.left);
    ast_sem(t->u.block.right);
    t->u.block.t = checkMismatch(t->u.block.left, t->u.block.right,0,"operator mismatch in -");
    return;
  case DIV:
    linecount = t->linenumber;
    ast_sem(t->u.block.left);
    ast_sem(t->u.block.right);
    t->u.block.t = checkMismatch(t->u.block.left, t->u.block.right,0,"operator mismatch in /");
    return;
  case MULT:
    linecount = t->linenumber;
    ast_sem(t->u.block.left);
    ast_sem(t->u.block.right);
    t->u.block.t = checkMismatch(t->u.block.left, t->u.block.right,0,"operator mismatch in *");
    return;
  case MOD:
    linecount = t->linenumber;
    ast_sem(t->u.block.left);
    ast_sem(t->u.block.right);
    t->u.block.t = checkMismatch(t->u.block.left, t->u.block.right,0,"operator mismatch in %");
    return;
  case EQ:
    linecount = t->linenumber;
    ast_sem(t->u.block.left);
    ast_sem(t->u.block.right);
    t->u.block.t = checkMismatch(t->u.block.left, t->u.block.right,1,"operator mismatch in =");
    return;
  case LT:
    linecount = t->linenumber;
    ast_sem(t->u.block.left);
    ast_sem(t->u.block.right);
    t->u.block.t = checkMismatch(t->u.block.left, t->u.block.right,1,"operator mismatch in <");
    return;
  case GT:
    linecount = t->linenumber;
    ast_sem(t->u.block.left);
    ast_sem(t->u.block.right);
    t->u.block.t = checkMismatch(t->u.block.left, t->u.block.right,1,"operator mismatch in >");
    return;
  case GE:
    linecount = t->linenumber;
    ast_sem(t->u.block.left);
    ast_sem(t->u.block.right);
    t->u.block.t = checkMismatch(t->u.block.left, t->u.block.right,1,"operator mismatch in >=");
    return;
  case LE:
    linecount = t->linenumber;
    ast_sem(t->u.block.left);
    ast_sem(t->u.block.right);
    t->u.block.t = checkMismatch(t->u.block.left, t->u.block.right,1,"operator mismatch in <=");
    return;
  case NE:
    linecount = t->linenumber;
    ast_sem(t->u.block.left);
    ast_sem(t->u.block.right);
    t->u.block.t = checkMismatch(t->u.block.left, t->u.block.right,1,"operator mismatch in <>");
    return;
  case UMIN:
    linecount = t->linenumber;
    ast_sem(t->u.block.left);
    ast_sem(t->u.block.right);
    t->u.block.t = checkMismatch(t->u.block.left, t->u.block.right,0,"operator mismatch in -");
    return;
  case UPL:
    linecount = t->linenumber;
    ast_sem(t->u.block.left);
    ast_sem(t->u.block.right);
    t->u.block.t = checkMismatch(t->u.block.left, t->u.block.right,0,"operator mismatch in +");
    return;
  case IF:
    linecount = t->linenumber;
    ast_sem(t->u.uif.cond);
    ast_sem(t->u.uif.block);
    ast_sem(t->u.uif.elseif);
    ast_sem(t->u.uif.elseb);
    return;
  case ELIF:
    linecount = t->linenumber;
    ast_sem(t->u.elif.cond);
    ast_sem(t->u.elif.block);
    ast_sem(t->u.elif.next);
    return;
  case LOOP:
  {
    loopnumber++;
    Loop te = malloc(sizeof(struct loops));
    te->id = t->u.loop.id;
    te->next = currentLoops;
    currentLoops = te;
    ast_sem(t->u.loop.block);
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
    ast_sem(t->u.block.left);
    ast_sem(t->u.block.right);
    t->u.block.t = checkMismatch(t->u.block.left, t->u.block.right,0,"mismatch in assignment");
    return;
  case AND:
    linecount = t->linenumber;
    ast_sem(t->u.block.left);
    ast_sem(t->u.block.right);
    t->u.block.t = condMismatch(t->u.block.left, t->u.block.right,"and mismatch");
    return;
  case OR:
    linecount = t->linenumber;
    ast_sem(t->u.block.left);
    ast_sem(t->u.block.right);
    t->u.block.t = condMismatch(t->u.block.left, t->u.block.right,"or mismatch");
    return;
  case LOR:
    linecount = t->linenumber;
    ast_sem(t->u.block.left);
    ast_sem(t->u.block.right);
    t->u.block.t = logicalMismatch(t->u.block.left, t->u.block.right,"Lor mismatch");
    return;
  case LAND:
    linecount = t->linenumber;
    ast_sem(t->u.block.left);
    ast_sem(t->u.block.right);
    t->u.block.t = logicalMismatch(t->u.block.left, t->u.block.right,"Land mismatch");
    return;
   case LNOT:{
    linecount = t->linenumber;
    ast_sem(t->u.block.left);
    Type left = getType(t->u.block.left);
    if (equalType(left, typeChar))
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
    ast_sem(t->u.block.left);
    Type left = getType(t->u.block.left);
    if (equalType(left, typeBoolean))
    {
      t->u.block.t = typeBoolean;
    }
    else
    {
      error("not mismatch");
    }
    return;
  }
  case EXIT:
    return;
  case KOMMA:{
    ast_sem(t->u.block.left);
    linecount = t->u.block.left->linenumber;
    if(currentParameter!=NULL)
    {
      printf("%d\n", currentParameter->u.eParameter.type);
      if(currentParameter == lastParameter && t->u.block.right!=NULL)
      {
          error("Different number of parameters");
      }
      parameterMismatch(currentParameter->u.eParameter.type, t->u.block.left,"Parameter mismatch");
      currentParameter = currentParameter->u.eParameter.next;
    }
    ast_sem(t->u.block.right);
    return;
  }
  case FUNCCALL:{
    linecount = t->linenumber;
    SymbolEntry *e = lookupFunc(t->u.funccall.s);
    t->u.funccall.t = e->u.eFunction.resultType;
    currentParameter = e->u.eFunction.firstArgument;
    lastParameter = e->u.eFunction.lastArgument;
    printf("Func Call with name %s and type %d\n",t->u.funccall.s,t->u.funccall.t);
    ast_sem(t->u.funccall.fpar);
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
    currentParameter = e->u.eFunction.firstArgument;
    lastParameter = e->u.eFunction.lastArgument;
    printf("Proc Call with name %s\n",t->u.proccall.id);
    ast_sem(t->u.proccall.block);
    return;
  }
  case ARRAYL:{
    currentDims++;
    ast_sem(t->u.arrayl.left);
    //Me auto edw lunoume to provlima me ta emfoleumena arrays kai me tis metavlites eswterika
    //Prepei na treksoume prwta to left meta na anathesoume to reftype kai meta deksia...
    t->u.arrayl.t = currentVariable->u.eVariable.type->refType;
    ast_sem(t->u.arrayl.right);
    Type right = getType(t->u.arrayl.right);
    if (!equalType(right, typeInteger))
    {
      error("Dimension need to be an integer");
    }
    return;
  }
  case STRING:
  {
    // printf("Hello\n");  //Implement
    return;
  }
  case RETURN:
  {
    ast_sem(t->u.ret.right);
    linecount = t->linenumber;
    if (currentFunctions != NULL)
    {
      returnMismatch(currentFunctions->e->u.eFunction.resultType,t->u.ret.right,"Return mismatch");
    }
    else
    {
      error("Return mismatch");
    }
    return;
  }
  }
}

typedef union{
  int i;
  char c;
} type;

typedef struct function_refs
{
  LLVMValueRef functionRef;
  char* name;
  struct function_refs * prev;
  type vars[0];
} *FuncRef;

FuncRef currentFuncRef = NULL,headFuncRef = NULL;


LLVMValueRef constant32Int(int n)
{
  return LLVMConstInt(LLVMInt32Type(),n,true);
}

LLVMValueRef constant8Int(int n)
{
  return LLVMConstInt(LLVMInt8Type(),n,true);
}

char* makeNewName(char* funcName,char* varName)
{
  char * newname = malloc(sizeof(strlen(funcName)+strlen(varName)+2));
  newname[0]='\0';
  const char * under = "_";
  strcat(newname,funcName);
  strcat(newname,under);
  strcat(newname,varName);
  return newname;
}

LLVMModuleRef mod = NULL;
LLVMPassManagerRef fpm = NULL;
LLVMBuilderRef Builder = NULL;
LLVMBasicBlockRef mainBlock = NULL;
LLVMValueRef func = NULL;

typedef struct LLVMfunctions
{
  unsigned int nestingLevel;
  char* name;
  struct functions *prev;
}*LLVMFunc;
LLVMFunc currentLLVMFunctions = NULL;
// SymbolEntry *currentParameter = NULL;
// SymbolEntry *lastParameter = NULL;

typedef struct loopsLLVM
{
  char* id;
  LLVMBasicBlockRef loopblock;
  LLVMBasicBlockRef afterblock;
  struct loops *next;
}*LoopLLVM;

int assignment = 0;

LoopLLVM currentLLVMLoops = NULL;

LLVMValueRef ast_compile(ast t, LLVMBasicBlockRef afterBlock, LLVMBasicBlockRef elseBlock, LLVMValueRef prevArray)
{
  if (t==NULL){
    return;
  }
  switch (t->k){
  case SEQ:
  {
    ast_compile(t->u.block.left,NULL,NULL,NULL);
    ast_compile(t->u.block.right,NULL,NULL,NULL);
    return;
  }
  case HEADER:
  {
    return;
  }
  case DEF:
  {
    if (currentLLVMFunctions == NULL)
    {
      LLVMTypeRef ret = LLVMFunctionType(LLVMInt32Type(),NULL,0,0);

      func = LLVMAddFunction(mod,t->u.def.s,ret);

      LLVMBuildCall(Builder,func,NULL,0,"FirstCall");

      LLVMBasicBlockRef BB = LLVMAppendBasicBlock(func,"entry");

      LLVMPositionBuilderAtEnd(Builder,BB);
      
      LLVMFunc temp = malloc(sizeof(struct LLVMfunctions));
      temp->name = t->u.def.s;
      temp->prev = NULL;
      temp->nestingLevel = 1;

      currentLLVMFunctions = temp;

      openScope();
      ast_compile(t->u.def.local,NULL,NULL,NULL);
      ast_compile(t->u.def.block,NULL,NULL,NULL);
      closeScope();
      free(temp);
      LLVMBuildRet(Builder,constant32Int(0));
      LLVMPositionBuilderAtEnd(Builder,mainBlock);
    }
    else 
    {
      LLVMTypeRef ret = LLVMFunctionType(LLVMInt32Type(),NULL,0,0);

      LLVMValueRef prevFunc = func;

      func = LLVMAddFunction(mod,t->u.def.s,ret);
      LLVMBasicBlockRef BB = LLVMAppendBasicBlock(func,"entry");

      LLVMBasicBlockRef prev = LLVMGetInsertBlock(Builder);

      LLVMPositionBuilderAtEnd(Builder,BB);
      
      LLVMFunc temp = malloc(sizeof(struct LLVMfunctions));
      temp->name = t->u.def.s;
      temp->nestingLevel = currentScope->nestingLevel + 1;
      temp->prev = currentLLVMFunctions;
      currentLLVMFunctions = temp;

      openScope();
      // ast_compile(t->u.def.header,NULL,NULL);
      ast_compile(t->u.def.local,NULL,NULL,NULL);
      ast_compile(t->u.def.block,NULL,NULL,NULL);
      closeScope();

      currentLLVMFunctions = currentLLVMFunctions->prev;
      free(temp);

      func = prevFunc;

      //Remove after we make return
      LLVMBuildRet(Builder,constant32Int(0));

      LLVMPositionBuilderAtEnd(Builder,prev);
    }

    return;
  }
  case DECL:
  {
    //Implement
    return NULL;
  }
  case FPAR:
    return NULL;

  case FTYPE:
    return NULL;

  case NUMBER:
  {
    return constant32Int(t->u.number.num);
  }
  case CONSTANT:
  {
    return constant8Int(t->u.constant.ch);
  }
  case VAR:
  {
    ast_compile(t->u.block.left,NULL,NULL,NULL);
    return NULL;
  }  
  case ARRAY:
    return NULL;
  case TYPE:
    return NULL;
  case IDSEQ:
  {
    char* newname = makeNewName(currentLLVMFunctions->name,t->u.idseq.id);
    newVariable(t->u.idseq.id, t->u.idseq.t);

    LLVMValueRef global = NULL;

    // Change Type
    if(t->u.idseq.t == typeInteger)
    {
      global=  LLVMAddGlobal(mod,LLVMInt32Type(),newname);
      LLVMSetInitializer(global,constant32Int(0));
    }
    else if(t->u.idseq.t == typeChar)
    {
      global =  LLVMAddGlobal(mod,LLVMInt8Type(),newname);
      LLVMSetInitializer(global,constant8Int(0));
    }
    else
    {
      LLVMTypeRef arrayType = NULL;
      LLVMTypeRef initialize = NULL;
      if(t->u.idseq.t->refType == typeInteger)
      {
        arrayType = LLVMArrayType(LLVMInt32Type(),t->u.idseq.t->size);
        LLVMValueRef* inits = malloc(sizeof(LLVMInt32Type()) * t->u.idseq.t->size);
        for(int i=0;i < t->u.idseq.t->size;i++)
        {
          inits[i] = constant32Int(0);
        }
        initialize = LLVMConstArray(LLVMInt32Type(),inits,t->u.idseq.t->size);
      }
      else if(t->u.idseq.t->refType == typeChar)
      {
        arrayType = LLVMArrayType(LLVMInt8Type(),t->u.idseq.t->size);

        LLVMValueRef* inits = malloc(sizeof(LLVMInt8Type()) * t->u.idseq.t->size);
        for(int i=0;i < t->u.idseq.t->size;i++)
        {
          inits[i] = constant8Int(0);
        }

        initialize = LLVMConstArray(LLVMInt8Type(),inits,t->u.idseq.t->size);       
      }
      else
      {
        error("Internal error ast.c 1136 line");
      }      
      global =  LLVMAddGlobal(mod,arrayType,newname);
      LLVMSetInitializer(global,initialize);
    }
    LLVMSetLinkage(global,LLVMPrivateLinkage);
    ast_compile(t->u.idseq.right,NULL,NULL,NULL);
    return NULL;
  }
  case ID:
  {
    SymbolEntry *e = lookup(t->u.identifier.id);
    LLVMFunc tempFunc = currentLLVMFunctions;
    while(tempFunc->nestingLevel!=e->nestingLevel)
    {
      tempFunc=tempFunc->prev;
    }
    char* newname = makeNewName(tempFunc->name,t->u.identifier.id);  
    LLVMValueRef getGlobal = LLVMGetNamedGlobal(mod,newname);
    if(assignment)
    {
      return getGlobal;
    }
    return LLVMBuildLoad(Builder,getGlobal,"tempLoad");
  }
  // Check if numbers returned need fixing
  case ARRAYL:
  {
    if(!assignment)
    {
      LLVMValueRef value = ast_compile(t->u.arrayl.right,NULL,NULL,NULL);
      if(t->u.arrayl.left != NULL && t->u.arrayl.left->k != ID)
      {
        LLVMValueRef newNext = NULL;
        if(prevArray != NULL)
        {
          newNext = LLVMBuildMul(Builder,value,prevArray,"newSize");
        }
        else
        {
          newNext = value;
        }
        assignment = 1;
        return ast_compile(t->u.arrayl.left,NULL,NULL,newNext);
      }
      assignment = 1;
      LLVMValueRef variable = ast_compile(t->u.arrayl.left,NULL,NULL,NULL);
      assignment = 0;
      LLVMValueRef* indices = malloc(sizeof(LLVMValueRef)*2);
      indices[0] = constant32Int(0);
      if(prevArray != NULL)
      {
        value = LLVMBuildMul(Builder,value,prevArray,"finalSize");
      }
      indices[1] = value;
      LLVMValueRef arrayElem = LLVMBuildInBoundsGEP(Builder,variable,indices,2,"pointer_array");
      return LLVMBuildLoad(Builder,arrayElem,"tempLoad");
    }
    assignment = 0;
    LLVMValueRef value = ast_compile(t->u.arrayl.right,NULL,NULL,NULL);
    if(t->u.arrayl.left != NULL && t->u.arrayl.left->k != ID)
    {
      LLVMValueRef newNext = NULL;
      if(prevArray != NULL)
      {
        newNext = LLVMBuildMul(Builder,value,prevArray,"newSize");
      }
      else
      {
        newNext = value;
      }
      assignment = 1;
      return ast_compile(t->u.arrayl.left,NULL,NULL,newNext);
    }
    assignment = 1;
    LLVMValueRef variable = ast_compile(t->u.arrayl.left,NULL,NULL,NULL);
    
    LLVMValueRef* indices = malloc(sizeof(LLVMValueRef)*2);
    indices[0] = constant32Int(0);
    if(prevArray != NULL)
    {
      value = LLVMBuildMul(Builder,value,prevArray,"finalSize");
    }
    indices[1] = value;
    return  LLVMBuildInBoundsGEP(Builder,variable,indices,2,"pointer_array");
  }
  case ASSI:
  {
    assignment = 0;
    LLVMValueRef value = ast_compile(t->u.block.right,NULL,NULL,NULL);
    assignment = 1;
    LLVMValueRef var = ast_compile(t->u.block.left,NULL,NULL,NULL);
    assignment = 0;
    return LLVMBuildStore(Builder,value,var);
  }
  case PLUS:
  {
    LLVMValueRef left = ast_compile(t->u.block.left,NULL,NULL,NULL);
    LLVMValueRef right = ast_compile(t->u.block.right,NULL,NULL,NULL);
    return LLVMBuildAdd(Builder,left,right,"addtemp");
  }
  case MINUS:
  {
    LLVMValueRef left = ast_compile(t->u.block.left,NULL,NULL,NULL);
    LLVMValueRef right = ast_compile(t->u.block.right,NULL,NULL,NULL);
    return LLVMBuildSub(Builder,left,right,"subtemp");
  }
  case DIV:
  {
    LLVMValueRef left = ast_compile(t->u.block.left,NULL,NULL,NULL);
    LLVMValueRef right = ast_compile(t->u.block.right,NULL,NULL,NULL);
    return LLVMBuildUDiv(Builder,left,right,"divtemp");
  }
  case MULT:
  {
    LLVMValueRef left = ast_compile(t->u.block.left,NULL,NULL,NULL);
    LLVMValueRef right = ast_compile(t->u.block.right,NULL,NULL,NULL);
    return LLVMBuildMul(Builder,left,right,"multtemp");
  }
  case MOD:
  {
    LLVMValueRef left = ast_compile(t->u.block.left,NULL,NULL,NULL);
    LLVMValueRef right = ast_compile(t->u.block.right,NULL,NULL,NULL);
    return LLVMBuildURem(Builder,left,right,"modtemp");
  }
  case EQ:
  {
    LLVMValueRef left = ast_compile(t->u.block.left,NULL,NULL,NULL);
    LLVMValueRef right = ast_compile(t->u.block.right,NULL,NULL,NULL);
    return LLVMBuildICmp (Builder,LLVMIntEQ, left,right, "condtemp");
  }
  case LT:
  {
    LLVMValueRef left = ast_compile(t->u.block.left,NULL,NULL,NULL);
    LLVMValueRef right = ast_compile(t->u.block.right,NULL,NULL,NULL);
    return LLVMBuildICmp (Builder,LLVMIntULT, left,right, "condtemp");
  }
  case GT:
  {
    LLVMValueRef left = ast_compile(t->u.block.left,NULL,NULL,NULL);
    LLVMValueRef right = ast_compile(t->u.block.right,NULL,NULL,NULL);
    return LLVMBuildICmp (Builder,LLVMIntUGT, left,right, "condtemp");
  }
  case GE:
  {
    LLVMValueRef left = ast_compile(t->u.block.left,NULL,NULL,NULL);
    LLVMValueRef right = ast_compile(t->u.block.right,NULL,NULL,NULL);
    return LLVMBuildICmp (Builder,LLVMIntUGE, left,right, "condtemp");
  }
  case LE:
  {
    LLVMValueRef left = ast_compile(t->u.block.left,NULL,NULL,NULL);
    LLVMValueRef right = ast_compile(t->u.block.right,NULL,NULL,NULL);
    return LLVMBuildICmp (Builder,LLVMIntULE, left,right, "condtemp");
  }
  case NE:
  {
    LLVMValueRef left = ast_compile(t->u.block.left,NULL,NULL,NULL);
    LLVMValueRef right = ast_compile(t->u.block.right,NULL,NULL,NULL);
    return LLVMBuildICmp (Builder,LLVMIntNE, left,right, "condtemp");
  }
  case UMIN:
  {    
    LLVMValueRef left = constant32Int(-1);
    LLVMValueRef right = ast_compile(t->u.block.right,NULL,NULL,NULL);
    return LLVMBuildMul(Builder,left,right,"multtemp");
  }
  case UPL:
  {
    return ast_compile(t->u.block.right,NULL,NULL,NULL);
  }
  case IF:
  {
    LLVMValueRef cond = ast_compile(t->u.uif.cond,NULL,NULL,NULL);
    LLVMBasicBlockRef BB1 = LLVMAppendBasicBlock(func,"ifcond");  
    if(t->u.uif.elseif != NULL)
    {
        LLVMBasicBlockRef BB2 = LLVMAppendBasicBlock(func,"elseifcond"); 
        LLVMBasicBlockRef BB3 = LLVMAppendBasicBlock(func,"aftercond");         
        LLVMValueRef ifstate = LLVMBuildCondBr(Builder,cond,BB1,BB2);   
        LLVMPositionBuilderAtEnd(Builder,BB1);
        LLVMValueRef block = ast_compile(t->u.uif.block,NULL,NULL,NULL);
        LLVMBuildBr(Builder,BB3);
        LLVMPositionBuilderAtEnd(Builder,BB2);
        if(t->u.uif.elseb != NULL)
        {
            LLVMBasicBlockRef BB4 = LLVMAppendBasicBlock(func,"elsecond");
            LLVMValueRef elseif = ast_compile(t->u.uif.elseif,BB3,BB4,NULL);
            LLVMPositionBuilderAtEnd(Builder,BB4);
            LLVMValueRef elseb = ast_compile(t->u.uif.elseb,NULL,NULL,NULL);
            LLVMBuildBr(Builder,BB3);
            LLVMPositionBuilderAtEnd(Builder,BB3);
        }
        else
        {
          LLVMValueRef elseif = ast_compile(t->u.uif.elseif,BB3,NULL,NULL);
          LLVMPositionBuilderAtEnd(Builder,BB3);
        }
    }
    else if(t->u.uif.elseb != NULL)
    {
      LLVMBasicBlockRef BB2 = LLVMAppendBasicBlock(func,"elsecond");
      LLVMBasicBlockRef BB3 = LLVMAppendBasicBlock(func,"aftercond");    
      LLVMValueRef ifstate = LLVMBuildCondBr(Builder,cond,BB1,BB2);
      LLVMPositionBuilderAtEnd(Builder,BB1);
      LLVMValueRef block = ast_compile(t->u.uif.block,NULL,NULL,NULL);
      LLVMBuildBr(Builder,BB3);
      LLVMPositionBuilderAtEnd(Builder,BB2);
      LLVMValueRef elseb = ast_compile(t->u.uif.elseb,NULL,NULL,NULL);
      LLVMBuildBr(Builder,BB3);
      LLVMPositionBuilderAtEnd(Builder,BB3);
    }
    else
    {
      LLVMBasicBlockRef BB2 = LLVMAppendBasicBlock(func,"aftercond");          
      LLVMValueRef ifstate = LLVMBuildCondBr(Builder,cond,BB1,BB2);    
      LLVMPositionBuilderAtEnd(Builder,BB1);
      LLVMValueRef block = ast_compile(t->u.uif.block,NULL,NULL,NULL);
      LLVMBuildBr(Builder,BB2);
      LLVMPositionBuilderAtEnd(Builder,BB2);
    }
    return NULL;
  }
  case ELIF:
  {
    LLVMValueRef cond = ast_compile(t->u.elif.cond,NULL,NULL,NULL);
    LLVMBasicBlockRef BB1 = LLVMAppendBasicBlock(func,"elifcond");    
    if(t->u.elif.next != NULL)
    {
        LLVMBasicBlockRef BB2 = LLVMAppendBasicBlock(func,"nextelifcond"); 
        LLVMValueRef elifstate = LLVMBuildCondBr(Builder,cond,BB1,BB2);
        LLVMPositionBuilderAtEnd(Builder,BB1);
        LLVMValueRef block = ast_compile(t->u.elif.block,NULL,NULL,NULL);
        LLVMBuildBr(Builder,afterBlock);
        LLVMPositionBuilderAtEnd(Builder,BB2);
        LLVMValueRef next = ast_compile(t->u.elif.next,afterBlock,elseBlock,NULL);
    }
    else
    {
      if(elseBlock != NULL)
      {
        LLVMValueRef elifstate = LLVMBuildCondBr(Builder,cond,BB1,elseBlock);
        LLVMPositionBuilderAtEnd(Builder,BB1);
        LLVMValueRef block = ast_compile(t->u.elif.block,NULL,NULL,NULL);
        LLVMBuildBr(Builder,afterBlock);
      }
    }
    return NULL;    
  }
  case LOOP:
  {
    LLVMBasicBlockRef BB1 = LLVMAppendBasicBlock(func,"loopblock"); 
    LLVMBuildBr(Builder,BB1);

    LLVMPositionBuilderAtEnd(Builder,BB1);
    LLVMBasicBlockRef BB2 = LLVMAppendBasicBlock(func,"afterloop");

    LoopLLVM temp = malloc(sizeof(struct loopsLLVM));  
    temp->loopblock = BB1;
    temp->afterblock = BB2;
    temp->next = currentLLVMLoops;
    if (t->u.loop.id != NULL)
    {
      temp->id=t->u.loop.id;
    }
    currentLLVMLoops = temp;    
    LLVMValueRef block = ast_compile(t->u.loop.block,NULL,NULL,NULL);
    currentLLVMLoops = currentLLVMLoops->next;
    free(temp);

    LLVMBuildBr(Builder,BB1);
    LLVMPositionBuilderAtEnd(Builder,BB2); 
    return NULL;
  }
  case BREAK:
  {
    LoopLLVM te = currentLLVMLoops;
    while (te!=NULL && t->u.ubreak.st != NULL)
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
        LLVMBuildBr(Builder,te->afterblock);
        return NULL;
      }
    }
    LLVMBuildBr(Builder,currentLLVMLoops->afterblock);    
    return NULL;
  }
  case CONTINUE:
  {
    LoopLLVM te = currentLLVMLoops;
    while (te!=NULL && t->u.ucontinue.st != NULL)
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
        LLVMBuildBr(Builder,te->loopblock);
        return NULL;
      }
    }
    LLVMBuildBr(Builder,currentLLVMLoops->loopblock);    
    return NULL;
  }
  case AND:
  {
    LLVMValueRef left = ast_compile(t->u.block.left,NULL,NULL,NULL);
    LLVMValueRef right = ast_compile(t->u.block.right,NULL,NULL,NULL);
    return LLVMBuildAnd(Builder, left, right, "andtemp");
  }
  case OR:
  {
    LLVMValueRef left = ast_compile(t->u.block.left,NULL,NULL,NULL);
    LLVMValueRef right = ast_compile(t->u.block.right,NULL,NULL,NULL);
    return LLVMBuildOr(Builder, left, right, "ortemp");
  }
  // LEFT TO TEST 
  case LOR:
  {
    LLVMValueRef left = ast_compile(t->u.block.left,NULL,NULL,NULL);
    LLVMValueRef right = ast_compile(t->u.block.right,NULL,NULL,NULL);
    return LLVMBuildOr(Builder, left, right, "lortemp");
  }
  case LAND:
  {
    LLVMValueRef left = ast_compile(t->u.block.left,NULL,NULL,NULL);
    LLVMValueRef right = ast_compile(t->u.block.right,NULL,NULL,NULL);
    return LLVMBuildAnd(Builder, left, right, "landtemp");
  }
  case LNOT:
  {
    LLVMValueRef left = ast_compile(t->u.block.left,NULL,NULL,NULL);
    return LLVMBuildNot(Builder, left, "lnottemp");
  }
  case NOT:
  {
    LLVMValueRef left = ast_compile(t->u.block.left,NULL,NULL,NULL);
    return LLVMBuildNot(Builder, left, "nottemp");
  }
  case EXIT:
    return NULL;
  case KOMMA:
    return NULL;
  case FUNCCALL:
    return NULL;
  case PROCCALL:
    return NULL;
  case STRING:
    return NULL;
  case RETURN:
    return NULL;
  }
}

void ast_llvm (ast t)
{
  printf("---------LLVM---------\n\n");
  mod = LLVMModuleCreateWithName("zds");
  fpm = LLVMCreateFunctionPassManagerForModule(mod);

  LLVMInitializeFunctionPassManager(fpm);

  LLVMTypeRef ret = LLVMFunctionType(LLVMInt32Type(),NULL,0,0);

  func = LLVMAddFunction(mod,"main",ret);

  mainBlock = LLVMAppendBasicBlock(func,"entry");

  Builder = LLVMCreateBuilder();

  LLVMPositionBuilderAtEnd(Builder,mainBlock);

  LLVMValueRef x = ast_compile(t,NULL,NULL,NULL);

  LLVMBuildRet(Builder,constant32Int(0));

  printf("%s\n",LLVMPrintModuleToString(mod));

  return;
}
