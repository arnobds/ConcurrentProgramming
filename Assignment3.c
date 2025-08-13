#include <stdio.h>
#include <stdlib.h>
#include <pthread.h>
#include <semaphore.h>
#include <unistd.h>
#include <stdbool.h>

#define NUM_PEOPLE 10

typedef struct {
    int items[NUM_PEOPLE]; 
    int front;
    int rear;
} Queue;

void initQueue(Queue *line){
    line->front = 0;
    line->rear = 0;
}

bool isEmpty(Queue *line){
    return line->front == line->rear;
}

bool isFull(Queue *line){
    return (line->front == (line->rear + 1) % NUM_PEOPLE);
}

void enqueue(Queue *line, int value){
    if (isFull(line)) {
        printf("Queue is full\n");
        return;
    }
    line->items[line->rear] = value;
    line->rear = (line->rear + 1) % NUM_PEOPLE; 
}

int dequeue(Queue *line){
    if (isEmpty(line)) {
        printf("Queue is empty\n");
        return -1;
    }
    int value = line->items[line->front];
    line->front = (line->front + 1) % NUM_PEOPLE;  
    return value;
}

sem_t mutex, empty;
int men = 0, women = 0;
Queue line;

void *man(void *arg){
    long id = (long)arg;
    while(1){
        sleep(rand() % 3 + 1);
        printf("Man %ld is waiting.\n", id);

        sem_wait(&mutex);
        enqueue(&line, id); 

        if (men == 0 && women == 0) sem_wait(&empty);  
        men++;
        dequeue(&line); 
        sem_post(&mutex);

        printf("Man %ld is using the bathroom.\n", id);
        sleep(rand() % 5 + 1);

        sem_wait(&mutex);
        men--;
        printf("Man %ld has finished using the bathroom.\n", id);
        if (men == 0) sem_post(&empty);
        sem_post(&mutex);
    }
}

void *woman(void *arg){
    long id = (long)arg;
    while(1){
        sleep(rand() % 3 + 1);
        printf("Woman %ld is waiting.\n", id);

        sem_wait(&mutex);
        enqueue(&line, id); 

        if (men == 0 && women == 0) sem_wait(&empty);
        women++;
        dequeue(&line);
        sem_post(&mutex);

        printf("Woman %ld is using the bathroom.\n", id);
        sleep(rand() % 5 + 1);

        sem_wait(&mutex);
        women--;
        printf("Woman %ld has finished using the bathroom.\n", id);
        if (women == 0) sem_post(&empty);
        sem_post(&mutex);
    }
}

int PEOPLE = 10;

int main(int argc, char *argv[]){
    if (argc > 1){
        PEOPLE = atoi(argv[1]);
    }
    pthread_t people[NUM_PEOPLE];
    sem_init(&mutex, 0, 1);
    sem_init(&empty, 0, 1);
    initQueue(&line);

    srand(time(NULL)); 
    for (long i = 0; i < NUM_PEOPLE; i++){
        if (rand() % 2 == 0){
            pthread_create(&people[i], NULL, man, (void *)i);
        } else {
            pthread_create(&people[i], NULL, woman, (void *)i);
        }
    }

    for(int i = 0; i < NUM_PEOPLE; i++){
        pthread_join(people[i], NULL);
    }

    sem_destroy(&mutex);
    sem_destroy(&empty);

    return 0;
}