#include <stdio.h>
#include <stdlib.h>
#include <pthread.h>

typedef struct
{
    int *array;
    int capacity;
    int front;
    int rear;
    int count;
    pthread_mutex_t mutex;
    pthread_cond_t not_full;
    pthread_cond_t not_empty;
} Buffer;

typedef struct
{
    int start;
    int end;
} ProducerArgs;

Buffer buffer;
int *input;
int producersRemaining;

int totalConsumed = 0;
long long totalSum = 0;

void initializeBuffer(int capacity)
{
    buffer.array = (int *)malloc(capacity * sizeof(int));
    if (buffer.array == NULL)
    {
        printf("Memory allocation failed\n");
        exit(1);
    }

    buffer.capacity = capacity;
    buffer.front = 0;
    buffer.rear = 0;
    buffer.count = 0;

    pthread_mutex_init(&buffer.mutex, NULL);
    pthread_cond_init(&buffer.not_full, NULL);
    pthread_cond_init(&buffer.not_empty, NULL);
}

void insert(int value)
{
    pthread_mutex_lock(&buffer.mutex);
    while (buffer.count == buffer.capacity)
    {
        pthread_cond_wait(&buffer.not_full, &buffer.mutex);
    }

    buffer.array[buffer.rear] = value;
    buffer.rear = (buffer.rear + 1) % buffer.capacity;
    buffer.count++;
    pthread_cond_signal(&buffer.not_empty);
    pthread_mutex_unlock(&buffer.mutex);
}

// Returns 1 if an element was removed.
// Returns 0 if all producers have finished and the buffer is empty.
 
int removeItem(int *value)
{
    pthread_mutex_lock(&buffer.mutex);
    while (buffer.count == 0 && producersRemaining > 0)
    {
        pthread_cond_wait(&buffer.not_empty, &buffer.mutex);
    }

    if (buffer.count == 0 && producersRemaining == 0)
    {
        pthread_mutex_unlock(&buffer.mutex);
        return 0;
    }

    *value = buffer.array[buffer.front];
    buffer.front = (buffer.front + 1) % buffer.capacity;
    buffer.count--;
    totalConsumed++;
    totalSum += *value;

    pthread_cond_signal(&buffer.not_full);
    pthread_mutex_unlock(&buffer.mutex);

    return 1;
}

void *produce(void *arg)
{
    ProducerArgs *producer = (ProducerArgs *)arg;
    for (int i = producer->start; i < producer->end; i++)
    {
        insert(input[i]);
    }
    pthread_mutex_lock(&buffer.mutex);
    producersRemaining--;

    if (producersRemaining == 0)
    {
        pthread_cond_broadcast(&buffer.not_empty);
    }

    pthread_mutex_unlock(&buffer.mutex);
    return NULL;
}

void *consume(void *arg)
{
    int value;
    (void)arg;

    while (removeItem(&value))
    {
        // The count and sum are updated inside removeItem(). 
    }
    return NULL;
}

void destroyBuffer(void)
{
    pthread_mutex_destroy(&buffer.mutex);
    pthread_cond_destroy(&buffer.not_full);
    pthread_cond_destroy(&buffer.not_empty);
    free(buffer.array);
}

int main(void)
{
    int n, p, c, s;
    int producersCreated = 0;
    int consumersCreated = 0;
    int threadError = 0;

    pthread_t producers[10];
    pthread_t consumers[10];
    ProducerArgs producerArgs[10];

    if (scanf("%d %d %d %d", &n, &p, &c, &s) != 4)
    {
        printf("Invalid input\n");
        return 1;
    }

    if (n < 1 || n > 100000 || p < 1 || p > 10 || c < 1 || c > 10 || s < 1 || s > 1000)
    {
        printf("Input values are outside the allowed limits\n");
        return 1;
    }

    input = (int *)malloc(n * sizeof(int));
    if (input == NULL)
    {
        printf("Memory allocation failed\n");
        return 1;
    }

    for (int i = 0; i < n; i++)
    {
        if (scanf("%d", &input[i]) != 1 || input[i] <= 0)
        {
            printf("Please enter positive integers only\n");
            free(input);
            return 1;
        }
    }

    initializeBuffer(s);
    producersRemaining = p;

    for (int i = 0; i < c; i++)
    {
        if (pthread_create(&consumers[i], NULL, consume, NULL) != 0)
        {
            threadError = 1;
            break;
        }

        consumersCreated++;
    }

    if (threadError == 0)
    {
        for (int i = 0; i < p; i++)
        {
            producerArgs[i].start = i * n / p;
            producerArgs[i].end = (i + 1) * n / p;

            if (pthread_create(&producers[i], NULL, produce, &producerArgs[i]) != 0)
            {
                threadError = 1;
                break;
            }

            producersCreated++;
        }
    }

    pthread_mutex_lock(&buffer.mutex);
    producersRemaining -= p - producersCreated;

    if (producersRemaining == 0)
    {
        pthread_cond_broadcast(&buffer.not_empty);
    }

    pthread_mutex_unlock(&buffer.mutex);

    for (int i = 0; i < producersCreated; i++)
    {
        pthread_join(producers[i], NULL);
    }

    for (int i = 0; i < consumersCreated; i++)
    {
        pthread_join(consumers[i], NULL);
    }

    if (threadError)
    {
        printf("Failed to create a thread\n");
        destroyBuffer();
        free(input);

        return 1;
    }

    printf("Total elements consumed: %d\n", totalConsumed);
    printf("Sum of elements: %lld\n", totalSum);

    destroyBuffer();
    free(input);

    return 0;
}
