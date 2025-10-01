#include <math.h>
#include <stdint.h>
#include <stdio.h>
#include <termios.h>

#define bksp 8

double x, y, z, t, LSTx;
double n, i, PV, PMT, FV;
double r0, r1, r2, r3, r4, r5, r6, r7, r8, r9;
double stats[6]; // Σx, Σy, Σx², Σy², Σxy, count;
int BEGIN, decimals = 3;
uint8_t prog[100];
int prog_len, prog_step, prog_running;

int get_key()
{
    struct termios t;
    tcgetattr(0, &t);
    t.c_lflag &= ~(ICANON | ECHO);
    tcsetattr(0, TCSANOW, &t);

    int key = getchar();

    tcsetattr(0, TCSANOW, &t);
    return key;
}

void display()
{
    printf("\r\033[K");

    printf("LSTx = %-20.*f n   = %-20.*f\n", decimals, LSTx, decimals, n);
    printf("t    = %-20.*f i   = %-20.*f\n", decimals, t,    decimals, i);
    printf("z    = %-20.*f PV  = %-20.*f\n", decimals, z,    decimals, PV);
    printf("y    = %-20.*f PMT = %-20.*f\n", decimals, y,    decimals, PMT);
    printf("x    = %-20.*f FV  = %-20.*f\n", decimals, x,    decimals, FV);
    printf("\n");

    char *_b = "\x1b[1m";
    char *b_ = "\x1b[0m";

    printf("%sn%s \t %si%s \t %sP%sV \t %sp%sMT \t %sF%sV \t %sC%sHS\n",
            _b, b_, _b, b_, _b, b_, _b, b_, _b, b_, _b, b_);
    printf("%sy%s^x \t 1/%sX%s \t %%%sT%s \t %sA%s%% \t %s%%%s \t %sE%sEX\n",
            _b, b_, _b, b_, _b, b_, _b, b_, _b, b_, _b, b_);
    printf("%sR%s/S \t %sS%sST \t %sr%s↓ \t %sx%s↔y \t CLx %s⌫%s \t %sENTER%s / %sL%sSTx\n",
            _b, b_, _b, b_, _b, b_, _b, b_, _b, b_, _b, b_, _b, b_);
    printf("\n");

    printf("%d", (int)x);
    fflush(stdout);
}

void digit(int typing, int key, int lastkey)
{
    if (typing) {
        x = (x * 10) + key - '0';
    } else {
        if (lastkey != '\n' && lastkey != bksp) {
            t = z;
            z = y;
            y = x;
        }

        x = key - '0';
    }
}

void add()
{
    LSTx = x;
    x = y + x; 
    y = z;
    z = t;
}

void sub()
{
    LSTx = x;
    x = y - x; 
    y = z;
    z = t;
}

void mul()
{
    LSTx = x;
    x = y * x; 
    y = z;
    z = t;
}

void divide()
{
    LSTx = x;
    x = y / x; 
    y = z;
    z = t;
}

void set_n() {
    if (!PV || !FV || n) {
        n = x;
        return;
    }

    double rate = i / 100.0;

    if (PMT == 0) {
        n = log(FV / PV) / log(1 + rate);
    } else {
        double guess_n = 1;
        double f;
        while (1) {
            f = PV * pow(1 + rate, guess_n) +
                PMT * (pow(1 + rate, guess_n) - 1) / rate - FV;
            if (fabs(f) < 1e-6) break;
            guess_n += f > 0 ? -0.01 : 0.01;
        }
        n = guess_n;
    }

    x = n;
}

void set_i() {
    if (!n || !PV || !FV || i) {
        i = x;
        return;
    }

    double guess_i = 0.01;
    double f;
    int iter = 0;

    while (iter++ < 10000) {
        double rate = guess_i;
        if (PMT == 0) {
            f = PV * pow(1 + rate, n) - FV;
        } else {
            f = PV * pow(1 + rate, n) +
                PMT * (pow(1 + rate, n) - 1) / rate - FV;
        }
        double df = n * PV * pow(1 + rate, n - 1);
        if (fabs(f) < 1e-10) break;
        guess_i -= f / df;
    }

    i = guess_i * 100;
    x = i;
}

void set_PV() {
    if (!n || !i || !FV || PV) {
        PV = x;
        return;
    }

    double rate = i / 100.0;

    if (PMT == 0) {
        PV = FV / pow(1 + rate, n);
    } else {
        PV = (FV - PMT * (pow(1 + rate, n) - 1) / rate) / pow(1 + rate, n);
    }

    x = PV;
}

void set_PMT() {
    if (!n || !i || !PV || !FV || PMT) {
        PMT = x;
        return;
    }

    double rate = i / 100.0;

    if (rate == 0) {
        PMT = (FV - PV) / n;
    } else {
        PMT = (FV - PV * pow(1 + rate, n)) * rate / (pow(1 + rate, n) - 1);
    }

    x = PMT;
}

void set_FV() {
    if (!n || !i || !PV || FV) {
        FV = x;
        return;
    }

    double rate = i / 100.0;

    if (PMT == 0) {
        FV = PV * pow(1 + rate, n);
    } else {
        FV = PV * pow(1 + rate, n) + PMT * (pow(1 + rate, n) - 1) / rate;
    }

    x = FV;
}

void CHS() {
    x = -x;
}

void yx() {
    LSTx = x;
    x = pow(y, x);
    y = z;
    z = t;
}

void reciprocal() {
    if (x == 0.0) {
        printf("\rError 0");
        get_key();
        return;
    }
    LSTx = x;
    x = 1.0 / x;
}

void percent_total() {
    if (y != 0.0) x = (x / y) * 100.0;
    else x = 0.0;
}

void delta_percent() {
    if (y != 0.0) x = (x - y) / y * 100.0;
    else x = 0.0;
}

void percent() {
    x = y * x / 100.0;
}

void EEX() {
}

void RS() {
}

void SST() {
}

void r()
{
    double tmp = t;
    t = z;
    z = y;
    y = x;
    x = tmp;
}

void xy()
{
    double tmp = x;
    x = y;
    y = tmp;
}

void CLx()
{
    x = 0;
}

void enter()
{
    t = z;
    z = y;
    y = x;
}

void get_LSTx()
{
    x = LSTx;
}

int main() {
    int key, lastkey, typing = 0;

    printf("Terminal 12-C\n\n");

    while (1) {
        display();

        lastkey = key;
        key = get_key();

        if (key >= '0' && key <= '9')
            digit(typing, key, lastkey);

        else if (key == '+') add();            // +
        else if (key == '-') sub();            // -
        else if (key == '*') mul();            // *
        else if (key == '/') divide();         // /

        else if (key == 'n') set_n();          // n
        else if (key == 'i') set_i();          // i
        else if (key == 'P') set_PV();         // PV
        else if (key == 'p') set_PMT();        // PMT
        else if (key == 'F') set_FV();         // FV
        else if (key == 'C') CHS();            // CHS

        else if (key == 'y') yx();             // y^x
        else if (key == 'X') reciprocal();     // 1/x
        else if (key == 'T') percent_total();  // %T
        else if (key == 'A') delta_percent();  // Δ%
        else if (key == '%') percent();        // %
        else if (key == 'E') EEX();            // EEX

        else if (key == 'R') RS();             // R/S
        else if (key == 'S') SST();            // SST
        else if (key == 'r') r();              // R↓
        else if (key == 'x') xy();             // x<>y
        else if (key == bksp) CLx();           // CLx
        else if (key == '\n') enter();         // ENTER
        else if (key == 'L') get_LSTx();       // LSTx

        if (key >= '0' && key <= '9') typing = 1;
        else typing = 0;

        printf("\r%-50d\033[10A", 0);
    }

    return 0;
}
