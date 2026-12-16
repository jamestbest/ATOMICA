//
// Created by jamestbest on 12/6/26.
//

#include <stdio.h>
#include <pthread.h>

#include "Shared/ArrayBucketG.h"

typedef int A;
BUCKET_PROTO(A, A, 16)
BUCKET_ADD(A, A, 16)

BUCKETG_PROTO(A, A, 16)
BUCKETG_ADD(A, A, 16)

AArrayBucketG array;

void* x(void* data) {
    for (int i = 0; i < 10000; ++i) {
        A_bucketg_add(&array, i);
    }

    return NULL;
}

static int check[10000];

int main(void) {
    array= A_bucketg_construct(1);

    pthread_t threads[10];
    for (int i = 0; i < 10; ++i) {
        pthread_create(&threads[i], NULL, x, NULL);
    }

    for (int i = 0; i < 10; ++i) {
        pthread_join(threads[i], NULL);
    }

    size_t total= 0;
    for (int i = 0; i < array.arr.pos; ++i) {
        ABucketEntry* bucket= ABucketEntry_array_get(&array.arr, i);

        total += bucket->pos;
        for (int j = 0; j < bucket->pos; ++j) {
            A a= bucket->data[j];
            check[a]++;
        }
    }
    printf("size: %zu\n", total);

    for (int i = 0; i < 10000; ++i) {
        assert(check[i] == 10);
    }

    printf("size: %zu\n", total);

    exit(0);
}