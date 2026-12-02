int main() {
    int a = 10;

    {
        int b = 20;
    }

    a = 30;
    b = 40;

    return a;
}