#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define tablesize 2003
#define maxdata 100

struct node {
    int key;
    char data[maxdata];
    struct node* prev;
    struct node* next;
};

struct entry {
    int key;
    struct node* value;
    struct entry* next;
};
struct lrucache {
    int capacity;
    int size;

  struct node* head;
    struct node* tail;

  struct entry* map[tablesize];
};

int hash(int key) {
    return (key % tablesize + tablesize) % tablesize;
}

struct node* createnode(int key, const char* data) {
    struct node* n = (struct node*)malloc(sizeof(struct node));

    n->key = key;
    strcpy(n->data, data);
    n->prev = NULL;
    n->next = NULL;

    return n;
}
void unlinknode(struct node* n) {
    n->prev->next = n->next;
    n->next->prev = n->prev;
}
void pushfront(struct lrucache* cache, struct node* n) {
    n->next = cache->head->next;
    n->prev = cache->head;

    cache->head->next->prev = n;
    cache->head->next = n;
}







struct entry* findentry(struct lrucache* cache, int key) {
    int index = hash(key);

    struct entry* cur = cache->map[index];

    while (cur != NULL) {
        if (cur->key == key)
            return cur;

        cur = cur->next;
    }

    return NULL;
}

void insertmap(struct lrucache* cache, int key, struct node* n) {
    int index = hash(key);
 struct entry* e = (struct entry*)malloc(sizeof(struct entry));

     e->key = key;
    e->value = n;
    e->next = cache->map[index];

    cache->map[index] = e;
}

void removemap(struct lrucache* cache, int key) {
    int index = hash(key);
 struct entry* cur = cache->map[index];
    struct entry* prev = NULL;

    while (cur != NULL) {
        if (cur->key == key) {
            if (prev == NULL)
                cache->map[index] = cur->next;
            else
                prev->next = cur->next;

            free(cur);
            return;
        }

        prev = cur;
        cur = cur->next;
    }
}

struct lrucache* createcache(int cap) {
    struct lrucache* cache =
        (struct lrucache*)malloc(sizeof(struct lrucache));

    cache->capacity = cap;
    cache->size = 0;

    for (int i = 0; i < tablesize; i++)
        cache->map[i] = NULL;

    cache->head = createnode(0, "");
    cache->tail = createnode(0, "");

    cache->head->next = cache->tail;
    cache->tail->prev = cache->head;

    return cache;
}

char* get(struct lrucache* cache, int key) {
    struct entry* e = findentry(cache, key);

    if (e == NULL)
        return "NULL";

    struct node* n = e->value;

    unlinknode(n);
    pushfront(cache, n);

    return n->data;
}

void put(struct lrucache* cache, int key, const char* value) {
    struct entry* e = findentry(cache, key);

    if (e != NULL) {
        struct node* n = e->value;

        strcpy(n->data, value);


        return;
    }

    if (cache->size >= cache->capacity) {
        struct node* lru = cache->tail->prev;

        unlinknode(lru);
        removemap(cache, lru->key);

        free(lru);

        cache->size--;
    }

    struct node* n = createnode(key, value);

    pushfront(cache, n);
    insertmap(cache, key, n);

    cache->size++;
}

void freecache(struct lrucache* cache) {
    if (cache == NULL)
        return;

    struct node* cur = cache->head;

    while (cur != NULL) {
        struct node* temp = cur->next;
        free(cur);
        cur = temp;
    }

    for (int i = 0; i < tablesize; i++) {
        struct entry* e = cache->map[i];

        while (e != NULL) {
            struct entry* temp = e->next;
            free(e);
            e = temp;
        }
    }

    free(cache);
}

int main() {
    struct lrucache* cache = NULL;
    char cmd[30];

    while (scanf("%29s", cmd) == 1) {

        if (strcmp(cmd, "createCache") == 0) {
            int cap;
            scanf("%d", &cap);

            freecache(cache);
            cache = createcache(cap);
        }

        else if (strcmp(cmd, "put") == 0) {
            int key;
            char value[maxdata];

            scanf("%d %99s", &key, value);

            put(cache, key, value);
        }

        else if (strcmp(cmd, "get") == 0) {
            int key;
            scanf("%d", &key);

            printf("%s\n", get(cache, key));
        }

        else if (strcmp(cmd, "exit") == 0) {
            break;
        }
    }

    freecache(cache);

    return 0;
}