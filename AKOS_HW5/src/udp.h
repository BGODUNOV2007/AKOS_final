#ifndef RW_UDP_H
#define RW_UDP_H
#include "common.h"
#include <netinet/in.h>

#define RETRY_MS 100
#define HEARTBEAT_MS 250
#define LEASE_MS 2500
#define DRAIN_MS 1800
#define DATAGRAM_MAX 1232
#define HEADER_SIZE 53
#define PAYLOAD_MAX (DATAGRAM_MAX - HEADER_SIZE)

struct packet {
    char kind;
    uint64_t session, seq, ack;
    char data[PAYLOAD_MAX + 1];
};

int udp_open(const char *ip, const char *port, bool server);
bool same_address(const struct sockaddr_in *a, const struct sockaddr_in *b);
int packet_send(int fd, const struct sockaddr_in *to, char kind, uint64_t session,
                uint64_t seq, uint64_t ack, const char *data);
int packet_read(int fd, struct sockaddr_in *from, struct packet *p);

int client_open(const char *ip, const char *port);
int client_send(const char *fmt, ...);
int client_receive(char *out, size_t cap, int wait_ms);
void client_confirm(void);
#endif
