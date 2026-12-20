int main() {
    int value, *p;
    value = 8;
    p = &value;
    *p = *p + 1;
    print value;
    return 0;
}
