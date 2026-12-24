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

ARRAY_ADD(Ref, Ref)
#define EXTRA_ADD(ref) Ref_array_add(&current_job.shared.ir_extra_array, ref);

#define COUNT_ZERO 0

#undef PROP_FAIL
#define PROP_FAIL(e, res) \
    Ref res;\
    {\
        InstRes tmp= e;\
        if (tmp.errcode != EC_SUCCESS) return tmp;\
        res= tmp.inst;\
    }\

LocalScope* c_scope;
#define GLOBAL_SCOPE NULL

static Ref add_instr(const HInst inst) {
    return HInst_array_add(&current_job.shared.insts, inst) + RB_COUNT;
}

static HInst* get_instr_ptr(const Ref ref) {
    if (ref - RB_COUNT >= current_job.shared.insts.pos) return NULL;
    return HInst_array_ptr(&current_job.shared.insts, ref - RB_COUNT);
}

static HInst get_instr(const Ref ref) {
    if (ref - RB_COUNT >= current_job.shared.insts.pos) assert(false);
    return HInst_array_get(&current_job.shared.insts, ref - RB_COUNT);
}

IRRes generate_ir(NodeIndex ni) {
    current_job.shared.insts= HInst_array_construct(current_job.shared.node_array.lhs.pos << 1);
    current_job.shared.ir_extra_array= Ref_array_construct(current_job.shared.node_array.lhs.pos);

    c_scope= GLOBAL_SCOPE;
    const InstRes res= generate_statement(ni);
    if (res.errcode != EC_SUCCESS) return (IRRes) {.errcode= res.errcode};

    return (IRRes) {
        .errcode= EC_SUCCESS,
        .instructions= current_job.shared.insts
    };
}

InstRes generate_brace(NodeIndex ni) {
    CHECK_NI(ni);

    LocalScope scope= create_scope();
    LocalScope* prev_scope= c_scope;
    c_scope= &scope;

    const size_t start= GET_LHS(ni);
    const size_t end= GET_RHS(ni);

    InstRes res= GEN_FAIL;
    if (start == NODE_INDEX_NONE || end == NODE_INDEX_NONE) {
        assert(false);
    }

    for (size_t i = start; i <= end; ++i) {
        const NodeIndex c_ni= NodeIndex_array_get(&current_job.shared.node_extra_array, i);

        const InstRes c_inst= generate_statement(c_ni);
        if (i == end) res= c_inst;
    }

    logger_add_local_scope(&scope);
    logger_commit();

    remove_scope(&scope);
    c_scope= prev_scope;

    GEN_SUCC(res.inst);
}

static InstRes generate_declaration(NodeIndex ni) {
    CHECK_NI(ni);

    const Token ident_token= GET_TOKEN(ni);
    const NodeIndex ident_ni= TOKEN_AS_NODE_INDEX(ident_token);
    const IdentID ident_id= GET_LHS(ident_ni);

    const Ref ref= add_instr(create_inst_stack_alloc(ni));

    // todo: when generate_rvalue does everything and doesn't prop a failure
    //  we can move this to after the value
    //  therefore we won't create circular dep. where x :: x + x
    add_to_scope(c_scope, ident_id, current_job.shared.tls_id, ref);

    const NodeIndex value= GET_RHS(ni);
    if (value != NODE_INDEX_NONE) {
        CHECK_NI(value);

        PROP_FAIL(generate_rvalue(value), value_ref);
        add_instr(create_store_inst(ref, value_ref));
    }


    return GEN_SUCC(ref);
}

static InstRes generate_statement(NodeIndex ni) {
    CHECK_NI(ni);

    switch (GET_TYPE(ni)) {
        case NT_ROOT:
            break;
        case NT_COMPOUND_STATEMENT:
            break;
        case NT_VAR_DECL:
        case NT_CONST_DECL:
            return generate_declaration(ni);
        case NT_IMPORT_STATEMENT:
            break;
        case NT_IF_EXPR: return generate_if(ni);
        case NT_ELSE_EXPR: assert(false);
        case NT_DO_WHILE_EXPR: return generate_do_while(ni);
        case NT_WHILE_EXPR: return generate_while(ni);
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
        case NT_IDENTIFIER: break;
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
        case NT_EXPR_VARIABLE: // my_var
            break;
        case NT_EXPR_FUNC_CALL: // func()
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

static InstRes generate_expr(NodeIndex ni) {
    CHECK_NI(ni);

    // todo: change to something that actually represents expressions
    return generate_statement(ni);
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
        case NT_IDENTIFIER: return generate_identifier(ni);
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

    HInst* r_inst= get_instr_ptr(ref);
    if (r_inst->tag == HT_FIELD) {
        r_inst->tag= HT_FIELD_LOAD;
        return GEN_SUCC(ref);
    }
    // todo: do for pointers i.e. dot postfix

    return GEN_SUCC(add_instr(create_inst(HT_LOAD, (HData) {.un_ref = ref})));
}

static HTag get_binary_inst_tag(Token t) {
    // todo: do
    switch (t.type) {
        case TT_OPERATOR_BINARY_PLUS: return HT_ADD;
        case TT_OPERATOR_BINARY_SUBTRACT:
        case TT_OPERATOR_BINARY_MORE:
        case TT_OPERATOR_BINARY_DOT:
        case TT_OPERATOR_BINARY_QUESTION:
        case TT_OPERATOR_BINARY_EXCLAMATION:
        case TT_OPERATOR_BINARY_SHIFT_RIGHT:
        case TT_OPERATOR_MULT:
        case TT_OPERATOR_DIV:
        case TT_OPERATOR_MOD:
        case TT_OPERATOR_EQ:
        case TT_OPERATOR_NEQ:
        case TT_OPERATOR_LESS:
        case TT_OPERATOR_LESS_EQ:
        case TT_OPERATOR_MORE_EQ:
        case TT_OPERATOR_SHIFT_LEFT:
        case TT_OPERATOR_AMBIGUOUS_SHIFT_RIGHT:
        case TT_INTERNAL_OPERATOR_ASSIGN_START:
        case TT_OPERATOR_ASSIGN:
        case TT_OPERATOR_ASSIGN_MULT:
        case TT_OPERATOR_ASSIGN_DIV:
        case TT_OPERATOR_ASSIGN_MOD:
        case TT_OPERATOR_ASSIGN_PLUS:
        case TT_OPERATOR_ASSIGN_SUBTRACT:
        case TT_INTERNAL_OPERATOR_ASSIGN_END:
        case TT_OPERATOR_BITWISE_AND:
        case TT_OPERATOR_BINARY_BITWISE_OR:
        case TT_OPERATOR_BITWISE_XOR:
        case TT_OPERATOR_LOGICAL_AND:
        case TT_OPERATOR_LOGICAL_OR:
        case TT_OPERATOR_LOGICAL_XOR:
        default:
            assert(false);
    }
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
    const Ref res= add_instr(create_bin_inst(tag, l_inst, r_inst));
    return GEN_SUCC(res);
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

    const Ref load_inst= add_instr(create_load_inst(l_inst));
    const Ref op_inst= add_instr(create_bin_inst(op_tag, load_inst, r_inst));
    assign_value= op_inst;

gen_bin_assign_no_op:;
    const Ref store_inst= add_instr(create_store_inst(l_inst, assign_value));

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

    const size_t block_start_count= current_job.shared.insts.pos;
    const Ref block_ref= add_instr(create_inst_block(COUNT_ZERO));

    PROP_FAIL(generate_lvalue(l), l_ref);

    const Ref cond_ref= add_instr(create_inst_is_error(l_ref));

    const HInst branch_instr= create_inst_condbr(cond_ref, COUNT_ZERO, COUNT_ZERO);
    const Ref cond_branch= add_instr(branch_instr);

    const Ref error_ref= add_instr(create_inst_get_error(l_ref));
                         add_instr(create_inst_return(error_ref));

    const size_t false_start_count= current_job.shared.insts.pos;
    PROP_FAIL(generate_lvalue(r), r_inst)
    const size_t false_end_count= current_job.shared.insts.pos;
    add_instr(create_inst_yield(block_ref, r_inst));

    InstrCondBranch* branch= extra_get_cond_branch(branch_instr.data.extra);
    branch->true_count= 2;
    branch->false_count= false_end_count - false_start_count;

    const size_t block_end_count= current_job.shared.insts.pos;
    get_instr_ptr(block_ref)->data.count= block_end_count - block_start_count;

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

    const size_t block_start_count= current_job.shared.insts.pos;
    const Ref block_ref= add_instr(create_inst_block(COUNT_ZERO));

    PROP_FAIL(generate_lvalue(l), l_inst);

    const Ref cond_ref= add_instr(create_inst_is_error(l_inst));

    const HInst branch_instr= create_inst_condbr(cond_ref, COUNT_ZERO, COUNT_ZERO);
    const Ref cond_branch= add_instr(branch_instr);

    // a.b? 1

    // generate the true
    const size_t true_start_count= current_job.shared.insts.pos;
    PROP_FAIL(generate_lvalue(r), r_inst)
    add_instr(create_inst_yield(block_ref, r_inst));
    const size_t true_end_count= current_job.shared.insts.pos;

    // generate the false
    const size_t false_start_count= current_job.shared.insts.pos;
    const Ref unwrap_ref= add_instr(create_inst_unwrap_error(l_inst));
    add_instr(create_inst_yield(block_ref, unwrap_ref));
    const size_t false_end_count= current_job.shared.insts.pos;

    InstrCondBranch* branch= extra_get_cond_branch(branch_instr.data.extra);
    branch->true_count= true_end_count - true_start_count;
    branch->false_count= false_end_count - false_start_count;

    const size_t block_end_count= current_job.shared.insts.pos;
    get_instr_ptr(block_ref)->data.count= block_end_count - block_start_count;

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
    return GEN_SUCC(add_instr(create_inst_field(l_ref, "a")));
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

static InstRes generate_else(const NodeIndex ni) {
    CHECK_NI(ni)

    const NodeElse n_else= get_node_else(ni);

    PROP_FAIL(generate_expr(n_else.output), output_ref);

    return GEN_SUCC(output_ref);
}

static InstRes generate_if(NodeIndex ni) {
    CHECK_NI(ni)

    // block
    //  generate the expression condition
    //  branch if false to false_st
    //  true statements
    //  yield value
    // false_st:
    //  false statements
    //  yield value

    const NodeIf n_if= get_node_if(ni);

    const size_t block_start_count= current_job.shared.insts.pos;
    const Ref block_ref= add_instr(create_inst_block(COUNT_ZERO));

    PROP_FAIL(generate_expr(ni), cond_ref);

    const HInst branch_instr= create_inst_condbr(cond_ref, COUNT_ZERO, COUNT_ZERO);
    const Ref cond_branch= add_instr(branch_instr);

    const size_t true_start= current_job.shared.insts.pos;
    PROP_FAIL(generate_statement(n_if.output), true_value_ref);
    add_instr(create_inst_yield(block_ref, true_value_ref));
    const size_t true_end= current_job.shared.insts.pos;

    const size_t false_start= current_job.shared.insts.pos;
    if (n_if.else_ != NODE_INDEX_NONE) {
        PROP_FAIL(generate_else(n_if.else_), false_value_ref);
        add_instr(create_inst_yield(block_ref, false_value_ref));
    } else {
        add_instr(create_inst_yield(block_ref, RB_VOID));
    }
    const size_t false_end= current_job.shared.insts.pos;

    InstrCondBranch* branch= extra_get_cond_branch(branch_instr.data.extra);
    branch->true_count= true_end - true_start;
    branch->false_count= false_end - false_start;
    
    const size_t block_end_count= current_job.shared.insts.pos;
    get_instr_ptr(block_ref)->data.count= block_end_count - block_start_count;
    
    return GEN_SUCC(block_ref);
}

static InstRes generate_do_while(const NodeIndex ni) {
    CHECK_NI(ni)

    const NodeDoWhile n_dw= get_node_do_while(ni);

    /*  outer block
     *  | inner block
     *  | | output
     *  | | cond
     *  | | |- true output BREAK INNER block
     *  | ` `- false output BREAK OUTER block
     *  ` repeat()
     */

    const size_t outer_block_start= current_job.shared.insts.pos;
    const size_t outer_block_ref= add_instr(create_inst_block(COUNT_ZERO));

    const size_t inner_block_start= current_job.shared.insts.pos;
    const Ref inner_block_ref= add_instr(create_inst_block(COUNT_ZERO));

    const size_t output_start= current_job.shared.insts.pos;
    PROP_FAIL(generate_statement(n_dw.output), output_ref);
    add_instr(create_inst_yield(inner_block_ref, output_ref));
    const size_t output_end= current_job.shared.insts.pos;

    PROP_FAIL(generate_expr(n_dw.cond), cond_ref);
    const HInst branch_inst= create_inst_condbr(cond_ref, COUNT_ZERO, COUNT_ZERO);
    const Ref branch_ref= add_instr(branch_inst);

    extra_get_cond_branch(branch_inst.data.extra);

    // if the condition is true we break from the inner block
    //  and fall back to the repeat
    add_instr(create_inst_yield(inner_block_ref, RB_NULL));

    // if the condition is false then we return null from the whole outer block
    add_instr(create_inst_yield(outer_block_ref, RB_NULL));

    InstrCondBranch* branch= extra_get_cond_branch(branch_inst.data.extra);
    branch->true_count= 1;
    branch->false_count= 1;

    const size_t inner_block_end= current_job.shared.insts.pos;
    get_instr_ptr(inner_block_ref)->data.count= inner_block_end - inner_block_start;

    add_instr(create_inst_branch(outer_block_ref));

    const size_t outer_block_end= current_job.shared.insts.pos;
    get_instr_ptr(outer_block_ref)->data.count= outer_block_end - outer_block_start;

    return GEN_SUCC(outer_block_ref);
}

static InstRes generate_while(const NodeIndex ni) {
    CHECK_NI(ni)

    const NodeWhile n_while= get_node_while(ni);

    /*  outer block
     *  | inner block
     *  | | cond
     *  | | |- true output BREAK INNER block
     *  | ` `- false output BREAK OUTER block
     *  ` repeat()
     */

    const size_t outer_block_start= current_job.shared.insts.pos;
    const size_t outer_block_ref= add_instr(create_inst_block(COUNT_ZERO));

    const size_t inner_block_start= current_job.shared.insts.pos;
    const Ref inner_block_ref= add_instr(create_inst_block(COUNT_ZERO));

    PROP_FAIL(generate_expr(n_while.cond), cond_ref);
    const HInst branch_inst= create_inst_condbr(cond_ref, COUNT_ZERO, COUNT_ZERO);
    const Ref branch_ref= add_instr(branch_inst);

    extra_get_cond_branch(branch_inst.data.extra);

    const size_t output_start= current_job.shared.insts.pos;
    PROP_FAIL(generate_statement(n_while.output), output_ref);
    add_instr(create_inst_yield(inner_block_ref, output_ref));
    const size_t output_end= current_job.shared.insts.pos;

    // if the condition is false then we return null from the whole outer block
    add_instr(create_inst_yield(outer_block_ref, RB_NULL));

    InstrCondBranch* branch= extra_get_cond_branch(branch_inst.data.extra);
    branch->true_count= output_end - output_start;
    branch->false_count= 1;

    const size_t inner_block_end= current_job.shared.insts.pos;
    get_instr_ptr(inner_block_ref)->data.count= inner_block_end - inner_block_start;

    add_instr(create_inst_branch(outer_block_ref));

    const size_t outer_block_end= current_job.shared.insts.pos;
    get_instr_ptr(outer_block_ref)->data.count= outer_block_end - outer_block_start;

    return GEN_SUCC(outer_block_ref);
}

static InstRes generate_identifier(const NodeIndex ni) {
    CHECK_NI(ni)

    const NodeIdentifier ident= get_node_identifier(ni);

    ScopeResult res= get_from_scope(c_scope, ident.id);
    if (!res.found) {
        current_job.state= JS_WAITING_FOR_DEPENDENCY;
        // todo: add info on what the dependency is
        add_dependent_job(current_job);
        swapcontext(&current_job.context, &current_job.worker->context);

        res= get_from_scope(c_scope, ident.id);
        if (!res.found) {
            current_job.state= JS_ERROR;
            swapcontext(&current_job.context, &current_job.worker->context);
            assert(false && "Should not return to a job that has errored!");
        }
    }

    Ref out;
    if (res.in_global) {
        // add_instr(create_load_global(res.tls_id, res.inst_ref));
        out= add_instr(create_load_inst(res.inst_ref)); // todo: change to global ref
    } else {
        out= add_instr(create_load_inst(res.inst_ref));
    }

    return GEN_SUCC(out);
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

static HInst create_inst_ref_node(const HTag tag, const NodeIndex ni) {
    return create_inst(tag, (HData) {.ref_node= ni});
}

static HInst create_inst_stack_alloc(const NodeIndex ni) {
    return create_inst_ref_node(HT_STACK_ALLOC, ni);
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

static HInst create_inst_branch(const Ref target) {
    return create_inst_ref_unary(HT_BRANCH, target);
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

    return (InstrCondBranch*)Ref_array_ptr(&current_job.shared.ir_extra_array, extra.extra_start);
}

