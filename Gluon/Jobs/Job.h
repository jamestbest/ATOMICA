//
// Created by jamescoward on 10/11/2026.
//

#ifndef ATOMICA_JOB_H
#define ATOMICA_JOB_H

#include "Gluon/File/FileID.h"
#include "Hadron/Hadron.h"
#include "Lexer/Token.h"
#include "Parser/Node.h"
#include "Parser/Parser.h"
#include "Parser/StringInterner.h"

#include "Shared/QueueBlocking.h"
#include "Shared/ArrayG.h"
#include "Shared/Buffer.h"

#include <ucontext.h>

#include "Gluon/Worker/Worker.h"

typedef enum {
    JOB_LEX,
    JOB_COLLECT_TLS,
    JOB_PARSE,
    JOB_IR_GEN,
    JOB_TIR_GEN,

    JOB_COUNT
} JobType;

extern const char* JOB_TYPE_STRINGS[JOB_COUNT];

typedef union {
    const char* lex_source;
    TokenArray tls_source;
    MyTokenSource parse_source;
    NodeIndex ir_gen_source;
} JobData;

typedef struct {
    // Lexer
    MyTokenSource source;

    // Parser
    NodeArray node_array;
    NodeIndexArray node_extra_array;
    TLSID tls_id;

    // IR
    // "a\0b\0main\0test\0my_func\0"
    Buffer interned_strings;
    SOArray string_id_to_offset;
    RefArray active_scope_entries;

    HInstArray insts;
    RefArray ir_extra_array;
} JobShared;

typedef void* UNUSED;
typedef union {
    TokenArray lex_result;
    UNUSED tls_result;
    NodeIndexArray parse_result;
} JobResult;

typedef enum {
    JS_ERROR,
    JS_COMPLETE,
    JS_IN_PROGRESS,
    JS_WAITING_FOR_DEPENDENCY,
    JS_WAITING_IN_QUEUE,
    JS_NONE
} JobState;

typedef struct {
    struct FileInfo* file_info;
    size_t job_id;
    size_t dependency_id;
    JobType type;
    JobData data;
    JobShared shared;
    JobResult result;
    JobState state;

    ucontext_t context;
    Worker* worker;
} Job;

typedef struct {
    size_t id;
    JobType type;
} JobSkeleton;

QB_PROTO(Job, Job)
ARRAY_PROTO(Job, Job)
ARRAYG_PROTO(Job, Job)
ARRAY_PROTO(JobSkeleton, JobSkeleton)
ARRAYG_PROTO(JobSkeleton, JobSkeleton)

#define NO_DEPENDENCY (0)

Job create_job(JobType type, JobData data, size_t dependency_id, struct FileInfo* file_info, JobShared shared);
Job create_lex_job(const char* source, struct FileInfo* file_info, JobShared shared);
Job create_parse_job(MyTokenSource source, size_t dependency_id, struct FileInfo* file_info, JobShared shared);
Job create_ir_job(NodeIndex source, size_t dependency_id, struct FileInfo* file_info, JobShared shared);
Job create_tls_job(TokenArray source, size_t dependency_id, struct FileInfo* file_info, JobShared shared);

bool job_requires_context(JobType type);

#endif //ATOMICA_JOB_H
