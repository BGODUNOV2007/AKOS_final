#include "udp.h"
#include <arpa/inet.h>
#include <errno.h>
#include <inttypes.h>
#include <stdio.h>
#include <string.h>
#include <sys/socket.h>
#include <unistd.h>

int udp_open(const char *ip, const char *port, bool server) {
    int n;
    struct sockaddr_in address = {.sin_family = AF_INET};
    if (!number(port, 1, 65535, &n) || inet_pton(AF_INET, ip, &address.sin_addr) != 1) {
        errno = EINVAL;
        return -1;
    }
    address.sin_port = htons((uint16_t)n);
    int fd = socket(AF_INET, SOCK_DGRAM | SOCK_NONBLOCK, 0);
    if (fd < 0) return -1;
    int rc = server ? bind(fd, (struct sockaddr *)&address, sizeof(address))
                    : connect(fd, (struct sockaddr *)&address, sizeof(address));
    if (rc == 0) return fd;
    int saved = errno;
    close(fd);
    errno = saved;
    return -1;
}

bool same_address(const struct sockaddr_in *a, const struct sockaddr_in *b) {
    return a->sin_addr.s_addr == b->sin_addr.s_addr && a->sin_port == b->sin_port;
}

int packet_send(int fd, const struct sockaddr_in *to, char kind, uint64_t session,
                uint64_t seq, uint64_t ack, const char *data) {
    char wire[DATAGRAM_MAX + 1];
    int n = snprintf(wire, sizeof(wire), "%c %016" PRIx64 " %016" PRIx64 " %016" PRIx64 " %s",
                     kind, session, seq, ack, data);
    if (n < HEADER_SIZE || n > DATAGRAM_MAX) return -1;
    ssize_t sent = sendto(fd, wire, (size_t)n, MSG_NOSIGNAL,
                          to ? (const struct sockaddr *)to : NULL, to ? sizeof(*to) : 0);
    return sent == n ? 0 : -1;
}

static bool hex16(const char *s, uint64_t *value) {
    *value = 0;
    for (int i = 0; i < 16; ++i) {
        unsigned char c = (unsigned char)s[i];
        unsigned digit;
        if (c >= '0' && c <= '9') digit = c - '0';
        else if (c >= 'a' && c <= 'f') digit = c - 'a' + 10;
        else return false;
        *value = (*value << 4) | digit;
    }
    return true;
}

int packet_read(int fd, struct sockaddr_in *from, struct packet *p) {
    char wire[DATAGRAM_MAX];
    socklen_t len = sizeof(*from);
    ssize_t n = recvfrom(fd, wire, sizeof(wire), MSG_TRUNC,
                         from ? (struct sockaddr *)from : NULL, from ? &len : NULL);
    if (n < 0) return -1;
    if (n < HEADER_SIZE || n > DATAGRAM_MAX || wire[1] != ' ' ||
        wire[18] != ' ' || wire[35] != ' ' || wire[52] != ' ' ||
        !hex16(wire + 2, &p->session) || !p->session ||
        !hex16(wire + 19, &p->seq) || !hex16(wire + 36, &p->ack)) return 0;
    size_t size = (size_t)n - HEADER_SIZE;
    const char *body = wire + HEADER_SIZE;
    if (memchr(body, 0, size) || memchr(body, '\n', size) || memchr(body, '\r', size)) return 0;
    p->kind = wire[0];
    memcpy(p->data, body, size);
    p->data[size] = 0;
    return 1;
}
