#include <stdlib.h>
#include "ds_stack.h"

Stack* stack_create() {
    Stack *s = malloc(sizeof(Stack));
    s->top = NULL;
    s->size = 0;
    return s;
}

void stack_destroy(Stack *s) {
    while (s->top) {
        StackNode *temp = s->top;
        s->top = temp->next;
        if (temp->track) {
            free(temp->track->title);
            free(temp->track->artist);
            free(temp->track->filename);
            free(temp->track->album_art);
            free(temp->track);
        }
        free(temp);
    }
    free(s);
}

void stack_push(Stack *s, Track *t) {
    StackNode *n = malloc(sizeof(StackNode));
    n->track = t;
    n->next = s->top;
    s->top = n;
    s->size++;
}

Track* stack_pop(Stack *s) {
    if (!s->top) return NULL;
    StackNode *n = s->top;
    Track *t = n->track;
    s->top = n->next;
    free(n);
    s->size--;
    return t;
}

Track* stack_peek(Stack *s) {
    return s->top ? s->top->track : NULL;
}
