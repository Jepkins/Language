#include "runner.h"
#include "trans.h"
#include "lang_nodes.h"
#include "stream.h"
#include "tree_dumper.h"

int compile(const char* source_file, const char* asm_file)
{
    FILE* in_fp = fopen(source_file, "r");
    if (!in_fp)
    {
        ERRMSGA("Could not open file: %s", source_file);
        return BAD_FILES;
    }
    FILE* out_fp = fopen(asm_file, "w");
    if (!out_fp)
    {
        ERRMSGA("Could not open file: %s", asm_file);
        return BAD_FILES;
    }

    tok_tree_t tree;
    tree.ctor();

    tree.source.in_file(in_fp);
    fclose(in_fp);

    if (!tokenize(&tree.source, &tree.tokens))
    {
        ERRMSG("Tokenization failed!");
        fclose(out_fp);
        tree.dtor();
        return BAD_TOKENS;
    }

    tree.root = build_tree(&tree.tokens);

    if (!tree.root)
    {
        ERRMSG("Tree building failed!");
        fclose(out_fp);
        tree.dtor();
        return BAD_TREE;
    }

    tree_dumper_t dmp;
    dmp.start("./dumps");
    dmp.new_dump(&tree); // TEMP
    dmp.end();
//
//     int ret = tree_to_asm(tree.root, out_fp);
    tree.dtor();
    fclose(out_fp);
//
//     return ret;
return 0; // TEMP
}
