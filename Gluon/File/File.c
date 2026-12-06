//
// Created by jamestbest on 11/18/26.
//

#include "File.h"

BUCKET_ADD(FileInfo, FileInfo, 16)
BUCKETG_ADD(FileInfo, FileInfo, 16)

FileInfoArrayBucket file_infos;

void set_file_info_buffer(FileInfo* file_info, void* buffer) {
    file_info->buffer= *(Buffer*)buffer;
}
