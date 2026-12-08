#include <stdio.h>
#include <string.h>
#include "types.h"
#include "validate.h"

status read_validate(int argc, char *argv[], operation operate){
    if(argv == NULL || argv[2] == NULL){
        fprintf(stderr, "ERROR: Invalid arguments passed to read_validate\n");
        return e_failure;
    }

    if(operate == e_view && argc != 3){
        fprintf(stderr, "ERROR: -v operation requires a file name\n");
        return e_failure;
    }

    if(operate == e_edit && argc != 5){
        fprintf(stderr, "ERROR: -e requires file name, modifier and value\n");
        return e_failure;
    }

    if(argc < 3){
        fprintf(stderr, "ERROR: File name is missing\n");
        return e_failure;
    }

    char *ptr = strrchr(argv[2], '.');
    if(ptr == NULL || strcmp(ptr, ".mp3") != 0){
        fprintf(stderr, "ERROR: %s is not an .mp3 file\n", argv[2]);
        return e_failure;
    }

    return e_success;
}