//
// Created by jamestbest on 11/28/26.
//

#ifndef ATOMICA_HADRONINTERNAL_H
#define ATOMICA_HADRONINTERNAL_H

#include "Hadron.h"
#include "Scope/LocalScope.h"

ARRAY_ADD(HInst, HInst)

typedef struct {
    int errcode;
    Ref inst;
} InstRes;

static InstRes generate_binary_assign(NodeIndex ni);
static InstRes generate_lvalue(NodeIndex ni);
static InstRes generate_binary(NodeIndex ni);
static InstRes generate_statement(NodeIndex ni, LocalScope* scope);

static HInst create_bin_inst(HTag tag, Ref left, Ref right);
static HInst create_inst(HTag tag, HData data);
static HInst create_inst_ref_unary(HTag tag, Ref ref);
static HInst create_inst_ref_bin(HTag tag, Ref zero, Ref one);
static HInst create_load_inst(Ref ref);
static HInst create_store_inst(Ref dst, Ref src);
static HInst create_inst_is_error(Ref ref);
static HInst create_inst_condbr(Ref cond_ref, uint32_t true_count, uint32_t false_count);
static HInst create_inst_unwrap_error(Ref error_ref);
static HInst create_inst_yield(Ref target, Ref value);
static HInst create_inst_count(HTag tag, uint64_t count);
static HInst create_inst_block(uint64_t count);
static HInst create_inst_get_error(Ref ref);
static HInst create_inst_return(Ref ref);
static HInst create_inst_field(Ref lvalue, char* field_name);
static HInst create_inst_ref_string(HTag tag, Ref lvalue, char* field_name);

typedef struct {
    Ref cond_ref;
    uint32_t true_count;
    uint32_t false_count;
} InstrCondBranch;

static InstrCondBranch* extra_get_cond_branch(ExtraInfo extra);

#define DEBUG

#ifdef DEBUG
#define CHECK_NI(ni) if ((ni) >= current_job.shared.node_array.lhs.pos) assert(false);
#elif
#define CHECK_NI(ni)
#endif

#define GEN_SUCC(i) ((InstRes){.errcode= EC_SUCCESS, .inst= i})
#define GEN_FAIL ((InstRes){.errcode= EC_FAIL})

// add instruction
#define ADD_INSTR(inst) (HInst_array_add(&insts, inst))

#endif //ATOMICA_HADRONINTERNAL_H
