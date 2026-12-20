typedef int Score;
struct Pair { int first; int second; };

int main() {
    struct Pair item;
    struct Pair *p;
    Score total;
    p = &item;
    item.first = 11;
    p->second = 31;
    total = p->first + item.second;
    print total;
    return 0;
}
