int add(int x, int y) {
    return x + y;
}

int main() {
    int total = 0;
    int i = 0;

    for (i = 0; i < 3; i++) {
        total += add(i, 1);
    }

    if (total > 0) {
        total = total * 2;
    } else {
        total = 0;
    }

    while (i < 4) {
        i++;
    }

    return total;
}