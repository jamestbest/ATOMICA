//
// Created by jamestbest on 12/16/26.
//

#include "LocalScope.h"

#include <stdbool.h>

#include "Gluon/Gluon.h"
#include "Logger/Logger.h"
#include "Parser/Node.h"
#include "Parser/StringInterner.h"
#include "ScopeResult.h"

typedef struct {
    IdentID id;
    Ref inst_ref;
} OverwrittenEntry;
ARRAY_PROTO_ADD(OverwrittenEntry, OEntry)
ARRAY_PROTO_ADD(IdentID, IdentID)

static __thread OEntryArray overwritten;
static __thread IdentIDArray declarations;

void local_scope_init() {
    overwritten= OEntry_array_construct(16);
    declarations= IdentID_array_construct(32);
    current_job.shared.active_scope_entries= Ref_array_construct(32);
}

ScopeResult get_from_local_scope(IdentID id) {
    const Ref ref= Ref_array_get(&current_job.shared.active_scope_entries, id);
    return (ScopeResult) {
        .in_global= false,
        .found= ref != RB_NONE,
        .tls_id= current_job.shared.tls_id,
        .inst_ref= ref
    };
}

bool add_to_local_scope(LocalScope* scope, IdentID id, Ref inst_ref) {
    const Ref prev= Ref_array_get(&current_job.shared.active_scope_entries, id);
    if (prev != RB_NONE) {
        for (int i = 0; i < scope->declaration_count; ++i) {
            if (IdentID_array_get(&declarations, declarations.pos - 1 - i) == id) {
                // redeclaration
                return false;
            }
        }

        // shadowing
        const OverwrittenEntry entry= (OverwrittenEntry) { .id= id, .inst_ref= prev };
        OEntry_array_add(&overwritten, entry);
        scope->overwrite_count++;
    }

    IdentID_array_add(&declarations, id);
    scope->declaration_count++;

    Ref_array_set(&current_job.shared.active_scope_entries, inst_ref, id);

    return true;
}

LocalScope create_scope() {
    return (LocalScope) { .declaration_count= 0, .overwrite_count= 0 };
}

void remove_scope(LocalScope* scope) {
    assert(declarations.pos >= scope->declaration_count);
    for (int i = 0; i < scope->declaration_count; ++i) {
        const IdentID id= IdentID_array_pop(&declarations);
        Ref_array_set(&current_job.shared.active_scope_entries, RB_NONE, id);
    }
    assert(overwritten.pos >= scope->overwrite_count);
    for (int i = 0; i < scope->overwrite_count; ++i) {
        const OverwrittenEntry entry= OEntry_array_pop(&overwritten);
        Ref_array_set(&current_job.shared.active_scope_entries, entry.inst_ref, entry.id);
    }

    scope->declaration_count= 0;
    scope->overwrite_count= 0;
}

void logger_add_local_scope(const LocalScope* scope) {
    logger_fadd("LocalScope entries:\n");
    for (size_t i = 0; i < scope->declaration_count; ++i) {
        const IdentID decl= IdentID_array_get(&declarations, declarations.pos - 1 - i);
        const Ref ref= Ref_array_get(&current_job.shared.active_scope_entries, decl);

        logger_fadd("\t- ID: %u -> Ref: %u\n", decl, ref);
    }
}
