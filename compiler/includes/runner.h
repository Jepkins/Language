#ifndef LOADER_H
#define LOADER_H

enum comp_errs_t {
    COMP_OK    =  0,
    BAD_FILES  = -1,
    BAD_TOKENS = -2,
    BAD_TREE   = -3
}; // any positive represents err count during tree analysys

int compile(const char* source_file, const char* asm_file);

#endif // LOADER_H
