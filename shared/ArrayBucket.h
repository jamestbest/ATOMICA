//
// Created by jamestbest on 12/6/26.
//

#ifndef ATOMICA_ARRAYBUCKET_H
#define ATOMICA_ARRAYBUCKET_H

#include "shared/Array.h"

#define BUCKET_ENTRY_PROTO(type, name, size) \
    typedef struct {\
        type data[size];\
        size_t pos;\
    } name##BucketEntry;\
    ARRAY_PROTO(name##BucketEntry*, name##BucketEntry)

#define BUCKET_ENTRY_ADD(type, name, size) \
    ARRAY_ADD(name##BucketEntry*, name##BucketEntry)

#define BUCKET_PROTO(type, name, entries_per_bucket)\
    BUCKET_ENTRY_PROTO(type, name, entries_per_bucket)\
    typedef name##BucketEntryArray name##ArrayBucket;\
    size_t name##_bucket_add(name##ArrayBucket* array, type elem);\
    type* name##_bucket_addp(name##ArrayBucket* array, type elem);\
    type* name##_bucket_ptr(name##ArrayBucket* array, size_t idx);\
    void name##_bucket_add_bucket(name##ArrayBucket* array);\
    name##ArrayBucket name##_bucket_construct(size_t bucket_count);\
    name##ArrayBucket name##_bucket_create();\

#define BUCKET_ADD(type, name, entries_per_bucket)\
    BUCKET_ENTRY_ADD(type, name, entries_per_bucket)\
    size_t name##_bucket_add(name##ArrayBucket* array, type elem) {\
        if (array->pos == 0) name##_bucket_add_bucket(array);\
        if (name##BucketEntry_array_get(array, array->pos - 1)->pos >= entries_per_bucket) name##_bucket_add_bucket(array);\
        name##BucketEntry* bucket= name##BucketEntry_array_get(array, array->pos - 1);\
        bucket->data[bucket->pos]= elem;\
        return bucket->pos++;\
    }\
    type* name##_bucket_addp(name##ArrayBucket* array, type elem) {\
        if (array->pos == 0) name##_bucket_add_bucket(array);\
        if (name##BucketEntry_array_get(array, array->pos - 1)->pos >= entries_per_bucket) name##_bucket_add_bucket(array);\
        name##BucketEntry* bucket= name##BucketEntry_array_get(array, array->pos - 1);\
        bucket->data[bucket->pos]= elem;\
        return &bucket->data[bucket->pos++];\
    }\
    type* name##_bucket_ptr(name##ArrayBucket* array, size_t idx) {\
        size_t bucket_idx= idx / entries_per_bucket;\
        size_t entry_idx= idx % entries_per_bucket;\
        if (bucket_idx >= array->pos) return NULL;\
        name##BucketEntry* bucket= name##BucketEntry_array_get(array, bucket_idx);\
        if (bucket == NULL) assert(false);\
        return &bucket->data[entry_idx];\
    }\
    void name##_bucket_add_bucket(name##ArrayBucket* array) {\
        name##BucketEntry* bucket= calloc(1, sizeof(name##BucketEntry));\
        if (bucket == NULL) assert(false);\
        name##BucketEntry_array_add(array, bucket);\
    }\
    name##ArrayBucket name##_bucket_construct(size_t bucket_count) {\
        name##BucketEntryArray temp= name##BucketEntry_array_construct(bucket_count);\
        return *(name##ArrayBucket*)&temp;\
    }\
    name##ArrayBucket name##_bucket_create() {\
        return name##_bucket_construct(1);\
    }

#endif //ATOMICA_ARRAYBUCKET_H
