//
// Created by jamestbest on 12/15/26.
//

#ifndef ATOMICA_HASHSET_H
#define ATOMICA_HASHSET_H

#include <stdint.h>
#include <stddef.h>
#include <stdbool.h>
#include <assert.h>
#include <stdlib.h>

#define HASH_MIN_SIZE 8
#define HASH_INVALID 0
#define HASH_HIGH_LOAD_FACTOR 0.7

#define HASH_PROTO(name, type_prefix, key_type, value_type, key_store_type) \
    typedef struct {\
        key_store_type key;\
        uint32_t hash;\
        value_type value;\
        uint32_t dist;\
    } type_prefix##HDEntry;\
    typedef struct {\
        type_prefix##HDEntry* entries;\
        size_t entry_count;\
        size_t capacity;\
    } type_prefix##HashDict;\
    type_prefix##HashDict name##_hash_construct(size_t size);\
    type_prefix##HashDict name##_hash_create();\
    bool name##_hash_insert(type_prefix##HashDict* dict, key_type key, value_type value);\
    bool name##_hash_set(type_prefix##HashDict* dict, key_type key, value_type value);\
    bool name##_hash_remove(type_prefix##HashDict* dict, key_type key, value_type* value_out);\
    bool name##_hash_get(type_prefix##HashDict* dict, key_type key, value_type* value_out);\
    double name##_hash_load_factor(type_prefix##HashDict* dict);\
    void name##_hash_resize(type_prefix##HashDict* dict);\
    bool name##_hash_has(type_prefix##HashDict* dict, key_type key);\

#define HASH_ADD(name, type_prefix, key_type, value_type, key_store_type, hash_function, cmp, key_to_store_type)\
    type_prefix##HashDict name##_hash_construct(size_t size) {\
        type_prefix##HashDict res= {\
            .entry_count= 0,\
            .capacity= size,\
            .entries= calloc(sizeof(type_prefix##HDEntry), size)\
        };\
        if (res.entries == NULL) assert(false && "Failed to allocate memory for hash construct");\
        return res;\
    }\
    type_prefix##HashDict name##_hash_create() { return name##_hash_construct(HASH_MIN_SIZE); }\
    bool name##_hash_insert(type_prefix##HashDict* dict, key_type key, value_type value) {\
        if (name##_hash_load_factor(dict) >= HASH_HIGH_LOAD_FACTOR) name##_hash_resize(dict);\
        uint32_t hash= hash_function(key);\
        uint32_t idx= hash % dict->capacity;\
        if (name##_hash_has(dict, key)) return false;\
        type_prefix##HDEntry new_entry= (type_prefix##HDEntry) {\
            .key= key_to_store_type(key, value),\
            .hash= hash,\
            .value= value,\
            .dist= 0\
        };\
        uint32_t i_off= 0;\
        while (true) {\
            if (i_off > dict->capacity) return false;\
            type_prefix##HDEntry* c_entry= &dict->entries[(idx + i_off) % dict->capacity];\
            if (c_entry->hash == HASH_INVALID) {\
                *c_entry= new_entry;\
                return true;\
            }\
            if (c_entry->dist < new_entry.dist) {\
                type_prefix##HDEntry temp= *c_entry;\
                *c_entry= new_entry;\
                new_entry= temp;\
            }\
            new_entry.dist++;\
            i_off++;\
        }\
    }\
    bool name##_hash_get_idx(type_prefix##HashDict* dict, key_type key, uint32_t* idx_out) {\
        uint32_t hash= hash_function(key);\
        uint32_t idx= hash % dict->capacity;\
        type_prefix##HDEntry* c_entry;\
        uint32_t i_off= 0;\
        while (true) {\
            if (i_off > dict->capacity) return false;\
            c_entry= &dict->entries[(idx + i_off) % dict->capacity];\
            if (c_entry->hash == HASH_INVALID) return false;\
            if (i_off > c_entry->dist) return false;\
            if (cmp(key, c_entry->key) == 0) {\
                if (idx_out) *idx_out= (idx + i_off) % dict->capacity;\
                return true;\
            }\
            i_off++;\
        }\
    }\
    bool name##_hash_get(type_prefix##HashDict* dict, key_type key, value_type* value_out) {\
        uint32_t idx;\
        bool res= name##_hash_get_idx(dict, key, &idx);\
        if (!res) return false;\
        if (value_out) *value_out= dict->entries[idx].value;\
        return true;\
    }\
    bool name##_hash_has(type_prefix##HashDict* dict, key_type key) { return name##_hash_get(dict, key, NULL); }\
    bool name##_hash_set(type_prefix##HashDict* dict, key_type key, value_type value) {\
        uint32_t idx;\
        bool res= name##_hash_get_idx(dict, key, &idx);\
        if (!res) return false;\
        dict->entries[idx].value= value;\
        return true;\
    }\
    bool name##_hash_remove(type_prefix##HashDict* dict, key_type key, value_type* value_out) {\
        uint32_t idx;\
        bool res= name##_hash_get_idx(dict, key, &idx);\
        if (!res) return false;\
        if (value_out) *value_out= dict->entries[idx].value;\
        dict->entries[idx].hash= HASH_INVALID;\
        size_t max_right_idx= idx;\
        bool ended_early= false;\
        for (; max_right_idx < dict->capacity; max_right_idx++) {\
            type_prefix##HDEntry* entry= &dict->entries[max_right_idx];\
            if (entry->dist == 0 || entry->hash == HASH_INVALID) { ended_early= true; break; }\
            entry->dist--;\
        }\
        memmove(&dict->entries[idx], &dict->entries[idx + 1], (max_right_idx - idx + 1) * sizeof(dict->entries[idx]));\
        if (!ended_early) {\
            size_t max_left_idx= 0;\
            for (; max_left_idx < idx; max_left_idx++) {\
                type_prefix##HDEntry* entry= &dict->entries[max_left_idx];\
                if (entry->dist == 0 || entry->hash == HASH_INVALID) { ended_early= true; break; }\
                entry->dist--;\
            }\
            dict->entries[dict->capacity - 1]= dict->entries[0];\
            memmove(&dict->entries[0], &dict->entries[1], (max_left_idx - idx + 1) * sizeof(dict->entries[idx]));\
        }\
        return true;\
    }\
    double name##_hash_load_factor(type_prefix##HashDict* dict) { return (double)dict->entry_count / dict->capacity; }\
    void name##_hash_resize(type_prefix##HashDict* dict) { assert(false); }\


void hash_init();
uint32_t murmur32(const uint8_t* key, size_t key_size, uint32_t seed);
uint32_t murmur32_(const uint8_t* key);
int test_murmur();
int test_dict();

#endif //ATOMICA_HASHSET_H
