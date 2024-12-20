#include "stream.h"
#include "tree_dumper.h"

int main()
{
    tree_dumper_t dmp;
    dmp.start("dumps");

    node_t* tree = new_fork(OPR, SEQ, new_fork(OPR, ASNT, new_node(ID, 0), new_node(VAL, 5)), new_node(OPR, RET));

    dmp.new_dump(tree);

    delete_branch(tree);
    dmp.end();

    stream_t str;
    str.ctor();

    int a = 10, b = 7;
    char buf[100];
    sprintf(buf, "a - b = %d\n a * b = %d\n", a - b, a * b);
    str.in_str(buf);

    printf("str: %s\n", str.see_cur());

    str.dtor();
    return 0;
}
