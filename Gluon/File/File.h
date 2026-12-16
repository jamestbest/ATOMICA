//
// Created by jamestbest on 11/18/26.
//

#ifndef ATOMICA_FILE_H
#define ATOMICA_FILE_H

#include <stddef.h>

#include "Gluon/Jobs/Job.h"
#include "Hadron/Scope/GlobalScope.h"
#include "Shared/Buffer.h"
#include "Shared/ArrayBucketG.h"

typedef struct FileInfo {
    FileID file_id;
    const char* file_name;
    const char* file_path;
    FileID from_file_id;

    GlobalScope scope;

    Buffer buffer;          // file contents + inserted content (#insert)
    TokenArray tokens;      // lexed tokens
    NodeIndex root_node;    //

    JobSkeletonArrayG jobs;
} FileInfo;

BUCKET_PROTO(FileInfo, FileInfo, 16)
BUCKETG_PROTO(FileInfo, FileInfo, 16)

extern FileInfoArrayBucket file_infos;

void set_file_info_buffer(FileInfo* file_info, void* buffer);

#endif //ATOMICA_FILE_H
