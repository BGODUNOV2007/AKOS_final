#include "common.h"
#include <arpa/inet.h>
#include <errno.h>
#include <limits.h>
#include <stdarg.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/socket.h>
#include <time.h>
#include <unistd.h>

bool number(const char *s, int lo, int hi, int *out) {
    char *end;
    if (!s || *s < '0' || *s > '9') return false;
    errno = 0;
    long val = strtol(s, &end, 10);
    if (errno || *end || val < lo || val > hi) return false;
    *out = (int)val;
    return true;
}

int split(char *s, char **words, int cap) {
    char *save = NULL;
    int n = 0;
    for (char *w = strtok_r(s, " \t\r", &save); w; w = strtok_r(NULL, " \t\r", &save)) {
        if (n == cap) return -1;
        words[n++] = w;
    }
    return n;
}

uint64_t fibonacci(int n) {
    uint64_t a = 0, b = 1;
    for (int i = 2; i <= n; ++i) {
        uint64_t next = a + b;
        a = b;
        b = next;
    }
    return n ? b : 0;
}

int64_t millis(void) {
    struct timespec t;
    clock_gettime(CLOCK_MONOTONIC, &t);
    return (int64_t)t.tv_sec * 1000 + t.tv_nsec / 1000000;
}

