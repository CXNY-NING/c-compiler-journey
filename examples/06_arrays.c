int main() {
    int squares[4], i, total;
    total = 0;
    for (i = 0; i < 4; i++) {
        squares[i] = i * i;
        total = total + squares[i];
    }
    print total;
    return 0;
}
