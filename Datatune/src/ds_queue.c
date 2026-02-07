#include <stdlib.h>
#include "ds_queue.h"

Queue* q_create() {
    Queue *q = malloc(sizeof(Queue));
    q->front = q->rear = NULL;
    q->size = 0;
    return q;
}

void q_destroy(Queue *q) {
    while (q->front) {
        QNode *tmp = q->front;
        q->front = tmp->next;
        if (tmp->track) {
            free(tmp->track->title);
            free(tmp->track->artist);
            free(tmp->track->filename);
            free(tmp->track->album_art);
            free(tmp->track);
        }
        free(tmp);
    }
    free(q);
}

void q_enqueue(Queue *q, Track *t) {
    QNode *n = malloc(sizeof(QNode));
    n->track = t;
    n->next = NULL;
    if (!q->rear) q->front = q->rear = n;
    else {
        q->rear->next = n;
        q->rear = n;
    }
    q->size++;
}

Track* q_dequeue(Queue *q) {
    if (!q->front) return NULL;
    QNode *n = q->front;
    Track *t = n->track;
    q->front = n->next;
    if (!q->front) q->rear = NULL;
    free(n);
    q->size--;
    return t;
}

Track* q_peek(Queue *q) {
    return q->front ? q->front->track : NULL;
}
