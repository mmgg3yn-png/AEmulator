#define _GNU_SOURCE
#include <errno.h>
#include <poll.h>
#include <signal.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/socket.h>
#include <sys/un.h>
#include <unistd.h>
#include "bproto.h"

#define BC_TRANSACTION 0x40406300u
#define BC_REPLY       0x40406301u
#define BC_AEMU_CTX_MGR 0x0000633eu
#define BR_TRANSACTION 0x80407202u
#define BR_REPLY       0x80407203u

static int connect_daemon(const char *path, uint32_t pid, uint32_t key) {
    int fd = socket(AF_UNIX, SOCK_SEQPACKET, 0);
    if (fd < 0) return -1;
    struct sockaddr_un sa = { .sun_family = AF_UNIX };
    if (strlen(path) >= sizeof sa.sun_path) return -1;
    strcpy(sa.sun_path, path);
    if (connect(fd, (struct sockaddr *)&sa, sizeof sa)) return -1;
    struct c_hello h = {0};
    h.h.op = OP_HELLO; h.pid = pid; h.tid = pid; h.main = 1; h.pad = key;
    if (send(fd, &h, sizeof h, 0) != sizeof h) return -1;
    return fd;
}
static int send_ctx_mgr(int fd) {
    struct { struct c_hdr h; uint32_t cmd; } m = {{OP_BCS,0,0,1000}, BC_AEMU_CTX_MGR};
    return send(fd, &m, sizeof m, 0) == sizeof m ? 0 : -1;
}
static int request_read(int fd) {
    struct c_hdr h = {OP_READ, F_READ, 4096, 1000};
    return send(fd, &h, sizeof h, 0) == sizeof h ? 0 : -1;
}
static int receive_packet(int fd, void *buf, size_t cap, size_t *n) {
    struct pollfd p = {fd, POLLIN, 0};
    int r = poll(&p, 1, 3000);
    if (r <= 0) return -1;
    ssize_t got = recv(fd, buf, cap, 0);
    if (got < 0) return -1;
    *n = (size_t)got; return 0;
}
static int send_txn(int fd, uint32_t cmd, uint32_t code, const char *payload, uint32_t flags) {
    struct { struct c_txn h; char data[4]; } m = {0};
    m.h.h.op = OP_TXN; m.h.h.flags = flags; m.h.h.read_size = 4096; m.h.h.euid = 1000;
    m.h.cmd = cmd; m.h.handle = 0; m.h.code = code; m.h.tflags = 0;
    m.h.data_size = 4; memcpy(m.data, payload, 4);
    return send(fd, &m, sizeof m, 0) == sizeof m ? 0 : -1;
}
int main(int argc, char **argv) {
    if (argc != 2) return 2;
    signal(SIGPIPE, SIG_IGN);
    int server = connect_daemon(argv[1], 2002, 0xB1640002u);
    int client = connect_daemon(argv[1], 1001, 0xB1640001u);
    if (server < 0 || client < 0) { perror("connect"); return 1; }
    if (send_ctx_mgr(server) || request_read(server)) { perror("setup"); return 1; }

    if (send_txn(client, BC_TRANSACTION, 0x51u, "PING", F_READ)) { perror("send transaction"); return 1; }
    unsigned char packet[8192]; size_t n = 0;
    if (receive_packet(server, packet, sizeof packet, &n) || n < sizeof(struct d_hdr)) {
        fprintf(stderr, "server did not receive transaction\n"); return 1;
    }
    struct d_hdr *in = (struct d_hdr *)packet;
    size_t in_data = sizeof(*in) + in->br_size;
    if (!(in->flags & F_TXN) || in->cmd != BR_TRANSACTION || in->code != 0x51u ||
        n < in_data + 4 || memcmp(packet + in_data, "PING", 4)) {
        fprintf(stderr, "invalid incoming transaction (flags=%u cmd=%x code=%x size=%zu)\n",
                in->flags, in->cmd, in->code, n); return 1;
    }

    if (send_txn(server, BC_REPLY, 0x51u, "PONG", 0)) { perror("send reply"); return 1; }
    if (receive_packet(client, packet, sizeof packet, &n) || n < sizeof(struct d_hdr)) {
        fprintf(stderr, "client did not receive reply\n"); return 1;
    }
    struct d_hdr *out = (struct d_hdr *)packet;
    size_t out_data = sizeof(*out) + out->br_size;
    if (!(out->flags & F_TXN) || out->cmd != BR_REPLY || out->code != 0x51u ||
        n < out_data + 4 || memcmp(packet + out_data, "PONG", 4)) {
        fprintf(stderr, "invalid reply (flags=%u cmd=%x code=%x size=%zu)\n",
                out->flags, out->cmd, out->code, n); return 1;
    }
    close(client); close(server);
    puts("Binder64 transaction integration passed: context manager, PING transaction, PONG reply");
    return 0;
}
