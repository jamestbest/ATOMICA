//
// Created by jamestbest on 12/6/26.
//

#ifndef ATOMICA_ARRAYBUCKETG_H
#define ATOMICA_ARRAYBUCKETG_H

#include "Shared/ArrayBucket.h"
#include "Shared/ArrayG.h"

#define BUCKET_ENTRYG_PROTO(type, name, size)\
    ARRAYG_PROTO(name##BucketEntry*, name##BucketEntry)

#define BUCKET_ENTRYG_ADD(type, name, size) \
    ARRAYG_ADD(name##BucketEntry*, name##BucketEntry)

#define BUCKETG_PROTO(type, name, entries_per_bucket)\
    BUCKET_ENTRYG_PROTO(type, name, entries_per_bucket)\
    typedef name##BucketEntryArrayG name##ArrayBucketG;\
    size_t name##_bucketg_add(name##ArrayBucketG* array, type elem);\
    type* name##_bucketg_addp(name##ArrayBucketG* array, type elem);\
    type* name##_bucketg_ptr(name##ArrayBucketG* array, size_t idx);\
    void name##_bucketg_add_bucket(name##ArrayBucketG* array);\
    name##ArrayBucketG name##_bucketg_construct(size_t bucket_count);\
    name##ArrayBucketG name##_bucketg_create();\

#define BUCKETG_ADD(type, name, entries_per_bucket)\
    BUCKET_ENTRYG_ADD(type, name, entries_per_bucket)\
    typedef name##BucketEntryArrayG name##ArrayBucketG;\
        size_t name##_bucketg_add(name##ArrayBucketG* array, type elem) {\
        pthread_mutex_lock(&array->mutex);\
        size_t res= name##_bucket_add(&array->arr, elem);\
        pthread_mutex_unlock(&array->mutex);\
        return res;\
    }\
    type* name##_bucketg_addp(name##ArrayBucketG* array, type elem) {\
        pthread_mutex_lock(&array->mutex);\
        type* res= name##_bucket_addp(&array->arr, elem);\
        pthread_mutex_unlock(&array->mutex);\
        return res;\
    }\
    type* name##_bucketg_ptr(name##ArrayBucketG* array, size_t idx) {\
        pthread_mutex_lock(&array->mutex);\
        type* res= name##_bucket_ptr(&array->arr, idx);\
        pthread_mutex_unlock(&array->mutex);\
        return res;\
    }\
    void name##_bucketg_add_bucket(name##ArrayBucketG* array) {\
        pthread_mutex_lock(&array->mutex);\
        name##_bucket_add_bucket(&array->arr);\
        pthread_mutex_unlock(&array->mutex);\
    }\
    name##ArrayBucketG name##_bucketg_construct(size_t bucket_count) {\
        name##ArrayBucketG array= {\
            .arr= name##BucketEntry_array_construct(bucket_count)\
        };\
        const int errcode= pthread_mutex_init(&array.mutex, NULL);\
        assert(errcode == 0);\
        return array;\
    }\
    name##ArrayBucketG name##_bucketg_create() {\
        return name##_bucketg_construct(1);\
    }

#endif //ATOMICA_ARRAYBUCKETG_H
