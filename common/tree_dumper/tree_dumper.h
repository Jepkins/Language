#ifndef TREE_DUMPER_H
#define TREE_DUMPER_H

#include <stdio.h>
#include "lang_nodes.h"
#include "macro_helper.h"

#define MAX_NAME_LEN 100
class tree_dumper_t {
public:
    int start (const char* dump_dir);
    int new_dump (node_t* root, const char reason[] = "unknown", code_position_t from = {});
    void end();
private:
    int new_htm(const char reason[], code_position_t from);
    int new_dot(node_t* node);
    void dot_node_entry(node_t* nd, FILE* dot_fp);
    void dot_entries_recoursion(node_t* nd, FILE* dot_fp);
    char m_root_dir[MAX_NAME_LEN]{};
    char m_dot_dir [MAX_NAME_LEN]{};
    char m_png_dir [MAX_NAME_LEN]{};
    FILE*  m_htm_fp      {nullptr};
    FILE*  m_curr_dot_fp {nullptr};
    size_t m_dump_num {0};
    bool m_started    {false};
};
#endif // TREE_DUMPER_H
