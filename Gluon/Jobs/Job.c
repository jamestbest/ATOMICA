//
// Created by jamescoward on 10/11/2026.
//

#include "Job.h"

#include "Gluon/File/File.h"
#include "Logger/Logger.h"
#include "Shared/QueueBlocking.h"
#include "Shared/ArrayG.h"
#include "Gluon/Gluon.h"

#include <ucontext.h>

QB_ADD(Job, Job)
ARRAY_ADD(Job, Job)
ARRAYG_ADD(Job, Job)
ARRAYG_ADD(JobSkeleton, JobSkeleton)

static size_t next_job_id= 1;

#define STACK_SIZE (1 * 1024 * 1024)

bool job_requires_context(JobType type) {
    switch (type) {
        case JOB_LEX:
        case JOB_COLLECT_TLS:
        case JOB_PARSE:
            return false;
        case JOB_IR_GEN: return true;

        case JOB_TIR_GEN:
        case JOB_COUNT:
        default:
            assert(false);
    }
}

Job create_job(
    const JobType type,
    const JobData data,
    const size_t dependency_id,
    FileInfo* file_info,
    JobShared shared
) {
    Job job= (Job) {
        .type= type,
        .data= data,
        .dependency_id= dependency_id,
        .job_id= next_job_id++,
        .file_info= file_info,
        .state= JS_NONE,
        .result= (JobResult){0},
        .shared= shared
    };

    if (job_requires_context(type)) {
        getcontext(&job.context);
        job.context.uc_stack.ss_sp= malloc(STACK_SIZE);
        job.context.uc_stack.ss_size= STACK_SIZE;
        job.context.uc_link= NULL;
        makecontext(&job.context, run_job, 0);
    }

    return job;
}

Job create_lex_job(const char* const source, FileInfo* file_info, JobShared shared) {
    logger_printf("Creating lex job for file %zu\n", file_info->file_id);
    return create_job(JOB_LEX, (JobData){.lex_source= source}, NO_DEPENDENCY, file_info, shared);
}

Job create_parse_job(const MyTokenSource source, const size_t dependency_id, FileInfo* file_info, JobShared shared) {
    return create_job(JOB_PARSE, (JobData){.parse_source= source}, dependency_id, file_info, shared);
}

Job create_ir_job(const NodeIndex source, const size_t dependency_id, FileInfo* file_info, JobShared shared) {
    return create_job(JOB_IR_GEN, (JobData){.ir_gen_source= source}, dependency_id, file_info, shared);
}

Job create_tls_job(const TokenArray source, const size_t dependency_id, FileInfo* file_info, JobShared shared) {
    return create_job(JOB_COLLECT_TLS, (JobData){.tls_source= source}, dependency_id, file_info, shared);
}

const char* JOB_TYPE_STRINGS[JOB_COUNT]= {
    [JOB_LEX]= "LEX",
    [JOB_COLLECT_TLS]= "COLLECT_TLS",
    [JOB_PARSE]= "PARSE",
    [JOB_IR_GEN]= "IR_GEN",
    [JOB_TIR_GEN]= "TIR_GEN",
};
