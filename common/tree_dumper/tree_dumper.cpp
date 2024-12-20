#include <stdio.h>
#include <stdlib.h>
#include <cstring>
#include "tree_dumper.h"
#include "lang_nodes.h"
#include "colors.h"
#include "macro_helper.h"

static char html_filename[] = "/dumps.html";

int tree_dumper_t::start (const char* dump_dir)
{
    if (strnlen(dump_dir, MAX_NAME_LEN) == MAX_NAME_LEN)
    {
        ERRMSG("Too long dump_dir name");
        return -1;
    }
    strcpy(m_root_dir, dump_dir);

    strcpy(m_dot_dir, m_root_dir);
    strcat(m_dot_dir, "/imgs/dots");

    strcpy(m_png_dir, m_root_dir);
    strcat(m_png_dir, "/imgs/pngs");

    char system_call[MAX_NAME_LEN+20] = {};
    sprintf(system_call, "mkdir -p %s", m_root_dir);
    system(system_call);
    sprintf(system_call, "mkdir -p %s", m_png_dir);
    system(system_call);
    sprintf(system_call, "mkdir -p %s", m_dot_dir);
    system(system_call);

    char html_filename_w_path[MAX_NAME_LEN + 20];
    strcpy(html_filename_w_path, m_root_dir);
    strcat(html_filename_w_path, html_filename);
     m_htm_fp = fopen(html_filename_w_path, "w");
    if (! m_htm_fp)
    {
        ERRMSG("Could not open html file");
        return 1;
    }
    fprintf( m_htm_fp,
            "<body style = \"background-color: #ffffffff; margin: 0px;\">\n"
            "<div style = \"margin: 0px; "
            "font-weight: bold; "
            "color: #000000; "
            "font-size: 30; "
            "font-family: Verdana, sans-serif; "
            "width: 100%%;\">\n"
            );

    m_started = true;
    return 0;
}

int tree_dumper_t::new_dump(tok_tree_t* tree, const char reason[], code_position_t from)
{
    if (tree == nullptr || tree->root == nullptr)
    {
        ERRMSG("invalid tree!");
        return -1;
    }
    if (m_started == false)
    {
        ERRMSG("dumping not m_started (try calling tree_dumper_t::start())");
        return -2;
    }

    new_dot(tree);
    new_htm(reason, from);

    fflush(m_htm_fp);
    m_dump_num++;
    return 0;
}

void tree_dumper_t::end()
{
    if (m_started)
    {
        fprintf( m_htm_fp, "</div>\n</body>");
        fclose( m_htm_fp);
    }
    m_started = false;
}

void tree_dumper_t::dot_entries_recoursion(tok_tree_t* tree, node_t* nd, FILE* dot_fp)
{
    if (!nd)
        return;

    dot_entries_recoursion(tree, nd->left,  dot_fp);
    dot_entries_recoursion(tree, nd->right, dot_fp);
    dot_node_entry(tree, nd, dot_fp);
}
void tree_dumper_t::dot_node_entry(tok_tree_t* tree, node_t* nd, FILE* dot_fp)
{
    size_t color = CL_LIGHT_GREEN;

    fprintf(dot_fp, "node%p [shape = circle; fillcolor = \"#%.8lX\"; style=filled; fixedsize = true; width = 1.5; height = 1.2; fontsize = 16; label =\"", nd, color);

    switch (nd->type)
    {
    case VAL:
        fprintf(dot_fp, "val\\n%lg", nd->key.val);
        break;

    case ID:
        fprintf(dot_fp, "id\\n%.*s", static_cast<int>(nd->len), tree->source.see(nd->pos));
        break;

    case OPR:
        fprintf(dot_fp, "opr(%d)\\n", nd->key.opr);
        fprintf(dot_fp, "%s", opr_num_to_name(nd->key.opr));
        break;
    }

    fprintf(dot_fp, "\"];\n");
    if (nd->left)
    {
        color = CL_BLACK;
        fprintf(dot_fp, "node%p -> node%p [color = \"#%.8lX\";];\n", nd, nd->left, color);
    }
    if (nd->right)
    {
        color = CL_BLACK;
        fprintf(dot_fp, "node%p -> node%p [color = \"#%.8lX\";];\n", nd, nd->right, color);
    }
}

int tree_dumper_t::new_dot(tok_tree_t* tree)
{
    char dot_name[MAX_NAME_LEN+20] = {};
    sprintf(dot_name, "%s%4s%lu%4s", m_dot_dir, "/img", m_dump_num, ".dot");
    FILE* dot_fp = fopen(dot_name, "w");
    if (!dot_fp)
    {
        ERRMSG("Failed to open .dot file");
        return 1;
    }
    m_curr_dot_fp = dot_fp;
    char png_name[MAX_NAME_LEN+20] = {};
    sprintf(png_name, "%s%4s%lu%4s", m_png_dir, "/img", m_dump_num, ".png");

    fprintf(dot_fp, "digraph\n{\nrankdir = TB; bgcolor = \"#%.8X\"; ranksep = 0.6;\n", CL_WHITE);

    dot_entries_recoursion(tree, tree->root, dot_fp);

    fprintf(dot_fp, "}\n");
    fclose(dot_fp);
    char syscall[2 * MAX_NAME_LEN + 60] = {};
    sprintf(syscall, "dot %s -Tpng -o %s", dot_name, png_name);
    system(syscall);
    return 0;
}

int tree_dumper_t::new_htm(const char reason[], code_position_t from)
{
    fprintf( m_htm_fp, "<pre style = \"margin-left: 10px; font-size: 20;\">\n");
    fprintf( m_htm_fp, "TREE DUMP (called from %s:%d in function %s, reason: %s, num = %lu)\n",
                       from.file, from.line, from.func, reason, m_dump_num);
    fprintf( m_htm_fp, "</pre>\n");

    char png_name[MAX_NAME_LEN] = {};
    sprintf(png_name, "%s%lu%s", "imgs/pngs/img", m_dump_num, ".png");

    fprintf( m_htm_fp, "<div style = \"overflow:scroll; width: 100%%; height = 60%%;\">\n<img src = %s>\n</div>\n", png_name);
    fprintf( m_htm_fp, "<hr style = \"border: 0px; width: 100%%; height: 6px; color: black; background-color: black;\">\n");
    return 0;
}
