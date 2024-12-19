#ifndef MACRO_HELPER_H
#define MACRO_HELPER_H

#include <stdio.h>

#ifndef CODE_POS_H
#define CODE_POS_H
typedef struct {
    const char* file;
    int line;
    const char* func;
} code_position_t;
#define POS__ {__FILE__, __LINE__, __func__}
#endif // CODE_POS_H


#define Q(a) #a
#define QUOTE(a) Q(a)
#define STUPID_CAT(a, ...) a ## __VA_ARGS__
#define CAT(a, ...) STUPID_CAT(a, __VA_ARGS__)

#define ERRMSG(msg) fprintf(stderr, "%s:%d in function %s:\n" msg "\n", __FILE__, __LINE__, __func__)
#define ERRMSGA(msg, ...) fprintf(stderr, "%s:%d in function %s:\n" msg "\n", __FILE__, __LINE__, __func__, __VA_ARGS__)

#endif // MACRO_HELPER_H
