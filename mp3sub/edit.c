#include "edit.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "types.h"

/* Decode header size for edit operation */
status deocde_and_read_header_size(edit_operation *e_op, unsigned char buff[]){
    if(e_op == NULL || buff == NULL){
        fprintf(stderr, "ERROR: Invalid pointer passed to decode header size\n");
        return e_failure;
    }

    e_op->tag_size = 0;
    for(int i = 0; i < 4; i++){
        if(buff[i] & 0x80){
            fprintf(stderr, "ERROR: Tag size byte %d is not synchsafe\n", i);
            return e_failure;
        }
        unsigned char byte = buff[i] & (~(1 << 7));
        e_op->tag_size = (e_op->tag_size << 7) | byte;
    }
    return e_success;
}

status open_edit_file(int argc, char *argv[], edit_operation *e_op){
    if(argc < 3 || e_op == NULL || argv == NULL || argv[2] == NULL){
        fprintf(stderr, "ERROR: Insufficient arguments passed. Use: ./a.out -e filename.mp3\n");
        return e_failure;
    }

    e_op->ptr_src = argv[2];
    e_op->fptr = fopen(argv[2], "rb");
    if(e_op->fptr == NULL){
        fprintf(stderr, "ERROR: Failed to open file %s\n", argv[2]);
        return e_failure;
    }

    printf("File opened successfully...!\n");
    return e_success;
}

/* Read and validate inputs: ./a.out -e song.mp3 -t "New Title" */
status read_and_validate(int argc, char *argv[], edit_operation *e_op){
    if(argc < 5 || e_op == NULL || e_op->fptr == NULL){
        fprintf(stderr, "ERROR: Insufficient arguments. Use: ./a.out -e <file.mp3> <modifier> <value>\n");
        return e_failure;
    }

    char *ptr = strrchr(argv[2], '.');
    if(ptr == NULL || strcmp(ptr, ".mp3") != 0){
        fprintf(stderr, "ERROR: %s is not an .mp3 file\n", argv[2]);
        return e_failure;
    }

    unsigned char buff[10];
    if(fread(buff, 1, 10, e_op->fptr) != 10){
        fprintf(stderr, "ERROR: Failed to read ID3 header\n");
        return e_failure;
    }

    if(memcmp(buff, "ID3", 3) != 0){
        fprintf(stderr, "ERROR: ID3 tag header not found\n");
        return e_failure;
    }

    e_op->version = buff[3];
    if(deocde_and_read_header_size(e_op, &buff[6]) == e_failure){
        return e_failure;
    }

    if(strcmp(argv[3], "-t") == 0){
        strcpy(e_op->target_frame_id, "TIT2");
    }
    else if(strcmp(argv[3], "-T") == 0){
        strcpy(e_op->target_frame_id, "TRCK");
    }
    else if(strcmp(argv[3], "-a") == 0){
        strcpy(e_op->target_frame_id, "TPE1");
    }
    else if(strcmp(argv[3], "-A") == 0){
        strcpy(e_op->target_frame_id, "TALB");
    }
    else if(strcmp(argv[3], "-y") == 0){
        strcpy(e_op->target_frame_id, "TYER");
    }
    else if(strcmp(argv[3], "-g") == 0 || strcmp(argv[3], "-m") == 0){
        strcpy(e_op->target_frame_id, "TCON");
    }
    else if(strcmp(argv[3], "-c") == 0){
        strcpy(e_op->target_frame_id, "COMM");
    }
    else{
        fprintf(stderr, "ERROR: Invalid editing option %s\n", argv[3]);
        return e_failure;
    }

    if(strlen(argv[4]) >= sizeof(e_op->new_value)){
        fprintf(stderr, "ERROR: New value exceeds buffer limit\n");
        return e_failure;
    }
    strcpy(e_op->new_value, argv[4]);

    return e_success;
}

/* Read frame header */
status read_edit_frame_header(edit_operation *e_op){
    if(e_op == NULL || e_op->fptr == NULL){
        fprintf(stderr, "ERROR: Invalid file pointer in read_edit_frame_header\n");
        return e_failure;
    }

    unsigned char buff[10];
    if(fread(buff, 1, 10, e_op->fptr) != 10){
        fprintf(stderr, "ERROR: Failed to read frame header\n");
        return e_failure;
    }

    memcpy(e_op->frame_id, buff, 4);
    e_op->frame_id[4] = '\0';

    e_op->frame_size = 0;

    if(e_op->version == 3){
        for(int i = 4; i < 8; i++){
            e_op->frame_size = (e_op->frame_size << 8) | buff[i];
        }
    }
    else if(e_op->version == 4){
        for(int i = 4; i < 8; i++){
            if(buff[i] & 0x80){
                fprintf(stderr, "ERROR: Invalid synchsafe frame size\n");
                return e_failure;
            }
            e_op->frame_size = (e_op->frame_size << 7) | (buff[i] & 0x7F);
        }
    }
    else{
        fprintf(stderr, "ERROR: Unsupported ID3 version (%u)\n", e_op->version);
        return e_failure;
    }

    memcpy(e_op->frame_flag, &buff[8], 2);
    return e_success;
}

/* Read frame data */
status read_edit_frame_data(edit_operation *e_op){
    if(e_op == NULL || e_op->fptr == NULL || e_op->frame_size == 0){
        fprintf(stderr, "ERROR: Invalid frame state in read_frame_data\n");
        return e_failure;
    }

    e_op->frame_data = malloc(e_op->frame_size);
    if(e_op->frame_data == NULL){
        fprintf(stderr, "ERROR: Memory allocation failed for frame data\n");
        return e_failure;
    }

    if(fread(e_op->frame_data, 1, e_op->frame_size, e_op->fptr) != e_op->frame_size){
        fprintf(stderr, "ERROR: Failed to read frame data\n");
        free(e_op->frame_data);
        e_op->frame_data = NULL;
        return e_failure;
    }

    return e_success;
}

/* Target and update the frame user wants to edit */
status find_target_frame(edit_operation *e_op){
    if(e_op == NULL || e_op->fptr == NULL){
        fprintf(stderr, "ERROR: Invalid edit context in find_target_frame\n");
        return e_failure;
    }

    unsigned int bytes_processed = 0;

    while(bytes_processed < e_op->tag_size){
        unsigned int remaining = e_op->tag_size - bytes_processed;

        if(remaining < 10){
            fprintf(stderr, "ERROR: Incomplete frame header within tag boundary\n");
            return e_failure;
        }

        long frame_position = ftell(e_op->fptr);
        if(frame_position < 0){
            fprintf(stderr, "ERROR: Failed to get current file position\n");
            return e_failure;
        }

        if(read_edit_frame_header(e_op) == e_failure){
            return e_failure;
        }

        if(e_op->frame_id[0] == '\0'){
            break;
        }

        if(strcmp(e_op->frame_id, e_op->target_frame_id) == 0){
            printf("Target frame found: %s\n", e_op->frame_id);

            if(read_edit_frame_data(e_op) == e_failure){
                return e_failure;
            }

            unsigned int old_frame_size = e_op->frame_size;
            long old_frame_end = frame_position + 10L + (long)old_frame_size;

            unsigned int new_size = (unsigned int)strlen(e_op->new_value) + 1;
            unsigned char *new_data = malloc(new_size);
            if(new_data == NULL){
                fprintf(stderr, "ERROR: Memory allocation failed for updated frame\n");
                free(e_op->frame_data);
                e_op->frame_data = NULL;
                return e_failure;
            }

            new_data[0] = 0;
            strcpy((char *)&new_data[1], e_op->new_value);
            e_op->frame_size = new_size;

            long size_diff = (long)new_size - (long)old_frame_size;
            unsigned int updated_tag_size = (unsigned int)((long)e_op->tag_size + size_diff);

            FILE *temp = fopen("temp.mp3", "wb");
            if(temp == NULL){
                fprintf(stderr, "ERROR: Failed to create temporary file temp.mp3\n");
                free(new_data);
                free(e_op->frame_data);
                e_op->frame_data = NULL;
                return e_failure;
            }

            rewind(e_op->fptr);

            unsigned char header[10];
            if(fread(header, 1, 10, e_op->fptr) != 10){
                fprintf(stderr, "ERROR: Failed to re-read ID3 header\n");
                fclose(temp);
                free(new_data);
                free(e_op->frame_data);
                e_op->frame_data = NULL;
                return e_failure;
            }

            header[6] = (updated_tag_size >> 21) & 0x7F;
            header[7] = (updated_tag_size >> 14) & 0x7F;
            header[8] = (updated_tag_size >> 7) & 0x7F;
            header[9] = updated_tag_size & 0x7F;

            if(fwrite(header, 1, 10, temp) != 10){
                fprintf(stderr, "ERROR: Failed to write updated ID3 header\n");
                fclose(temp);
                free(new_data);
                free(e_op->frame_data);
                e_op->frame_data = NULL;
                return e_failure;
            }

            if(fseek(e_op->fptr, 10, SEEK_SET) != 0){
                fprintf(stderr, "ERROR: Failed to seek past ID3 header\n");
                fclose(temp);
                free(new_data);
                free(e_op->frame_data);
                e_op->frame_data = NULL;
                return e_failure;
            }

            unsigned char buff[1024];
            long remaining_bytes = frame_position - 10;

            while(remaining_bytes > 0){
                unsigned int bytes = (remaining_bytes > (long)sizeof(buff)) ? (unsigned int)sizeof(buff) : (unsigned int)remaining_bytes;

                if(fread(buff, 1, bytes, e_op->fptr) != bytes){
                    fprintf(stderr, "ERROR: Failed while reading preceding tag bytes\n");
                    fclose(temp);
                    free(new_data);
                    free(e_op->frame_data);
                    e_op->frame_data = NULL;
                    return e_failure;
                }

                if(fwrite(buff, 1, bytes, temp) != bytes){
                    fprintf(stderr, "ERROR: Failed while writing preceding tag bytes\n");
                    fclose(temp);
                    free(new_data);
                    free(e_op->frame_data);
                    e_op->frame_data = NULL;
                    return e_failure;
                }

                remaining_bytes -= bytes;
            }

            unsigned char frame_header[10];
            memcpy(frame_header, e_op->frame_id, 4);

            if(e_op->version == 4){
                frame_header[4] = (new_size >> 21) & 0x7F;
                frame_header[5] = (new_size >> 14) & 0x7F;
                frame_header[6] = (new_size >> 7) & 0x7F;
                frame_header[7] = new_size & 0x7F;
            }
            else{
                frame_header[4] = (new_size >> 24) & 0xFF;
                frame_header[5] = (new_size >> 16) & 0xFF;
                frame_header[6] = (new_size >> 8) & 0xFF;
                frame_header[7] = new_size & 0xFF;
            }

            memcpy(&frame_header[8], e_op->frame_flag, 2);

            if(fwrite(frame_header, 1, 10, temp) != 10){
                fprintf(stderr, "ERROR: Failed to write updated frame header\n");
                fclose(temp);
                free(new_data);
                free(e_op->frame_data);
                e_op->frame_data = NULL;
                return e_failure;
            }

            if(fwrite(new_data, 1, new_size, temp) != new_size){
                fprintf(stderr, "ERROR: Failed to write updated frame data\n");
                fclose(temp);
                free(new_data);
                free(e_op->frame_data);
                e_op->frame_data = NULL;
                return e_failure;
            }

            if(fseek(e_op->fptr, old_frame_end, SEEK_SET) != 0){
                fprintf(stderr, "ERROR: Failed to seek past old frame\n");
                fclose(temp);
                free(new_data);
                free(e_op->frame_data);
                e_op->frame_data = NULL;
                return e_failure;
            }

            size_t bytes;
            while((bytes = fread(buff, 1, sizeof(buff), e_op->fptr)) > 0){
                if(fwrite(buff, 1, bytes, temp) != bytes){
                    fprintf(stderr, "ERROR: Failed while copying remaining file data\n");
                    fclose(temp);
                    free(new_data);
                    free(e_op->frame_data);
                    e_op->frame_data = NULL;
                    return e_failure;
                }
            }

            free(new_data);
            free(e_op->frame_data);
            e_op->frame_data = NULL;
            fclose(temp);
            fclose(e_op->fptr);
            e_op->fptr = NULL;

            if(remove(e_op->ptr_src) != 0 || rename("temp.mp3", e_op->ptr_src) != 0){
                fprintf(stderr, "ERROR: Failed to replace original MP3 file\n");
                return e_failure;
            }

            return e_success;
        }

        if(fseek(e_op->fptr, (long)e_op->frame_size, SEEK_CUR) != 0){
            fprintf(stderr, "ERROR: Failed while skipping frame data\n");
            return e_failure;
        }

        bytes_processed += 10 + e_op->frame_size;
    }

    fprintf(stderr, "ERROR: Target frame %s not found\n", e_op->target_frame_id);
    return e_failure;
}