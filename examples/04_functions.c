int plus(int a, int b);

int main() {
    print plus(plus(1, 2), 4);
    return 0;
}

int plus(int a, int b) {
    return a + b;
}
