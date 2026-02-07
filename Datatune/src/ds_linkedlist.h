#ifndef DS_LINKEDLIST_H
#define DS_LINKEDLIST_H

typedef struct Track {
    int id;
    char *title;
    char *artist;
    char *filename;
    int play_count;
    char *album_art;
} Track;

typedef struct LLNode {
    Track *track;
    struct LLNode *next;
} LLNode;

typedef struct LinkedList {
    LLNode *head;
    int size;
} LinkedList;

/* LinkedList API */
LinkedList* ll_create();
void ll_destroy(LinkedList *list);
void ll_append(LinkedList *list, Track *t);
Track* ll_remove_by_index(LinkedList *list, int index);
Track* ll_get(LinkedList *list, int index);

#endif // DS_LINKEDLIST_H
