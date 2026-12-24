//
// Created by jamestbest on 12/22/26.
//

#include "ContextTest.h"

#include <ucontext.h>
#include <pthread.h>
#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>

pthread_t threads[2];
ucontext_t worker_contexts[2];
ucontext_t context[2];

#define STACK_SIZE (1 * 1024 * 1024)

void f() {
    printf("f end\n");
    swapcontext(&context[0], &worker_contexts[0]);
    printf("BAD");
}

typedef struct {
    ucontext_t context;
} Worker;

typedef enum {
    JOB_STARTING,
    JOB_NEEDS_DEPENDENCY,
    JOB_COMPLETE
} JobState;

typedef struct {
    int job_type;
    ucontext_t context;
    uint8_t* stack;
    uint32_t stack_size;
    Worker* worker;
    size_t count;
    JobState state;
} Job;

pthread_mutex_t mutex;
Job jobs[1];
bool has_job= false;

Job current_job[2];
__thread int thread_id;

#define DW_REG_ENC_RSP 7
void job_func() {
    while (true) {
        printf("Job func ended on thread: %d type: %x\n", thread_id, current_job[thread_id].job_type);
        current_job[thread_id].count++;
        printf("Count is %zu\n", current_job[thread_id].count);

        if (rand() % 100 == 50) {
            current_job[thread_id].job_type= JOB_COMPLETE;
        } else current_job[thread_id].job_type= JOB_NEEDS_DEPENDENCY;

        swapcontext(&current_job[thread_id].context, &current_job[thread_id].worker->context);

        printf("GOOD\n");
    }
}

void create_job() {
    printf("Creating job\n");
    jobs[0]= (Job) {
        .job_type= 0x1234,
        .stack= malloc(STACK_SIZE),
        .stack_size= STACK_SIZE
    };
    int res= getcontext(&jobs[0].context);
    jobs[0].context.uc_stack.ss_sp= jobs[0].stack;
    jobs[0].context.uc_stack.ss_size= jobs[0].stack_size;
    jobs[0].context.uc_link= NULL;
    jobs[0].job_type= JOB_STARTING;
    makecontext(&jobs[0].context, job_func, 0);
}

void* worker_thread(void* data) {
    Worker w= (Worker) {};
    int id= *(int*)data;
    thread_id= id;

    while (true) {
        pthread_mutex_lock(&mutex);
        if (has_job) {
            if (current_job[id].job_type == JOB_COMPLETE) {
                printf("COMPLETE\n");
                pthread_mutex_unlock(&mutex);
                break;
            }
            has_job= false;
            current_job[id]= jobs[0];
            pthread_mutex_unlock(&mutex);

            current_job[id].worker= &w;
            swapcontext(&w.context, &current_job[id].context);

            pthread_mutex_lock(&mutex);
            jobs[0]= current_job[thread_id];
            has_job= true;
            pthread_mutex_unlock(&mutex);
        } else {
            pthread_mutex_unlock(&mutex);
        }
    }
}

int main() {
    pthread_mutex_init(&mutex, NULL);

    for (int i = 0; i < 2; ++i) {
        int* id= malloc(sizeof(int));
        *id= i;
        pthread_create(&threads[i], NULL, worker_thread, id);
    }
    pthread_mutex_lock(&mutex);
    has_job= true;
    create_job();
    pthread_mutex_unlock(&mutex);

    // for (int i = 0; i < 10; ++i) {
    //     printf("Main checking.\n");
    //     if (!has_job) ;
    // }

    fflush(stdout);
    for (int i = 0; i < 2; ++i) {
        pthread_join(threads[i], NULL);
    }

    printf("main end.\n");
}