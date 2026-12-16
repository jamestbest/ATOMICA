//
// Created by jamestbest on 12/16/26.
//

#include "LocalScope.h"

#include <stdbool.h>

#include "Gluon/Gluon.h"
#include "Logger/Logger.h"
#include "Parser/Node.h"
#include "Parser/StringInterner.h"

typedef struct {
    IdentID id;
    NodeIndex node_index;
} OverwrittenEntry;
ARRAY_PROTO_ADD(OverwrittenEntry, OEntry)
ARRAY_PROTO_ADD(IdentID, IdentID)

static __thread OEntryArray overwritten;
static __thread IdentIDArray declarations;

void local_scope_init() {
    overwritten= OEntry_array_construct(16);
    declarations= IdentID_array_construct(32);
    current_job.shared.active_scope_entries= NodeIndex_array_construct(32);
}

bool add_to_local_scope(LocalScope* scope, IdentID id, NodeIndex node_index) {
    const NodeIndex prev= NodeIndex_array_get(&current_job.shared.active_scope_entries, id);
    if (prev != NODE_INDEX_NONE) {
        for (int i = 0; i < scope->declaration_count; ++i) {
            if (IdentID_array_get(&declarations, declarations.pos - 1 - i) == id) {
                // redeclaration
                return false;
            }
        }

        // shadowing
        const OverwrittenEntry entry= (OverwrittenEntry) { .id= id, .node_index= prev };
        OEntry_array_add(&overwritten, entry);
        scope->overwrite_count++;
    }

    IdentID_array_add(&declarations, id);
    scope->declaration_count++;

    NodeIndex_array_set(&current_job.shared.active_scope_entries, node_index, id);

    return true;
}

LocalScope create_scope() {
    return (LocalScope) { .declaration_count= 0, .overwrite_count= 0 };
}

void remove_scope(LocalScope* scope) {
    assert(declarations.pos >= scope->declaration_count);
    for (int i = 0; i < scope->declaration_count; ++i) {
        const IdentID id= IdentID_array_pop(&declarations);
        NodeIndex_array_set(&current_job.shared.active_scope_entries, NODE_INDEX_NONE, id);
    }
    assert(overwritten.pos >= scope->overwrite_count);
    for (int i = 0; i < scope->overwrite_count; ++i) {
        const OverwrittenEntry entry= OEntry_array_pop(&overwritten);
        NodeIndex_array_set(&current_job.shared.active_scope_entries, entry.node_index, entry.id);
    }

    scope->declaration_count= 0;
    scope->overwrite_count= 0;
}

void logger_add_local_scope(const LocalScope* scope) {
    logger_fadd("LocalScope entries:\n");
    for (size_t i = 0; i < scope->declaration_count; ++i) {
        const IdentID decl= IdentID_array_get(&declarations, declarations.pos - 1 - i);
        const NodeIndex ni= NodeIndex_array_get(&current_job.shared.active_scope_entries, decl);

        logger_fadd("\t- ID: %u -> NI: %u\n", decl, ni);
    }
}
