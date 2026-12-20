/* Compiled by GCC to check Sub_C storage against the independent System V layout. */
struct Box {
    unsigned char mark;
    long total;
    int values[2];
};

union Word {
    int value;
    unsigned char low;
};

int check_layout(struct Box *items, union Word *word)
{
    int valid = items[0].mark == 'R' && items[0].total == 3000000001L &&
        items[1].values[1] == -42 && word->low == 2;

    items[1].total = 17;
    items[1].values[0] = 23;
    word->value = 513;
    return valid;
}
