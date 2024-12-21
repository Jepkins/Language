#ifndef EXPR_NODES_H
#define EXPR_NODES_H

#include <stdlib.h>
#include "myvec.h"
#include "mystack.h"
#include "stream.h"


//============================
typedef double value_t;
//============================

enum opr_num_t {
    UNKNOWN_OPR,

// logic
    STOP, // EOF
    SCAN,
    PRINT,
    SEQ, // ';'
    RET,
    DECL_VAR,
    DECL_FUNC,
    REFR_FUNC,
    IF_EN,
    WHILE_EN,
    BRKT_OPN,  // '('
    BRKT_CLS,  // ')'
    SCOPE_OPN, // '{'
    SCOPE_CLS, // '}'
    COMMA,     // ','
    ARG_SEQ,   // var a, var t, ...
    PAR_SEQ,   // a, b, c, ..
    CALL,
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
    {SQRT, "sqrt"},
    {LOG,  "log"},
    {SIN,  "sin"},
    {COS,  "cos"},
    {TAN,  "tan"},
    {COT,  "cot"}
};

static const opr_t log_oprs_list[] = {
    {RET,       "return"},
    {WHILE_EN,  "while"},
    {PRINT,     "print"},
    {SCAN,      "scan"},
    {DECL_FUNC, "func"},
    {DECL_VAR,  "var"},
    {IF_EN,     "if"},
    {BRKT_OPN,  "("},
    {BRKT_CLS,  ")"},
    {SCOPE_OPN, "{"},
    {SCOPE_CLS, "}"},
    {COMMA,     ","},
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
    value_t    val;
    size_t      id;
    opr_num_t  opr;
} node_key_t;

typedef struct node_t node_t;
struct node_t {
    node_type_t type;
    node_key_t key;
    size_t pos;
    size_t len;
    node_t* left;
    node_t* right;
};

//=============================

class tok_tree_t {
public:
    void ctor();
    void dtor();

    node_t* root;
    myvec_t<node_t> tokens;
    stream_t source;
};

node_t* new_node(node_type_t type = VAL, double value = 0, size_t pos = 0, size_t len = 0);
node_t* new_fork(node_type_t type, double value, node_t* left = nullptr, node_t* right = nullptr);

int delete_branch(node_t* root);
void free_node (node_t* node);

node_t* copy_node(node_t* orig);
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

int preorder_route (node_t* root, void (*node_operation) (node_t*));
int inorder_route  (node_t* root, void (*node_operation) (node_t*));
int postorder_route(node_t* root, void (*node_operation) (node_t*));

#endif // EXPR_NODES_H
