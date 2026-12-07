#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>

#define TABLE_SIZE 31
#define MAX_KILLS 100

#define READY 0
#define RUNNING 1
#define WAITING 2
#define TERMINATED 3

typedef struct PCB
{
    char name[50];
    int pid;
    int burst;
    int ioStart;
    int ioDuration;
    int remaining;
    int executed;
    int ioRemaining;
    int ioDone;
    int completion;
    int state;
    int killed;
    int killTime;
} PCB;

typedef struct Node
{
    PCB *pcb;
    struct Node *next;
} Node;

typedef struct Queue
{
    Node *front;
    Node *rear;
} Queue;

typedef struct HashNode
{
    int key;
    PCB *pcb;
    struct HashNode *next;
} HashNode;

typedef struct Kill
{
    int pid;
    int time;
} Kill;

HashNode *table[TABLE_SIZE];
Queue readyQueue;
Queue waitingQueue;
Queue terminatedQueue;
Kill kills[MAX_KILLS];
int killCount = 0;
int processCount = 0;
PCB *running = NULL;

void initQueue(Queue *q)
{
    q->front = NULL;
    q->rear = NULL;
}

void enqueue(Queue *q, PCB *pcb)
{
    Node *node = (Node *)malloc(sizeof(Node));
    node->pcb = pcb;
    node->next = NULL;
    if (q->rear == NULL)
    {
        q->front = node;
        q->rear = node;
    }
    else
    {
        q->rear->next = node;
        q->rear = node;
    }
}

PCB *dequeue(Queue *q)
{
    Node *temp;
    PCB *pcb;
    if (q->front == NULL)
    {
        return NULL;
    }
    temp = q->front;
    pcb = temp->pcb;
    q->front = temp->next;
    if (q->front == NULL)
    {
        q->rear = NULL;
    }
    free(temp);
    return pcb;
}

void removeFromQueue(Queue *q, PCB *pcb)
{
    Node *cur = q->front;
    Node *prev = NULL;
    while (cur != NULL)
    {
        if (cur->pcb == pcb)
        {
            if (prev == NULL)
            {
                q->front = cur->next;
            }
            else
            {
                prev->next = cur->next;
            }
            if (cur == q->rear)
            {
                q->rear = prev;
            }
            free(cur);
            return;
        }
        prev = cur;
        cur = cur->next;
    }
}

int queueSize(Queue *q)
{
    int count = 0;
    Node *cur = q->front;
    while (cur != NULL)
    {
        count++;
        cur = cur->next;
    }
    return count;
}

int hashFunction(int key)
{
    return key % TABLE_SIZE;
}

void insertPCB(PCB *pcb)
{
    int index = hashFunction(pcb->pid);
    HashNode *node = (HashNode *)malloc(sizeof(HashNode));
    node->key = pcb->pid;
    node->pcb = pcb;
    node->next = table[index];
    table[index] = node;
}

PCB *getPCB(int pid)
{
    int index = hashFunction(pid);
    HashNode *cur = table[index];
    while (cur != NULL)
    {
        if (cur->key == pid)
        {
            return cur->pcb;
        }
        cur = cur->next;
    }
    return NULL;
}

void terminateProcess(PCB *pcb, int time, int killed)
{
    pcb->state = TERMINATED;
    pcb->completion = time;
    pcb->killed = killed;
    pcb->killTime = time;
    enqueue(&terminatedQueue, pcb);
}

void applyKills(int time)
{
    int i;
    PCB *pcb;
    for (i = 0; i < killCount; i++)
    {
        if (kills[i].time == time)
        {
            pcb = getPCB(kills[i].pid);
            if (pcb == NULL || pcb->state == TERMINATED)
            {
                continue;
            }
            if (pcb == running)
            {
                running = NULL;
            }
            else if (pcb->state == READY)
            {
                removeFromQueue(&readyQueue, pcb);
            }
            else if (pcb->state == WAITING)
            {
                removeFromQueue(&waitingQueue, pcb);
            }
            terminateProcess(pcb, time, 1);
            printf("Time %d: Process %s (PID %d) killed\n", time, pcb->name, pcb->pid);
        }
    }
}

void updateWaiting()
{
    Node *cur = waitingQueue.front;
    Node *next;
    PCB *pcb;
    while (cur != NULL)
    {
        next = cur->next;
        pcb = cur->pcb;
        pcb->ioRemaining--;
        if (pcb->ioRemaining == 0)
        {
            removeFromQueue(&waitingQueue, pcb);
            pcb->state = READY;
            enqueue(&readyQueue, pcb);
        }
        cur = next;
    }
}

void readInput()
{
    char line[200];
    char first[50];
    PCB *pcb;
    printf("Enter process details (name pid burst io_start io_duration)\n");
    printf("Enter kill events as: KILL pid time\n");
    printf("Use 0 0 for processes with no I/O\n");
    printf("Enter an empty line to finish\n");
    while (fgets(line, sizeof(line), stdin) != NULL)
    {
        if (line[0] == '\n' || line[0] == '\r' || line[0] == '\0')
        {
            break;
        }
        if (sscanf(line, "%s", first) != 1)
        {
            break;
        }
        if (strcmp(first, "KILL") == 0)
        {
            if (killCount < MAX_KILLS)
            {
                if (sscanf(line, "%*s %d %d", &kills[killCount].pid, &kills[killCount].time) == 2)
                {
                    killCount++;
                }
                else
                {
                    printf("Invalid kill line, skipped\n");
                }
            }
        }
        else
        {
            pcb = (PCB *)malloc(sizeof(PCB));
            if (sscanf(line, "%s %d %d %d %d", pcb->name, &pcb->pid, &pcb->burst, &pcb->ioStart, &pcb->ioDuration) != 5)
            {
                printf("Invalid input line, skipped\n");
                free(pcb);
                continue;
            }
            if (getPCB(pcb->pid) != NULL)
            {
                printf("Duplicate PID, skipped\n");
                free(pcb);
                continue;
            }
            pcb->remaining = pcb->burst;
            pcb->executed = 0;
            pcb->ioRemaining = 0;
            pcb->ioDone = 0;
            pcb->completion = 0;
            pcb->killed = 0;
            pcb->killTime = 0;
            pcb->state = READY;
            insertPCB(pcb);
            enqueue(&readyQueue, pcb);
            processCount++;
        }
    }
}

void runScheduler()
{
    int time = 0;
    int finished;
    while (1)
    {
        if (queueSize(&terminatedQueue) == processCount)
        {
            break;
        }
        applyKills(time);
        if (queueSize(&terminatedQueue) == processCount)
        {
            break;
        }
        if (running == NULL)
        {
            running = dequeue(&readyQueue);
            if (running != NULL)
            {
                running->state = RUNNING;
            }
        }
        if (running != NULL)
        {
            printf("Time %d: Running %s (PID %d)\n", time, running->name, running->pid);
        }
        else
        {
            printf("Time %d: CPU idle\n", time);
        }
        sleep(1);
        if (running != NULL)
        {
            running->executed++;
            running->remaining--;
        }
        updateWaiting();
        if (running != NULL)
        {
            finished = 0;
            if (running->remaining == 0)
            {
                terminateProcess(running, time + 1, 0);
                printf("Time %d: Process %s (PID %d) finished\n", time + 1, running->name, running->pid);
                running = NULL;
                finished = 1;
            }
            if (!finished && running->ioDuration > 0 && running->ioStart > 0 && running->ioDone == 0 && running->executed == running->ioStart)
            {
                running->ioDone = 1;
                running->ioRemaining = running->ioDuration;
                running->state = WAITING;
                enqueue(&waitingQueue, running);
                printf("Time %d: Process %s (PID %d) moved to waiting for I/O\n", time + 1, running->name, running->pid);
                running = NULL;
            }
        }
        time++;
    }
}

void displayResults()
{
    PCB *pcb;
    int turnaround;
    int waiting;
    printf("\n%-6s %-12s %-6s %-6s %-14s %-12s %s\n", "PID", "Name", "CPU", "IO", "Status", "Turnaround", "Waiting");
    while ((pcb = dequeue(&terminatedQueue)) != NULL)
    {
        if (pcb->killed)
        {
            printf("%-6d %-12s %-6d %-6d KILLED at %-4d %-12s %s\n", pcb->pid, pcb->name, pcb->burst, pcb->ioDuration, pcb->killTime, "-", "-");
        }
        else
        {
            turnaround = pcb->completion;
            waiting = turnaround - pcb->burst;
            printf("%-6d %-12s %-6d %-6d %-14s %-12d %d\n", pcb->pid, pcb->name, pcb->burst, pcb->ioDuration, "OK", turnaround, waiting);
        }
    }
}

int main()
{
    int i;
    for (i = 0; i < TABLE_SIZE; i++)
    {
        table[i] = NULL;
    }
    initQueue(&readyQueue);
    initQueue(&waitingQueue);
    initQueue(&terminatedQueue);
    readInput();
    if (processCount == 0)
    {
        printf("No processes to schedule\n");
        return 0;
    }
    runScheduler();
    displayResults();
    return 0;
}