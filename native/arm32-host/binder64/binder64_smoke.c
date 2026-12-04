#define _GNU_SOURCE
#include <errno.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/socket.h>
#include <sys/un.h>
#include <unistd.h>
#include "bproto.h"

int main(int argc, char **argv) {
    if (argc != 2) return 2;
    int fd = socket(AF_UNIX, SOCK_SEQPACKET, 0);
    if (fd < 0) { perror("socket"); return 1; }
    struct sockaddr_un sa = { .sun_family = AF_UNIX };
    if (strlen(argv[1]) >= sizeof sa.sun_path) return 2;
    strcpy(sa.sun_path, argv[1]);
    if (connect(fd, (struct sockaddr *)&sa, sizeof sa) < 0) { perror("connect"); return 1; }

    struct c_hello hello = {0};
    hello.h.op = OP_HELLO;
    hello.pid = (uint32_t)getpid();
    hello.tid = hello.pid;
    hello.main = 1;
    hello.pad = hello.pid ^ 0xA32B64u;
    if (send(fd, &hello, sizeof hello, 0) != (ssize_t)sizeof hello) { perror("send hello"); return 1; }

    struct c_hdr read_req = {0};
    read_req.op = OP_READ;
    read_req.flags = F_READ | F_NONBLOCK;
    read_req.read_size = 4096;
    read_req.euid = (uint32_t)geteuid();
    if (send(fd, &read_req, sizeof read_req, 0) != (ssize_t)sizeof read_req) { perror("send read"); return 1; }

    struct d_hdr reply;
    ssize_t n = recv(fd, &reply, sizeof reply, 0);
    if (n != (ssize_t)sizeof reply) {
        fprintf(stderr, "unexpected reply size: %zd (expected %zu)\n", n, sizeof reply);
        return 1;
    }
    if (reply.flags != F_AGAIN || reply.br_size != 0) {
        fprintf(stderr, "unexpected Binder idle response: flags=%u br_size=%u\n", reply.flags, reply.br_size);
        return 1;
    }
    close(fd);
    puts("Binder64 wire smoke test passed: HELLO + nonblocking READ/F_AGAIN");
    return 0;
}
