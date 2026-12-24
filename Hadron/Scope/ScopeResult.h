//
// Created by jamestbest on 12/21/26.
//

#ifndef ATOMICA_SCOPERESULT_H
#define ATOMICA_SCOPERESULT_H

#include <stdbool.h>

#include "Hadron/Hadron.h"
#include "Parser/Node.h"
#include "Parser/Parser.h"

typedef struct {
    bool found;
    bool in_global;
    Ref inst_ref;
    TLSID tls_id;
} ScopeResult;

#endif //ATOMICA_SCOPERESULT_H
