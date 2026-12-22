
#include <stdio.h>
#include <stdlib.h>
#include <pthread.h>

int *buffer;
int *arr;

int N, P, C, S;
int front = 0, rear = 0, count = 0;

int totalConsumed = 0;
long long sum = 0;

int activeProducers;

pthread_mutex_t mutex;
pthread_cond_t not_full, not_empty;

void initializeBuffer(int size)
{
    buffer = (int *)malloc(size * sizeof(int));

    S = size;
    activeProducers = P;

    pthread_mutex_init(&mutex, NULL);
    pthread_cond_init(&not_full, NULL);
    pthread_cond_init(&not_empty, NULL);
}

void insert(int value)
{
    pthread_mutex_lock(&mutex);

    while (count == S)
    {
        pthread_cond_wait(&not_full, &mutex);
    }

    buffer[rear] = value;
    rear = (rear + 1) % S;
    count++;

    pthread_cond_signal(&not_empty);

    pthread_mutex_unlock(&mutex);
}

int removeitem()
{
    pthread_mutex_lock(&mutex);

    while (count == 0 && activeProducers > 0)
    {
        pthread_cond_wait(&not_empty, &mutex);
    }

    if (count == 0 && activeProducers == 0)
    {
        pthread_mutex_unlock(&mutex);
        return -1;
    }

    int value = buffer[front];

    front = (front + 1) % S;
    count--;

    totalConsumed++;
    sum += value;

    pthread_cond_signal(&not_full);

    pthread_mutex_unlock(&mutex);

    return value;
}

void *produce(void *arg)
{
    int id = *(int *)arg;

    int start = id * N / P;
    int end = (id + 1) * N / P;

    for (int i = start; i < end; i++)
    {
        insert(arr[i]);
    }

    pthread_mutex_lock(&mutex);

    activeProducers--;

    pthread_cond_broadcast(&not_empty);

    pthread_mutex_unlock(&mutex);

    return NULL;
}

void *consume(void *arg)
{
    while (1)
    {
        int value = removeitem();

        if (value == -1)
        {
            break;
        }
    }

    return NULL;
}

void destroyBuffer()
{
    pthread_mutex_destroy(&mutex);
    pthread_cond_destroy(&not_full);
    pthread_cond_destroy(&not_empty);

    free(buffer);
    free(arr);
}

int main()
{
    scanf("%d %d %d %d", &N, &P, &C, &S);

    if (N < 1 || N > 100000 ||
        P < 1 || P > 10 ||
        C < 1 || C > 10 ||
        S < 1 || S > 1000)
    {
        printf("Invalid input\n");
        return 0;
    }

    arr = (int *)malloc(N * sizeof(int));

    for (int i = 0; i < N; i++)
    {
        scanf("%d", &arr[i]);
    }

    initializeBuffer(S);

    pthread_t producer[P], consumer[C];
    int id[P];

    for (int i = 0; i < C; i++)
    {
        pthread_create(&consumer[i], NULL, consume, NULL);
    }

    for (int i = 0; i < P; i++)
    {
        id[i] = i;
        pthread_create(&producer[i], NULL, produce, &id[i]);
    }

    for (int i = 0; i < P; i++)
    {
        pthread_join(producer[i], NULL);
    }

    for (int i = 0; i < C; i++)
    {
        pthread_join(consumer[i], NULL);
    }

    printf("Total elements consumed: %d\n", totalConsumed);
    printf("Sum of elements: %lld\n", sum);

    destroyBuffer();

    return 0;
}
