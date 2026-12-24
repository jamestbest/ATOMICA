//
// Created by jamescoward on 11/11/2026.
//
#include "Gluon.h"

#include <stdio.h>

#include "Error.h"
#include "Jobs/Job.h"
#include "Lexer/Lexer.h"
#include "Logger/Logger.h"
#include "Parser/Parser.h"
#include "Parser/TLSCollection/TLSPass.h"
#include "Shared/String.h"
#include "Gluon/File/File.h"
#include "Hadron/Hadron.h"
#include "Hadron/Scope/LocalScope.h"
#include "Parser/SharedParsing.h"
#include "Parser/StringInterner.h"
#include "Worker/Worker.h"

// active todos
static JobQB jobs;
// jobs that require other jobs to complete
static JobArrayG dependent_jobs;

static void jobs_init() {
    jobs= Job_qb_construct(10);
    dependent_jobs= Job_arrayg_construct(10);
}

void add_job(Job job) {
    job.state= JS_WAITING_IN_QUEUE;
    Job_qb_add(&jobs, job);
}

void add_dependent_job(Job job) {
    job.state= JS_WAITING_FOR_DEPENDENCY;
    Job_arrayg_add(&dependent_jobs, job);
}

void check_job_dependencies(Job job) {
    pthread_mutex_lock(&dependent_jobs.mutex);
    for (int i = 0; i < dependent_jobs.arr.pos; ++i) {
        const Job* const j= Job_array_ptr(&dependent_jobs.arr, i);
        if (j->dependency_id == job.job_id) {
            // this job can be made active
            // const Job j_copy= dependent_jobs.arr._remove_unordered;
            // Job_qb_add(&jobs, j_copy);
        }
    }
    pthread_mutex_unlock(&dependent_jobs.mutex);
}

static void pre_job(const Job job) {
    logger_printf("<<PREJOB>> (%s) id: %zu file: %zu\n", JOB_TYPE_STRINGS[job.type], job.job_id, job.file_info->file_id);

    if (job.type == JOB_LEX) {
        set_token_cache(0, 0);
    }

    if (job.type > JOB_LEX) {
        set_lex_buffer(job.file_info->buffer);
    }

    if (job.type == JOB_PARSE) {
        interner_init();
        local_scope_init();

        set_token_cache(job.data.parse_source.start_line, job.data.parse_source.start_idx);
    }

    if (job.type == JOB_IR_GEN) {
    }
}

static void post_job(Job job) {
    logger_printf("<<POSTJOB>> id: %zu file: %zu\n", job.job_id, job.file_info->file_id);
    check_job_dependencies(job);
    switch (job.type) {
        case JOB_LEX: {
            const Job next_job= create_tls_job(job.result.lex_result, NO_DEPENDENCY, job.file_info, job.shared);
            add_job(next_job);
            break;
        }
        case JOB_COLLECT_TLS: {
            logger_print("Finished collecting tls's.\n");
            break;
        }
        case JOB_PARSE: {
            // because of insert the AST could contain multiple TLSs
            const NodeIndexArray tlses= job.result.parse_result;
            for (int i = 0; i < tlses.pos; ++i) {
                NodeIndex tls_ni= NodeIndex_array_get(&tlses, i);

                Job next_job= create_ir_job(tls_ni, NO_DEPENDENCY, job.file_info, job.shared);
                next_job.shared.tls_id= get_tls_id();

                add_job(next_job);
            }

            break;
        }
        case JOB_IR_GEN:
            break;
        case JOB_TIR_GEN:
            break;
    }
}

void run_job() {
    switch (current_job.type) {
        case JOB_LEX: {
            const LexRes res= lex(current_job.data.lex_source);
            if (res.errcode != EC_SUCCESS) current_job.state= JS_ERROR;
            else current_job.state= JS_COMPLETE;

            current_job.result.lex_result= res.tokens;
            break;
        }
        case JOB_COLLECT_TLS: {
            const int res= collect_tls(current_job.data.tls_source, current_job.file_info);
            if (res != EC_SUCCESS) current_job.state= JS_ERROR;
            else current_job.state= JS_COMPLETE;

            break;
        }
        case JOB_PARSE: {
            const int res= parse(current_job.data.parse_source, &current_job.result.parse_result);
            if (res != EC_SUCCESS) current_job.state= JS_ERROR;
            else current_job.state= JS_COMPLETE;

            break;
        }
        case JOB_IR_GEN:
            const IRRes res= generate_ir(current_job.data.ir_gen_source);
            if (res.errcode != EC_SUCCESS) current_job.state= JS_ERROR;
            else current_job.state= JS_COMPLETE;

            break;
        case JOB_TIR_GEN:
            break;
        default:
            assert(false);
    }

    if (job_requires_context(current_job.type)) {
        swapcontext(&current_job.context, &current_job.worker->context);
    } else return;
}

FileInfo* create_file_info(const char* filename, const char* file_path, FileID from_file_id) {
    const FileID res= FileInfo_bucket_add(&file_infos, (FileInfo) {
        .file_id= INVALID_FILE_ID,
        .file_name= filename,
        .file_path= file_path,
        .from_file_id= from_file_id,
        .jobs= JobSkeleton_arrayg_construct(25),
        .scope= GSEntry_array_construct(10),
        .root_node= NODE_INDEX_NONE,
        .buffer= buffer_create()
    });
    FileInfo* info= FileInfo_bucket_ptr(&file_infos, res);
    info->file_id= res;

    return info;
}

__thread Job current_job;
static void* worker_thread(void* arg) {
    logger_thread_init();

    Worker worker= (Worker) {
        .id= (uint64_t)arg,
    };

    while (true) {
        current_job= Job_qb_pop(&jobs);
        current_job.worker= &worker;

        pre_job(current_job);

        if (job_requires_context(current_job.type)) {
            swapcontext(&current_job.worker->context, &current_job.context);
        } else {
            run_job();
        }

        if (current_job.state == JS_WAITING_FOR_DEPENDENCY) {
            printf("WAITING FOR DEP.\n");
            add_job(current_job);
            continue;
        }

        if (current_job.state == JS_COMPLETE) {
            printf("Returned from job with complete!.\n");
        } else if (current_job.state == JS_ERROR) {
            printf("Returned from job with error!.\n");
        }

        post_job(current_job);
    }
}

static void file_infos_init() {
    file_infos= FileInfo_bucket_construct(1);
    FileInfo_bucket_add(&file_infos,
        (FileInfo) {
            .file_name= "INVALID FILE INFO",
            .file_id= INVALID_FILE_ID,
            .file_path= "INVALID FILE INFO",
            .from_file_id= INVALID_FILE_ID,
        }
    );
}

FileID compile_file(const char* file_path, const FileID from_file_id) {
    // todo: check if this file is already being compiled
    //   if so return the file_id that already exists
    FileInfo* info= create_file_info(
        get_filename(file_path),
        file_path,
        from_file_id
    );
    add_job(create_lex_job(file_path, info, (JobShared){0}));

    return info->file_id;
}

#define MAX_THREADS 1
static pthread_t threads[MAX_THREADS];

// the orchestrator
int orchestrate(const char* source_file_path) {
    jobs_init();
    file_infos_init();

    compile_file(source_file_path, INVALID_FILE_ID);

    for (size_t i = 0; i < MAX_THREADS; ++i) {
        const int res= pthread_create(&threads[i], NULL, worker_thread, NULL);
        assert(res == 0);
    }

    for (int i = 0; i < MAX_THREADS; ++i) {
        const int res= pthread_join(threads[i], NULL);
        assert(res == 0);
    }

    return EC_SUCCESS;
}