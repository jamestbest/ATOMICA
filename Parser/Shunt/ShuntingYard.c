//
// Created by jamescoward on 25/10/2026.
//

#include "ShuntingYard.h"

#include <stdio.h>
#include <string.h>

#include "Logger/Logger.h"
#include "Parser/Parser.h"
#include "Parser/SharedParsing.h"
#include "Parser/Parserr/Parserr.h"
#include "Shared/String.h"
#include "Gluon/Gluon.h"

typedef enum {
    // operand like
    EXPECTING_START,

    // just got operator, expecting operand OR LPAREN
    // + 14, + (14), ret, continue, break, {},
    EXPECTING_OPERAND_LIKE,

    // 14 +,  // todo tentative 14], x[
    EXPECTING_OPERATOR_LIKE,
} EXPECTING;

static bool check_and_update_expectations(const MyTokenType type, EXPECTING* expecting) {
    // if expecting operand like do we have operand like next
    //  etc

    bool is_valid;
    switch (*expecting) {
        case EXPECTING_START:
        case EXPECTING_OPERAND_LIKE: {
            is_valid= is_valid_expr_start(type);
            break;
        }
        case EXPECTING_OPERATOR_LIKE: {
            is_valid=   is_binary_operator(type) ||
                        is_ternary_operator(type) ||
                        is_postfix_operator(type) ||
                        type == TT_RPAREN;
            break;
        }
        default: assert(false);
    }

    if (!is_valid)
        return false;

    switch (*expecting) {
        case EXPECTING_START:
        case EXPECTING_OPERAND_LIKE: {
            if (is_prefix_operator(type) || type == TT_LPAREN) break;
            *expecting= EXPECTING_OPERATOR_LIKE; break;
        }
        case EXPECTING_OPERATOR_LIKE: {
            if (is_postfix_operator(type) || type == TT_RPAREN) break;
            *expecting= EXPECTING_OPERAND_LIKE; break;
        }
        default: assert(false);
    }

    return true;
}

typedef NodeRes (*ParseFunc)(void);
static ParseFunc parse_functions[]= {
    [TT_IDENTIFIER]= parse_identifier_expression,
    [TT_KEYWORD_YIELD]= parse_yield,
    [TT_KEYWORD_DEFER]= parse_defer,
    [TT_KEYWORD_RET]= parse_ret,
    [TT_KEYWORD_BREAK]= parse_break,
    [TT_KEYWORD_CONTINUE]= parse_continue,
    [TT_KEYWORD_FOR]= parse_for,
    [TT_KEYWORD_WHILE]= parse_while,
    [TT_KEYWORD_DO]= parse_do,
    [TT_KEYWORD_IF]= parse_if,
    [TT_LBRACE]= parse_compound_statement,
};

bool is_valid_expr_start(const MyTokenType type) {
    if (is_prefix_operator(type)) return true;

    switch (type) {
        case TT_LBRACE:
        case TT_LPAREN:
        case TT_LBRACKET:
        case TT_IDENTIFIER:
        case TT_KEYWORD_BREAK:
        case TT_KEYWORD_CONTINUE:
        case TT_KEYWORD_DATA:
        case TT_KEYWORD_DO:
        case TT_KEYWORD_FOR:
        case TT_KEYWORD_IF:
        case TT_OPERATOR_PREFIX_MARK:
        case TT_KEYWORD_RET:
        case TT_OPERATOR_PREFIX_UNMARK:
        case TT_KEYWORD_WHILE:
        case TT_KEYWORD_YIELD:
        case TT_KEYWORD_DEFER:
        case TT_TYPE_I1:
        case TT_TYPE_I2:
        case TT_TYPE_I4:
        case TT_TYPE_I8:
        case TT_TYPE_N1:
        case TT_TYPE_N2:
        case TT_TYPE_N4:
        case TT_TYPE_N8:
        case TT_TYPE_Q2:
        case TT_TYPE_Q4:
        case TT_TYPE_Q8:
        case TT_TYPE_Q16:
        case TT_DOLLAR:
        case TT_TYPE_STRING:
        case TT_TYPE_BOOL:
        case TT_BOOLEAN_TRUE:
        case TT_BOOLEAN_FALSE:
        case TT_NULL:
        case TT_LIT_INT:
        case TT_LIT_FLOAT:
        case TT_LIT_STRING:
            return true;
        default:
            return false;
    }
}

// right side of ?!
bool is_valid_qe_expr_start(const MyTokenType type) {
    return is_valid_expr_start(type) || type == TT_OPERATOR_BINARY_BITWISE_OR;
}

#define PRECEDENCE_OFFSET (TT_INTERNAL_OPERATOR_START - 1)
static uint8_t PRECEDENCE[TT_INTERNAL_OPERATOR_END - TT_INTERNAL_OPERATOR_START + 1]= {
    [TT_OPERATOR_POSTFIX_PLUS_PLUS - PRECEDENCE_OFFSET]= 1,
    [TT_OPERATOR_POSTFIX_MINUS_MINUS - PRECEDENCE_OFFSET]= 1,
    [TT_OPERATOR_AMBIGUOUS_DOT - PRECEDENCE_OFFSET]= 1,

    [TT_OPERATOR_PREFIX_PLUS_PLUS - PRECEDENCE_OFFSET]= 2,
    [TT_OPERATOR_PREFIX_MINUS_MINUS - PRECEDENCE_OFFSET]= 2,
    [TT_OPERATOR_PREFIX_PLUS - PRECEDENCE_OFFSET]= 2,
    [TT_OPERATOR_PREFIX_SUBTRACT - PRECEDENCE_OFFSET]= 2,
    [TT_OPERATOR_BITWISE_NOT - PRECEDENCE_OFFSET]= 2,
    [TT_OPERATOR_PREFIX_EXCLAMATION - PRECEDENCE_OFFSET]= 2,
    [TT_OPERATOR_CAST - PRECEDENCE_OFFSET]= 2,
    [TT_OPERATOR_PREFIX_ADDRESS - PRECEDENCE_OFFSET]= 2,

    [TT_OPERATOR_POSTFIX_QUESTION - PRECEDENCE_OFFSET]= 3,
    [TT_OPERATOR_POSTFIX_CARROT - PRECEDENCE_OFFSET]= 3,

    [TT_OPERATOR_PREFIX_UNMARK - PRECEDENCE_OFFSET]= 4,
    [TT_OPERATOR_PREFIX_MARK - PRECEDENCE_OFFSET]= 4,

    [TT_OPERATOR_MULT - PRECEDENCE_OFFSET]= 4,
    [TT_OPERATOR_DIV - PRECEDENCE_OFFSET]= 4,
    [TT_OPERATOR_MOD - PRECEDENCE_OFFSET]= 4,

    [TT_OPERATOR_BINARY_PLUS - PRECEDENCE_OFFSET]= 5,
    [TT_OPERATOR_BINARY_SUBTRACT - PRECEDENCE_OFFSET]= 5,

    [TT_OPERATOR_SHIFT_LEFT - PRECEDENCE_OFFSET]= 6,
    [TT_OPERATOR_BINARY_SHIFT_RIGHT - PRECEDENCE_OFFSET]= 6,

    [TT_OPERATOR_LESS - PRECEDENCE_OFFSET]= 7,
    [TT_OPERATOR_BINARY_MORE - PRECEDENCE_OFFSET]= 7,
    [TT_OPERATOR_LESS_EQ - PRECEDENCE_OFFSET]= 7,
    [TT_OPERATOR_MORE_EQ - PRECEDENCE_OFFSET]= 7,

    [TT_OPERATOR_EQ - PRECEDENCE_OFFSET]= 8,
    [TT_OPERATOR_NEQ - PRECEDENCE_OFFSET]= 8,

    [TT_OPERATOR_BITWISE_AND - PRECEDENCE_OFFSET]= 11,
    [TT_OPERATOR_BITWISE_XOR - PRECEDENCE_OFFSET]= 12,
    [TT_OPERATOR_BINARY_BITWISE_OR - PRECEDENCE_OFFSET]= 13,
    [TT_OPERATOR_LOGICAL_AND - PRECEDENCE_OFFSET]= 14,
    [TT_OPERATOR_LOGICAL_OR - PRECEDENCE_OFFSET]= 15,

    [TT_OPERATOR_TERNARY_CAPTURE - PRECEDENCE_OFFSET]= 16,

    [TT_OPERATOR_ASSIGN - PRECEDENCE_OFFSET]= 17,
    [TT_OPERATOR_ASSIGN_MULT - PRECEDENCE_OFFSET]= 17,
    [TT_OPERATOR_ASSIGN_DIV - PRECEDENCE_OFFSET]= 17,
    [TT_OPERATOR_ASSIGN_MOD - PRECEDENCE_OFFSET]= 17,
    [TT_OPERATOR_ASSIGN_PLUS - PRECEDENCE_OFFSET]= 17,
    [TT_OPERATOR_ASSIGN_SUBTRACT - PRECEDENCE_OFFSET]= 17,
};

uint8_t get_prec(MyTokenType type) {
    return PRECEDENCE[type - PRECEDENCE_OFFSET];
}

bool is_prefix_operator(MyTokenType type) {
    return type > TT_INTERNAL_OPERATOR_PREFIX_START &&
           type < TT_INTERNAL_OPERATOR_PREFIX_END;
}

bool is_postfix_operator(MyTokenType type) {
    return type > TT_INTERNAL_OPERATOR_POSTFIX_START &&
           type < TT_INTERNAL_OPERATOR_POSTFIX_END;
}

bool is_unary_operator(MyTokenType type) {
    return type > TT_INTERNAL_OPERATOR_UNARY_START &&
           type < TT_INTERNAL_OPERATOR_UNARY_END;
}

bool is_assign_operator(const MyTokenType type) {
    return type > TT_INTERNAL_OPERATOR_ASSIGN_START &&
           type < TT_INTERNAL_OPERATOR_ASSIGN_END;
}

bool is_right_assoc(const MyTokenType type) {
    return is_prefix_operator(type) ||
           is_assign_operator(type);
}

bool is_binary_operator(const MyTokenType type) {
    return type > TT_INTERNAL_OPERATOR_BINARY_START &&
           type < TT_INTERNAL_OPERATOR_BINARY_END;
}

bool is_ternary_operator(const MyTokenType type) {
    return type == TT_OPERATOR_TERNARY_CAPTURE;
}

bool is_operator(const MyTokenType type) {
    return type > TT_INTERNAL_OPERATOR_START &&
           type < TT_INTERNAL_OPERATOR_END;
}

static NodeRes build_unary_operator(const Token operator, NodeIndexArray* output_s) {
    if (output_s->pos < 1) {
        logger_fadd("Tried to form a unary operator, but there are no operands on the stack.\nOperator: ");
        logger_add_token(operator, -1, -1, current_job.shared.source);
        logger_newline();
        logger_commit();
        return NODE_FAIL(EC_FAIL);
    }

    const NodeIndex ni= node_create(NT_EXPR_OPERATOR_UNARY, operator);
    SET_LHS(NodeIndex_array_pop(output_s), ni);

    return NODE_SUCC(ni);
}

static NodeRes build_ternary_operator(const Token operator, NodeIndexArray* output_s) {
    if (output_s->pos < 3) {
        logger_fadd("Tried to form a ternary operator, but there are less than three operands on the stack.\nOperator:");
        logger_add_token(operator, -1, -1, current_job.shared.source);
        logger_newline();
        logger_commit();
        return NODE_FAIL(EC_FAIL);
    }

    const NodeIndex ni= node_create(NT_EXPR_OPERATOR_TERNARY, operator);

    const NodeIndex right= NodeIndex_array_pop(output_s);
    const NodeIndex middle= NodeIndex_array_pop(output_s);
    const NodeIndex left= NodeIndex_array_pop(output_s);

    const NodeIndex temp[3]= {
        left,
        middle,
        right
    };
    const NodeIndex start= NodeIndex_array_add_bulk(&current_job.shared.node_extra_array, (void*)temp, 3);
    const NodeIndex end= start + 2;

    SET_LHS(start, ni);
    SET_RHS(end, ni);

    return NODE_SUCC(ni);
}

static NodeRes build_binary_operator(const Token operator, NodeIndexArray* output_s) {
    if (output_s->pos < 2) {
        logger_fadd("Tried to form a binary operator, but there are only one or fewer operands on the stack.\nOperator: ");
        logger_add_token(operator, -1, -1, current_job.shared.source);
        logger_newline();
        logger_commit();
        return NODE_FAIL(EC_FAIL);
    }

    const NodeIndex ni= node_create(NT_EXPR_OPERATOR_BINARY, operator);
    SET_RHS(NodeIndex_array_pop(output_s), ni);
    const NodeIndex lhs= NodeIndex_array_pop(output_s);
    SET_LHS(lhs, ni);

    return NODE_SUCC(ni);
}

static NodeRes build_operator(const Token operator, NodeIndexArray* output_s) {
    if (is_binary_operator(operator.type)) return build_binary_operator(operator, output_s);
    if (is_unary_operator(operator.type)) return build_unary_operator(operator, output_s);
    if (is_ternary_operator(operator.type)) return build_ternary_operator(operator, output_s);

    assert(false);
}

static void disambiguate_operator_type(Token* token, TokenArray* operator_s, EXPECTING expecting) {
    // -
    // a-b
    // -x
    // x++
    // a?b
    switch (token->type) {
        case TT_OPERATOR_AMBIGUOUS_PLUS: {
            token->type= (expecting == EXPECTING_OPERATOR_LIKE) ? TT_OPERATOR_BINARY_PLUS : TT_OPERATOR_PREFIX_PLUS;
            break;
        }
        case TT_OPERATOR_AMBIGUOUS_SUBTRACT: {
            token->type= (expecting == EXPECTING_OPERATOR_LIKE) ? TT_OPERATOR_BINARY_SUBTRACT : TT_OPERATOR_PREFIX_SUBTRACT;
            break;
        }
        case TT_OPERATOR_AMBIGUOUS_MORE: {
            token->type= (expecting == EXPECTING_OPERATOR_LIKE) ? TT_OPERATOR_BINARY_MORE : TT_OPERATOR_PREFIX_ADDRESS;
            break;
        }
        case TT_OPERATOR_AMBIGUOUS_DOT: {
            const Token n= peek();
            if (n.type == TT_IDENTIFIER ||
                n.type == TT_LIT_INT
            ) {
                token->type= TT_OPERATOR_BINARY_DOT;
            } else {
                token->type= TT_OPERATOR_POSTFIX_DOT;
            }
            break;
        }
        case TT_OPERATOR_AMBIGUOUS_QUESTION: {
            const Token n= peek();
            if (is_valid_qe_expr_start(n.type)) {
                token->type= TT_OPERATOR_BINARY_QUESTION;
            } else {
                token->type= TT_OPERATOR_POSTFIX_QUESTION;
            }
            break;
        }
        case TT_OPERATOR_AMBIGUOUS_EXCLAMATION: {
            if (expecting == EXPECTING_OPERAND_LIKE) {
                token->type= TT_OPERATOR_PREFIX_EXCLAMATION;
                break;
            }

            const Token n= peek();
            if (is_valid_qe_expr_start(n.type)) {
                token->type= TT_OPERATOR_BINARY_EXCLAMATION;
            } else {
                token->type= TT_OPERATOR_POSTFIX_EXCLAMATION;
            }
            break;
        }

        case TT_OPERATOR_AMBIGUOUS_SHIFT_RIGHT: {
            if (expecting == EXPECTING_OPERATOR_LIKE) {
                token->type= TT_OPERATOR_BINARY_SHIFT_RIGHT;
                break;
            }

            const Token first_token= (Token) {.type= TT_OPERATOR_PREFIX_ADDRESS, .buffer_index= token->buffer_index};
            Token_array_add(operator_s, first_token);

            token->type= TT_OPERATOR_PREFIX_ADDRESS;
            token->buffer_index++;
            break;
        }

        case TT_OPERATOR_AMBIGUOUS_PLUS_PLUS: {
            token->type= (expecting == EXPECTING_OPERATOR_LIKE) ? TT_OPERATOR_POSTFIX_PLUS_PLUS : TT_OPERATOR_PREFIX_PLUS_PLUS;
            break;
        }
        case TT_OPERATOR_AMBIGUOUS_MINUS_MINUS: {
            token->type= (expecting == EXPECTING_OPERATOR_LIKE) ? TT_OPERATOR_POSTFIX_MINUS_MINUS : TT_OPERATOR_PREFIX_MINUS_MINUS;
            break;
        }
        default: break;
    }
}

static int check_operator(NodeIndexArray* output_s, TokenArray* operator_s, const Token o1) {
    while (!Token_array_empty(operator_s)) {
        Token o2 = Token_array_get(operator_s, operator_s->pos - 1);
        if (o2.type == TT_LPAREN) break;

        const uint8_t o1_pres= get_prec(o1.type);
        const uint8_t o2_pres= get_prec(o2.type);

        if (o2_pres > o1_pres) break;
        if (o2_pres == o1_pres && is_right_assoc(o1.type)) break;

        Token o2_mirror= Token_array_pop(operator_s);
        assert(memcmp(&o2, &o2_mirror, sizeof(Token)) == 0);

        const NodeRes op_res= build_operator(o2, output_s);
        if (op_res.errcode != EC_SUCCESS) return op_res.errcode;

        NodeIndex_array_add(output_s, op_res.index);
    }

    return EC_SUCCESS;
}

// |:a,b,c|
// |:x|
static NodeRes parse_operator_ternary_capture() {
    Token op;
    if (!expect(TT_OPERATOR_TERNARY_CAPTURE, &op)) {
        assert(false && "Attempted to parse ternary capture, but did not start with ternary operator");
    }

    if (check(TT_OPERATOR_BINARY_BITWISE_OR)) {
        return parse_error("Captures must not be empty.\n");
    }

    const NodeRes first_ident_res= parse_identifier("Captures must contain identifiers");
    PROP_FAIL(first_ident_res)
    const NodeIndex first_ident= first_ident_res.index;

    NodeIndex ni;
    if (peek().type == TT_COMMA) {
        ni= node_create(NT_IDENTIFIER_LIST, GET_TOKEN(first_ident));

        SET_LHS(current_job.shared.node_extra_array.pos, ni);
        do {
            Token ident;
            if (!expect(TT_IDENTIFIER, &ident)) {
                return unexpected(TT_IDENTIFIER, current(),
                    "Capture comma list must be identifiers seperated by commas, e.g. x,y,z\n");
            }
            NodeIndex_array_add(&current_job.shared.node_extra_array, TOKEN_AS_NODE_INDEX(ident));
        } while (EXPECT(TT_COMMA));
        SET_RHS(current_job.shared.node_extra_array.pos - 1, ni);
    } else {
        ni= first_ident;
    }

    if (!EXPECT(TT_OPERATOR_BINARY_BITWISE_OR)) {
        return unexpected(TT_OPERATOR_BINARY_BITWISE_OR, current(),
            "Capture's must be enclosed in |:x|\n");
    }

    return NODE_SUCC(ni);
}

NodeRes shunt(bool allow_trailing_parens) {
    Token c;

    NodeIndexArray output_s= NodeIndex_array_construct(5);
    TokenArray operator_s= Token_array_construct(5);
    EXPECTING expecting= EXPECTING_START;
    while (c= current(), c.type != TT_DELIMITER && c.type != TT_EOTS) {
        // literal numbers
        // function calls -- identifier()
        // variable names -- identifiers
        // braces -- {}
        // control flow keywords -- ret, continue, break
        // if statements
        // whiles, do whiles, for loops
        // binary operators
        // unary operators

        disambiguate_operator_type(&c, &operator_s, expecting);

        // todo
        // types -- value is their size
        // maybe defer
        // maybe import
        if (!check_and_update_expectations(c.type, &expecting)) {
            break;
        }

        // todo: if types are valid in expressions i.e. they give their size
        //  then how can ? be used on a type and in an expression
        //  it is ambiguous
        // y: Type      y: i4?
        // x:= y?       x:= y?
        if (is_valid_type_start(c.type) && c.type != TT_IDENTIFIER) {
            const NodeRes res= parse_type();
            PROP_FAIL(res)

            NodeIndex_array_add(&output_s, res.index);
            continue;
        }

        // x |:a,b,c| z
        // x y z
        // |:|

        if (c.type == TT_OPERATOR_TERNARY_CAPTURE) {
            const NodeRes res= parse_operator_ternary_capture();
            PROP_FAIL(res)

            if (check_operator(&output_s, &operator_s, c) != EC_SUCCESS) return NODE_FAIL(EC_FAIL);

            NodeIndex_array_add(&output_s, res.index);
            Token_array_add(&operator_s, c);

            continue;
        }

        if (is_operator(c.type)) {
            consume();
            const Token o1= c;

            if (check_operator(&output_s, &operator_s, o1) != EC_SUCCESS) return NODE_FAIL(EC_FAIL);

            Token_array_add(&operator_s, o1);
            continue;
        }

        bool end= false;
        switch (c.type) {
            case TT_LIT_FLOAT:
            case TT_LIT_INT:
            case TT_LIT_STRING: {
                const Token tok= consume();
                // todo: maybe split the ints and floats?
                const NodeIndex ni= node_create(NT_EXPR_LITERAL, tok);
                NodeIndex_array_add(&output_s, ni);

                break;
            }
            case TT_DOLLAR: {
                const NodeRes res= parse_dollar();
                PROP_FAIL(res)

                NodeIndex_array_add(&output_s, res.index);
                break;
            }

            case TT_LBRACKET: {
                const NodeRes array_res= parse_array_literal();
                PROP_FAIL(array_res);

                NodeIndex_array_add(&output_s, array_res.index);
                break;
            }

            case TT_IDENTIFIER: {
                // variable
                // function call
                // an array index x[]
                const NodeRes ident_res= parse_identifier_expression();
                PROP_FAIL(ident_res);

                NodeIndex_array_add(&output_s, ident_res.index);
                break;
            }
            case TT_KEYWORD_RET:
            case TT_KEYWORD_BREAK:
            case TT_KEYWORD_CONTINUE:
            case TT_KEYWORD_FOR:
            case TT_KEYWORD_WHILE:
            case TT_KEYWORD_DO:
            case TT_KEYWORD_IF:
            case TT_KEYWORD_DEFER:
            case TT_LBRACE: {
                const ParseFunc func= parse_functions[c.type];
                assert(func);

                const NodeRes res= func();
                PROP_FAIL(res)

                NodeIndex_array_add(&output_s, res.index);
                break;
            }

            case TT_LPAREN: {
                Token_array_add(&operator_s, consume());
                break;
            }
            case TT_RPAREN: {
                const Token r_paren_tok= current();

                if (Token_array_empty(&operator_s)) {
                    if (!allow_trailing_parens) {
                        logger_fadd("Found mismatching parenthesis in expression.\nExtra right paren: ");
                        logger_add_token(r_paren_tok, -1, -1, current_job.shared.source);
                        logger_newline();
                        logger_commit();
                        return NODE_FAIL(EC_FAIL);
                    }
                    end= true;
                    break;
                }

                Token t;
                while (!Token_array_empty(&operator_s)) {
                    t= Token_array_get(&operator_s, operator_s.pos - 1);
                    if (t.type == TT_LPAREN) break;

                    const NodeRes op_res= build_operator(Token_array_pop(&operator_s), &output_s);
                    PROP_FAIL(op_res)

                    NodeIndex_array_add(&output_s, op_res.index);
                }

                if (t.type != TT_LPAREN) {
                    if (!allow_trailing_parens) {
                        logger_fadd("Found mismatching parenthesis in expression.\nExtra right paren: ");
                        logger_add_token(r_paren_tok, -1, -1, current_job.shared.source);
                        logger_newline();
                        logger_commit();
                        return NODE_FAIL(EC_FAIL);
                    }
                    end= true;
                    break;
                }

                consume();
                Token_array_pop(&operator_s);
                break;
            }

            default: {
                end= true;
                break;
            }
        }

        if (end) break;
    }

    while (!Token_array_empty(&operator_s)) {
        const Token op= Token_array_pop(&operator_s);
        if (op.type == TT_LPAREN) {
            logger_fadd("Mismatched parenthesis, got an lparen without rparen to match.\nLParen: ");
            logger_add_token(op, -1, -1, current_job.shared.source);
            logger_newline();
            logger_commit();
            return NODE_FAIL(EC_FAIL);
        }

        const NodeRes op_res= build_operator(op, &output_s);
        PROP_FAIL(op_res)

        NodeIndex_array_add(&output_s, op_res.index);
    }

    fflush(stdout);

    return NODE_SUCC(NodeIndex_array_pop(&output_s));
}