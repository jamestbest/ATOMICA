//
// Created by jamestbest on 12/16/26.
//

#include "Scope.h"

#include <string.h>

#include "GlobalScope.h"
#include "Gluon/File/File.h"
#include "Logger/Logger.h"

bool add_to_scope(LocalScope* local_scope, const IdentID id, const TLSID tls_id, const NodeIndex ni) {
    if (local_scope) {
        bool res= add_to_local_scope(local_scope, id, ni);
        logger_add_local_scope(local_scope);
        logger_commit();
        return res;
    }

    // todo: the whole global scope is messed up, it probably needs some kind of string
    //  interning stuff, but currently there are only local string interns and so IdentIDs
    //  are not valid to compare across them. So for now we dup
    bool res= add_to_global_scope((GlobalScopeEntry) {
        .ident= strdup(interner_get_string(id)),
        .flags= 0,
        .ni= ni,
        .tls_id= tls_id
    });
    print_all_global_scope_entries();
    return res;
}