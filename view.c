#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include "types.h"
#include "view.h"

status view_operation_work(int argc, char *argv[], view_operation *v_op){
    if(v_op == NULL){
        fprintf(stderr, "ERROR: Invalid view context\n");
        return e_failure;
    }

    if(open_files(argc, argv, v_op) != e_success){
        return e_failure;
    }

    memset(&v_op->metadeta, 0, sizeof(v_op->metadeta));

    if(read_header_and_validate(v_op) != e_success){
        if(v_op->fptr != NULL){
            fclose(v_op->fptr);
            v_op->fptr = NULL;
        }
        return e_failure;
    }

    unsigned int remaining_size = v_op->tag_size;

    while(remaining_size >= 10){
        if(read_frame_header(v_op) != e_success){
            if(v_op->fptr != NULL){
                fclose(v_op->fptr);
                v_op->fptr = NULL;
            }
            return e_failure;
        }

        if(v_op->frame_id[0] == '\0'){
            break;
        }

        remaining_size -= 10;

        if(v_op->frame_size > remaining_size){
            fprintf(stderr, "ERROR: Frame size (%u) exceeds remaining tag size (%u) at frame %s\n",
                    v_op->frame_size, remaining_size, v_op->frame_id);
            if(v_op->fptr != NULL){
                fclose(v_op->fptr);
                v_op->fptr = NULL;
            }
            return e_failure;
        }

        if(read_frame_data(v_op) != e_success){
            if(v_op->fptr != NULL){
                fclose(v_op->fptr);
                v_op->fptr = NULL;
            }
            return e_failure;
        }

        compare_support_tag(v_op);

        remaining_size -= v_op->frame_size;

        free(v_op->frame_data);
        v_op->frame_data = NULL;
    }

    if(v_op->fptr != NULL){
        fclose(v_op->fptr);
        v_op->fptr = NULL;
    }

    return e_success;
}

/* Check what type of operation user wants to perform */
operation check_operation(char *argv[]){
    if(argv == NULL || argv[1] == NULL){
        return e_unsupported;
    }

    if(strcmp(argv[1], "-h") == 0 || strcmp(argv[1], "--help") == 0){
        return e_help;
    }

    if(strcmp(argv[1], "-v") == 0){
        return e_view;
    }

    if(strcmp(argv[1], "-e") == 0){
        return e_edit;
    }

    return e_unsupported;
}

/* Open input file in binary read mode */
status open_files(int argc, char *argv[], view_operation *v_op){
    if(argc < 3 || v_op == NULL || argv == NULL || argv[2] == NULL){
        fprintf(stderr, "ERROR: Insufficient arguments passed. Try: ./a.out -v filename.mp3\n");
        return e_failure;
    }

    v_op->ptr_src = argv[2];
    v_op->fptr = fopen(argv[2], "rb");
    if(v_op->fptr == NULL){
        fprintf(stderr, "ERROR: Failed to open file %s\n", argv[2]);
        return e_failure;
    }

    printf("File Opened in Read Binary mode\n");
    return e_success;
}

/* Decode header of MP3 and check whether it is ID3 */
status read_header_and_validate(view_operation *v_op){
    if(v_op == NULL || v_op->fptr == NULL){
        fprintf(stderr, "ERROR: Invalid file pointer in read_header_and_validate\n");
        return e_failure;
    }

    unsigned char buff[10];
    if(fread(buff, 1, 10, v_op->fptr) != 10){
        fprintf(stderr, "ERROR: Failed to read ID3 tag header\n");
        return e_failure;
    }

    if(buff[0] == 'I' && buff[1] == 'D' && buff[2] == '3'){
        printf("TAG : ID3\n");
    }
    else{
        fprintf(stderr, "ERROR: ID3 tag not found\n");
        return e_failure;
    }

    v_op->version = buff[3];
    if(decode_header_size(&buff[6], v_op) != e_success){
        return e_failure;
    }

    return e_success;
}

/* Decode synchsafe 4-byte tag size */
status decode_header_size(unsigned char buff[], view_operation *v_op){
    if(v_op == NULL || buff == NULL){
        fprintf(stderr, "ERROR: Invalid pointer in decode_header_size\n");
        return e_failure;
    }

    v_op->tag_size = 0;
    for(int i = 0; i < 4; i++){
        if(buff[i] & 0x80){
            fprintf(stderr, "ERROR: Tag size byte %d is not synchsafe\n", i);
            return e_failure;
        }
        unsigned char byte = buff[i] & (~(1 << 7));
        v_op->tag_size = (v_op->tag_size << 7) | byte;
    }
    return e_success;
}

/* Read frame header to get frame ID and size */
status read_frame_header(view_operation *v_op){
    if(v_op == NULL || v_op->fptr == NULL){
        fprintf(stderr, "ERROR: Invalid file pointer in read_frame_header\n");
        return e_failure;
    }

    unsigned char buff[10];
    if(fread(buff, 1, 10, v_op->fptr) != 10){
        fprintf(stderr, "ERROR: Failed reading frame header\n");
        return e_failure;
    }

    memcpy(v_op->frame_id, buff, 4);
    v_op->frame_id[4] = '\0';

    v_op->frame_size = 0;

    if(v_op->version == 3){
        for(int i = 4; i < 8; i++){
            v_op->frame_size = (v_op->frame_size << 8) | buff[i];
        }
    }
    else{
        for(int i = 4; i < 8; i++){
            if(buff[i] & 0x80){
                fprintf(stderr, "ERROR: Invalid synchsafe frame size\n");
                return e_failure;
            }
            v_op->frame_size = (v_op->frame_size << 7) | (buff[i] & 0x7F);
        }
    }

    memcpy(v_op->frame_flag, buff + 8, 2);
    return e_success;
}

/* Read frame data into heap buffer */
status read_frame_data(view_operation *v_op){
    if(v_op == NULL || v_op->fptr == NULL){
        fprintf(stderr, "ERROR: Invalid view state in read_frame_data\n");
        return e_failure;
    }

    if(v_op->frame_size == 0){
        v_op->frame_data = NULL;
        return e_success;
    }

    v_op->frame_data = malloc(v_op->frame_size);
    if(v_op->frame_data == NULL){
        fprintf(stderr, "ERROR: Memory allocation failed for frame data\n");
        return e_failure;
    }

    if(fread(v_op->frame_data, 1, v_op->frame_size, v_op->fptr) != v_op->frame_size){
        fprintf(stderr, "ERROR: Failed reading frame data\n");
        free(v_op->frame_data);
        v_op->frame_data = NULL;
        return e_failure;
    }

    return e_success;
}

/* Compare supported frame IDs and copy text into metadata struct */
status compare_support_tag(view_operation *v_op){
    if(v_op == NULL || v_op->frame_data == NULL || v_op->frame_size < 1){
        return e_failure;
    }

    if(strcmp(v_op->frame_id, "COMM") == 0){
        /* Layout: [encoding:1][language:3][short description...\0][actual comment...] */
        if(v_op->frame_size > 4){
            unsigned int idx = 4;
            while(idx < v_op->frame_size && v_op->frame_data[idx] != '\0'){
                idx++;
            }
            if(idx < v_op->frame_size){
                idx++; /* skip '\0' */
            }
            if(idx < v_op->frame_size){
                unsigned int text_size = v_op->frame_size - idx;
                if(text_size >= sizeof(v_op->metadeta.comment)){
                    text_size = sizeof(v_op->metadeta.comment) - 1;
                }
                memcpy(v_op->metadeta.comment, v_op->frame_data + idx, text_size);
                v_op->metadeta.comment[text_size] = '\0';
                return e_success;
            }
        }
        return e_failure;
    }

    char *m_ptr = NULL;
    unsigned int dest_size = 0;

    if(strcmp(v_op->frame_id, "TIT2") == 0){
        m_ptr = v_op->metadeta.title;
        dest_size = sizeof(v_op->metadeta.title);
    }
    else if(strcmp(v_op->frame_id, "TPE1") == 0){
        m_ptr = v_op->metadeta.artist;
        dest_size = sizeof(v_op->metadeta.artist);
    }
    else if(strcmp(v_op->frame_id, "TALB") == 0){
        m_ptr = v_op->metadeta.album;
        dest_size = sizeof(v_op->metadeta.album);
    }
    else if(strcmp(v_op->frame_id, "TYER") == 0){
        m_ptr = v_op->metadeta.year;
        dest_size = sizeof(v_op->metadeta.year);
    }
    else if(strcmp(v_op->frame_id, "TRCK") == 0){
        m_ptr = v_op->metadeta.track;
        dest_size = sizeof(v_op->metadeta.track);
    }
    else if(strcmp(v_op->frame_id, "TCON") == 0){
        m_ptr = v_op->metadeta.genre;
        dest_size = sizeof(v_op->metadeta.genre);
    }
    else{
        return e_success;
    }

    unsigned char encoding_data = v_op->frame_data[0];
    if(encoding_data == 0 || encoding_data == 3){
        unsigned int text_size = v_op->frame_size - 1;
        if(text_size >= dest_size){
            text_size = dest_size - 1;
        }
        memcpy(m_ptr, v_op->frame_data + 1, text_size);
        m_ptr[text_size] = '\0';
        return e_success;
    }

    return e_failure;
}

/* Display file metadata */
status display_file_data(view_operation *v_op)
{
    if(v_op == NULL)
    {
        fprintf(stderr, "ERROR: Invalid metadata pointer in display_file_data\n");
        return e_failure;
    }

    /* Blue table outline and heading */
    printf("\033[1;34m");
    printf("\n+----------------+--------------------------------+\n");
    printf("|                 MP3 METADATA                   |\n");
    printf("+----------------+--------------------------------+\n");

    /* Yellow column headings */
    printf("\033[1;33m");
    printf("| FIELD          | VALUE                          |\n");

    /* Blue separator */
    printf("\033[1;34m");
    printf("+----------------+--------------------------------+\n");

    /* Cyan field names and green values */
    printf("\033[1;36m");
    printf("| Title          | ");

    printf("\033[1;32m");
    printf("%-30.30s", v_op->metadeta.title);

    printf("\033[1;36m");
    printf(" |\n| Artist         | ");

    printf("\033[1;32m");
    printf("%-30.30s", v_op->metadeta.artist);

    printf("\033[1;36m");
    printf(" |\n| Album          | ");

    printf("\033[1;32m");
    printf("%-30.30s", v_op->metadeta.album);

    printf("\033[1;36m");
    printf(" |\n| Year           | ");

    printf("\033[1;32m");
    printf("%-30.30s", v_op->metadeta.year);

    printf("\033[1;36m");
    printf(" |\n| Track          | ");

    printf("\033[1;32m");
    printf("%-30.30s", v_op->metadeta.track);

    printf("\033[1;36m");
    printf(" |\n| Genre          | ");

    printf("\033[1;32m");
    printf("%-30.30s", v_op->metadeta.genre);

    printf("\033[1;36m");
    printf(" |\n| Comment        | ");

    printf("\033[1;32m");
    printf("%-30.30s", v_op->metadeta.comment);

    /* Final blue border */
    printf("\033[1;34m");
    printf(" |\n+----------------+--------------------------------+\n");

    /* Reset terminal color */
    printf("\033[0m");

    return e_success;
}