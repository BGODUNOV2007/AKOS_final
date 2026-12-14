#include "udp.h"
#include <errno.h>
#include <poll.h>
#include <signal.h>
#include <stdarg.h>
#include <stdio.h>
#include <string.h>
#include <sys/random.h>
#include <unistd.h>

// Один процесс обслуживает один логический сеанс. Прикладная команда
// остаётся в памяти до получения подтверждения от сервера.
static int fd = -1;
static uint64_t session, command_no, delivered, ping_no;
static int64_t last_seen, next_ping, next_retry;
static char pending[PAYLOAD_MAX + 1];
static volatile sig_atomic_t interrupted;

static void on_signal(int sig) { (void)sig; interrupted = 1; }

int client_open(const char *ip, const char *port) {
    ssize_t n;
    do n = getrandom(&session, sizeof(session), 0); while (n < 0 && errno == EINTR);
    if (n != (ssize_t)sizeof(session)) return -1;
    if (!session) session = 1;
    fd = udp_open(ip, port, false);
    if (fd >= 0) {
        last_seen = millis();
        struct sigaction action = {.sa_handler = on_signal};
        sigemptyset(&action.sa_mask);
        sigaction(SIGINT, &action, NULL);
        sigaction(SIGTERM, &action, NULL);
    }
    return fd;
}

int client_send(const char *fmt, ...) {
    if (*pending) return -1;
    va_list ap;
    va_start(ap, fmt);
    int n = vsnprintf(pending, sizeof(pending), fmt, ap);
    va_end(ap);
    if (n <= 0 || (size_t)n >= sizeof(pending)) return -1;
    ++command_no;
    next_retry = 0;
    return 0;
}

static void transmit(char kind, uint64_t seq, const char *data) {
    // После исчезновения сервера connected UDP может вернуть ECONNREFUSED.
    // Состояние сеанса меняется только по тайм-ауту или подтверждённому сообщению.
    packet_send(fd, NULL, kind, session, seq, delivered, data);
}

static int receive_until(char *out, size_t cap, int64_t until, bool linger) {
    for (;;) {
        int64_t now = millis();
        if (interrupted) {
            for (int i = 0; i < 3; ++i) transmit('L',0,"");
            return -2;
        }
        if (!linger && now >= last_seen + LEASE_MS) return -1;
        if (now >= until) return 0;
        if (!linger && *pending && now >= next_retry) {
            transmit('Q',command_no,pending);
            next_retry = now + RETRY_MS;
        }
        if (!linger && now >= next_ping) {
            transmit('P',++ping_no,"");
            next_ping = now + HEARTBEAT_MS;
        }
        int64_t remaining = until - now;
        struct pollfd poller = {fd, POLLIN, 0};
        int ready = poll(&poller, 1, remaining < 25 ? (int)remaining : 25);
        if (ready <= 0) {
            if (ready < 0 && errno != EINTR) return -1;
            continue;
        }
        struct packet p;
        if (packet_read(fd, NULL, &p) != 1 || p.session != session ||
            (p.kind != 'D' && p.kind != 'A' && p.kind != 'P')) continue;
        last_seen = millis();
        if (p.ack == command_no) *pending = 0;
        if (p.kind != 'D') continue;
        if (p.seq == delivered + 1 && !linger) {
            size_t len = strlen(p.data);
            if (len >= cap) return -1;
            memcpy(out, p.data, len + 1);
            ++delivered;
            transmit('A',0,"");
            return 1;
        }
        if (p.seq <= delivered) transmit('A',0,"");
    }
}

int client_receive(char *out, size_t cap, int wait_ms) {
    int64_t until = wait_ms < 0 ? INT64_MAX : millis() + wait_ms;
    return receive_until(out, cap, until, false);
}

void client_confirm(void) {
    // Сохраняем сокет ненадолго для повторного ACK, если первый ACK потерялся.
    (void)receive_until(NULL, 0, millis() + 3 * RETRY_MS, true);
}
