#include "macro_helper.h"
#include "trans.h"

#define CUR (tokens->see(*pos))
#define NEXT (*pos)++;
#define PRV (*pos)--;
#define CH_OPR(num) (CUR->type == OPR && CUR->key.opr == num)
#define SNTXERR(msg) if (imp == FORCE) {fprintf(stderr, "SNTXERR(%s:%d): " msg "\n\tpos = %zu\n", __FILE__, __LINE__, *pos); err_ocrd = true;} return nullptr;
#define SNTXERR_FORCE(msg) fprintf(stderr, "SNTXERR(%s:%d): " msg "\n\tpos = %zu\n", __FILE__, __LINE__, *pos); err_ocrd = true; return nullptr;

static bool err_ocrd = false;

enum importance_t {
    FORCE,
    SOFT
};

static node_t* copy_armless(node_t* orig);

static node_t* try_Glob     (myvec_t<node_t>* tokens, size_t* pos, importance_t imp = SOFT);
static node_t* try_ID       (myvec_t<node_t>* tokens, size_t* pos, importance_t imp = SOFT);

static node_t* try_Decl_func(myvec_t<node_t>* tokens, size_t* pos, importance_t imp = SOFT);
static node_t* try_Decl_var (myvec_t<node_t>* tokens, size_t* pos, importance_t imp = SOFT);
static node_t* try_Decl_var_basic (myvec_t<node_t>* tokens, size_t* pos, importance_t imp = SOFT);
static node_t* try_Call     (myvec_t<node_t>* tokens, size_t* pos, importance_t imp = SOFT);

static node_t* try_Par_list (myvec_t<node_t>* tokens, size_t* pos, importance_t imp = SOFT);
static node_t* try_Expr_list(myvec_t<node_t>* tokens, size_t* pos, importance_t imp = SOFT);

static node_t* try_Scope    (myvec_t<node_t>* tokens, size_t* pos, importance_t imp = SOFT);
static node_t* try_OPR      (myvec_t<node_t>* tokens, size_t* pos, importance_t imp = SOFT);
static node_t* try_RET      (myvec_t<node_t>* tokens, size_t* pos, importance_t imp = SOFT);
static node_t* try_Asnt     (myvec_t<node_t>* tokens, size_t* pos, importance_t imp = SOFT);
static node_t* try_Print    (myvec_t<node_t>* tokens, size_t* pos, importance_t imp = SOFT);
static node_t* try_Scan     (myvec_t<node_t>* tokens, size_t* pos, importance_t imp = SOFT);
static node_t* try_IF       (myvec_t<node_t>* tokens, size_t* pos, importance_t imp = SOFT);
static node_t* try_WHILE    (myvec_t<node_t>* tokens, size_t* pos, importance_t imp = SOFT);

static node_t* try_Expr     (myvec_t<node_t>* tokens, size_t* pos, importance_t imp = SOFT);
static node_t* try_T        (myvec_t<node_t>* tokens, size_t* pos, importance_t imp = SOFT);
static node_t* try_P        (myvec_t<node_t>* tokens, size_t* pos, importance_t imp = SOFT);
static node_t* try_Num      (myvec_t<node_t>* tokens, size_t* pos, importance_t imp = SOFT);
static node_t* try_Expr_func(myvec_t<node_t>* tokens, size_t* pos, importance_t imp = SOFT);


node_t* build_tree(myvec_t<node_t>* tokens)
{
    size_t pos = 0;
    node_t* root = try_Glob(tokens, &pos, FORCE);

    if (err_ocrd)
    {
        delete_branch(root);
        return nullptr;
    }

    return root;
}

static node_t* try_Glob (myvec_t<node_t>* tokens, size_t* pos, importance_t imp)
{
    node_t* node = nullptr;
    if ((node = try_Decl_func(tokens, pos)))
    {
        node = new_fork(OPR, SEQ, node, try_Glob(tokens, pos, SOFT));
        return node;
    }
    else if ((node = try_Decl_var(tokens, pos)))
    {
        if (!CH_OPR(SEQ))
        {
            delete_branch(node);
            SNTXERR_FORCE("Expected ';'")
        }
        NEXT

        node = new_fork(OPR, SEQ, node, try_Glob(tokens, pos, SOFT));
        return node;
    }
    else
    {
        SNTXERR("Expected global declarations");
    }
}

static node_t* try_ID (myvec_t<node_t>* tokens, size_t* pos, importance_t imp)
{
    if (CUR->type == ID)
    {
        node_t* nd = copy_armless(CUR);
        NEXT
        return nd;
    }
    else
    {
        SNTXERR("Expected ID");
    }
}

static node_t* try_Decl_func (myvec_t<node_t>* tokens, size_t* pos, importance_t imp)
{
    if (!CH_OPR(DECL_FUNC))
    {
        SNTXERR("Expected function declaration")
    }
    node_t* decl = copy_armless(CUR);
    decl->left = new_node(OPR, REFR_FUNC);
    NEXT

    node_t* id = try_ID(tokens, pos, FORCE);
    if (!id)
    {
        delete_branch(decl);
        return nullptr;
    }
    decl->left->left = id;

    if (!CH_OPR(BRKT_OPN))
    {
        delete_branch(decl);
        SNTXERR_FORCE("Expected '('")
    }
    NEXT

    node_t* pars = try_Par_list(tokens, pos, SOFT);
    decl->left->right = pars;

    if (!CH_OPR(BRKT_CLS))
    {
        delete_branch(decl);
        SNTXERR_FORCE("Expected ')'")
    }
    NEXT

    node_t* scope = try_Scope(tokens, pos, FORCE);
    if (!scope)
    {
        delete_branch(decl);
        return nullptr;
    }

    if (scope->left->left)
    {
        move_child(scope, scope->left->left); // gets rid of ;{}
        decl->right = scope;
    }
    else
    {
        delete_branch(scope);
    }

    return decl;
}

static node_t* try_Decl_var (myvec_t<node_t>* tokens, size_t* pos, importance_t imp)
{
    node_t* decl = try_Decl_var_basic(tokens, pos, imp);
    if (!decl)
    {
        delete_branch(decl);
        return nullptr;
    }

    if (CH_OPR(ASNT))
    {
        NEXT
        node_t* expr = try_Expr(tokens, pos, FORCE);

        if (!expr)
        {
            delete_branch(decl);
            return nullptr;
        }

        decl->right = expr;
    }

    return decl;
}

static node_t* try_Decl_var_basic (myvec_t<node_t>* tokens, size_t* pos, importance_t imp)
{
    if (!CH_OPR(DECL_VAR))
    {
        SNTXERR("Expected variable declaration")
    }

    node_t* decl = copy_armless(CUR);
    NEXT

    node_t* id = try_ID(tokens, pos, FORCE);
    if (!id)
    {
        delete_branch(decl);
        return nullptr;
    }

    decl->left = id;

    return decl;
}

static node_t* try_Call (myvec_t<node_t>* tokens, size_t* pos, importance_t imp)
{
    size_t init_pos = *pos;
    node_t* call = new_node(OPR, CALL);

    node_t* id = try_ID(tokens, pos);
    if (!id)
    {
        delete_branch(call);
        SNTXERR("Expected function identificator")
    }

    call->left = id;

    if (!CH_OPR(BRKT_OPN))
    {
        delete_branch(call);
        *pos = init_pos;
        SNTXERR("Expected '('")
    }
    NEXT

    node_t* args = try_Expr_list(tokens, pos, FORCE);
    if (!args)
    {
        delete_branch(args);
        return nullptr;
    }

    call->right = args;

    if (!CH_OPR(BRKT_CLS))
    {
        delete_branch(call);
        SNTXERR_FORCE("Expected ')'")
    }
    NEXT

    return call;
}

static node_t* try_Par_list (myvec_t<node_t>* tokens, size_t* pos, importance_t imp)
{
    node_t* decl = try_Decl_var_basic(tokens, pos, imp);
    if (!decl)
    {
        return nullptr;
    }
    decl = new_fork(OPR, SEQ, decl);
    node_t* root = decl;

    while (CH_OPR(COMMA))
    {
        NEXT
        node_t* ret = try_Decl_var_basic(tokens, pos, FORCE);
        if (!ret)
        {
            delete_branch(decl);
            return nullptr;
        }
        ret = new_fork(OPR, SEQ, ret);
        decl->right = ret;
        decl = ret;
    }
    return root;
}

static node_t* try_Expr_list (myvec_t<node_t>* tokens, size_t* pos, importance_t imp)
{
    node_t* decl = try_Expr(tokens, pos, imp);
    if (!decl)
    {
        return nullptr;
    }
    decl = new_fork(OPR, SEQ, decl);
    node_t* root = decl;

    while (CH_OPR(COMMA))
    {
        NEXT
        node_t* ret = try_Expr(tokens, pos, FORCE);
        if (!ret)
        {
            delete_branch(decl);
            return nullptr;
        }
        ret = new_fork(OPR, SEQ, ret);
        decl->right = ret;
        decl = ret;
    }
    return root;
}

static node_t* try_Scope (myvec_t<node_t>* tokens, size_t* pos, importance_t imp)
{
    if (!CH_OPR(SCOPE_OPN))
    {
        SNTXERR("Expected '{'")
    }
    NEXT

    node_t* opr = nullptr;

    while (true)
    {
        node_t* ret = try_OPR(tokens, pos, SOFT);
        if (!ret)
        {
            if (CH_OPR(SEQ))
            {
                NEXT
                continue;
            }
            else
            {
                break;
            }
        }

        if (!CH_OPR(SEQ))
        {
            delete_branch(opr);
            delete_branch(ret);
            SNTXERR_FORCE("Expected ';'")
        }
        NEXT
        if (opr) ret = new_fork(OPR, SEQ, opr, ret);
        opr = ret;
    }

    if (!CH_OPR(SCOPE_CLS))
    {
        delete_branch(opr);
        SNTXERR_FORCE("Expected '}'")
    }
    NEXT

    opr = new_fork(OPR, SEQ, new_fork(OPR, SCOPE_OPN, opr), new_node(OPR, SCOPE_CLS));
    return opr;
}

static node_t* try_OPR (myvec_t<node_t>* tokens, size_t* pos, importance_t imp)
{
    node_t* opr = nullptr;

    if ((opr = try_RET(tokens, pos)))
    {
        return opr;
    }
    else if ((opr = try_Decl_var(tokens, pos)))
    {
        return opr;
    }
    else if ((opr = try_IF(tokens, pos)))
    {
        return opr;
    }
    else if ((opr = try_WHILE(tokens, pos)))
    {
        return opr;
    }
    else if ((opr = try_Call(tokens, pos)))
    {
        return opr;
    }
    else if ((opr = try_Asnt(tokens, pos)))
    {
        return opr;
    }
    else if ((opr = try_Print(tokens, pos)))
    {
        return opr;
    }
    else if ((opr = try_Scan(tokens, pos)))
    {
        return opr;
    }
    else
    {
        SNTXERR("Expected operator")
    }
}

static node_t* try_RET (myvec_t<node_t>* tokens, size_t* pos, importance_t imp)
{
    if (!CH_OPR(RET))
    {
        SNTXERR("expected 'return'")
    }
    NEXT

    node_t* expr = try_Expr(tokens, pos, FORCE);
    if (!expr)
    {
        return nullptr;
    }
    return new_fork(OPR, RET, expr);
}

static node_t* try_Print (myvec_t<node_t>* tokens, size_t* pos, importance_t imp)
{
    if (!CH_OPR(PRINT))
    {
        SNTXERR("expected 'print'")
    }
    NEXT

    node_t* expr = try_Expr(tokens, pos, FORCE);
    if (!expr)
    {
        return nullptr;
    }
    return new_fork(OPR, PRINT, expr);
}

static node_t* try_Scan (myvec_t<node_t>* tokens, size_t* pos, importance_t imp)
{
    if (!CH_OPR(SCAN))
    {
        SNTXERR("expected 'SCAN'")
    }
    NEXT

    node_t* expr = try_Expr(tokens, pos, FORCE);
    if (!expr)
    {
        return nullptr;
    }
    return new_fork(OPR, SCAN, expr);
}

static node_t* try_Asnt (myvec_t<node_t>* tokens, size_t* pos, importance_t imp)
{
    node_t* id = try_ID(tokens, pos, imp);
    if (!id)
    {
        return nullptr;
    }

    if (!CH_OPR(ASNT))
    {
        delete_branch(id);
        SNTXERR("Expected '='")
    }
    NEXT

    node_t* asnt = new_fork(OPR, ASNT, id);

    node_t* lexpr = try_Expr(tokens, pos, FORCE);
    if (!lexpr)
    {
        delete_branch(asnt);
        return nullptr;
    }

    asnt->right = lexpr;

    return asnt;
}

static node_t* try_IF (myvec_t<node_t>* tokens, size_t* pos, importance_t imp)
{
    if (!CH_OPR(IF_EN))
    {
        SNTXERR("Expected 'if'")
    }
    NEXT

    if (!CH_OPR(BRKT_OPN))
    {
        SNTXERR_FORCE("Expected '('")
    }
    NEXT

    node_t* pred = try_Expr(tokens, pos, FORCE);
    if (!pred)
    {
        return nullptr;
    }

    if (!CH_OPR(BRKT_CLS))
    {
        SNTXERR_FORCE("Expected ')'")
    }
    NEXT

    node_t* scp = try_Scope(tokens, pos, FORCE);
    if (!scp)
    {
        delete_branch(pred);
        return nullptr;
    }

    node_t* opr_if = new_fork(OPR, IF_EN, pred, scp);

    return opr_if;
}

static node_t* try_WHILE (myvec_t<node_t>* tokens, size_t* pos, importance_t imp)
{
    if (!CH_OPR(WHILE_EN))
    {
        SNTXERR("Expected 'while'")
    }
    NEXT

    if (!CH_OPR(BRKT_OPN))
    {
        SNTXERR_FORCE("Expected '('")
    }
    NEXT

    node_t* pred = try_Expr(tokens, pos, FORCE);
    if (!pred)
    {
        return nullptr;
    }

    if (!CH_OPR(BRKT_CLS))
    {
        SNTXERR_FORCE("Expected ')'")
    }
    NEXT

    node_t* scp = try_Scope(tokens, pos, FORCE);
    if (!scp)
    {
        delete_branch(pred);
        return nullptr;
    }

    node_t* opr_while = new_fork(OPR, WHILE_EN, pred, scp);

    return opr_while;
}

static node_t* try_Expr (myvec_t<node_t>* tokens, size_t* pos, importance_t imp)
{
    node_t* exp = try_T(tokens, pos, imp);
    if (!exp)
    {
        return nullptr;
    }

    while (CH_OPR(ADD) || CH_OPR(SUB))
    {
        bool isadd = CH_OPR(ADD);
        NEXT
        node_t* scnd = try_T(tokens, pos, FORCE);
        if (!scnd)
        {
            delete_branch(exp);
            return nullptr;
        }
        if (isadd)
            exp = new_fork(OPR, ADD, exp, scnd);
        else
            exp = new_fork(OPR, SUB, exp, scnd);
    }

    return exp;
}

static node_t* try_T (myvec_t<node_t>* tokens, size_t* pos, importance_t imp)
{
    node_t* exp = try_P(tokens, pos, imp);
    if (!exp)
    {
        return nullptr;
    }

    while (CH_OPR(MUL) || CH_OPR(DIV))
    {
        bool ismul = CH_OPR(MUL);
        NEXT
        node_t* scnd = try_P(tokens, pos, FORCE);
        if (!scnd)
        {
            delete_branch(exp);
            return nullptr;
        }
        if (ismul)
            exp = new_fork(OPR, MUL, exp, scnd);
        else
            exp = new_fork(OPR, DIV, exp, scnd);
    }

    return exp;
}

static node_t* try_P (myvec_t<node_t>* tokens, size_t* pos, importance_t imp)
{
    bool has_min = false;
    if (CH_OPR(MIN))
    {
        NEXT
        has_min = true;
    }

    node_t* body = nullptr;
    if (CH_OPR(BRKT_OPN))
    {
        NEXT
        body = try_Expr(tokens, pos, FORCE);
        if (!body)
        {
            return nullptr;
        }

        if (!CH_OPR(BRKT_CLS))
        {
            delete_branch(body);
            SNTXERR_FORCE("Expected ')'")
        }
        NEXT
    }
    else if (
        (body = try_Num       (tokens, pos, SOFT)) ||
        (body = try_Expr_func (tokens, pos, SOFT)) ||
        (body = try_Call      (tokens, pos, SOFT)) ||
        (body = try_ID        (tokens, pos, SOFT)))
    {
        ;
    }
    else
    {
        SNTXERR("Expected primary expression");
    }

    if (CH_OPR(POW))
    {
        NEXT
        node_t* pow = try_P(tokens, pos, FORCE);
        if (!pow)
        {
            delete_branch(body);
            return nullptr;
        }
        body = new_fork(OPR, POW, body, pow);
    }

    if (has_min)
    {
        body = new_fork(OPR, MIN, body);
    }
    return body;
}

static node_t* try_Expr_func (myvec_t<node_t>* tokens, size_t* pos, importance_t imp)
{
    if (CUR->type != OPR)
        return nullptr;

    switch (CUR->key.opr)
    {
    case SQRT:
    case LOG:
    case SIN:
    case COS:
    case TAN:
    case COT:
        break;

    default:
        SNTXERR("Expected expression function")
    }
    opr_num_t opr = CUR->key.opr;
    NEXT

    if (!CH_OPR(BRKT_OPN))
    {
        SNTXERR_FORCE("Expected '('")
    }
    NEXT

    node_t* arg = try_Expr(tokens, pos, FORCE);
    if (!arg)
    {
        return nullptr;
    }

    if (!CH_OPR(BRKT_CLS))
    {
        delete_branch(arg);
        SNTXERR_FORCE("Expected ')'")
    }
    NEXT

    return new_fork(OPR, opr, arg);
}

static node_t* try_Num (myvec_t<node_t>* tokens, size_t* pos, importance_t imp)
{
    if (CUR->type == VAL)
    {
        node_t* ret = copy_armless(CUR);
        NEXT
        return ret;
    }
    else
    {
        return nullptr;
    }
}

static node_t* copy_armless(node_t* orig)
{
    node_t* copy = copy_node(orig);

    copy->left = nullptr;
    copy->right = nullptr;

    return copy;
}
