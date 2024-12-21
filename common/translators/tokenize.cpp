#include <ctype.h>
#include <string.h>
#include "macro_helper.h"
#include "trans.h"

static bool try_comment (stream_t* src);
static bool try_comma   (stream_t* src, myvec_t<node_t>* tokens);
static bool try_log_opr (stream_t* src, myvec_t<node_t>* tokens);
static bool try_arithm  (stream_t* src, myvec_t<node_t>* tokens);
static bool try_expr_func    (stream_t* src, myvec_t<node_t>* tokens);
static bool try_id      (stream_t* src, myvec_t<node_t>* tokens);

int strcmp_nont(const char* s1, const char* s2);

#define SPC src->skip_space();
#define CUR src->cur()
#define CUR_C src->see_cur()
#define FWD(i) src->seek(CUR_SEEK, i)
#define ADD_TOK(tip, kiy, beg, length) \
    do {\
        tokens->pushback({});\
        node_t* top = tokens->see(tokens->size() - 1);\
        top->type = tip;\
        top->pos = beg;\
        top->len = length;\
        switch (tip)\
        {\
        case VAL:\
            top->key.val = kiy;\
            break;\
\
        case ID:\
            top->key.id = (size_t) kiy;\
            break;\
\
        case OPR:\
            top->key.opr = (opr_num_t) kiy;\
            break;\
        }\
    } while(0)

bool tokenize(stream_t* src, myvec_t<node_t>* tokens)
{
    bool has_err = false;

    while (!src->eof())
    {
        SPC

        if (try_log_opr(src, tokens))
        {
            continue;
        }

        if (isalpha(*CUR_C))
        {
            if (try_expr_func(src, tokens))
            {
                continue;
            }
            if (try_id(src, tokens))
            {
                continue;
            }
        }
        else
        {
            if (try_comma(src, tokens))
            {
                continue;
            }
            if (try_comment(src))
            {
                continue;
            }
            if (try_arithm(src, tokens))
            {
                continue;
            }
        }

        if (!src->eof())
        { // FUCK: better debug
            ERRMSGA("ERROR: unknown token: %.5s", src->see_cur());
            has_err = true;
            src->seek(CUR_SEEK, 1);
        }
    }

    ADD_TOK(OPR, STOP, 0, 0);

    if (has_err)
        return false;

    return true;
}

int strcmp_nont(const char* str, const char* patrn)
{
    while (*str != '\0' && *patrn != '\0' && *str == *patrn)
    {
        str++;
        patrn++;
    }
    if (*patrn == '\0')
        return 0;

    return *patrn - *str;
}

static bool try_log_opr (stream_t* src, myvec_t<node_t>* tokens)
{
    bool alpha_start = (isalpha(*CUR_C));

    size_t size = sizeof(log_oprs_list) / sizeof(*log_oprs_list);
    for (size_t i = 0; i < size; i++)
    {
        if (strcmp_nont(CUR_C, log_oprs_list[i].name) == 0)
        {
            size_t len = strlen(log_oprs_list[i].name);
            char* next = (CUR_C + len);
            if (alpha_start && (isalpha(*next) || isdigit(*next)))
            {
                continue;
            }
            ADD_TOK(OPR, log_oprs_list[i].num, CUR, len);
            FWD(len);
            return true;
        }
    }
    return false;
}

static bool try_expr_func (stream_t* src, myvec_t<node_t>* tokens)
{
    size_t size = sizeof(expr_funcs_list) / sizeof(*expr_funcs_list);
    for (size_t i = 0; i < size; i++)
    {
        if (strcmp_nont(CUR_C, expr_funcs_list[i].name) == 0)
        {
            size_t len = strlen(expr_funcs_list[i].name);
            char* next = (CUR_C + len);
            if (isalpha(*next) || isdigit(*next))
            {
                continue;
            }
            ADD_TOK(OPR, expr_funcs_list[i].num, CUR, len);
            FWD(len);
            return true;
        }
    }
    return false;
}

static bool try_id (stream_t* src, myvec_t<node_t>* tokens)
{
    if (!isalpha(*CUR_C))
        return false;

    size_t beg_idx = CUR;
    size_t len = 0;

    while (isalpha(*CUR_C) || isdigit(*CUR_C))
    {
        FWD(1);
        len++;
    }

    if (len == 0)
        return false;

    ADD_TOK(ID, 0, beg_idx, len);

    return true;
}

static bool try_comma (stream_t* src, myvec_t<node_t>* tokens)
{
    if (*CUR_C == ',')
    {
        ADD_TOK(OPR, COMMA, CUR, 1);
        FWD(1);
        return true;
    }

    return false;
}

static bool try_comment (stream_t* src)
{
    if (*CUR_C != '/')
        return false;

    if (*(CUR_C + 1) == '*')
    {
        FWD(2);
        while (*(CUR_C + 1) != '\0' && *CUR_C != '*' && *(CUR_C + 1) != '/')
        {
            FWD(1);
        }
        FWD(2);
        return true;
    }
    if (*(CUR_C + 1) == '/')
    {
        while (*CUR_C != '\0' && *CUR_C != '\n')
        {
            FWD(1);
        }
        return true;
    }

    return false;
}

static bool try_arithm  (stream_t* src, myvec_t<node_t>* tokens)
{
    switch (*CUR_C)
    {
    case '+':
        ADD_TOK(OPR, ADD, CUR, 1);
        FWD(1);
        return true;

    case '-':
        if (tokens->see(tokens->size() - 1)->type != OPR || tokens->see(tokens->size() - 1)->key.opr == BRKT_CLS)
            ADD_TOK(OPR, SUB, CUR, 1);

        else
            ADD_TOK(OPR, MIN, CUR, 1);

        FWD(1);
        return true;

    case '*':
        ADD_TOK(OPR, MUL, CUR, 1);
        FWD(1);
        return true;

    case '/':
        ADD_TOK(OPR, DIV, CUR, 1);
        FWD(1);
        return true;

    case '^':
        ADD_TOK(OPR, POW, CUR, 1);
        FWD(1);
        return true;

    default:
        break;
    }

    char* shifted = {};

    double val = strtod(CUR_C, &shifted);

    if (shifted == CUR_C)
        return false;

    ADD_TOK(VAL, val, CUR, shifted - CUR_C);
    FWD(shifted - CUR_C);

    return true;
}
