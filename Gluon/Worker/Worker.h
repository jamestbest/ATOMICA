//
// Created by jamestbest on 12/22/26.
//

#ifndef ATOMICA_WORKER_H
#define ATOMICA_WORKER_H

#include <stdint.h>
#include <ucontext.h>

typedef struct {
    ucontext_t context;
    uint64_t id;
} Worker;

#endif //ATOMICA_WORKER_H
