#include <stdio.h>
#include <math.h>
#include <cstdlib>
#include <cstring>
#include "lang_nodes.h"
#include "macro_helper.h"

static bool neutral_collapse (node_t* root);
static bool constant_collapse(node_t* root);
static double calculate_skipping_ids(node_t* root);

static bool   factors_collapse     (node_t* root);
static double factors_collapse_rec (node_t* root);

#define IS1(node) (node->type == VAL && node->key.val == 1)
#define IS0(node) (node->type == VAL && node->key.val == 0)

node_t* new_node(node_type_t type, double value)
{
    node_t* nd = (node_t*) calloc(1, sizeof(node_t));
    if (!nd)
    {
        ERRMSG("Allocation error!");
        return nullptr;
    }

    nd->type = type;
    switch (type)
    {
    case VAL:
        nd->key.val = value;
        break;

    case ID:
        nd->key.id = (size_t) value;
        break;

    case OPR:
        nd->key.opr = (opr_num_t) value;
        break;
    }

    return nd;
}

node_t* new_fork(node_type_t type, double value, node_t* left, node_t* right)
{
    node_t* fork = new_node(type, value);
    if (!fork) return nullptr;

    fork->left  = left;
    fork->right = right;

    return fork;
}

void free_node (node_t* node)
{
    if (!node)
        return;

    free(node);
}

int delete_branch(node_t* root)
{
    return postorder_route(root, free_node);
}

node_t* copy_tree(node_t* root)
{
    if (!root)
        return nullptr;

    node_t* new_root = new_node();

    memcpy(new_root, root, sizeof(*root));

    new_root->left  = copy_tree(root->left);
    new_root->right = copy_tree(root->right);

    return new_root;
}

bool move_tree(node_t* dst, node_t* asnt)
{
    if (!dst || !asnt || dst == asnt)
        return false;

    delete_branch(dst->left);
    delete_branch(dst->right);

    memcpy(dst, asnt, sizeof(*asnt));

    free_node(asnt);

    return true;
}

bool swap_tree(node_t* tr1, node_t* tr2)
{
    if (!tr1 || !tr1)
        return false;

    node_t* temp = new_node();

    memcpy(temp, tr1, sizeof(*temp));
    memcpy(tr1,  tr2, sizeof(*temp));
    memcpy(tr2, temp, sizeof(*temp));

    free_node(temp);
    return true;
}

bool move_child(node_t* parent, node_t* child)
{
    if (!parent || !child || parent == child)
        return false;

    node_t* parent_left  = parent->left;
    node_t* parent_right = parent->right;

    memcpy(parent, child, sizeof(*child));

    child->left  = nullptr;
    child->right = nullptr;
    delete_branch(parent_left);
    delete_branch(parent_right);

    return true;
}

bool isleaf(node_t* node)
{
    if (!node)
        return false;

    return !(node->left || node->right);
}

bool isparent(node_t* potential_parent, node_t* potential_child)
{
    if (!potential_parent || !potential_child)
        return false;

    if (potential_parent->left  == potential_child
     || potential_parent->right == potential_child)
    {
        return true;
    }

    return isparent(potential_parent->left,  potential_child)
        || isparent(potential_parent->right, potential_child);
}

void simplify_tree(node_t* root)
{
    if (!root)
        return;

    simplify_tree(root->right);
    simplify_tree(root->left);


    do {
        simplify_tree(root->right);
        simplify_tree(root->left);
    }
    while(constant_collapse(root) || neutral_collapse(root) || factors_collapse(root));
}

static bool neutral_collapse (node_t* root)
{
    if (!root || root->type != OPR)
        return false;

    switch (root->key.opr)
    {
    case ADD:
        if (IS0(root->left))
        {
            move_child(root, root->right);
            return true;
        }
        if (IS0(root->right))
        {
            move_child(root, root->left);
            return true;
        }
        if (root->right->type == OPR && root->right->key.opr == MIN)
        {
            root->key.opr = SUB;
            move_child(root->right, root->right->left);
            return true;
        }
        return false;

    case SUB:
        if (IS0(root->right))
        {
            move_child(root, root->left);
            return true;
        }
        if (IS0(root->left))
        {
            free_node(root->left);
            root->key.opr = MIN;
            root->left = root->right;
            root->right = nullptr;
            return true;
        }
        if (root->right->type == OPR && root->right->key.opr == MIN)
        {
            root->key.opr = ADD;
            move_child(root->right, root->right->left);
            return true;
        }
        return false;

    case MUL:
        if (IS1(root->left))
        {
            move_child(root, root->right);
            return true;
        }
        if (IS1(root->right))
        {
            move_child(root, root->left);
            return true;
        }
        if (IS0(root->left) || IS0(root->right))
        {
            move_tree(root, new_node(VAL, 0));
            return true;
        }
        if (root->right->type == VAL && root->right->key.val == -1)
        {
            root->key.opr = MIN;
            free_node(root->right);
            root->right = nullptr;
            return true;
        }
        if (root->left->type == VAL && root->left->key.val == -1)
        {
            root->key.opr = MIN;
            move_tree(root->left, root->right);
            root->right = nullptr;
            return true;
        }
        return false;

    case DIV:
        if (IS0(root->left))
        {
            move_tree(root, new_node(VAL, 0));
            return true;
        }
        if (IS1(root->right))
        {
            move_child(root, root->left);
            return true;
        }
        return false;

    case POW:
        if (IS1(root->right))
        {
            move_child(root, root->left);
            return true;
        }
        if (IS0(root->right) || IS1(root->left))
        {
            move_tree(root, new_node(VAL, 1));
            return true;
        }
        if (IS0(root->left))
        {
            move_tree(root, new_node(VAL, 0));
            return true;
        }
        return false;

    case MIN:
        if (IS0(root->left))
        {
            move_child(root, root->left);
            return true;
        }
        if (root->left->type == OPR && root->left->key.opr == MIN)
        {
            move_child(root, root->left->left);
        }
        return false;

    default:
        return false;
    }
}

static bool constant_collapse(node_t* root)
{
    if (!root || isleaf(root))
        return false;

    double val = calculate_skipping_ids(root);

    if (isnan(val))
        return false;

    move_tree(root, new_node(VAL, val));

    return true;
}

static double calculate_skipping_ids(node_t* expr)
{
    if (!expr)
        return NAN;

    if (expr->type == VAL)
        return expr->key.val;

    if (expr->type == ID)
        return NAN;

    switch (expr->key.opr)
    {
    case ADD:
        return calculate_skipping_ids(expr->left) + calculate_skipping_ids(expr->right);

    case SUB:
        return calculate_skipping_ids(expr->left) - calculate_skipping_ids(expr->right);

    case MUL:
        return calculate_skipping_ids(expr->left) * calculate_skipping_ids(expr->right);

    case DIV:
        return calculate_skipping_ids(expr->left) / calculate_skipping_ids(expr->right);

    case POW:
        return std::pow(calculate_skipping_ids(expr->left), calculate_skipping_ids(expr->right));

    case MIN:
        return - calculate_skipping_ids(expr->left);

    case SQRT:
        return std::sqrt(calculate_skipping_ids(expr->left));

    case LOG:
        return std::log(calculate_skipping_ids(expr->left));

    case SIN:
        return std::sin(calculate_skipping_ids(expr->left));

    case COS:
        return std::cos(calculate_skipping_ids(expr->left));

    case TAN:
        return std::tan(calculate_skipping_ids(expr->left));

    case COT:
        return 1/std::tan(calculate_skipping_ids(expr->left));

    default:
        return NAN;
    }
}

static bool factors_collapse (node_t* root)
{
    if (!root || isleaf(root))
        return false;

    if (root->type != OPR || (root->key.opr != MUL && root->key.opr != DIV))
        return false;

    opr_num_t opr = root->key.opr;
    node_t* left = root->left;
    node_t* right = root->right;

    double fact = NAN;
    bool fact_got = false;

    double factr = factors_collapse_rec (right);

    if (isnan(factr))
    {
        if (left->type == VAL)
            return false;
    }
    else
    {
        fact_got = true;

        if (right->type == VAL)
        {
            right->key.val = 1;
        }

        if (opr == MUL)
        {
            fact = factr;
        }
        else // is DIV
        {
            fact = 1 / factr;
        }
    }

    double factl = factors_collapse_rec (left);

    if (!isnan(factl))
    {
        if (fact_got)
        {
            fact *= factl;
        }
        else
        {
            fact_got = true;
            fact = factl;
        }
    }

    if (!fact_got)
        return false;

    if (left->type == VAL)
    {
        left->key.val = fact;
        return true;
    }

    node_t* fork = new_fork(OPR, MUL, new_node(VAL, fact), new_node());
    memcpy(fork->right, root, sizeof(*root));

    memcpy(root, fork, sizeof(*fork));
    free_node(fork);

    return true;
}

static double factors_collapse_rec (node_t* root)
{
    if (!root)
        return NAN;

    if (root->type == VAL)
        return root->key.val;

    if (root->type != OPR || (root->key.opr != MUL && root->key.opr != DIV && root->key.opr != MIN))
        return NAN;

    opr_num_t opr = root->key.opr;
    node_t*  left = root->left;
    node_t* right = root->right;

    if (root->key.opr == MIN)
    {
        move_child(root, left);

        double ret = factors_collapse_rec (root);

        if (isnan(ret))
        {
            return -1;
        }
        else
        {
            if (root->type == VAL)
            {
                root->key.val = 1;
            }
            return -ret;
        }
    }

    double fact = NAN;
    bool fact_got = false;

    double factl = factors_collapse_rec (left);

    if (factl == 1 && left->type == VAL)
    {
        factl = NAN;
    }

    if (!isnan(factl))
    {
        if (left->type == VAL)
        {
            left->key.val = 1;
        }

        fact = factl;
        fact_got = true;
    }

    double factr = factors_collapse_rec (right);

    if (!isnan(factr))
    {
        if (right->type == VAL)
            right->key.val = 1;

        if (opr == MUL)
        {
            if (fact_got)
            {
                fact *= factr;
            }
            else
            {
                fact = factr;
            }
        }
        else // is DIV
        {
            if (fact_got)
            {
                fact /= factr;
            }
            else
            {
                fact = factr;
            }
        }
    }

    return fact;
}

const char* opr_num_to_name(opr_num_t num)
{
    switch (num)
    {
    case ADD:
        return "+";

    case SUB:
        return "-";

    case MUL:
        return "*";

    case DIV:
        return "/";

    case MIN:
        return "-";

    case POW:
        return "^";

    default:
        break;
    }

    int func_size = (int) (sizeof(expr_funcs_list) / sizeof(*expr_funcs_list));

    for (int i = 0; i < func_size; i++)
    {
        if (expr_funcs_list[i].num == num)
        {
            return expr_funcs_list[i].name;
        }
    }

    int log_size = (int) (sizeof(log_oprs_list) / sizeof(*log_oprs_list));

    for (int i = 0; i < log_size; i++)
    {
        if (log_oprs_list[i].num == num)
        {
            return log_oprs_list[i].name;
        }
    }

    return "";
}

opr_num_t opr_name_to_num(const char* name)
{
    if (!name)
    {
        ERRMSG("name == nullptr!");
        return UNKNOWN_OPR;
    }

    int func_size = (int) (sizeof(expr_funcs_list) / sizeof(*expr_funcs_list));

    for (int i = 0; i < func_size; i++)
    {
        if (strcmp(expr_funcs_list[i].name, name) == 0)
        {
            return expr_funcs_list[i].num;
        }
    }

    int log_size = (int) (sizeof(log_oprs_list) / sizeof(*log_oprs_list));

    for (int i = 0; i < log_size; i++)
    {
        if (strcmp(log_oprs_list[i].name, name) == 0)
        {
            return log_oprs_list[i].num;
        }
    }

    return UNKNOWN_OPR;
}


int preorder_route (node_t* root, void (*node_operation) (node_t*))
{
    if (!root)
        return 0;

    int ret = 1;
    node_operation(root);
    ret += preorder_route(root->left,  node_operation);
    ret += preorder_route(root->right, node_operation);
    return ret;
}

int inorder_route (node_t* root, void (*node_operation) (node_t*))
{
    if (!root)
        return 0;

    int ret = 1;
    ret += inorder_route(root->left,  node_operation);
    node_operation(root);
    ret += inorder_route(root->right, node_operation);
    return ret;
}

int postorder_route (node_t* root, void (*node_operation) (node_t*))
{
    if (!root)
        return 0;

    int ret = 1;
    ret += postorder_route(root->left,  node_operation);
    ret += postorder_route(root->right, node_operation);
    node_operation(root);
    return ret;
}
