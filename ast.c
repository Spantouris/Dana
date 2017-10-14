#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "ast.h"
#include "symbol.h"
#include "error.h"

static ast ast_make (Command k, Type t, char* s,char ch, int n, ast l, ast r,int line) {
  ast p;
  if ((p = malloc(sizeof(struct ast))) == NULL)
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
  if ((p = malloc(sizeof(struct ast))) == NULL)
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

ast ast_var( ast l, ast r)
{
	return ast_make(VAR,NULL,'\0','\0',0,l,r,0);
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
  if ((p = malloc(sizeof(struct ast))) == NULL)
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
  if ((p = malloc(sizeof(struct ast))) == NULL)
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

// static char* loopId;
// static int loopBreak = 0;
// static int loopContinue= 0;

// int ast_run(ast t)
// {
//   if (t==NULL){
//     return 0;
//   }
//
//   switch (t->k){
//   case SEQ:
//   {
//     ast_run(t->u.block.left);
//     if(loopBreak || loopContinue)
//       return 0;
//     ast_run(t->u.block.right);
//     return 0;
//   }
//   case IF:{
//     int active = 0;
//     if (ast_run(t->u.uif.cond)!=0)
//     {
//       active = 1;
//       printf("if: ");
//       ast_run(t->u.uif.block);
//     }
//     else if ( t->u.uif.elseif != NULL)
//     {
//       active = ast_run(t->u.uif.elseif);
//     }
//
//     if( t->u.uif.elseb != NULL && !active)
//     {
//       printf("else: ");
//       ast_run(t->u.uif.elseb);
//     }
//     return 0;
//   }
//   case LOOP:
//     printf("%s:\n",t->u.loop.id);
//     while(true)
//     {
//       ast_run(t->u.loop.block);
//       if(loopBreak && (strcmp(t->u.loop.id,loopId)==0 || strcmp(loopId,"") == 0))
//       {
//         loopBreak = 0;
//         break;
//       }
//       else if(loopContinue  && (strcmp(t->u.loop.id,loopId)==0 || strcmp(loopId,"") == 0))
//       {
//         loopContinue = 0;
//       }
//       else if(loopContinue  && strcmp(t->u.loop.id,loopId)!=0)
//       {
//         break;
//       }
//       else if(loopBreak && strcmp(t->u.loop.id,loopId)!=0)
//       {
//         break;
//       }
//     }
//     return 0;
//   case BREAK:
//     loopBreak = 1;
//     loopId = t->u.ubreak.st;
//     return 0;
//   case CONTINUE:
//     loopContinue = 1;
//     loopId = t->u.ubreak.st;
//     return 0;
//   case ELIF:{
//     int active = 0;
//
//     if(ast_run(t->u.elif.cond)!=0)
//     {
//       active = 1;
//       printf("elif: ");
//       ast_run(t->u.elif.block);
//     }
//     else if(t->u.elif.next!=NULL)
//     {
//       active = ast_run(t->u.elif.next);
//     }
//
//     return active;
//   }
//   case ARRAY:
//     printf("[%d]",t->u.array.num);
//     ast_run(t->u.block.right);
//     return;
//   case VAR:
//     ast_run(t->u.block.left);
//     ast_run(t->u.block.right);
//     return;
//   case TYPE:
//     ast_run(t->u.type.right);
//     return;
//   case IDSEQ:
//     ast_run(t->u.idseq.right);
//     return;
//   case PLUS:
//     printf("%d\n",ast_run(t->u.block.left) + ast_run(t->u.block.right));
//     return ast_run(t->u.block.left) + ast_run(t->u.block.right);
//   case MINUS:
//     printf("%d\n",ast_run(t->u.block.left) - ast_run(t->u.block.right));
//     return ast_run(t->u.block.left) - ast_run(t->u.block.right);
//   case MULT:
//     printf("%d\n",ast_run(t->u.block.left) * ast_run(t->u.block.right));
//     return ast_run(t->u.block.left) * ast_run(t->u.block.right);
//   case DIV:
//     printf("%d\n",ast_run(t->u.block.left) / ast_run(t->u.block.right));
//     return ast_run(t->u.block.left) / ast_run(t->u.block.right);
//   case MOD:
//     printf("%d\n",ast_run(t->u.block.left) % ast_run(t->u.block.right));
//     return ast_run(t->u.block.left) % ast_run(t->u.block.right);
//   case LT:
//     printf("%d<%d\n",ast_run(t->u.block.left) , ast_run(t->u.block.right));
//     return ast_run(t->u.block.left) < ast_run(t->u.block.right);
//   case GT:
//     printf("%d>%d\n",ast_run(t->u.block.left) , ast_run(t->u.block.right));
//     return ast_run(t->u.block.left) > ast_run(t->u.block.right);
//   case EQ:
//     printf("%d==%d\n",ast_run(t->u.block.left) , ast_run(t->u.block.right));
//     return ast_run(t->u.block.left) == ast_run(t->u.block.right);
//   case LE:
//     printf("%d<=%d\n",ast_run(t->u.block.left) , ast_run(t->u.block.right));
//     return ast_run(t->u.block.left) <= ast_run(t->u.block.right);
//   case NE:
//     printf("%d!=%d\n",ast_run(t->u.block.left) , ast_run(t->u.block.right));
//     return ast_run(t->u.block.left) != ast_run(t->u.block.right);
//   case GE:
//     printf("%d>=%d\n",ast_run(t->u.block.left) , ast_run(t->u.block.right));
//     return ast_run(t->u.block.left) >= ast_run(t->u.block.right);
//   case NOT:
//     return !ast_run(t->u.block.left);
//   case AND:
//     return ast_run(t->u.block.left) && ast_run(t->u.block.right);
//   case OR:
//     return ast_run(t->u.block.left) || ast_run(t->u.block.right);
//   case LAND:
//     printf("%d\n",ast_run(t->u.block.left) & ast_run(t->u.block.right));
//     return ast_run(t->u.block.left) & ast_run(t->u.block.right);;
//   case LOR:
//     printf("%d\n",ast_run(t->u.block.left) | ast_run(t->u.block.right));
//     return ast_run(t->u.block.left) | ast_run(t->u.block.right);
//   case LNOT:
//     printf("%d\n",~ast_run(t->u.block.left));
//     return ~ast_run(t->u.block.left);
//   case UMIN:
//     return -ast_run(t->u.block.left);
//   case NUMBER:
//     return t->u.number.num;
//   case CONSTANT:
//     printf("%c\n",t->u.constant.ch);
//     return t->u.constant.ch;
//   case STRING:
//     printf("%s\n",t->u.string.st);
//     return t->u.string.st;
//   }
// }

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
    default:
      if(t->u.block.t)
        return t->u.block.t;
      else
        return NULL;
  }
}

void parameterMismatch(Type typicalPar, ast realPar, char* msg)
{
  Type right = getType(realPar);
  if (!equalType(typicalPar, right))
  {
    error(msg);
  }
}

Type checkMismatch(ast l, ast r, int isCond, char* msg )
{
  Type left,right;
  left = getType(l);
  right = getType(r);
  //printf("Type: %d\n",left);
  //printf("Type: %d\n",right);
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

Type condMismatch(ast l, ast r, char* msg )
{
  Type left,right;
  left = getType(l);
  right = getType(r);
  //printf("Type: %d\n",left);
  //printf("Type: %d\n",right);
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

typedef struct Dimensions
{
  int dim;
  struct Dimensions *next;
}*Dims;

Type tid;
Dims currentDims = NULL; //Dimensions for arrays
Dims tempDims = NULL;

int ref = 0;
int arraySize = 0;
int functionParam = 0;

typedef struct functions
{
  SymbolEntry *e;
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
    if(currentScope==NULL)
    {
      openScope();
      printf("Def: %s with nesting: %d and type: %d\n",t->u.def.s,currentScope->nestingLevel,t->u.def.t);
      ast_sem(t->u.def.local);
      ast_sem(t->u.def.block);
      closeScope();
    }
    else
    {
      SymbolEntry *e = newFunction(t->u.def.s);
      openScope();
      printf("Def: %s with nesting: %d and type: %d\n",t->u.def.s,currentScope->nestingLevel,t->u.def.t);
      Func f = malloc(sizeof(struct functions));
      f->e = e;
      f->prev = currentFunctions;
      currentFunctions = f;
      functionParam=1;
      ast_sem(t->u.def.header);
      functionParam=0;
      endFunctionHeader(e,t->u.def.t);
      ast_sem(t->u.def.local);
      ast_sem(t->u.def.block);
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
    printf("Decl: %s with nesting: %d and type: %d\n",t->u.def.s,currentScope->nestingLevel,t->u.def.t);
    Func f = malloc(sizeof(struct functions));
    f->e = e;
    f->prev = currentFunctions;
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
    ast_sem(t->u.block.right);
    ast_sem(t->u.block.left);
    arraySize = 0;
    ref = 0;
    currentDims = NULL;
    tempDims = NULL;
    return;
  case ARRAY:
    if(arraySize != 0)
    {
      arraySize *= t->u.array.num;  //Allagh
      Dims newDim = malloc(sizeof(struct Dimensions));
      newDim->dim = t->u.array.num;
      newDim->next = NULL;
      tempDims->next = newDim;
      tempDims = newDim;
    }
    else
    {
      arraySize += t->u.array.num;  //Allagh
      currentDims = malloc(sizeof(struct Dimensions));
      currentDims->dim = t->u.array.num;
      currentDims->next = NULL;
      tempDims = currentDims;
    }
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

    Dims taas = tid->dimensions;
    while(taas!=NULL)
    {
      printf("%d ",taas->dim);
      taas = taas->next;
    }
    printf("\n");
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
    printf("%s\n",t->u.identifier.id);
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
    return;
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
    printf("%d\n", currentParameter->u.eParameter.type);
    if(currentParameter == lastParameter && t->u.block.right!=NULL)
    {
        error("Different number of parameters");
    }
    parameterMismatch(currentParameter->u.eParameter.type, t->u.block.left,"Parameter mismatch");
    currentParameter = currentParameter->u.eParameter.next;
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
    ast_sem(t->u.arrayl.left);
    printf("ok\n");
    return;
  }
  }
}
