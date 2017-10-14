#ifndef __STACK_H__
#define __STACK_H__

typedef struct node
{
    int data;
    struct node* next;
} *Stack;

void init();
void push(int data);
void pop();
int empty();
int display();

#endif
