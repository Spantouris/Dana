#include <stdio.h>
#include <stdlib.h>
#include "stack.h"

Stack head = NULL;
int end = 0;

void init()
{
    head = NULL;
}

void push(int data)
{
	  end++;
    Stack tmp = (Stack)malloc(sizeof(struct node));
    if(tmp == NULL)
    {
        exit(0);
    }
    tmp->data = data;
    tmp->next = head;
    head = tmp;
}

void pop()
{
    end--;
    Stack tmp = head;
    head = head->next;
    free(tmp);
}

int empty()
{
    return head == NULL ? 1 : 0;
}

int display()
{
    return head->data;
}
