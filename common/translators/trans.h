#ifndef TRANS_H
#define TRANS_H

#include "myvec.h"
#include "lang_nodes.h"
#include "stream.h"

bool    tokenize(stream_t* src, myvec_t<node_t>*);
node_t* build_tree(myvec_t<node_t>* tokens);
int     tree_to_asm(node_t* root, FILE* asm_fp);

int strcmp_nont(const char* s1, const char* s2);

#endif // TRANS_H
