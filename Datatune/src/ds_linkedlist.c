#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "ds_linkedlist.h"

LinkedList* ll_create() {
    LinkedList *l = malloc(sizeof(LinkedList));
    l->head = NULL;
    l->size = 0;
    return l;
}

void ll_destroy(LinkedList *list) {
    LLNode *cur = list->head;
    while (cur) {
        LLNode *tmp = cur;
        cur = cur->next;
        if (tmp->track) {
            free(tmp->track->title);
            free(tmp->track->artist);
            free(tmp->track->filename);
            free(tmp->track->album_art);
            free(tmp->track);
        }
        free(tmp);
    }
    free(list);
}

void ll_append(LinkedList *list, Track *t) {
    LLNode *node = malloc(sizeof(LLNode));
    node->track = t;
    node->next = NULL;
    if (!list->head) {
        list->head = node;
    } else {
        LLNode *cur = list->head;
        while (cur->next) cur = cur->next;
        cur->next = node;
    }
    list->size++;
}

Track* ll_remove_by_index(LinkedList *list, int index) {
    if (index < 0 || index >= list->size) return NULL;
    LLNode *cur = list->head, *prev = NULL;
    for (int i=0;i<index;i++) {
        prev = cur;
        cur = cur->next;
    }
    if (prev) prev->next = cur->next;
    else list->head = cur->next;
    Track *t = cur->track;
    free(cur);
    list->size--;
    return t;
}

Track* ll_get(LinkedList *list, int index) {
    if (index < 0 || index >= list->size) return NULL;
    LLNode *cur = list->head;
    for (int i=0;i<index;i++) cur = cur->next;
    return cur->track;
}
