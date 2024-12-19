#ifndef EXPR_NODES_H
#define EXPR_NODES_H

#include <stdlib.h>
#include "myvec.h"
#include "mystack.h"


//============================
typedef double value_t;
//============================
enum id_type_t {
    VAR,
    FUNC
};

typedef struct {
    id_type_t type;
    const char* name;
    size_t len;
} nametable_entry_t;

#define NOT_FOUND -1lu

enum add_status_t{
    ADDED,
    ALREADY_PRESENT,
    INVALID_NAME
};

class nametable_t {
public:
    void ctor();
    void dtor();
    const char* name(size_t idx) const;
    id_type_t   type(size_t idx) const;
    size_t      len (size_t idx) const;
    size_t find_by_name(const char* name) const;
    add_status_t add(const char* name, id_type_t type);
    void enter_scope();
    void exit_scope();

private:
    myvec_t<nametable_entry_t> m_arr;
    mystack_t<size_t> m_prev_scope_sizes;
    size_t m_scope;
    bool m_init;
};
//=============================
enum opr_num_t {
    UNKNOWN_OPR,

// logic
    SEQ, // ';'
    RET,
    DECL_VAR,
    DECL_FUNC,
    IF_EN,
    WHILE_EN,
    BRKT_OPN,  // '('
    BRKT_CLS,  // ')'
    SCOPE_OPN, // '{'
    SCOPE_CLS, // '}'
    ARG_SEQ,
    ASNT, // '='

// arithmetics
    ADD,
    SUB,
    MUL,
    DIV,
    POW,
    MIN,
    SQRT,
    LOG,
    SIN,
    COS,
    TAN,
    COT
};

typedef struct {
    opr_num_t num;
    const char* name;
} opr_t;

static const opr_t expr_funcs_list[] = {
    {RET,  "return"},
    {SQRT, "sqrt"},
    {LOG,  "log"},
    {SIN,  "sin"},
    {COS,  "cos"},
    {TAN,  "tan"},
    {COT,  "cot"}
};

static const opr_t log_oprs_list[] = {
    {WHILE_EN,  "while"},
    {DECL_FUNC, "func"},
    {DECL_VAR,  "var"},
    {IF_EN,     "if"},
    {BRKT_OPN,  "("},
    {BRKT_CLS,  ")"},
    {SCOPE_OPN, "{"},
    {SCOPE_CLS, "}"},
    {ASNT,      "="},
    {SEQ,       ";"}
};
//=============================

enum node_type_t {
    VAL,
    ID,
    OPR
};

typedef union {
    value_t   val;
    size_t     id;
    opr_num_t opr;
} node_key_t;

typedef struct node_t node_t;
struct node_t {
    node_type_t type;
    node_key_t key;
    node_t* left;
    node_t* right;
};

//=============================


node_t* new_node(node_type_t type = VAL, double value = 0);
node_t* new_fork(node_type_t type, double value, node_t* left = nullptr, node_t* right = nullptr);

int delete_branch(node_t* root);
void free_node (node_t* node);

node_t* copy_tree(node_t* root);
// MIND: UB if dst and asnt are vertically related
bool move_tree(node_t* dst, node_t* asnt);
bool swap_tree(node_t* tr1, node_t* tr2);
// MIND: UB if parent is not ancestor of child
bool move_child(node_t* parent, node_t* child);


bool isleaf(node_t* node);
bool isparent(node_t* potential_parent, node_t* potential_child);

void simplify_tree(node_t* root);

const char* opr_num_to_name(opr_num_t num);
opr_num_t   opr_name_to_num(const char* name);

int preorder_route (node_t* root, void (*node_operation) (node_t*));
int inorder_route  (node_t* root, void (*node_operation) (node_t*));
int postorder_route(node_t* root, void (*node_operation) (node_t*));

#endif // EXPR_NODES_H
