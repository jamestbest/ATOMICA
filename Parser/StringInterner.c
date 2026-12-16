//
// Created by jamestbest on 12/16/26.
//

#include "StringInterner.h"

#include <stdatomic.h>

#include "Shared/Buffer.h"
#include "Shared/Array.h"
#include <string.h>

#include "Gluon/Gluon.h"

// [0. 2, 4,    9,    14]
ARRAY_ADD(StrOffset, SO)

static __thread IdentID ident_id= 0;
uint32_t get_ident_id() {
    bool done= false;
    uint32_t c_val;
    while (!done) {
        c_val= ident_id;
        done= atomic_compare_exchange_strong(&ident_id, &c_val, c_val + 1);
    }

    return c_val;
}

static StrOffset add_string(const char* string, const IdentID id) {
    const StrOffset res= buffer_fadd(&current_job.shared.interned_strings, "%s", string);
    buffer_addc(&current_job.shared.interned_strings, '\0');
    SO_array_set(&current_job.shared.string_id_to_offset, res, id);
    return res;
}
static char* get_string(const StrOffset offset) {
    return (char*)&current_job.shared.interned_strings.data[offset];
}
static int compare(const char* const key, const StrOffset key_store) {
    return strcmp(key, get_string(key_store));
}
HASH_ADD(ident, Ident, const char*, IdentID, StrOffset, murmur32_, compare, add_string)
static __thread IdentHashDict ident_hash;

void interner_init() {
    ident_hash= ident_hash_construct(128);
    current_job.shared.string_id_to_offset= SO_array_construct(100);
    current_job.shared.interned_strings= buffer_construct(1024);
    ident_id= 0;
}

IdentID check_ident(const char* ident) {
    IdentID id;
    if (ident_hash_get(&ident_hash, ident, &id)) return id;

    id= get_ident_id();

    SO_array_add(&current_job.shared.string_id_to_offset, 0);
    NodeIndex_array_add(&current_job.shared.active_scope_entries, NODE_INDEX_NONE);

    if (!ident_hash_insert(&ident_hash, ident, id)) assert(false && "Failed to add ident to hash dict");

    return id;
}

const char* interner_get_string(const IdentID id) {
    if (id >= current_job.shared.interned_strings.pos)
        return "<<ERROR>>FAILED_TO_GET_STRING";
    const StrOffset offset= SO_array_get(&current_job.shared.string_id_to_offset, id);
    return (char*)current_job.shared.interned_strings.data + offset;
}
