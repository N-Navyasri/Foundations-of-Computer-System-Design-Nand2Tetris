#include "writer.h"
#include <stdlib.h>
#include <stdio.h>
#include <string.h>
#include <ctype.h>

/* Table entry for mnemonic→bits */
typedef struct { const char *mnemonic, *bits; } TableEntry;

/* DEST field lookup */
static TableEntry dest_map[] = {
    {"",   "000"}, {"M",   "001"}, {"D",   "010"}, {"MD",  "011"},
    {"A",  "100"}, {"AM",  "101"}, {"AD",  "110"}, {"AMD", "111"},
};
static const size_t DEST_MAP_SIZE = sizeof dest_map/sizeof *dest_map;

/* COMP field lookup */
static TableEntry comp_map[] = {
    {"0",   "0101010"}, {"1",    "0111111"}, {"-1",   "0111010"},
    {"D",   "0001100"}, {"A",    "0110000"}, {"!D",   "0001101"},
    {"!A",  "0110001"}, {"-D",   "0001111"}, {"-A",   "0110011"},
    {"D+1", "0011111"}, {"A+1",  "0110111"}, {"D-1",  "0001110"},
    {"A-1", "0110010"}, {"D+A",  "0000010"}, {"D-A",  "0010011"},
    {"A-D", "0000111"}, {"D&A",  "0000000"}, {"D|A",  "0010101"},
    {"M",   "1110000"}, {"!M",   "1110001"}, {"-M",   "1110011"},
    {"M+1", "1110111"}, {"M-1",  "1110010"}, {"D+M",  "1000010"},
    {"D-M", "1010011"}, {"M-D",  "1000111"}, {"D&M",  "1000000"},
    {"D|M", "1010101"},
};
static const size_t COMP_MAP_SIZE = sizeof comp_map/sizeof *comp_map;

/* JUMP field lookup */
static TableEntry jump_map[] = {
    {"",    "000"}, {"JGT", "001"}, {"JEQ", "010"}, {"JGE", "011"},
    {"JLT", "100"}, {"JNE", "101"}, {"JLE", "110"}, {"JMP", "111"},
};
static const size_t JUMP_MAP_SIZE = sizeof jump_map/sizeof *jump_map;

/* Look up bits by scanning the given table */
static const char *find_bits(const TableEntry *table, size_t count, const char *mnemonic) {
    for (size_t idx = 0; idx < count; idx++) {
        if (strcmp(table[idx].mnemonic, mnemonic) == 0) {
            return table[idx].bits;
        }
    }
    return NULL;  // error
}

/* Build a 16-bit binary string for an A-instruction or C-instruction */
static char *convert_to_binary(const char *instruction) {
    if (instruction[0] == '@') {
        /* A-instruction: @value */
        int numeric_val = atoi(instruction + 1);
        char *binary_str = malloc(17);
        if (!binary_str) exit(EXIT_FAILURE);
        binary_str[16] = '\0';
        for (int pos = 15; pos >= 0; pos--) {
            binary_str[pos] = (numeric_val & 1) ? '1' : '0';
            numeric_val >>= 1;
        }
        return binary_str;
    }

    /* C-instruction: dest=comp;jump (each part optional) */
    char dest_field[4] = "", comp_field[8] = "", jump_field[4] = "";
    const char *eq_sign = strchr(instruction, '=');
    const char *semi_colon = strchr(instruction, ';');

    if (eq_sign) {
        size_t dest_len = eq_sign - instruction;
        memcpy(dest_field, instruction, dest_len);
        dest_field[dest_len] = '\0';
        size_t comp_len = semi_colon ? (size_t)(semi_colon - eq_sign - 1) : strlen(eq_sign + 1);
        strncpy(comp_field, eq_sign + 1, comp_len);
        comp_field[comp_len] = '\0';
    } else {
        /* no dest */
        size_t comp_len = semi_colon ? (size_t)(semi_colon - instruction) : strlen(instruction);
        strncpy(comp_field, instruction, comp_len);
        comp_field[comp_len] = '\0';
    }

    if (semi_colon) {
        strcpy(jump_field, semi_colon + 1);
    }

    const char *comp_bits = find_bits(comp_map, COMP_MAP_SIZE, comp_field);
    const char *dest_bits = find_bits(dest_map, DEST_MAP_SIZE, dest_field);
    const char *jump_bits = find_bits(jump_map, JUMP_MAP_SIZE, jump_field);

    if (!comp_bits || !dest_bits || !jump_bits) {
        fprintf(stderr, "Error: invalid C-instruction '%s'\n", instruction);
        exit(EXIT_FAILURE);
    }

    char *binary_out = malloc(17);
    if (!binary_out) exit(EXIT_FAILURE);
    /* C-instructions start with "111" */
    snprintf(binary_out, 17, "111%s%s%s", comp_bits, dest_bits, jump_bits);
    return binary_out;
}

/* —— Public API —— */

Writer *
writer_create(const char *asm_file_path, const char *hack_file_path)
{
    Writer *writer_obj = malloc(sizeof *writer_obj);
    if (!writer_obj) { perror("malloc"); exit(EXIT_FAILURE); }

    writer_obj->parser = parser_create(asm_file_path);
    fprintf(stderr, "DEBUG: writer_create opening '%s'\n", hack_file_path);

    writer_obj->out_fp = fopen(hack_file_path, "w");
    if (!writer_obj->out_fp) { perror("fopen"); exit(EXIT_FAILURE); }

    return writer_obj;
}

void
writer_write(Writer *writer_obj)
{
    while (parser_has_more(writer_obj->parser)) {
        char *instruction = parser_advance(writer_obj->parser);
        char *binary_code  = convert_to_binary(instruction);
        fprintf(stderr, "DEBUG: writing -> %s\n", binary_code);
        fprintf(writer_obj->out_fp, "%s\n", binary_code);
        free(binary_code);
    }
    fflush(writer_obj->out_fp);
}

void
writer_destroy(Writer *writer_obj)
{
    if (!writer_obj) return;
    fclose(writer_obj->out_fp);
    parser_destroy(writer_obj->parser);
    free(writer_obj);
}

