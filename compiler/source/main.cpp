#include "math.h"
#include "tree_dumper.h"

int main()
{
    tree_dumper dmp;
    dmp.start("dumps");

    node_t* tree = new_fork(OPR, SEQ, new_fork(OPR, ASNT, new_node(ID, 0), new_node(VAL, 5)), new_node(OPR, RET));

    dmp.new_dump(tree);

    delete_branch(tree);
    dmp.end();
    return 0;
}
