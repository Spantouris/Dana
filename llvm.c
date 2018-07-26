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

LLVMValueRef constant32Int(int n)
{
  return LLVMConstInt(LLVMInt32Type(),n,true);
}

LLVMValueRef constant8Int(int n)
{
  return LLVMConstInt(LLVMInt8Type(),n,true);
}

LLVMValueRef constant1Int(int n)
{
  return LLVMConstInt(LLVMInt1Type(),n,true);
}

char* makeNewName(char* funcName, const char* varName)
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
  SymbolEntry* e;
  struct LLVMfunctions *prev;
}*LLVMFunc;
LLVMFunc currentLLVMFunctions = NULL;

typedef struct loopsLLVM
{
  char* id;
  LLVMBasicBlockRef loopblock;
  LLVMBasicBlockRef afterblock;
  struct loopsLLVM *next;
}*LoopLLVM;

int assignment = 0;
int funcParam = 0;
int byref = 0;
int exitUsed = 0;
int isfunc = 0;

typedef struct paramLLVM
{
  LLVMTypeRef value;
  int by_ref;
  int is_array;
  int id;
  struct paramLLVM* next;
}*ParLLVM;

typedef struct allocaLLVM
{
  LLVMValueRef value;
  char* name;
  struct allocaLLVM* next;
}* AlloLLVM;

AlloLLVM allVariables = NULL;

LoopLLVM currentLLVMLoops = NULL;
ParLLVM headParamList = NULL,currentParamList = NULL;

LLVMValueRef ast_compile(ast t, LLVMBasicBlockRef afterBlock, LLVMBasicBlockRef elseBlock, loRefs prevArray, CallLLVM func_args)
{
  if (t==NULL){
    return NULL;
  }
  switch (t->k){
  case SEQ:
  {
    ast_compile(t->u.block.left,NULL,NULL,NULL,NULL);
    ast_compile(t->u.block.right,NULL,NULL,NULL,NULL);
    return NULL;
  }  
  case DEF:
  {
    if (currentLLVMFunctions == NULL)
    {
      LLVMTypeRef ret = LLVMFunctionType(LLVMVoidType(),NULL,0,0);

      func = LLVMAddFunction(mod,t->u.def.s,ret);

      LLVMBuildCall(Builder,func,NULL,0,"");

      LLVMBasicBlockRef BB = LLVMAppendBasicBlock(func,"entry");

      LLVMPositionBuilderAtEnd(Builder,BB);
      
      LLVMFunc temp = malloc(sizeof(struct LLVMfunctions));
      temp->name = t->u.def.s;
      temp->prev = NULL;
      temp->e = NULL;
      temp->nestingLevel = 1;

      currentLLVMFunctions = temp;

      openScope();
      ast_compile(t->u.def.local,NULL,NULL,NULL,NULL);
      ast_compile(t->u.def.block,NULL,NULL,NULL,NULL);
      closeScope();
      free(temp);

      if(!exitUsed)
        LLVMBuildRetVoid(Builder);
      
      LLVMPositionBuilderAtEnd(Builder,mainBlock);
    }
    else 
    {
      SymbolEntry *e = newFunction(t->u.def.s);
      openScope();

      LLVMFunc temp = malloc(sizeof(struct LLVMfunctions));
      temp->name = t->u.def.s;
      temp->nestingLevel = currentScope->nestingLevel;
      temp->prev = currentLLVMFunctions;
      temp->e = e;
      currentLLVMFunctions = temp;

      ast_compile(t->u.def.header,NULL,NULL,NULL,NULL);

      endFunctionHeader(e,t->u.def.t);
      
      //Return type
      LLVMTypeRef retu = NULL;
      if(t->u.def.t==typeInteger)
      {
        retu = LLVMInt32Type();
      }
      else if(t->u.def.t == typeChar)
      {
        retu = LLVMInt8Type();
      }
      else
      {
        retu = LLVMVoidType();
      }

      LLVMTypeRef ret = NULL;

      if(currentParamList != NULL)
      {
        printf("Parameters for %s: %d\n",t->u.def.s,currentParamList->id+1);
        LLVMTypeRef* indices = malloc(sizeof(LLVMTypeRef)*(currentParamList->id+1));
        
        ParLLVM tempParam = headParamList;
        for(int i=0;i<currentParamList->id+1;i++)
        {
          indices[i] = tempParam->value;
          tempParam = tempParam->next;
        }
        ret = LLVMFunctionType(retu,indices,currentParamList->id+1,0);        
      }
      else
      {
        ret = LLVMFunctionType(retu,NULL,0,0);
      }   

      LLVMValueRef prevFunc = func;


      func = LLVMGetNamedFunction(mod,t->u.def.s);
      if(func == NULL)
      {
        func = LLVMAddFunction(mod,t->u.def.s,ret);
      }

      LLVMBasicBlockRef BB = LLVMAppendBasicBlock(func,"entry");

      LLVMBasicBlockRef prev = LLVMGetInsertBlock(Builder);

      LLVMPositionBuilderAtEnd(Builder,BB);

      if(currentParamList != NULL)
      {
        LLVMValueRef param = LLVMGetFirstParam(func);
        SymbolEntry* symbolParam = e->u.eFunction.firstArgument;
        ParLLVM funcTemp = headParamList;

        while(param != NULL)
        {
          char* newname = makeNewName(currentLLVMFunctions->name,symbolParam->id);
          LLVMValueRef glo = NULL;
          if(symbolParam->u.eParameter.mode != PASS_BY_REFERENCE && funcTemp->is_array == 0)
          {
            // LLVMValueRef glo = LLVMGetNamedGlobal(mod,newname);
            if(symbolParam->u.eParameter.type == typeInteger)
            {
              glo = LLVMBuildArrayAlloca(Builder,funcTemp->value,constant32Int(0),newname);
            }
            else if(symbolParam->u.eParameter.type == typeChar)
            {
              glo = LLVMBuildArrayAlloca(Builder,funcTemp->value,constant8Int(0),newname);
            }
            LLVMBuildStore(Builder,param,glo);                      
            AlloLLVM newVar = malloc(sizeof(struct allocaLLVM));
            newVar->value = glo; 
            newVar->name = newname;
            newVar->next = allVariables;
            allVariables = newVar;
          }   
          // else if(symbolParam->u.eParameter.mode == PASS_BY_REFERENCE && funcTemp->is_array ==1)
          // {
          //   glo = LLVMGetNamedGlobal(mod,newname);            
          //   LLVMBuildStore(Builder,param,glo);   
          //   printf("Helloololo");
          // }
          symbolParam = symbolParam->u.eParameter.next;
          param = LLVMGetNextParam(param);    
          funcTemp = funcTemp->next;       
        }
        while(headParamList!=NULL)
        {
          currentParamList = headParamList;
          headParamList = headParamList->next;
          free(currentParamList);
        }
        currentParamList = NULL;
        headParamList = NULL;
      }     

      ast_compile(t->u.def.local,NULL,NULL,NULL,NULL);
      ast_compile(t->u.def.block,NULL,NULL,NULL,NULL);
      closeScope();

      currentLLVMFunctions = currentLLVMFunctions->prev;
      free(temp);

      if(!exitUsed && t->u.def.t == typeVoid)
        LLVMBuildRetVoid(Builder);

      func = prevFunc;
      exitUsed = 0;
      LLVMPositionBuilderAtEnd(Builder,prev);
    }

    return NULL;
  }
  case HEADER:
  {
    printf("%s\n",t->u.header.s );
    funcParam = 1;
    ast_compile(t->u.header.fpar,NULL,NULL,NULL,NULL);
    funcParam = 0;
    return NULL;
  }
  case FPAR:
  {
    ast_compile(t->u.block.left,NULL,NULL,NULL,NULL);
    ast_compile(t->u.block.right,NULL,NULL,NULL,NULL);
    return NULL;
  }
  //Implement below funcs and strings in sem
  case DECL:
  {
    SymbolEntry *e = newFunction(t->u.decl.id);
    openScope();
    LLVMFunc temp = malloc(sizeof(struct LLVMfunctions));
    temp->name = t->u.decl.id;
    forwardFunction(e);
    temp->nestingLevel = currentScope->nestingLevel;
    temp->prev = currentLLVMFunctions;
    temp->e = e;
    currentLLVMFunctions = temp;

    ast_compile(t->u.decl.right,NULL,NULL,NULL,NULL);
    endFunctionHeader(e,t->u.decl.t);

    LLVMTypeRef retu = NULL;
    if(t->u.decl.t==typeInteger)
    {
      retu = LLVMInt32Type();
    }
    else if(t->u.decl.t == typeChar)
    {
      retu = LLVMInt8Type();
    }
    else
    {
      retu = LLVMVoidType();
    }

    LLVMTypeRef ret = NULL;

    if(currentParamList != NULL)
    {
      printf("Parameters for %s: %d\n",t->u.decl.id,currentParamList->id +1);
      LLVMTypeRef* indices = malloc(sizeof(LLVMTypeRef)*(currentParamList->id+1));
      
      ParLLVM tempParam = headParamList;
      for(int i=0;i<currentParamList->id+1;i++)
      {
        indices[i] = tempParam->value;
        tempParam = tempParam->next;
      }
      ret = LLVMFunctionType(retu,indices,currentParamList->id+1,0);

      while(headParamList != NULL)
      {
        currentParamList = headParamList;
        headParamList = headParamList->next;
        free(currentParamList);
      }
      currentParamList = NULL;
      headParamList = NULL;
    }
    else
    {
      ret = LLVMFunctionType(retu,NULL,0,0);
    }   
    LLVMAddFunction(mod,t->u.def.s,ret);

    closeScope();
    currentLLVMFunctions = currentLLVMFunctions->prev;
    free(temp);
    return NULL;
  }
  case FTYPE:
  {
    if(t->u.ftype.ref)
    {
      byref = 1;
    }
    return NULL;  
  }
  case EXIT:
  {
    exitUsed = 1;
    return LLVMBuildRetVoid(Builder);
  }
  case KOMMA:
  {
    if (t->u.block.isRef)
    {
      isfunc = 1;
    }
    LLVMValueRef parameter = ast_compile(t->u.block.left,NULL,NULL,NULL,NULL);
    isfunc = 0;
    CallLLVM temp = malloc(sizeof(struct callprocLLVM));
    temp->value = parameter;
    temp->next = NULL;
    if (func_args->value == NULL)
    {
      func_args->value = parameter;
      func_args->next = NULL;
    }
    else
    {
      CallLLVM temp2 = func_args;
      while (temp2->next != NULL)
      {
        temp2 = temp2->next;
      }
      temp2->next = temp;
    }
    ast_compile(t->u.block.right,NULL,NULL,NULL,func_args);
    return NULL;
  }
  case FUNCCALL:
  {
    LLVMValueRef call = LLVMGetNamedFunction(mod,t->u.funccall.s);

    SymbolEntry *e = lookupFunc(t->u.funccall.s);

    SymbolEntry *parameter = e->u.eFunction.firstArgument;

    int num_param = LLVMCountParams(call);

    CallLLVM head = malloc(sizeof(struct callprocLLVM));

    ast_compile(t->u.funccall.fpar,NULL,NULL,NULL,head);

    CallLLVM temp = head;
    LLVMValueRef* args = malloc(sizeof(LLVMValueRef)*num_param);
    for (int i=0;i<num_param;i++)
    {
      if(parameter->u.eParameter.type->kind == TYPE_IARRAY && parameter->u.eParameter.type->refType->kind == TYPE_ARRAY)
      {
        if(parameter->u.eParameter.type->refType->refType == typeInteger)
        {
          temp->value = LLVMBuildPointerCast(Builder,temp->value,LLVMPointerType(LLVMArrayType(LLVMInt32Type(),0),0),"bitcast");
        }
        else
        {
          temp->value = LLVMBuildPointerCast(Builder,temp->value,LLVMPointerType(LLVMArrayType(LLVMInt8Type(),0),0),"bitcast");
        }
      }
      else if(parameter->u.eParameter.type->kind == TYPE_IARRAY)
      {        
        if(parameter->u.eParameter.type->refType == typeInteger)
        {
          temp->value = LLVMBuildPointerCast(Builder,temp->value,LLVMPointerType(LLVMArrayType(LLVMInt32Type(),0),0),"bitcast");
        }
        else
        {
          temp->value = LLVMBuildPointerCast(Builder,temp->value,LLVMPointerType(LLVMArrayType(LLVMInt8Type(),0),0),"bitcast");
        }        
      }
      args[i] = temp->value;
      CallLLVM fr = temp;
      temp = temp->next;
      free(fr);
      parameter = parameter->u.eParameter.next;
    }

    return LLVMBuildCall(Builder,call,args,num_param,"funccall");
  }
  case PROCCALL:
  {
    LLVMValueRef call = LLVMGetNamedFunction(mod,t->u.proccall.id);

    SymbolEntry *e = lookupFunc(t->u.funccall.s);

    SymbolEntry *parameter = e->u.eFunction.firstArgument;

    int num_param = LLVMCountParams(call);
    CallLLVM head = malloc(sizeof(struct callprocLLVM));

    ast_compile(t->u.proccall.block,NULL,NULL,NULL,head);
    CallLLVM temp = head;
    LLVMValueRef* args = malloc(sizeof(LLVMValueRef)*num_param);
    for (int i=0;i<num_param;i++)
    {
      if(parameter->u.eParameter.type->kind == TYPE_IARRAY && parameter->u.eParameter.type->refType->kind == TYPE_ARRAY)
      {
        if(parameter->u.eParameter.type->refType->refType == typeInteger)
        {
          temp->value = LLVMBuildPointerCast(Builder,temp->value,LLVMPointerType(LLVMArrayType(LLVMInt32Type(),0),0),"bitcast");
        }
        else
        {
          temp->value = LLVMBuildPointerCast(Builder,temp->value,LLVMPointerType(LLVMArrayType(LLVMInt8Type(),0),0),"bitcast");
        }
      }
      else if(parameter->u.eParameter.type->kind == TYPE_IARRAY)
      {        
        if(parameter->u.eParameter.type->refType == typeInteger)
        {
          temp->value = LLVMBuildPointerCast(Builder,temp->value,LLVMPointerType(LLVMArrayType(LLVMInt32Type(),0),0),"bitcast");
        }
        else
        {
          temp->value = LLVMBuildPointerCast(Builder,temp->value,LLVMPointerType(LLVMArrayType(LLVMInt8Type(),0),0),"bitcast");
        }        
      }
      args[i] = temp->value;
      CallLLVM fr = temp;
      temp = temp->next;
      free(fr);
      parameter = parameter->u.eParameter.next;
    }

    LLVMBuildCall(Builder,call,args,num_param,"");
    return NULL;
  }
  case RETURN:
  {
    return LLVMBuildRet(Builder,ast_compile(t->u.ret.right,NULL,NULL,NULL,NULL));
  }
  case STRING:
  {
    printf("%s\n", t->u.string.st);
    printf("HAHAHA\talllfla\n");
    LLVMValueRef global = LLVMBuildGlobalString(Builder, t->u.string.st, "string");

    // LLVMSetLinkage(global, LLVMPrivateLinkage);

    // LLVMSetInitializer(global, LLVMConstString(t->u.string.st,strlen(t->u.string.st),true));

    return global;
  }
  case NUMBER:
  {
    return constant32Int(t->u.number.num);
  }
  case CONSTANT:
  {
    if(t->u.constant.t == typeBoolean)
    {
      return constant1Int(t->u.constant.ch);
    }
    return constant8Int(t->u.constant.ch);
  }
  case VAR:
  {
    if(funcParam)
    {
      ast_compile(t->u.block.right,NULL,NULL,NULL,NULL);
    }
    ast_compile(t->u.block.left,NULL,NULL,NULL,NULL);
    byref = 0;
    return NULL;
  }
  case IDSEQ:
  {
    if(funcParam)
    {
      ParLLVM newParam = malloc(sizeof(struct paramLLVM));
      newParam->is_array = 0;
      if(byref)
      {
        newParam->by_ref = 1;
      }
      if(t->u.idseq.t == typeInteger)
      {
        if(byref)
        {
          newParam->value= LLVMPointerType(LLVMInt32Type(),0);          
        }
        else
        {
          newParam->value= LLVMInt32Type();

          // char* newname = makeNewName(currentLLVMFunctions->name,t->u.idseq.id);
          // if(LLVMGetNamedGlobal(mod,newname) == NULL)
          // {            
          //   LLVMValueRef global=  LLVMAddGlobal(mod,LLVMInt32Type(),newname);
          //   LLVMSetInitializer(global,constant32Int(0));
          //   LLVMSetLinkage(global,LLVMPrivateLinkage);
          // }
        }        
      }
      else if(t->u.idseq.t == typeChar)
      {
        if(byref)
        {
          newParam->value= LLVMPointerType(LLVMInt8Type(),0); 

        }
        else
        {
          newParam->value= LLVMInt8Type();

          // char* newname = makeNewName(currentLLVMFunctions->name,t->u.idseq.id);          
          // if(LLVMGetNamedGlobal(mod,newname) == NULL)
          // {  
          //   LLVMValueRef global=  LLVMAddGlobal(mod,LLVMInt8Type(),newname);
          //   LLVMSetInitializer(global,constant8Int(0));
          //   LLVMSetLinkage(global,LLVMPrivateLinkage);
          // }
        }
      }
      else
      {
        newParam->by_ref = 1;
        byref = 1;
        // LLVMValueRef init = NULL;
        if(t->u.idseq.t->refType == typeInteger)
        {
          newParam->is_array = 1;
          if(t->u.idseq.t->kind == TYPE_IARRAY)
          {
            newParam->value = LLVMArrayType(LLVMInt32Type(),t->u.idseq.t->size);
            newParam->value = LLVMPointerType(newParam->value,0);
            // LLVMPrintTypeToString(newParam->value);

            // init = LLVMConstArray(LLVMInt32Type(),NULL,0);
          }
          else
          {
            newParam->value = LLVMArrayType(LLVMInt32Type(),t->u.idseq.t->size);
            newParam->value = LLVMPointerType(newParam->value,0);

            // LLVMValueRef* inits = malloc(sizeof(LLVMInt32Type()) * t->u.idseq.t->size);
            // for(int i=0;i < t->u.idseq.t->size;i++)
            // {
            //   inits[i] = constant32Int(0);
            // }
            // init = LLVMConstArray(LLVMInt32Type(),inits,t->u.idseq.t->size);
          }
        }
        else if(t->u.idseq.t->refType == typeChar)
        {
          newParam->is_array = 1;
          if(t->u.idseq.t->kind == TYPE_IARRAY)
          {
            newParam->value = LLVMArrayType(LLVMInt8Type(),t->u.idseq.t->size);
            newParam->value = LLVMPointerType(newParam->value,0);

            // init = LLVMConstArray(LLVMInt8Type(),NULL,0);
          }
          else
          {
            newParam->value = LLVMArrayType(LLVMInt8Type(),t->u.idseq.t->size);
            newParam->value = LLVMPointerType(newParam->value,0);

            // LLVMValueRef* inits = malloc(sizeof(LLVMInt8Type()) * t->u.idseq.t->size);
            // for(int i=0;i < t->u.idseq.t->size;i++)
            // {
            //   inits[i] = constant32Int(0);
            // }
            // init = LLVMConstArray(LLVMInt8Type(),inits,t->u.idseq.t->size);
          }
        }
        else if(t->u.idseq.t->kind == TYPE_IARRAY && t->u.idseq.t->refType->refType == typeInteger)
        {          
          newParam->is_array = 1;
          newParam->value = LLVMArrayType(LLVMInt32Type(),t->u.idseq.t->size);
          newParam->value = LLVMPointerType(newParam->value,0);
          // init = LLVMConstArray(LLVMInt32Type(),NULL,0);
        }
        else if(t->u.idseq.t->kind == TYPE_IARRAY && t->u.idseq.t->refType->refType == typeChar)
        {
          newParam->is_array = 1;
          newParam->value = LLVMArrayType(LLVMInt8Type(),t->u.idseq.t->size);
          newParam->value = LLVMPointerType(newParam->value,0);

          // init = LLVMConstArray(LLVMInt8Type(),NULL,0);
        }
        else
        {
          // printf("%d",t->u.idseq.t);
          error("Internal error llvm.c idseq");
        }      
        // char* newname = makeNewName(currentLLVMFunctions->name,t->u.idseq.id);
        // LLVMValueRef global =  LLVMAddGlobal(mod,newParam->value,newname);
        // LLVMSetInitializer(global,init);
        // LLVMSetLinkage(global,LLVMPrivateLinkage);
      }

      if(byref)
      {
        printf("Parameter id: %s",t->u.idseq.id);
        newParameter(t->u.idseq.id,t->u.idseq.t,PASS_BY_REFERENCE,currentLLVMFunctions->e);        
      }
      else
      {
        printf("Parameter id with value: %s",t->u.idseq.id);
        newParameter(t->u.idseq.id,t->u.idseq.t,PASS_BY_VALUE,currentLLVMFunctions->e);
      }

      if(headParamList!=NULL && currentParamList != NULL)
      {
        newParam->id = currentParamList->id+1;
      }
      else
      {
        newParam->id = 0;
      }
      if(headParamList == NULL)
      {
        headParamList = newParam;
        currentParamList = newParam;
        newParam->next = NULL;
      }
      else
      {
        currentParamList->next = newParam;
        newParam->next = NULL;
        currentParamList = newParam;
      }
      ast_compile(t->u.idseq.right,NULL,NULL,NULL,NULL);
      return NULL;
    }

    char* newname = makeNewName(currentLLVMFunctions->name,t->u.idseq.id);
    newVariable(t->u.idseq.id, t->u.idseq.t);

    LLVMValueRef global = NULL;

    // Change Type
    if(t->u.idseq.t == typeInteger)
    {
      global=  LLVMBuildArrayAlloca(Builder,LLVMInt32Type(),constant32Int(0),newname);
      // global =  LLVMAddGlobal(mod,LLVMInt32Type(),newname);
      // LLVMSetInitializer(global,constant32Int(0));
    }
    else if(t->u.idseq.t == typeChar)
    {
      global=  LLVMBuildArrayAlloca(Builder,LLVMInt8Type(),constant8Int(0),newname);
      // global =  LLVMAddGlobal(mod,LLVMInt8Type(),newname);
      // LLVMSetInitializer(global,constant8Int(0));
    }
    else
    {
      LLVMTypeRef arrayType = NULL;
      LLVMValueRef initialize = NULL;
      if(t->u.idseq.t->refType == typeInteger)
      {
        arrayType = LLVMArrayType(LLVMInt32Type(),t->u.idseq.t->size);
        initialize = constant32Int(0);
        // LLVMValueRef* inits = malloc(sizeof(LLVMInt32Type()) * t->u.idseq.t->size);
        // for(int i=0;i < t->u.idseq.t->size;i++)
        // {
        //   inits[i] = constant32Int(0);
        // }
        // initialize = LLVMConstArray(LLVMInt32Type(),inits,t->u.idseq.t->size);
      }
      else if(t->u.idseq.t->refType == typeChar)
      {
        arrayType = LLVMArrayType(LLVMInt8Type(),t->u.idseq.t->size);
        initialize = constant8Int(0);
        // LLVMValueRef* inits = malloc(sizeof(LLVMInt8Type()) * t->u.idseq.t->size);
        // for(int i=0;i < t->u.idseq.t->size;i++)
        // {
        //   inits[i] = constant8Int(0);
        // }

        // initialize = LLVMConstArray(LLVMInt8Type(),inits,t->u.idseq.t->size);       
      }
      else
      {
        error("Internal error llvm.c idseq");
      }      
      // global =  LLVMAddGlobal(mod,arrayType,newname);
      global= LLVMBuildArrayAlloca(Builder,arrayType,initialize,newname);
      // LLVMSetInitializer(global,initialize);
    }

    AlloLLVM newAllo = malloc(sizeof(struct allocaLLVM));
    newAllo->value = global;
    newAllo->name = newname;
    newAllo->next = allVariables;
    allVariables = newAllo;

    // LLVMSetLinkage(global,LLVMPrivateLinkage);
    ast_compile(t->u.idseq.right,NULL,NULL,NULL,NULL);
    return NULL;
  }
  case ID:
  {
    SymbolEntry *e = lookup(t->u.identifier.id);
    LLVMFunc tempFunc = currentLLVMFunctions;
    printf("Entry Type of variable %s with nesting %d: %d\n",t->u.identifier.id,e->nestingLevel,e->entryType);
    while(tempFunc->nestingLevel!=e->nestingLevel)
    {
      tempFunc=tempFunc->prev;
    }
    LLVMValueRef getVariable = NULL;
    if(e->entryType != ENTRY_PARAMETER || (e->entryType == ENTRY_PARAMETER && e->u.eParameter.mode == PASS_BY_VALUE))
    {
      char* newname = makeNewName(tempFunc->name,t->u.identifier.id);
      // getVariable = LLVMGetNamedGlobal(mod,newname);      
      AlloLLVM temp = allVariables;
      while(strcmp(newname,temp->name)!=0)
      {
        temp = temp->next;
      }
      getVariable = temp->value;
    }
    else
    {
      // if(e->u.eParameter.mode == PASS_BY_REFERENCE && (e->u.eParameter.type->kind == TYPE_IARRAY || e->u.eParameter.type->kind == TYPE_ARRAY))
      // {
      //   char* newname = makeNewName(tempFunc->name,t->u.identifier.id);
      //   getVariable = LLVMGetNamedGlobal(mod,newname);
      // }
      // else
      // {
        LLVMValueRef getFunc = LLVMGetNamedFunction(mod,tempFunc->name);
        LLVMValueRef param = LLVMGetFirstParam(getFunc);
        SymbolEntry* symbolParam = tempFunc->e->u.eFunction.firstArgument;

        while(symbolParam!=e)
        { 
          symbolParam = symbolParam->u.eParameter.next;
          param = LLVMGetNextParam(param);
        }
        getVariable = param;
      // }
    }
    if(assignment || isfunc)
    {
      return getVariable;
    }
    return LLVMBuildLoad(Builder,getVariable,"tempLoad");
  }
  case ARRAYL:
  {
    int startedAssi = assignment;
    if (t->u.arrayl.left->k == STRING)
    {
      assignment = 0;
      LLVMValueRef value = ast_compile(t->u.arrayl.right,NULL,NULL,NULL,NULL);
      assignment = 1;
      LLVMValueRef variable = ast_compile(t->u.arrayl.left,NULL,NULL,NULL,NULL);
      if(startedAssi == 0)
      {
        assignment=0;
      }
      LLVMValueRef* indices = malloc(sizeof(LLVMValueRef)*2);
      indices[0] = constant32Int(0);
      indices[1] = value;
      LLVMValueRef stringElem = LLVMBuildInBoundsGEP(Builder,variable,indices,2,"string_pointer");
      // LLVMValueRef stringElem = LLVMBuildExtractElement(Builder,variable,value,"string_pointer");
      if(startedAssi == 0)
      {
        return LLVMBuildLoad(Builder,stringElem,"string_elem");
      }
      return stringElem;
    }
    else
    {      
      // printf("assignment: %d\n",assignment);
      assignment = 0;
      LLVMValueRef value = ast_compile(t->u.arrayl.right,NULL,NULL,NULL,NULL);
      if(t->u.arrayl.left != NULL && t->u.arrayl.left->k != ID)
      {
        loRefs newNext = malloc(sizeof(struct listOfRefs));
        newNext->value = value;
        newNext->prev=prevArray;
        if(startedAssi == 1)
        {
          assignment = 1;
        }
        return ast_compile(t->u.arrayl.left,NULL,NULL,newNext,NULL);
      }
      if(prevArray!=NULL)
      {
        loRefs newNext = malloc(sizeof(struct listOfRefs)); 
        newNext->value = value;
        newNext->prev=prevArray;
        prevArray=newNext;      
      }

      assignment = 1;
      LLVMValueRef variable = ast_compile(t->u.arrayl.left,NULL,NULL,NULL,NULL);
      if(startedAssi == 0)
      {
        assignment=0;
      }

      LLVMValueRef* indices = malloc(sizeof(LLVMValueRef)*2);
      indices[0] = constant32Int(0);
      if(prevArray != NULL)
      {
        LLVMValueRef final = NULL;
        nDims temp = t->u.arrayl.left->u.identifier.t->size_dims;
        loRefs temp2 = prevArray;
        temp = t->u.arrayl.left->u.identifier.t->size_dims;
        nDims newTemp = malloc(sizeof(struct number_dims));
        newTemp->size=1;
        newTemp->prev=NULL;
        int tempDims = 0;
        while(temp!=NULL)
        {
          tempDims +=1;
          temp=temp->prev;
        }
        printf("TempDims: %d",tempDims);
        printf("CurrentDims: %d",t->u.arrayl.left->u.identifier.t->dimensions);
        temp = t->u.arrayl.left->u.identifier.t->size_dims;
        while(temp!=NULL && (temp->prev != NULL || (temp->prev==NULL && tempDims==t->u.arrayl.left->u.identifier.t->dimensions-1)))
        {
          nDims newTemp2 = malloc(sizeof(struct number_dims));
          newTemp2->size = temp->size;
          newTemp2->prev = newTemp;
          printf("Size: %d\n",newTemp2->size );
          newTemp=newTemp2;
          temp=temp->prev;
        }
        temp = newTemp;
        // while(temp2!=NULL)
        // {
        //   printf("%d\n",temp2->value);
        //   printf("%d\n",temp->size);
        //   temp = temp->prev;
        //   temp2 = temp2->prev;
        // }
        while(temp2 != NULL)
        {
          LLVMValueRef mul = LLVMBuildMul(Builder,temp2->value,constant32Int(temp->size),"size");          
          if(final==NULL)
          {
            final = mul;
          }
          else
          {
            final = LLVMBuildAdd(Builder,final,mul,"sizeAdd");
          }
          temp2=temp2->prev;
          temp=temp->prev;
        }
        value = final;
      }
      indices[1] = value;
      LLVMValueRef arrayElem = LLVMBuildInBoundsGEP(Builder,variable,indices,2,"pointer_array");
      // LLVMValueRef arrayElem = LLVMBuildExtractValue(Builder,variable,value,"pointer_array");
      if(startedAssi == 0)
      {
        // LLVMValueRef arrayElem = LLVMBuildExtractElement(Builder,variable,value,"pointer_array");
        // return arrayElem;
        return LLVMBuildLoad(Builder,arrayElem,"tempLoad");
      }
      return arrayElem;
    }
  }
  case ASSI:
  {
    assignment = 0;
    LLVMValueRef value = ast_compile(t->u.block.right,NULL,NULL,NULL,NULL);
    assignment = 1;
    LLVMValueRef var = ast_compile(t->u.block.left,NULL,NULL,NULL,NULL);
    assignment = 0;
    return LLVMBuildStore(Builder,value,var);
  }
  case PLUS:
  {
    LLVMValueRef left = ast_compile(t->u.block.left,NULL,NULL,NULL,NULL);
    LLVMValueRef right = ast_compile(t->u.block.right,NULL,NULL,NULL,NULL);
    return LLVMBuildAdd(Builder,left,right,"addtemp");
  }
  case MINUS:
  {
    LLVMValueRef left = ast_compile(t->u.block.left,NULL,NULL,NULL,NULL);
    LLVMValueRef right = ast_compile(t->u.block.right,NULL,NULL,NULL,NULL);
    return LLVMBuildSub(Builder,left,right,"subtemp");
  }
  case DIV:
  {
    LLVMValueRef left = ast_compile(t->u.block.left,NULL,NULL,NULL,NULL);
    LLVMValueRef right = ast_compile(t->u.block.right,NULL,NULL,NULL,NULL);
    return LLVMBuildUDiv(Builder,left,right,"divtemp");
  }
  case MULT:
  {
    LLVMValueRef left = ast_compile(t->u.block.left,NULL,NULL,NULL,NULL);
    LLVMValueRef right = ast_compile(t->u.block.right,NULL,NULL,NULL,NULL);
    return LLVMBuildMul(Builder,left,right,"multtemp");
  }
  case MOD:
  {
    LLVMValueRef left = ast_compile(t->u.block.left,NULL,NULL,NULL,NULL);
    LLVMValueRef right = ast_compile(t->u.block.right,NULL,NULL,NULL,NULL);
    return LLVMBuildURem(Builder,left,right,"modtemp");
  }
  case EQ:
  {
    LLVMValueRef left = ast_compile(t->u.block.left,NULL,NULL,NULL,NULL);
    LLVMValueRef right = ast_compile(t->u.block.right,NULL,NULL,NULL,NULL);
    return LLVMBuildICmp (Builder,LLVMIntEQ, left,right, "condtemp");
  }
  case LT:
  {
    LLVMValueRef left = ast_compile(t->u.block.left,NULL,NULL,NULL,NULL);
    LLVMValueRef right = ast_compile(t->u.block.right,NULL,NULL,NULL,NULL);
    return LLVMBuildICmp (Builder,LLVMIntULT, left,right, "condtemp");
  }
  case GT:
  {
    LLVMValueRef left = ast_compile(t->u.block.left,NULL,NULL,NULL,NULL);
    LLVMValueRef right = ast_compile(t->u.block.right,NULL,NULL,NULL,NULL);
    return LLVMBuildICmp (Builder,LLVMIntUGT, left,right, "condtemp");
  }
  case GE:
  {
    LLVMValueRef left = ast_compile(t->u.block.left,NULL,NULL,NULL,NULL);
    LLVMValueRef right = ast_compile(t->u.block.right,NULL,NULL,NULL,NULL);
    return LLVMBuildICmp (Builder,LLVMIntUGE, left,right, "condtemp");
  }
  case LE:
  {
    LLVMValueRef left = ast_compile(t->u.block.left,NULL,NULL,NULL,NULL);
    LLVMValueRef right = ast_compile(t->u.block.right,NULL,NULL,NULL,NULL);
    return LLVMBuildICmp (Builder,LLVMIntULE, left,right, "condtemp");
  }
  case NE:
  {
    LLVMValueRef left = ast_compile(t->u.block.left,NULL,NULL,NULL,NULL);
    LLVMValueRef right = ast_compile(t->u.block.right,NULL,NULL,NULL,NULL);
    return LLVMBuildICmp (Builder,LLVMIntNE, left,right, "condtemp");
  }
  case UMIN:
  {    
    LLVMValueRef left = constant32Int(-1);
    LLVMValueRef right = ast_compile(t->u.block.right,NULL,NULL,NULL,NULL);
    return LLVMBuildMul(Builder,left,right,"multtemp");
  }
  case UPL:
  {
    return ast_compile(t->u.block.right,NULL,NULL,NULL,NULL);
  }
  case IF:
  {
    LLVMValueRef cond = ast_compile(t->u.uif.cond,NULL,NULL,NULL,NULL);
    LLVMBasicBlockRef BB1 = LLVMAppendBasicBlock(func,"ifcond");  
    if(t->u.uif.elseif != NULL)
    {
        LLVMBasicBlockRef BB2 = LLVMAppendBasicBlock(func,"elseifcond"); 
        LLVMBasicBlockRef BB3 = LLVMAppendBasicBlock(func,"aftercond");         
        LLVMBuildCondBr(Builder,cond,BB1,BB2);   
        LLVMPositionBuilderAtEnd(Builder,BB1);
        ast_compile(t->u.uif.block,NULL,NULL,NULL,NULL);
        LLVMBuildBr(Builder,BB3);
        LLVMPositionBuilderAtEnd(Builder,BB2);
        if(exitUsed)
        {
          exitUsed = 0;
        }
        if(t->u.uif.elseb != NULL)
        {
            LLVMBasicBlockRef BB4 = LLVMAppendBasicBlock(func,"elsecond");
            ast_compile(t->u.uif.elseif,BB3,BB4,NULL,NULL);
            LLVMPositionBuilderAtEnd(Builder,BB4);
            if(exitUsed)
            {
              exitUsed = 0;
            }
            ast_compile(t->u.uif.elseb,NULL,NULL,NULL,NULL);
            LLVMBuildBr(Builder,BB3);
            LLVMPositionBuilderAtEnd(Builder,BB3);
        }
        else
        {
          ast_compile(t->u.uif.elseif,BB3,NULL,NULL,NULL);
          LLVMPositionBuilderAtEnd(Builder,BB3);
        }
    }
    else if(t->u.uif.elseb != NULL)
    {
      LLVMBasicBlockRef BB2 = LLVMAppendBasicBlock(func,"elsecond");
      LLVMBasicBlockRef BB3 = LLVMAppendBasicBlock(func,"aftercond");    
      LLVMBuildCondBr(Builder,cond,BB1,BB2);
      LLVMPositionBuilderAtEnd(Builder,BB1);
      ast_compile(t->u.uif.block,NULL,NULL,NULL,NULL);
      LLVMBuildBr(Builder,BB3);
      LLVMPositionBuilderAtEnd(Builder,BB2);
      if(exitUsed)
      {
        exitUsed = 0;
      }
      ast_compile(t->u.uif.elseb,NULL,NULL,NULL,NULL);
      LLVMBuildBr(Builder,BB3);
      LLVMPositionBuilderAtEnd(Builder,BB3);
    }
    else
    {
      LLVMBasicBlockRef BB2 = LLVMAppendBasicBlock(func,"aftercond");          
      LLVMBuildCondBr(Builder,cond,BB1,BB2);    
      LLVMPositionBuilderAtEnd(Builder,BB1);
      ast_compile(t->u.uif.block,NULL,NULL,NULL,NULL);
      LLVMBuildBr(Builder,BB2);
      LLVMPositionBuilderAtEnd(Builder,BB2);
    }
    if(exitUsed)
    {
      exitUsed = 0;
    }
    return NULL;
  }
  case ELIF:
  {
    LLVMValueRef cond = ast_compile(t->u.elif.cond,NULL,NULL,NULL,NULL);
    LLVMBasicBlockRef BB1 = LLVMAppendBasicBlock(func,"elifcond");    
    if(t->u.elif.next != NULL)
    {
        LLVMBasicBlockRef BB2 = LLVMAppendBasicBlock(func,"nextelifcond"); 
        LLVMBuildCondBr(Builder,cond,BB1,BB2);
        LLVMPositionBuilderAtEnd(Builder,BB1);
        ast_compile(t->u.elif.block,NULL,NULL,NULL,NULL);
        LLVMBuildBr(Builder,afterBlock);
        LLVMPositionBuilderAtEnd(Builder,BB2);
        ast_compile(t->u.elif.next,afterBlock,elseBlock,NULL,NULL);
    }
    else
    {
      if(elseBlock != NULL)
      {
        LLVMBuildCondBr(Builder,cond,BB1,elseBlock);
        LLVMPositionBuilderAtEnd(Builder,BB1);
        ast_compile(t->u.elif.block,NULL,NULL,NULL,NULL);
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
    ast_compile(t->u.loop.block,NULL,NULL,NULL,NULL);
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
    LLVMValueRef left = ast_compile(t->u.block.left,NULL,NULL,NULL,NULL);
    LLVMValueRef right = ast_compile(t->u.block.right,NULL,NULL,NULL,NULL);
    return LLVMBuildAnd(Builder, left, right, "andtemp");
  }
  case OR:
  {
    LLVMValueRef left = ast_compile(t->u.block.left,NULL,NULL,NULL,NULL);
    LLVMValueRef right = ast_compile(t->u.block.right,NULL,NULL,NULL,NULL);
    return LLVMBuildOr(Builder, left, right, "ortemp");
  }
  // LEFT TO TEST 
  case LOR:
  {
    LLVMValueRef left = ast_compile(t->u.block.left,NULL,NULL,NULL,NULL);
    LLVMValueRef right = ast_compile(t->u.block.right,NULL,NULL,NULL,NULL);
    return LLVMBuildOr(Builder, left, right, "lortemp");
  }
  case LAND:
  {
    LLVMValueRef left = ast_compile(t->u.block.left,NULL,NULL,NULL,NULL);
    LLVMValueRef right = ast_compile(t->u.block.right,NULL,NULL,NULL,NULL);
    return LLVMBuildAnd(Builder, left, right, "landtemp");
  }
  case LNOT:
  {
    LLVMValueRef left = ast_compile(t->u.block.left,NULL,NULL,NULL,NULL);
    return LLVMBuildNot(Builder, left, "lnottemp");
  }
  case NOT:
  {
    LLVMValueRef left = ast_compile(t->u.block.left,NULL,NULL,NULL,NULL);
    return LLVMBuildNot(Builder, left, "nottemp");
  }  
  case ARRAY:
    return NULL;
  case TYPE:
    return NULL;
  }
  return NULL;
}

void libraries()
{
	LLVMTypeRef* int8 = malloc(sizeof(LLVMTypeRef));
	int8[0] = LLVMInt8Type();

	LLVMTypeRef* int32 = malloc(sizeof(LLVMTypeRef));
	int32[0] = LLVMInt32Type();

	//WriteInteger
	LLVMTypeRef ret = LLVMFunctionType(LLVMVoidType(),int32,1,0);
	LLVMValueRef writeInt = LLVMAddFunction(mod,"writeInteger",ret);

	//WriteChar 
	ret = LLVMFunctionType(LLVMVoidType(),int8,1,0);
	LLVMAddFunction(mod,"writeChar",ret);

	//ReadInt
	ret = LLVMFunctionType(LLVMInt32Type(),NULL,0,0);
	LLVMValueRef readInt = LLVMAddFunction(mod,"readInteger",ret);

	//ReadChar
	ret = LLVMFunctionType(LLVMInt8Type(),NULL,0,0);
	LLVMAddFunction(mod,"readChar",ret);

	//WriteString
	LLVMTypeRef stringPointer = LLVMPointerType(LLVMArrayType(LLVMInt8Type(),0),0);
	ret = LLVMFunctionType(LLVMVoidType(), &stringPointer,1,0);
	LLVMAddFunction(mod,"writeString",ret);

	//ReadString
	LLVMTypeRef* params = malloc(sizeof(LLVMTypeRef*)*2);
	params[0] = LLVMInt32Type();
	params[1] = stringPointer;
	ret = LLVMFunctionType(LLVMVoidType(), params,2,0);
	LLVMAddFunction(mod,"readString",ret);

	//ReadByte
  ret = LLVMFunctionType(LLVMInt8Type(),NULL,0,0);  
  LLVMValueRef readByte = LLVMAddFunction(mod,"readByte",ret);
  LLVMBasicBlockRef block = LLVMAppendBasicBlock(readByte,"entry");
  LLVMPositionBuilderAtEnd(Builder,block);
  LLVMValueRef intReaded = LLVMBuildCall(Builder,readInt,NULL,0,"int");
  LLVMBuildRet(Builder,LLVMBuildTrunc(Builder,intReaded,LLVMInt8Type(),"shrink"));

	//WriteByte
	ret = LLVMFunctionType(LLVMVoidType(),int8,1,0);
  LLVMValueRef writeByte = LLVMAddFunction(mod,"writeByte",ret);
  block = LLVMAppendBasicBlock(writeByte,"entry");
  LLVMPositionBuilderAtEnd(Builder,block);
  LLVMValueRef param = LLVMGetFirstParam(writeByte);
  LLVMValueRef sendParam = LLVMBuildSExt(Builder,param,LLVMInt32Type(),"extend");
  LLVMValueRef* sendArray = malloc(sizeof(LLVMValueRef));
  sendArray[0] = sendParam;
  LLVMBuildCall(Builder,writeInt,sendArray,1,"");
  LLVMBuildRetVoid(Builder);

  //Extend
  ret = LLVMFunctionType(LLVMInt32Type(),int8,1,0);
  LLVMValueRef extend = LLVMAddFunction(mod,"extend",ret);
  block = LLVMAppendBasicBlock(extend,"entry");
  LLVMPositionBuilderAtEnd(Builder,block);
  param = LLVMGetFirstParam(extend);
  LLVMBuildRet(Builder,LLVMBuildSExt(Builder,param,LLVMInt32Type(),"exten"));

	//Shrink
  ret = LLVMFunctionType(LLVMInt8Type(),int32,1,0);
  LLVMValueRef shrink = LLVMAddFunction(mod,"shrink",ret);
  block = LLVMAppendBasicBlock(shrink,"entry");
  LLVMPositionBuilderAtEnd(Builder,block);
  param = LLVMGetFirstParam(shrink);
  LLVMBuildRet(Builder,LLVMBuildTrunc(Builder,param,LLVMInt8Type(),"shrin"));

	//Strlen
  ret = LLVMFunctionType(LLVMInt32Type(), &stringPointer, 1,0);
  LLVMAddFunction(mod,"strlen",ret);

	//Strcmp
  params[0] = stringPointer;
  params[1] = stringPointer;

  ret = LLVMFunctionType(LLVMInt32Type(), params, 2,0);
  LLVMAddFunction(mod,"strcmp",ret);

	//Strcpy -> problem
  ret = LLVMFunctionType(LLVMVoidType(), params, 2,0);
  LLVMAddFunction(mod,"strcpy",ret);

	//Strcat -> problem
  ret = LLVMFunctionType(LLVMVoidType(), params, 2,0);
  LLVMAddFunction(mod,"strcat",ret);
}

void ast_llvm (ast t)
{
  printf("---------LLVM---------\n\n");
  mod = LLVMModuleCreateWithName("zds");
  fpm = LLVMCreateFunctionPassManagerForModule(mod);

  LLVMInitializeFunctionPassManager(fpm);


  LLVMTypeRef ret = LLVMFunctionType(LLVMVoidType(),NULL,0,0);

  func = LLVMAddFunction(mod,"main",ret);

  mainBlock = LLVMAppendBasicBlock(func,"entry");

  Builder = LLVMCreateBuilder();

  libraries();

  LLVMPositionBuilderAtEnd(Builder,mainBlock);
  
  ast_compile(t,NULL,NULL,NULL,NULL);

  LLVMBuildRetVoid(Builder);

  while(allVariables!=NULL)
  {
    AlloLLVM temp = allVariables;
    allVariables = allVariables->next;
    free(temp);
  }

  char** message = NULL;
  if(LLVMVerifyModule(mod,LLVMReturnStatusAction,message))
  {
    printf("%s\n",LLVMPrintModuleToString(mod));
    return;
  }
  // LLVMRunPassManager(fpm,mod);
  // LLVMFinalizeFunctionPassManager(fpm);
  printf("%s\n",LLVMPrintModuleToString(mod));
  LLVMDisposeModule(mod);
  return;
}
