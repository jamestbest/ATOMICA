//
// Created by jamestbest on 12/5/26.
//

#ifndef ATOMICA_GLOBALSCOPE_H
#define ATOMICA_GLOBALSCOPE_H

#include <stddef.h>

#include "Gluon/File/FileID.h"
#include "Parser/Node.h"
#include "Parser/Parser.h"
#include "Shared/ArrayG.h"

typedef struct {
    const char* ident;
    size_t tls_id;
    NodeIndex ni;
    uint32_t flags;
} GlobalScopeEntry;

ARRAY_PROTO(GlobalScopeEntry, GSEntry)
ARRAYG_PROTO(GlobalScopeEntry, GSEntry)

typedef GSEntryArrayG GlobalScope;

bool add_to_global_scope(GlobalScopeEntry entry);
GlobalScopeEntry create_global_scope_entry(TLSID tls_id, const char* ident, NodeIndex node_index);

void print_all_global_scope_entries();

#endif //ATOMICA_GLOBALSCOPE_H
