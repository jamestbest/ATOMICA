//
// Created by jamestbest on 12/5/26.
//

#include "GlobalScope.h"

#include <string.h>

#include "Gluon/Gluon.h"
#include "Gluon/File/File.h"
#include "Logger/Logger.h"
#include "Parser/Parser.h"

ARRAY_ADD(GlobalScopeEntry, GSEntry)
ARRAYG_ADD(GlobalScopeEntry, GSEntry)

static void print_add_global_scope_entry(const GlobalScopeEntry* entry);

static bool already_in_scope_no_lock(const char* ident, GlobalScope* scope) {
    for (int i = 0; i < scope->arr.pos; ++i) {
        const GlobalScopeEntry* entry= GSEntry_array_ptr(&scope->arr, i);

        if (strcmp(entry->ident, ident) == 0) {
            return true;
        }
    }
    return false;
}

bool add_to_global_scope(GlobalScopeEntry entry) {
    GlobalScope* scope= &current_job.file_info->scope;

    pthread_mutex_lock(&scope->mutex);

    if (already_in_scope_no_lock(entry.ident, scope)) {
        // todo: give line number info
        logger_errorf("Global scope variable redefinition, %s already exists.\n", entry.ident);
        pthread_mutex_unlock(&scope->mutex);
        return false;
    } else {
        GSEntry_array_add(&scope->arr, entry);
    }

    pthread_mutex_unlock(&scope->mutex);
    return true;
}

GlobalScopeEntry create_global_scope_entry(TLSID tls_id, const char* ident, NodeIndex node_index) {
    return (GlobalScopeEntry) {
        .tls_id= tls_id,
        .ident= ident,
        .ni= node_index,
        .flags= 0
    };
}

// todo: we do a lot of io whilst holding a lock, which isn't great
//  this is temp stuff for debugging, but maybe we use it later and so
//  this should change in someway, perhaps to copying all of the data
//  and then printing that instead.

void print_all_global_scope_entries() {
    FileInfo* fi= current_job.file_info;

    pthread_mutex_lock(&fi->scope.mutex);
    for (int i = 0; i < fi->scope.arr.pos; ++i) {
        print_add_global_scope_entry(GSEntry_array_ptr(&fi->scope.arr, i));
        logger_newline();
    }
    pthread_mutex_unlock(&fi->scope.mutex);

    logger_commit();
}

void print_add_global_scope_entry(const GlobalScopeEntry* entry) {
    logger_fadd("|GLEntry| %s linked to tls %zu @ %u",
        entry->ident,
        entry->tls_id,
        entry->ni
    );
    // todo: print flags when they have meaning
}
