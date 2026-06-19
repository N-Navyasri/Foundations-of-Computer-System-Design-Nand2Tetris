#include "assembler.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

/* Replace the trailing ".asm" with ".hack"; returns a malloc’d string or NULL */
static char *
replace_ext_hack(const char *filename)
{
    const char *extension = strrchr(filename, '.');
    if (!extension || strcmp(extension, ".asm") != 0) {
        return NULL;
    }
    size_t base_len = extension - filename;
    /* 5 chars for ".hack" + 1 for '\0' */
    char *new_name = malloc(base_len + 6);
    if (!new_name) {
        return NULL;
    }
    memcpy(new_name, filename, base_len);
    memcpy(new_name + base_len, ".hack", 6);
    return new_name;
}

Assembler *
assembler_create(const char *asm_file)
{
    char *hack_file = replace_ext_hack(asm_file);
    if (!hack_file) {
        fprintf(stderr, "Error: '%s' is not a .asm file\n", asm_file);
        return NULL;
    }

    Assembler *assembler_obj = malloc(sizeof *assembler_obj);
    if (!assembler_obj) {
        free(hack_file);
        return NULL;
    }

    assembler_obj->asm_path  = strdup(asm_file);
    assembler_obj->hack_path = hack_file;
    assembler_obj->writer    = writer_create(assembler_obj->asm_path, assembler_obj->hack_path);
    return assembler_obj;
}

void
assembler_compile(Assembler *assembler_obj)
{
    if (!assembler_obj) return;
    writer_write(assembler_obj->writer);
}

void
assembler_destroy(Assembler *assembler_obj)
{
    if (!assembler_obj) return;
    writer_destroy(assembler_obj->writer);
    free(assembler_obj->asm_path);
    free(assembler_obj->hack_path);
    free(assembler_obj);
}

int
main(int argc, char *argv[])
{
    if (argc != 2) {
        fprintf(stderr, "Usage: %s <file.asm>\n", argv[0]);
        return EXIT_FAILURE;
    }

    Assembler *assembler_instance = assembler_create(argv[1]);
    if (!assembler_instance) return EXIT_FAILURE;

    assembler_compile(assembler_instance);
    assembler_destroy(assembler_instance);
    return EXIT_SUCCESS;
}

