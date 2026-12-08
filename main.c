#include <stdio.h>
#include "types.h"
#include "validate.h"
#include "view.h"
#include "edit.h"

int main(int argc, char *argv[]){
    operation operate;
    view_operation v_op;
    edit_operation e_op;

    if(argc < 2 || argc > 5){
        fprintf(stderr, "ERROR: Incorrect format of command line arguments.\nUse \"./a.out -h\" for help\n");
        return e_failure;
    }

    operate = check_operation(argv);
    if(operate == e_unsupported){
        fprintf(stderr, "ERROR : The User entered operation is invalid\n");
        return e_failure;
    }

  if(operate == e_help){
    /* Main heading - Blue */
    printf("\033[1;34m");
    printf("================================================\n");
    printf("          MP3 TAG READER & EDITOR               \n");
    printf("================================================\n");

    /* Usage heading - Yellow */
    printf("\033[1;33m");
    printf("USAGE\n");
    printf("\033[0m");

    printf("  -v <file.mp3>                       View MP3 tags\n");
    printf("  -e <file.mp3> <modifier> <value>    Edit MP3 tags\n");
    printf("  -h, --help                          Display help menu\n");

    printf("\n");

    /* Modifier heading - Blue */
    printf("\033[1;34m");
    printf("--------------- MODIFIERS ----------------------\n");
    printf("+----------+----------------+\n");

    /* Column headings - Yellow */
    printf("\033[1;33m");
    printf("| Modifier | Description    |\n");

    /* Table separator - Blue */
    printf("\033[1;34m");
    printf("+----------+----------------+\n");

    /* Modifiers - Cyan, descriptions - Green */
    printf("\033[1;36m");
    printf("| -t       | ");

    printf("\033[1;32m");
    printf("%-14s", "Title");

    printf("\033[1;36m");
    printf(" |\n| -T       | ");

    printf("\033[1;32m");
    printf("%-14s", "Track");

    printf("\033[1;36m");
    printf(" |\n| -a       | ");

    printf("\033[1;32m");
    printf("%-14s", "Artist");

    printf("\033[1;36m");
    printf(" |\n| -A       | ");

    printf("\033[1;32m");
    printf("%-14s", "Album");

    printf("\033[1;36m");
    printf(" |\n| -y       | ");

    printf("\033[1;32m");
    printf("%-14s", "Year");

    printf("\033[1;36m");
    printf(" |\n| -c       | ");

    printf("\033[1;32m");
    printf("%-14s", "Comment");

    printf("\033[1;36m");
    printf(" |\n| -g       | ");

    printf("\033[1;32m");
    printf("%-14s", "Genre");

    /* Bottom border - Blue */
    printf("\033[1;34m");
    printf(" |\n+----------+----------------+\n");
    printf("================================================\n");

    /* Reset terminal color */
    printf("\033[0m");

    return e_success;
}
    status ret = read_validate(argc, argv, operate);
    if(ret != e_success){
        return e_failure;
    }
    
    if(operate == e_edit){
        printf("edit operation\n");

        if(open_edit_file(argc, argv, &e_op) != e_success){
            return e_failure;
        }

        if(read_and_validate(argc, argv, &e_op) != e_success){
            if(e_op.fptr != NULL){
                fclose(e_op.fptr);
            }
            return e_failure;
        }

        if(find_target_frame(&e_op) != e_success){
            if(e_op.fptr != NULL){
                fclose(e_op.fptr);
            }
            return e_failure;
        }
    }

    if(operate == e_view){
        printf("view operation\n");

        if(view_operation_work(argc, argv, &v_op) != e_success){
            return e_failure;
        }

        display_file_data(&v_op);
    }

    return e_success;
}