//
// Created by jamescoward on 23/10/2026.
//

#ifndef ATOMICA_PARSER_H
#define ATOMICA_PARSER_H

#include "Lexer/Token.h"
#include "Shared/Array.h"
#include "Node.h"

typedef uint32_t TLSID;

bool is_valid_type_start(MyTokenType type);
uint32_t get_tls_id();

int parse(MyTokenSource source, NodeIndexArray* output);

#endif //ATOMICA_PARSER_H
