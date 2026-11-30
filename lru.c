#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#define TABLE_SIZE 1009

struct Node
{
    int key;
    char data[100];
    struct Node *prev;
    struct Node *next;
};

struct Entry
{
    int key;
    struct Node *node;
    struct Entry *next;
};

struct Node *head = NULL;
struct Node *tail = NULL;
struct Entry *table[TABLE_SIZE];
int capacity = 0;
int size = 0;

int hashIndex(int key)
{
    int idx = key % TABLE_SIZE;
    if (idx < 0)
    {
        idx = idx + TABLE_SIZE;
    }
    return idx;
}

struct Node *findNode(int key)
{
    struct Entry *temp = table[hashIndex(key)];
    while (temp != NULL)
    {
        if (temp->key == key)
        {
            return temp->node;
        }
        temp = temp->next;
    }
    return NULL;
}

void addEntry(int key, struct Node *node)
{
    int idx = hashIndex(key);
    struct Entry *e = (struct Entry *)malloc(sizeof(struct Entry));
    e->key = key;
    e->node = node;
    e->next = table[idx];
    table[idx] = e;
}

void removeEntry(int key)
{
    int idx = hashIndex(key);
    struct Entry *temp = table[idx];
    struct Entry *prev = NULL;
    while (temp != NULL)
    {
        if (temp->key == key)
        {
            if (prev == NULL)
            {
                table[idx] = temp->next;
            }
            else
            {
                prev->next = temp->next;
            }
            free(temp);
            return;
        }
        prev = temp;
        temp = temp->next;
    }
}

void addToFront(struct Node *node)
{
    node->prev = NULL;
    node->next = head;
    if (head != NULL)
    {
        head->prev = node;
    }
    head = node;
    if (tail == NULL)
    {
        tail = node;
    }
}

void removeNode(struct Node *node)
{
    if (node->prev != NULL)
    {
        node->prev->next = node->next;
    }
    else
    {
        head = node->next;
    }
    if (node->next != NULL)
    {
        node->next->prev = node->prev;
    }
    else
    {
        tail = node->prev;
    }
    node->prev = NULL;
    node->next = NULL;
}

void createCache(int cap)
{
    int i;
    capacity = cap;
    size = 0;
    head = NULL;
    tail = NULL;
    for (i = 0; i < TABLE_SIZE; i++)
    {
        table[i] = NULL;
    }
}

char *get(int key)
{
    struct Node *node = findNode(key);
    if (node == NULL)
    {
        return NULL;
    }
    removeNode(node);
    addToFront(node);
    return node->data;
}

void put(int key, char *value)
{
    struct Node *node = findNode(key);
    if (node != NULL)
    {
        strcpy(node->data, value);
        removeNode(node);
        addToFront(node);
        return;
    }
    node = (struct Node *)malloc(sizeof(struct Node));
    node->key = key;
    strcpy(node->data, value);
    addToFront(node);
    addEntry(key, node);
    size++;
    if (size > capacity)
    {
        struct Node *lru = tail;
        removeEntry(lru->key);
        removeNode(lru);
        free(lru);
        size--;
    }
}

int main()
{
    char cmd[20];
    char value[100];
    int key;
    int cap;
    char *result;

    while (scanf("%s", cmd) != EOF)
    {
        if (strcmp(cmd, "createCache") == 0)
        {
            scanf("%d", &cap);
            createCache(cap);
        }
        else if (strcmp(cmd, "put") == 0)
        {
            scanf("%d %s", &key, value);
            put(key, value);
        }
        else if (strcmp(cmd, "get") == 0)
        {
            scanf("%d", &key);
            result = get(key);
            if (result == NULL)
            {
                printf("NULL\n");
            }
            else
            {
                printf("%s\n", result);
            }
        }
        else if (strcmp(cmd, "exit") == 0)
        {
            break;
        }
    }
    return 0;
}
