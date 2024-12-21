
#include "macro_helper.h"
#include "trans.h"

static int toasm_rec (node_t* root, stream_t* src, nametable_t* nametab, FILE* asm_fp);

static int translate_call      (node_t* root, stream_t* src, nametable_t* nametab, FILE* asm_fp);
static int execute_decl_var  (node_t* root, stream_t* src, nametable_t* nametab, FILE* asm_fp);
static int execute_decl_func (node_t* root, stream_t* src, nametable_t* nametab, FILE* asm_fp);
static int execute_asnt      (node_t* root, stream_t* src, nametable_t* nametab, FILE* asm_fp);

static bool control_ret(node_t* body);

static int    expr_to_stack     (node_t* root, stream_t* src, nametable_t* nametab, FILE* asm_fp);
static int    expr_to_stack_opr (node_t* root, stream_t* src, nametable_t* nametab, FILE* asm_fp);
static char*  get_ram_location  (node_t* root, stream_t* src, nametable_t* nametab);
static size_t get_id_idx        (node_t* root, stream_t* src, nametable_t* nametab);
static size_t get_argn (node_t* seq);

#define MAXPOSLEN 30

#define INSTRUCT(msg) fprintf(asm_fp, msg "\n")
#define INSTRUCTA(msg, ...) fprintf(asm_fp, msg "\n", __VA_ARGS__)

#define SNTXERR(msg) fprintf(stderr, "Syntax error (%s:%d): " msg "\n", __FILE__, __LINE__)
#define SNTXERRA(msg, ...) fprintf(stderr, "Syntax error (%s:%d): " msg "\n", __FILE__, __LINE__, __VA_ARGS__)

#define WARN(msg) fprintf(stderr, "Warning (%s:%d): " msg "\n", __FILE__, __LINE__)
#define WARNA(msg, ...) fprintf(stderr, "Warning (%s:%d): " msg "\n", __FILE__, __LINE__, __VA_ARGS__)

#define REC(node) toasm_rec(node, src, nametab, asm_fp)
#define EXPR(node) expr_to_stack(node, src, nametab, asm_fp)

int tree_to_asm(node_t* root, stream_t* src, FILE* asm_fp)
{
    nametable_t nametab;
    nametab.ctor();

    INSTRUCT("call :main");
    INSTRUCT("hlt");
    int ret = toasm_rec(root, src, &nametab, asm_fp);

    return ret;
}

static int toasm_rec (node_t* root, stream_t* src, nametable_t* nametab, FILE* asm_fp)
{
    if (!root)
        return 0;

    if (root->type != OPR)
    {
        ERRMSG("Compromised tree!!!");
        return 1;
    }

    int ret = 0;
    char* str = nullptr;
    switch (root->key.opr)
    {
    case SEQ:
        return (REC(root->left) + REC(root->right));

    case DECL_VAR:
        return execute_decl_var (root, src, nametab, asm_fp);

    case DECL_FUNC:
        return execute_decl_func(root, src, nametab, asm_fp);

    case CALL:
        return translate_call(root, src, nametab, asm_fp);

    case RET:
        ret = EXPR(root->left);
        INSTRUCT("pop AX");
        INSTRUCT("ret");
        return ret;

    case PRINT:
        ret = EXPR(root->left);
        INSTRUCT("out");
        return ret;

    case SCAN:
        str = get_ram_location(root->left, src, nametab);
        if (!str)
        {
            return 1;
        }
        INSTRUCT ("in");
        INSTRUCTA("pop %s", str);
        return 0;

    case SCOPE_OPN:
        nametab->enter_scope();
        REC(root->left);
        return 0;

    case SCOPE_CLS:
        nametab->exit_scope();
        return 0;

    case ASNT:
        return execute_asnt(root, src, nametab, asm_fp);

    case IF_EN:
        ret += EXPR(root->left);
        INSTRUCT("push 0");
        INSTRUCTA("je :endif#%p", root);

        ret += REC(root->right);

        INSTRUCTA(":endif#%p", root);
        return ret;

    case WHILE_EN:
        INSTRUCTA(":begwh#%p", root);

        ret += EXPR(root->left);
        INSTRUCT("push 0");
        INSTRUCTA("je :endwh#%p", root);

        ret += REC(root->right);

        INSTRUCTA("jmp :begwh#%p", root);
        INSTRUCTA(":endwh#%p", root);
        return ret;

    default:
        ERRMSGA("opr = <wtf?> (num = %d)\n", root->key.opr);
        return 1;
    }
}

static bool control_ret(node_t* body)
{
    if (!body || body->type != OPR)
        return false;

    if (body->key.opr == SEQ)
    {
        if (body->right)
            return control_ret(body->right);

        else
            return control_ret(body->left);
    }

    if (body->key.opr == RET)
        return true;

    // MIND: if/else
    return false;
}

static size_t get_id_idx (node_t* id, stream_t* src, nametable_t* nametab)
{
    size_t idx = nametab->find_by_name(src->see(id->pos), id->len);
    if (idx == NOT_FOUND)
    {
        SNTXERRA("Use of undeclared identifier: %.*s", (int) id->len, src->see(id->pos));
    }
    return idx;
}

static char* get_ram_location(node_t* id, stream_t* src, nametable_t* nametab)
{
    size_t idx = get_id_idx(id, src, nametab);
    if (idx == NOT_FOUND)
    {
        return nullptr;
    }

    char* ram = (char*) calloc(MAXPOSLEN, sizeof(char));
    size_t glob = nametab->glob_cnt();
    if (idx < glob)
    {
        sprintf(ram, "[%zu]", idx);
    }
    else
    {
        sprintf(ram, "[BX+%zu]", idx - glob);
    }

    return ram;
}

static int translate_call (node_t* root, stream_t* src, nametable_t* nametab, FILE* asm_fp)
{
    node_t* id = root->left;
    size_t idx = get_id_idx(id, src, nametab);
    if (idx == NOT_FOUND)
    {
        return 1;
    }

    node_t* decl = nametab->see(idx)->decl_node;
    if (decl->key.opr != DECL_FUNC)
    {
        SNTXERR("Trying to use variable identifier as a function");
        return 1;
    }

    size_t n_arg_provided = get_argn(root->right);
    size_t n_arg_expected = get_argn(decl->left->right); // FUCK: breaks if default values

    if (n_arg_provided != n_arg_expected)
    {
        SNTXERRA("call of %.*s does not match expected number of parameters (expected %zu)", (int) id->len, src->see(id->pos), n_arg_expected);
        return 1;
    }

    size_t my_size = nametab->size() - nametab->glob_cnt();

    int ret = 0;
    node_t* arg_seq = root->right;
    for (size_t i = 0; i < n_arg_provided; i++)
    {
        ret += EXPR(arg_seq->left);
        INSTRUCTA("pop [BX+%zu]", i + my_size);
        arg_seq = arg_seq->right;
    }
    INSTRUCTA("mov BX BX+%zu", my_size);

    INSTRUCTA("call :%.*s", (int) id->len, src->see(id->pos));
    INSTRUCT("push BX");
    INSTRUCTA("push %zu", my_size);
    INSTRUCT("sub");
    INSTRUCT("pop BX");

    return ret;
}

static int execute_decl_var (node_t* root, stream_t* src, nametable_t* nametab, FILE* asm_fp)
{
    node_t* id = root->left;
    size_t idx = nametab->find_by_name(src->see(id->pos), id->len);
    if (idx != NOT_FOUND)
    {
        SNTXERRA("Redeclaration of %.*s", (int) id->len, src->see(id->pos));
        return 1;
    }
    nametab->add(src->see(id->pos), (int) id->len, VAR, root);

    int ret = 0;
    if (root->right)
    {
        ret = execute_asnt(root, src, nametab, asm_fp);
    }
    return ret;
}

static int execute_decl_func (node_t* root, stream_t* src, nametable_t* nametab, FILE* asm_fp)
{
    node_t* id = root->left->left;
    add_status_t ret = nametab->add(src->see(id->pos), id->len, FUNC, root);
    if (ret == ALREADY_PRESENT)
    {
        SNTXERRA("Redeclaration of %.*s", (int) id->len, src->see(id->pos));
        return 1;
    }

    INSTRUCTA(":%.*s", (int) id->len, src->see(id->pos));
    nametab->enter_scope();
    int loc_vars_ret = REC(root->left->right);
    int body_ret = REC(root->right);
    nametab->exit_scope();

    if (!control_ret(root->right))
    {
        WARNA("Control reaches end of %.*s() without return", (int) id->len, src->see(id->pos));
        INSTRUCT("mov AX 0 \n ret");
    }
    return loc_vars_ret + body_ret;
}

static int execute_asnt (node_t* root, stream_t* src, nametable_t* nametab, FILE* asm_fp)
{
    char* ram_pos = get_ram_location(root->left, src, nametab);
    if (!ram_pos)
    {
        return 1;
    }

    int ret = expr_to_stack(root->right, src, nametab, asm_fp);
    INSTRUCTA("pop %s", ram_pos);
    free(ram_pos);
    return ret;
}

static int expr_to_stack (node_t* root, stream_t* src, nametable_t* nametab, FILE* asm_fp)
{
    if (!root)
        return 0;

    char* pos = nullptr;
    switch (root->type)
    {
    case VAL:
        INSTRUCTA("push %lg", root->key.val);
        return 0;

    case ID:
        pos = get_ram_location(root, src, nametab);
        if (!pos)
            return 1;

        INSTRUCTA("push %s", pos);
        free(pos);
        return 0;

    case OPR:
        return expr_to_stack_opr(root, src, nametab, asm_fp);

    default:
        ERRMSG("opr == <wtf?>");
        return 1;
    }
}

static int expr_to_stack_opr (node_t* root, stream_t* src, nametable_t* nametab, FILE* asm_fp)
{
    int ret = 0;
    if (root->key.opr == CALL)
    {
        ret = translate_call(root, src, nametab, asm_fp);
        INSTRUCT("push AX");
        return ret;
    }

    ret =   expr_to_stack(root->left,  src, nametab, asm_fp) +
            expr_to_stack(root->right, src, nametab, asm_fp);

    switch (root->key.opr)
    {
    case ADD:
        INSTRUCT("add");
        return ret;

    case SUB:
        INSTRUCT("sub");
        return ret;

    case MUL:
        INSTRUCT("mul");
        return ret;

    case DIV:
        INSTRUCT("div");
        return ret;

    case POW:
        INSTRUCT("pow");
        return ret;

    case MIN:
        INSTRUCT("inv");
        return ret;

    case SQRT:
        INSTRUCT("sqrt");
        return ret;

    case LOG:
        INSTRUCT("log");
        return ret;

    case SIN:
        INSTRUCT("sin");
        return ret;

    case COS:
        INSTRUCT("cos");
        return ret;

    case TAN:
        INSTRUCT("tan");
        return ret;

    case COT:
        INSTRUCT("cot");
        return ret;

    default:
        ERRMSGA("opr = <wtf?>, num = %d\n", root->key.opr);
        return ret + 1;
    }
}

static size_t get_argn (node_t* seq)
{
    size_t cnt = 0;

    while (seq)
    {
        cnt++;
        seq = seq->right;
    }
    return cnt;
}
