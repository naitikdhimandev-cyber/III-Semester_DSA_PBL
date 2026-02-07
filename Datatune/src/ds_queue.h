#ifndef DS_QUEUE_H
#define DS_QUEUE_H

#include "ds_linkedlist.h"

typedef struct QNode {
    Track *track;
    struct QNode *next;
} QNode;

typedef struct Queue {
    QNode *front;
    QNode *rear;
    int size;
} Queue;

Queue* q_create();
void q_destroy(Queue *q);
void q_enqueue(Queue *q, Track *t);
Track* q_dequeue(Queue *q);
Track* q_peek(Queue *q);

#endif // DS_QUEUE_H
