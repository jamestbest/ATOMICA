//
// Created by jamestbest on 12/16/26.
//

#ifndef ATOMICA_SCOPE_H
#define ATOMICA_SCOPE_H

#include <stdbool.h>

#include "LocalScope.h"
#include "ScopeResult.h"
#include "Parser/Parser.h"

bool add_to_scope(LocalScope* local_scope, IdentID id, TLSID tls_id, NodeIndex ni);
ScopeResult get_from_scope(LocalScope* local_scope, IdentID id);

#endif //ATOMICA_SCOPE_H
