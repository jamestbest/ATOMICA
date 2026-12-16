//
// Created by jamestbest on 12/15/26.
//

#include "HashDict.h"

#include <assert.h>
#include <stdlib.h>
#include <string.h>
#include <stdbool.h>
#include <stdio.h>

#include "Buffer.h"

#define MM_c1 0xcc9e2d51
#define MM_c2 0x1b873593
#define MM_r1 15
#define MM_r2 13
#define MM_m 5
#define MM_n 0xe6546b64

#define ROL32(x, amount) ((x << amount) | (x >> (32 - amount)))

static uint32_t HASH_SEED= 0x80074234;
void hash_init() {
    HASH_SEED= rand();
}

uint32_t murmur32_(const uint8_t* key) {
    return murmur32(key, strlen(key), HASH_SEED);
}

uint32_t murmur32(const uint8_t* key, const size_t key_size, const uint32_t seed) {
    uint32_t hash= seed;

    const size_t aligned_size= key_size / 4;
    for (size_t i = 0; i < aligned_size; ++i) {
        uint32_t k= *(uint32_t*)key;
        key += 4;

        k= k * MM_c1;
        k= ROL32(k, MM_r1);
        k= k * MM_c2;

        hash= hash ^ k;
        hash= ROL32(hash, MM_r2);
        hash= (hash * MM_m) + MM_n;
    }

    const uint32_t size= key_size & 0b11;
    uint32_t k= 0;
    for (int i = 0; i < size; ++i) {
        k <<= 8;
        k |= key[i];
    }
    if (size) {
        k= k * MM_c1;
        k= ROL32(k, MM_r1);
        k= k * MM_c2;

        hash= hash ^ k;
    }

    hash= hash ^ key_size;

    hash= hash ^ (hash >> 16);
    hash= hash * 0x85ebca6b;
    hash= hash ^ (hash >> 13);
    hash= hash * 0xc2b2ae35;
    hash= hash ^ (hash >> 16);

    if (hash == 0) hash= 0x85ebca6b;

    return hash;
}

int test_murmur() {
    uint32_t seed;
    uint8_t key[100];

    // test 1
    #define TEST_1_KEY ""
    strcpy(key, TEST_1_KEY);

    // test 1a
    seed= 0;
    assert(murmur32(key, sizeof(TEST_1_KEY) - 1, seed) == 0x0);

    // test 1b
    seed= 1;
    assert(murmur32(key, sizeof(TEST_1_KEY) - 1, seed) == 0x514E28B7);

    // test 1c
    seed= 0xffffffff;
    assert(murmur32(key, sizeof(TEST_1_KEY) - 1, seed) == 0x81F16F39);

    // test 2
    #define TEST_2_KEY "test"
    strcpy(key, TEST_2_KEY);

    // test 2a
    seed= 0x0;
    assert(murmur32(key, sizeof(TEST_2_KEY) - 1, seed) == 0xba6bd213);

    // test 2b
    seed= 0x9747b28c;
    assert(murmur32(key, sizeof(TEST_2_KEY) - 1, seed) == 0x704b81dc);

    // test 3
    #define TEST_3_KEY "Hello, world!"
    strcpy(key, TEST_3_KEY);

    // test 3a
    seed= 0x0;
    assert(murmur32(key, sizeof(TEST_3_KEY) - 1, seed) == 0xc0363e43);

    // test 3b
    seed= 0x9747b28c;
    assert(murmur32(key, sizeof(TEST_3_KEY) - 1, seed) == 0x24884CBA);

    return 0;
}
