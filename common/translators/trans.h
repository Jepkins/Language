#ifndef TRANS_H
#define TRANS_H

#include "myvec.h"
#include "lang_nodes.h"
#include "stream.h"

//==========================================================
enum id_type_t {
    VAR,
    FUNC
};

typedef struct {
    id_type_t type;
    const char* name;
    size_t len;
    node_t* decl_node;
} nametable_entry_t;

#define NOT_FOUND -1lu

enum add_status_t {
    ADDED,
    ALREADY_PRESENT,
    INVALID_NAME
};

class nametable_t {
public:
    void ctor();
    void dtor();
    nametable_entry_t* see(size_t idx) const;
    size_t size()      const;
    size_t last_size() const;
    size_t glob_cnt() const;
    size_t find_by_name(const char* name, size_t name_len) const;
    add_status_t add(const char* name, size_t len, id_type_t type, node_t* decl_node = nullptr);
    void enter_scope();
    void exit_scope();

private:
    myvec_t<nametable_entry_t> m_arr;
    mystack_t<size_t> m_prev_scope_sizes;
    size_t m_scope; // FUCK: == m_prev_scope_sizes.size()
    size_t m_glob_cnt;
    bool m_init;
};
//==========================================================

bool    tokenize(stream_t* src, myvec_t<node_t>* tokens);
node_t* build_tree(myvec_t<node_t>* tokens);
int     tree_to_asm(node_t* root, stream_t* src, FILE* asm_fp);

int strcmp_nont(const char* s1, const char* s2);

#endif // TRANS_H
