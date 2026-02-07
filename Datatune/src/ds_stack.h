#ifndef DS_STACK_H
#define DS_STACK_H

#include "ds_linkedlist.h"

typedef struct StackNode {
    Track *track;
    struct StackNode *next;
} StackNode;

typedef struct Stack {
    StackNode *top;
    int size;
} Stack;

Stack* stack_create();
void stack_destroy(Stack *s);
void stack_push(Stack *s, Track *t);
Track* stack_pop(Stack *s);
Track* stack_peek(Stack *s);

#endif // DS_STACK_H
