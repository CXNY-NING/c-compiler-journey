int main() {
    int i, sum;
    sum = 0;
    for (i = 1; i <= 5; i++) {
        if (i == 3) { continue; }
        sum = sum + i;
    }
    print sum;
    do { sum--; } while (sum > 10);
    print sum;
    return 0;
}
