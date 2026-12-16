//
// Created by jamestbest on 12/16/26.
//

#ifndef ATOMICA_STRINGINTERNER_H
#define ATOMICA_STRINGINTERNER_H

#include <stdint.h>
#include <stddef.h>

#include "Shared/HashDict.h"
#include "Shared/Array.h"

typedef uint32_t StrOffset;
typedef uint32_t IdentID;

ARRAY_PROTO(StrOffset, SO)
HASH_PROTO(ident, Ident, const char*, IdentID, StrOffset)

void interner_init();
uint32_t get_ident_id();
IdentID check_ident(const char* ident);
const char* interner_get_string(IdentID id);

#endif //ATOMICA_STRINGINTERNER_H
