#ifndef EDIT_H
#define EDIT_H

#include <stdio.h>
#include "types.h"

typedef struct{
    char *ptr_src;
    unsigned char version;
    FILE *fptr;
    unsigned int tag_size;
    char frame_id[5];
    unsigned int frame_size;
    unsigned char frame_flag[2];
    unsigned char *frame_data;
    char target_frame_id[5];
    char new_value[256];
} edit_operation;

status deocde_and_read_header_size(edit_operation *e_op, unsigned char buff[]);
status open_edit_file(int argc, char *argv[], edit_operation *e_op);
status read_and_validate(int argc, char *argv[], edit_operation *e_op);
status read_edit_frame_header(edit_operation *e_op);
status read_edit_frame_data(edit_operation *e_op);
status find_target_frame(edit_operation *e_op);

#endif