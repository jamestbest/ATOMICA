//
// Created by jamestbest on 12/16/26.
//

#ifndef ATOMICA_LOCALSCOPE_H
#define ATOMICA_LOCALSCOPE_H

#include <stddef.h>
#include <stdbool.h>

#include "Parser/Node.h"
#include "Parser/StringInterner.h"
#include "ScopeResult.h"

typedef struct {
    size_t overwrite_count;
    size_t declaration_count;
} LocalScope;

void local_scope_init();

void remove_scope(LocalScope* scope);
LocalScope create_scope();
bool add_to_local_scope(LocalScope* scope, IdentID id, NodeIndex node_index);
void logger_add_local_scope(const LocalScope* scope);

ScopeResult get_from_local_scope(IdentID id);

#endif //ATOMICA_LOCALSCOPE_H
