//
// Created by jamestbest on 11/28/26.
//

#include "Hadron.h"
#include "HadronInternal.h"
#include "Gluon/Gluon.h"
#include "Logger/Logger.h"

#include "Parser/SharedParsing.h"
#include "Parser/Shunt/ShuntingYard.h"
#include "Scope/LocalScope.h"
#include "Scope/Scope.h"

__thread HInstArray insts;

ARRAY_PROTO_ADD(Ref, Ref)
static __thread RefArray ir_extra_array;
#define EXTRA_ADD(ref) Ref_array_add(&ir_extra_array, ref);

#define COUNT_ZERO 0

#undef PROP_FAIL
#define PROP_FAIL(e, res) if (e.errcode != EC_SUCCESS) return e;\
    Ref res= e.inst;

IRRes generate_ir(NodeIndex ni) {
    insts= HInst_array_construct(current_job.shared.node_array.lhs.pos << 1);
    ir_extra_array= Ref_array_construct(current_job.shared.node_array.lhs.pos);

    LocalScope scope= create_scope();
    generate_statement(ni, &scope);
    remove_scope(&scope);

    return (IRRes) {
        .errcode= EC_SUCCESS,
        .instructions= insts
    };
}

InstRes generate_brace(NodeIndex ni) {
    CHECK_NI(ni);

    LocalScope scope= create_scope();

    const size_t start= GET_LHS(ni);
    const size_t end= GET_RHS(ni);

    InstRes res= GEN_FAIL;
    if (start == NODE_INDEX_NONE || end == NODE_INDEX_NONE) {
        assert(false);
    }

    for (size_t i = start; i <= end; ++i) {
        const NodeIndex c_ni= NodeIndex_array_get(&current_job.shared.node_extra_array, i);

        const InstRes c_inst= generate_statement(c_ni, &scope);
        if (i == end) res= c_inst;
    }

    logger_add_local_scope(&scope);
    logger_commit();

    remove_scope(&scope);

    GEN_SUCC(res.inst);
}

static InstRes generate_declaration(NodeIndex ni, LocalScope* scope) {
    const Token ident_token= GET_TOKEN(ni);
    const NodeIndex ident_ni= TOKEN_AS_NODE_INDEX(ident_token);
    const IdentID ident_id= GET_LHS(ident_ni);

    add_to_scope(scope, ident_id, current_job.shared.tls_id, ni);

    return GEN_SUCC((Ref)0);
}

static InstRes generate_statement(NodeIndex ni, LocalScope* scope) {
    CHECK_NI(ni);

    switch (GET_TYPE(ni)) {
        case NT_ROOT:
            break;
        case NT_COMPOUND_STATEMENT:
            break;
        case NT_VAR_DECL:
        case NT_CONST_DECL:
            return generate_declaration(ni, scope);
        case NT_IMPORT_STATEMENT:
            break;
        case NT_IF_EXPR:
            break;
        case NT_ELSE_EXPR:
            break;
        case NT_DO_WHILE_EXPR:
            break;
        case NT_WHILE_EXPR:
            break;
        case NT_FOR_EACH_EXPR:
            break;
        case NT_FOR_EXPR:
            break;
        case NT_LAMBDA:
            break;
        case NT_LAMBDA_HEADER:
            break;
        case NT_PARAM:
            break;
        case NT_TYPED_IDENTIFIER:
            break;
        case NT_TYPE_ERRORABLE:
            break;
        case NT_TYPE_ARRAY_STATIC:
            break;
        case NT_TYPE_ARRAY_DYNAMIC:
            break;
        case NT_TYPE_ARRAY_LINK:
            break;
        case NT_TYPE_ARRAY_POOL:
            break;
        case NT_TYPE_ARRAY_SLICE:
            break;
        case NT_TYPE_NULLABLE:
            break;
        case NT_TYPE_POINTER:
            break;
        case NT_TYPE_MARKED:
            break;
        case NT_TYPE_BASE:
            break;
        case NT_TYPE_LINK:
            break;
        case NT_TYPE_CONST:
            break;
        case NT_TYPE_DATA:
            break;
        case NT_DATA_FIELDS:
            break;
        case NT_DATA_PARAMETERISED_FIELDS:
            break;
        case NT_DATA_FIELD:
            break;
        case NT_DATA_VARIANT:
            break;
        case NT_IDENTIFIER_LITERAL:
            break;
        case NT_IDENTIFIER:
            break;
        case NT_IDENTIFIER_LIST:
            break;
        case NT_EXPR_CODE_LITERAL:
            break;
        case NT_EXPR_LITERAL:
            break;
        case NT_EXPR_LITERAL_ARRAY:
            break;
        case NT_EXPR_OPERATOR_BINARY:
            break;
        case NT_EXPR_OPERATOR_UNARY:
            break;
        case NT_EXPR_OPERATOR_TERNARY:
            break;
        case NT_EXPR_VARIABLE:
            break;
        case NT_EXPR_FUNC_CALL:
            break;
        case NT_EXPR_ARRAY_INDEX:
            break;
        case NT_EXPR_RETURN:
            break;
        case NT_EXPR_RETURN_ERROR:
            break;
        case NT_EXPR_YIELD:
            break;
        case NT_EXPR_YIELD_ERROR:
            break;
        case NT_EXPR_BREAK:
            break;
        case NT_EXPR_BREAK_ERROR:
            break;
        case NT_EXPR_CONTINUE:
            break;
        case NT_EXPR_DEFER:
            break;
        case NT_EXPR_DEFER_ERROR:
            break;
    }
}

static InstRes generate_lvalue(NodeIndex ni) {
    CHECK_NI(ni)

    switch (GET_TYPE(ni)) {
        case NT_ROOT:
            break;
        case NT_COMPOUND_STATEMENT: return generate_brace(ni);
        case NT_VAR_DECL:
            break;
        case NT_CONST_DECL:
            break;
        case NT_IMPORT_STATEMENT:
            break;
        case NT_IF_EXPR:
            break;
        case NT_ELSE_EXPR:
            break;
        case NT_DO_WHILE_EXPR:
            break;
        case NT_WHILE_EXPR:
            break;
        case NT_FOR_EACH_EXPR:
            break;
        case NT_FOR_EXPR:
            break;
        case NT_LAMBDA:
            break;
        case NT_LAMBDA_HEADER:
            break;
        case NT_PARAM:
            break;
        case NT_TYPED_IDENTIFIER:
            break;
        case NT_TYPE_ERRORABLE:
            break;
        case NT_TYPE_ARRAY_STATIC:
            break;
        case NT_TYPE_ARRAY_DYNAMIC:
            break;
        case NT_TYPE_ARRAY_LINK:
            break;
        case NT_TYPE_ARRAY_POOL:
            break;
        case NT_TYPE_ARRAY_SLICE:
            break;
        case NT_TYPE_NULLABLE:
            break;
        case NT_TYPE_POINTER:
            break;
        case NT_TYPE_MARKED:
            break;
        case NT_TYPE_BASE:
            break;
        case NT_TYPE_LINK:
            break;
        case NT_TYPE_CONST:
            break;
        case NT_TYPE_DATA:
            break;
        case NT_DATA_FIELDS:
            break;
        case NT_DATA_PARAMETERISED_FIELDS:
            break;
        case NT_DATA_FIELD:
            break;
        case NT_DATA_VARIANT:
            break;
        case NT_IDENTIFIER_LITERAL:
            break;
        case NT_IDENTIFIER:
            break;
        case NT_IDENTIFIER_LIST:
            break;
        case NT_EXPR_CODE_LITERAL:
            break;
        case NT_EXPR_LITERAL:
            break;
        case NT_EXPR_LITERAL_ARRAY:
            break;
        case NT_EXPR_OPERATOR_BINARY: return generate_binary(ni);
        case NT_EXPR_OPERATOR_UNARY:
            break;
        case NT_EXPR_OPERATOR_TERNARY:
            break;
        case NT_EXPR_VARIABLE:
            break;
        case NT_EXPR_FUNC_CALL:
            break;
        case NT_EXPR_ARRAY_INDEX:
            break;
        case NT_EXPR_RETURN:
            break;
        case NT_EXPR_RETURN_ERROR:
            break;
        case NT_EXPR_YIELD:
            break;
        case NT_EXPR_YIELD_ERROR:
            break;
        case NT_EXPR_BREAK:
            break;
        case NT_EXPR_BREAK_ERROR:
            break;
        case NT_EXPR_CONTINUE:
            break;
        case NT_EXPR_DEFER:
            break;
        case NT_EXPR_DEFER_ERROR:
            break;
        default: assert(false);
    }
}

static InstRes generate_rvalue(NodeIndex ni) {
    PROP_FAIL(generate_lvalue(ni), ref);

    // every instruction that generates an lvalue by default should be translated

    HInst* r_inst= HInst_array_ptr(&insts, ref);
    if (r_inst->tag == HT_FIELD) {
        r_inst->tag= HT_FIELD_LOAD;
        return GEN_SUCC(ref);
    }
    // todo: do for pointers i.e. dot postfix

    return GEN_SUCC(ADD_INSTR(create_inst(HT_LOAD, (HData) {.un_ref = ref})));
}

static HTag get_binary_inst_tag(Token t) {
    // todo: do
    switch (t.type) {}
}

static InstRes generate_binary_simple(NodeIndex ni) {
    CHECK_NI(ni);

    const NodeIndex l= GET_LHS(ni);
    const NodeIndex r= GET_RHS(ni);

    CHECK_NI(l)
    CHECK_NI(r)

    PROP_FAIL(generate_lvalue(l), l_inst);
    PROP_FAIL(generate_lvalue(r), r_inst);

    const HTag tag= get_binary_inst_tag(GET_TOKEN(ni));

    return GEN_SUCC(HInst_array_add(&insts,
        create_bin_inst(tag, l_inst, r_inst)
    ));
}

static HTag get_inst_tag_from_assign(const MyTokenType type) {
    assert(is_assign_operator(type));
    assert(type != TT_OPERATOR_ASSIGN);

    switch (type) {
        case TT_OPERATOR_ASSIGN_MULT: return HT_MUL;
        case TT_OPERATOR_ASSIGN_DIV: return HT_DIV;
        case TT_OPERATOR_ASSIGN_MOD: return HT_MOD;
        case TT_OPERATOR_ASSIGN_PLUS: return HT_ADD;
        case TT_OPERATOR_ASSIGN_SUBTRACT: return HT_SUB;
        default: assert(false);
    }
}

static InstRes generate_binary_assign(NodeIndex ni) {
    CHECK_NI(ni)

    const Token t= GET_TOKEN(ni);
    Ref assign_value;

    // x += y
    // x.a += y.b * c
    CHECK_NI(ni);

    const NodeIndex l= GET_LHS(ni);
    const NodeIndex r= GET_RHS(ni);

    CHECK_NI(l)
    CHECK_NI(r)

    PROP_FAIL(generate_lvalue(l), l_inst);
    PROP_FAIL(generate_rvalue(r), r_inst);

    if (t.type == TT_OPERATOR_ASSIGN) {
        assign_value= r_inst;
        goto gen_bin_assign_no_op;
    }

    const HTag op_tag= get_inst_tag_from_assign(t.type);

    const Ref load_inst= ADD_INSTR(create_load_inst(l_inst));
    const Ref op_inst= ADD_INSTR(create_bin_inst(op_tag, load_inst, r_inst));
    assign_value= op_inst;

gen_bin_assign_no_op:;
    const Ref store_inst= ADD_INSTR(create_store_inst(l_inst, assign_value));

    return GEN_SUCC(store_inst);
}

static InstRes generate_binary_exclamation(NodeIndex ni) {
    CHECK_NI(ni);

    // a!b
    // if a is error return error
    // else b

    // check if a is error
    // branch cond
    // true:
    //   get error
    //   return error
    // false:
    //   generate b
    //   yield b

    const NodeIndex l= GET_LHS(ni);
    const NodeIndex r= GET_RHS(ni);

    CHECK_NI(l)
    CHECK_NI(r)

    const size_t block_start_count= insts.pos;
    const Ref block_ref= ADD_INSTR(create_inst_block(COUNT_ZERO));

    PROP_FAIL(generate_lvalue(l), l_ref);

    const Ref cond_ref= ADD_INSTR(create_inst_is_error(l_ref));

    const HInst branch_instr= create_inst_condbr(cond_ref, COUNT_ZERO, COUNT_ZERO);
    const Ref cond_branch= ADD_INSTR(branch_instr);

    InstrCondBranch* branch= extra_get_cond_branch(branch_instr.data.extra);

    const Ref error_ref= ADD_INSTR(create_inst_get_error(l_ref));
                         ADD_INSTR(create_inst_return(error_ref));
    branch->true_count= 2;

    const size_t false_start_count= insts.pos;
    PROP_FAIL(generate_lvalue(r), r_inst)
    const size_t false_end_count= insts.pos;
    branch->true_count= false_end_count - false_start_count;
    ADD_INSTR(create_inst_yield(block_ref, r_inst));

    const size_t block_end_count= insts.pos;
    HInst_array_ptr(&insts, block_ref)->data.count= block_end_count - block_start_count;

    return GEN_SUCC(block_ref);
}

static InstRes generate_binary_question(NodeIndex ni) {
    CHECK_NI(ni);

    // a?x
    // if a is error then b
    // else a

    // wrapped in a block
    // check if a is error
    // branch cond
    // true:
    //  generate b
    //  yield b
    // false:
    //  unwrap a
    //  yield a

    const NodeIndex l= GET_LHS(ni);
    const NodeIndex r= GET_RHS(ni);

    CHECK_NI(l)
    CHECK_NI(r)

    const size_t block_start_count= insts.pos;
    const Ref block_ref= ADD_INSTR(create_inst_block(COUNT_ZERO));

    PROP_FAIL(generate_lvalue(l), l_inst);

    const Ref cond_ref= ADD_INSTR(create_inst_is_error(l_inst));

    const HInst branch_instr= create_inst_condbr(cond_ref, COUNT_ZERO, COUNT_ZERO);
    const Ref cond_branch= ADD_INSTR(branch_instr);

    InstrCondBranch* branch= extra_get_cond_branch(branch_instr.data.extra);

    // a.b? 1

    // generate the true
    const size_t true_start_count= insts.pos;
    PROP_FAIL(generate_lvalue(r), r_inst)
    const size_t true_end_count= insts.pos;
    branch->true_count= true_end_count - true_start_count;
    ADD_INSTR(create_inst_yield(block_ref, r_inst));
    // generate the false
    const size_t false_start_count= insts.pos;
    const Ref unwrap_ref= ADD_INSTR(create_inst_unwrap_error(l_inst));
    const size_t false_end_count= insts.pos;
    branch->false_count= false_end_count - false_start_count;
    ADD_INSTR(create_inst_yield(block_ref, unwrap_ref));

    const size_t block_end_count= insts.pos;
    HInst_array_ptr(&insts, block_ref)->data.count= block_end_count - block_start_count;

    return GEN_SUCC(block_ref);
}

static InstRes generate_binary_dot(NodeIndex ni) {
    CHECK_NI(ni)

    // get the lvalue of the left
    // a.b
    // a.b.c

    const NodeIndex l= GET_LHS(ni);
    const NodeIndex r= GET_RHS(ni);

    CHECK_NI(l)
    CHECK_NI(r)

    assert(GET_TYPE(r) == NT_EXPR_VARIABLE);

    // todo extract the variable name from the token
    // i.e. GET_TOKEN(r).data.buffer_index -> string
    // this requires making the string buffer, probably a modification to Buffer

    PROP_FAIL(generate_lvalue(l), l_ref);
    return GEN_SUCC(ADD_INSTR(create_inst_field(l_ref, "a")));
}

static InstRes generate_binary(NodeIndex ni) {
    CHECK_NI(ni)

    const Token t= GET_TOKEN(ni);
    assert(is_binary_operator(t.type));

    switch (t.type) {
        case TT_OPERATOR_BINARY_PLUS:
        case TT_OPERATOR_BINARY_SUBTRACT:
        case TT_OPERATOR_BINARY_SHIFT_RIGHT:
        case TT_OPERATOR_MULT:
        case TT_OPERATOR_DIV:
        case TT_OPERATOR_MOD:
        case TT_OPERATOR_EQ:
        case TT_OPERATOR_NEQ:
        case TT_OPERATOR_BINARY_MORE:
        case TT_OPERATOR_LESS:
        case TT_OPERATOR_LESS_EQ:
        case TT_OPERATOR_MORE_EQ:
        case TT_OPERATOR_SHIFT_LEFT:
        case TT_OPERATOR_BITWISE_AND:
        case TT_OPERATOR_BINARY_BITWISE_OR:
        case TT_OPERATOR_BITWISE_XOR:
        case TT_OPERATOR_LOGICAL_AND:
        case TT_OPERATOR_LOGICAL_OR:
        case TT_OPERATOR_LOGICAL_XOR:
            return generate_binary_simple(ni);

        case TT_OPERATOR_BINARY_DOT: return generate_binary_dot(ni);
        case TT_OPERATOR_BINARY_QUESTION: return generate_binary_question(ni);
        case TT_OPERATOR_BINARY_EXCLAMATION: return generate_binary_exclamation(ni);


        case TT_OPERATOR_ASSIGN:
        case TT_OPERATOR_ASSIGN_MULT:
        case TT_OPERATOR_ASSIGN_DIV:
        case TT_OPERATOR_ASSIGN_MOD:
        case TT_OPERATOR_ASSIGN_PLUS:
        case TT_OPERATOR_ASSIGN_SUBTRACT:
            return generate_binary_assign(ni);

        default: assert(false);
    }
}

static HInst create_bin_inst(HTag tag, Ref left, Ref right) {
    return (HInst) {
        .tag= tag,
        .data= (HData) {
            .bin= (HDBin) {
                .left= left,
                .right= right
            }
        }
    };
}

static HInst create_inst(const HTag tag, const HData data) {
    return (HInst) {
        .tag= tag,
        .data= data
    };
}

static HInst create_inst_ref_unary(const HTag tag, const Ref ref) {
    return create_inst(tag, (HData) {.un_ref= ref});
}

static HInst create_inst_ref_bin(const HTag tag, const Ref zero, const Ref one) {
    return create_inst(tag, (HData) {.bin_ref= {.zero= zero, .one= one}});
}

static HInst create_load_inst(Ref ref) {
    return create_inst_ref_unary(HT_LOAD, ref);
}

static HInst create_store_inst(Ref dst, Ref src) {
    return create_inst_ref_bin(HT_STORE, dst, src);
}

static HInst create_inst_is_error(Ref ref) {
    return create_inst_ref_unary(HT_IS_ERROR, ref);
}

static HInst create_inst_return(Ref ref) {
    return create_inst_ref_unary(HT_RETURN, ref);
}

static HInst create_inst_get_error(Ref ref) {
    return create_inst_ref_unary(HT_GET_ERROR, ref);
}

static HInst create_inst_count(HTag tag, uint64_t count) {
    return create_inst(tag, (HData) {
        .count= count
    });
}

static HInst create_inst_block(uint64_t count) {
    return create_inst_count(HT_BLOCK, count);
}

static HInst create_inst_condbr(Ref cond_ref, uint32_t true_count, uint32_t false_count) {
    const uint32_t extra_start= EXTRA_ADD(cond_ref)
                                EXTRA_ADD(true_count)
    const uint32_t extra_end=   EXTRA_ADD(false_count)

    const HInst instr= create_inst(HT_BCOND, (HData) {
        .extra= {
            .extra_start= extra_start,
            .extra_end= extra_end
        }
    });

    return instr;
}

static HInst create_inst_unwrap_error(Ref error_ref) {
    return create_inst_ref_unary(HT_UNWRAP_ERROR, error_ref);
}

static HInst create_inst_yield(Ref target, Ref value) {
    return create_inst_ref_bin(HT_YIELD, target, value);
}

static HInst create_inst_ref_string(HTag tag, Ref lvalue, char* field_name) {
    return create_inst(tag, (HData) {
        .ref_string = {
            .ref= lvalue,
            .string= field_name
        }
    });
}

static HInst create_inst_field(Ref lvalue, char* field_name) {
    return create_inst_ref_string(HT_FIELD, lvalue, field_name);
}

static InstrCondBranch* extra_get_cond_branch(const ExtraInfo extra) {
    assert(((extra.extra_end - extra.extra_start) * 4) == sizeof(InstrCondBranch));

    return (InstrCondBranch*)Ref_array_ptr(&ir_extra_array, extra.extra_start);
}

