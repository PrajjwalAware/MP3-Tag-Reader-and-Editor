#ifndef VIEW_H
#define VIEW_H

#include <stdio.h>
#include "types.h"

/* For store and access metadata and tag */
typedef struct{
    char title[100];
    char artist[100];
    char album[100];
    char year[10];
    char track[10];
    char genre[50];
    char comment[256];
} mp3_metadata;

/* For view operation */
typedef struct{
    char *ptr_src;
    char version;
    FILE *fptr;
    unsigned int tag_size;
    char frame_id[5];
    unsigned int frame_size;
    char frame_flag[2];
    unsigned char *frame_data;
    mp3_metadata metadeta;
} view_operation;

status view_operation_work(int argc, char *argv[], view_operation *v_op);

/* This function checks that what type of operation user wants to perform */
operation check_operation(char *argv[]);

/* This is to read and validate the user entered command line arguments */
status read_validate(int argc, char *argv[], operation operate);

/* This function opens the file in binary read mode */
status open_files(int argc, char *argv[], view_operation *v_op);

/* This checks that the decode header is ID3 or not */
status read_header_and_validate(view_operation *v_op);

/* This function decodes header size */
status decode_header_size(unsigned char buff[], view_operation *v_op);

/* This read frame header and decode size */
status read_frame_header(view_operation *v_op);

/* This read frame data and point by the pointer to it */
status read_frame_data(view_operation *v_op);

/* This compares each tag of metadeta and store it in the struct metadeta */
status compare_support_tag(view_operation *v_op);

/* Display the metadata of file */
status display_file_data(view_operation *v_op);

#endif