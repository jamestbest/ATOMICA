//
// Created by jamestbest on 11/28/26.
//

#ifndef ATOMICA_HADRON_H
#define ATOMICA_HADRON_H

#include <stdint.h>

#include "Parser/Node.h"
#include "Parser/StringInterner.h"

typedef uint32_t Ref;
ARRAY_PROTO(Ref, Ref)

typedef enum {
    RB_NONE,

    RB_VOID,
    RB_NULL,

    RB_COUNT
} RefBase;

typedef enum {
    HT_STRUCT_DECL,
    HT_DATA_DECL,

    HT_BLOCK, // count
    HT_YIELD, // bin_ref(target block, value) this is the value of the block

    HT_FIELD, // ref_string(target, field name)        // makes an lvalue
    HT_FIELD_LOAD, // ref_string(target, field name)    // makes an rvalue

    HT_RETURN, // un_ref(result)

    HT_STACK_ALLOC,

    HT_STORE, // bin_ref

    HT_LOAD, // un_ref

    HT_BCOND,   //
    HT_BRANCH, // unconditional branch
        // un_ref to branch target

    HT_IS_ERROR, // un_ref(error ref)
    HT_GET_ERROR, // un_ref(error ref) // get the error from a variable (usually to return it)
    HT_UNWRAP_ERROR, // un_ref to error insts

    HT_MUL,
    HT_DIV,
    HT_MOD,
    HT_ADD,
    HT_SUB
} HTag;

typedef struct {
    Ref left;
    Ref right;
} HDBin;

typedef struct {
    uint32_t extra_start;
    uint32_t extra_end;
} ExtraInfo;

typedef union {
    HDBin bin;
    Ref un_ref;
    struct {
        Ref zero;
        Ref one;
    } bin_ref;
    ExtraInfo extra;
    uint64_t count;
    struct {
        Ref ref;
        char* string; // todo: turn into string ref to match 8 byte total
    } ref_string;
    NodeIndex ref_node;
} HData;
// _Static_assert(sizeof(HData) == 8);

// todo: split into two arrays for DOD
typedef struct {
    HTag tag;
    HData data;
} HInst;

#include "Shared/Array.h"
ARRAY_PROTO(HInst, HInst)

typedef struct {
    int errcode;
    HInstArray instructions;
} IRRes;

IRRes generate_ir(NodeIndex ni);

#endif //ATOMICA_HADRON_H
