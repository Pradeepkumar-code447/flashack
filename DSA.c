#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define SIZE 401
#define K 50
#define V 100

typedef struct Node {
    char key[K], value[V];
    int freq;
    struct Node *prev, *next;
} Node;

typedef struct Group {
    int freq;
    Node *head, *tail;
    struct Group *prev, *next;
} Group;

typedef struct Entry {
    char key[K];
    Node *node;
    struct Entry *next;
} Entry;

Entry *hash[SIZE] = {NULL};
Group *minGroup = NULL;
int capacity, count = 0;

// Hash function
unsigned int hashKey(char *key) {
    unsigned int h = 0;
    while (*key)
        h = (h * 31 + (unsigned char)*key++) % SIZE;
    return h;
}

// Hash map operations
Node *find(char *key) {
    Entry *e = hash[hashKey(key)];
    while (e) {
        if (!strcmp(e->key, key)) return e->node;
        e = e->next;
    }
    return NULL;
}

void insertHash(Node *n) {
    int i = hashKey(n->key);
    Entry *e = malloc(sizeof(Entry));
    strcpy(e->key, n->key);
    e->node = n;
    e->next = hash[i];
    hash[i] = e;
}

void deleteHash(char *key) {
    int i = hashKey(key);
    Entry *e = hash[i], *p = NULL;

    while (e) {
        if (!strcmp(e->key, key)) {
            if (p) p->next = e->next;
            else hash[i] = e->next;
            free(e);
            return;
        }
        p = e;
        e = e->next;
    }
}

// Frequency group lookup
Group *findGroup(int f) {
    Group *g = minGroup;
    while (g && g->freq < f) g = g->next;
    return (g && g->freq == f) ? g : NULL;
}

// Create frequency group
Group *createGroup(int f) {
    Group *g = calloc(1, sizeof(Group));
    g->freq = f;

    Group *p = minGroup;
    while (p && p->freq < f) p = p->next;

    if (!p) {
        Group *last = minGroup;
        if (!last) minGroup = g;
        else {
            while (last->next) last = last->next;
            last->next = g;
            g->prev = last;
        }
    } else {
        g->next = p;
        g->prev = p->prev;
        if (p->prev) p->prev->next = g;
        else minGroup = g;
        p->prev = g;
    }
    return g;
}

// Remove empty group
void removeGroup(Group *g) {
    if (g->head) return;

    if (g->prev) g->prev->next = g->next;
    else minGroup = g->next;

    if (g->next) g->next->prev = g->prev;
    free(g);
}

// Doubly linked list operations
void addNode(Group *g, Node *n) {
    n->prev = g->tail;
    n->next = NULL;

    if (g->tail) g->tail->next = n;
    else g->head = n;

    g->tail = n;
}

void removeNode(Group *g, Node *n) {
    if (n->prev) n->prev->next = n->next;
    else g->head = n->next;

    if (n->next) n->next->prev = n->prev;
    else g->tail = n->prev;
}

// Increase frequency and update recency
void accessNode(Node *n) {
    Group *old = findGroup(n->freq);
    int f = n->freq + 1;

    removeNode(old, n);
    removeGroup(old);

    Group *g = findGroup(f);
    if (!g) g = createGroup(f);

    n->freq = f;
    addNode(g, n);
}

// GET operation
void GET(char *key) {
    Node *n = find(key);

    if (!n) {
        printf("GET(%s): NOT FOUND\n", key);
        return;
    }

    printf("GET(%s): %s\n", key, n->value);
    accessNode(n);
}

// PUT operation
void PUT(char *key, char *value) {
    if (capacity == 0) {
        printf("PUT(%s): FAILED - Zero capacity\n", key);
        return;
    }

    Node *n = find(key);

    if (n) {
        strcpy(n->value, value);
        accessNode(n);
        printf("PUT(%s): UPDATED, Frequency=%d\n",
               key, n->freq);
        return;
    }

    // Evict least frequently used, then least recently used
    if (count == capacity) {
        Group *g = minGroup;
        Node *victim = g->head;

        printf("EVICTED %s: LFU frequency=%d",
               victim->key, victim->freq);

        if (victim->next)
            printf(", LRU tie-breaker");
        printf("\n");

        removeNode(g, victim);
        deleteHash(victim->key);
        removeGroup(g);
        free(victim);
        count--;
    }

    n = calloc(1, sizeof(Node));
    strcpy(n->key, key);
    strcpy(n->value, value);
    n->freq = 1;

    Group *g = findGroup(1);
    if (!g) g = createGroup(1);

    addNode(g, n);
    insertHash(n);
    count++;

    printf("PUT(%s): INSERTED, Frequency=1\n", key);
}

// STATE operation
void STATE() {
    printf("\n--- CACHE STATE ---\n");

    if (!count) printf("Cache is empty.\n");

    for (Group *g = minGroup; g; g = g->next) {
        for (Node *n = g->head; n; n = n->next) {
            printf("%s | %s | Frequency: %d\n",
                   n->key, n->value, n->freq);
        }
    }

    printf("Cache: %d/%d\n", count, capacity);
    printf("-------------------\n");
}

// Free allocated memory
void cleanup() {
    while (minGroup) {
        Group *g = minGroup;
        Node *n = g->head;

        while (n) {
            Node *next = n->next;
            free(n);
            n = next;
        }

        minGroup = g->next;
        free(g);
    }

    for (int i = 0; i < SIZE; i++) {
        while (hash[i]) {
            Entry *e = hash[i];
            hash[i] = e->next;
            free(e);
        }
    }
}

int main() {
    int choice;
    char key[K], value[V];

    printf("Campus Cloud File Cache Simulator\n");
    printf("Enter capacity (0-200): ");

    if (scanf("%d", &capacity) != 1 ||
        capacity < 0 || capacity > 200) {
        printf("Invalid capacity!\n");
        return 1;
    }

    while (1) {
        printf("\n1.GET  2.PUT  3.STATE  4.EXIT\nChoice: ");

        if (scanf("%d", &choice) != 1) break;

        switch (choice) {
            case 1:
                printf("Key: ");
                scanf("%49s", key);
                GET(key);
                break;

            case 2:
                printf("Key and Value: ");
                scanf("%49s %99s", key, value);
                PUT(key, value);
                break;

            case 3:
                STATE();
                break;

            case 4:
                cleanup();
                printf("Exiting...\n");
                return 0;

            default:
                printf("Invalid choice!\n");
        }
    }

    cleanup();
    return 0;
}