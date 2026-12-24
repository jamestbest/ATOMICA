//
// Created by jamestbest on 12/16/26.
//

#include "Scope.h"

#include <string.h>

#include "GlobalScope.h"
#include "Gluon/Gluon.h"
#include "Gluon/File/File.h"
#include "Logger/Logger.h"
#include "ScopeResult.h"

bool add_to_scope(LocalScope* local_scope, const IdentID id, const TLSID tls_id, const Ref inst_ref) {
    if (local_scope) {
        bool res= add_to_local_scope(local_scope, id, inst_ref);
        logger_add_local_scope(local_scope);
        logger_commit();
        return res;
    }

    // todo: the whole global scope is messed up, it probably needs some kind of string
    //  interning stuff, but currently there are only local string interns and so IdentIDs
    //  are not valid to compare across them. So for now we dup
    const bool res= add_to_global_scope((GlobalScopeEntry) {
        .ident= strdup(interner_get_string(id)),
        .flags= 0,
        .inst_ref= inst_ref,
        .tls_id= tls_id
    });
    print_all_global_scope_entries();
    return res;
}

ScopeResult get_from_scope(LocalScope* local_scope, const IdentID id) {
    if (local_scope) {
        const ScopeResult res= get_from_local_scope(id);
        if (res.found) return res;
    }

    const char* ident= interner_get_string(id);
    return get_from_global_scope(
        &current_job.file_info->scope,
        ident
    );
}
