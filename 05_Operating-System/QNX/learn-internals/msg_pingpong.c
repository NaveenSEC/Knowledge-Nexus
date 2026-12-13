/* msg_pingpong.c - QNX message passing in one program (server thread + client).
 *
 * What it shows:
 *   - name_attach()/name_open(): a server publishes a name, a client connects
 *   - MsgReceive()/MsgReply() on the server, MsgSend() on the client
 *   - the cost of one send/receive/reply round trip (ClockCycles)
 *   - thread states SEND / RECEIVE / REPLY in `pidin threads` while it runs
 *
 * Build (on the build PC):  qcc -Vgcc_ntoaarch64le -O2 -Wall -o msg_pingpong msg_pingpong.c
 * Run (on the Pi):          ./msg_pingpong 200000      (number of round trips)
 * Priority inheritance demo: on -p 30 ./msg_pingpong 50000000 &   then   pidin -p msg_pingpong threads
 *   -> while serving the client, the server thread runs at the client's priority.
 *
 * Follows the name_attach() server pattern from the QNX Programmer's Guide.
 * NOT compiled in this repo (needs the QNX SDP).
 */
#include <errno.h>
#include <inttypes.h>
#include <pthread.h>
#include <stdio.h>
#include <stdlib.h>
#include <sys/dispatch.h>
#include <sys/neutrino.h>
#include <sys/syspage.h>

#define SERVICE_NAME "kn_pingpong"

typedef struct _pulse msg_header_t;     /* first member: lets the server tell pulses/IO msgs apart */
typedef struct {
    msg_header_t hdr;
    int value;
} my_msg_t;

static void *server(void *arg)
{
    name_attach_t *att = arg;
    my_msg_t msg;

    for (;;) {
        rcvid_t rcvid = MsgReceive(att->chid, &msg, sizeof msg, NULL);
        if (rcvid == -1) { perror("MsgReceive"); break; }
        if (rcvid == 0) {                        /* a pulse, e.g. client disconnected */
            if (msg.hdr.code == _PULSE_CODE_DISCONNECT) ConnectDetach(msg.hdr.scoid);
            continue;
        }
        if (msg.hdr.type == _IO_CONNECT) {       /* name_open() sends this first */
            MsgReply(rcvid, EOK, NULL, 0);
            continue;
        }
        if (msg.hdr.type > _IO_BASE && msg.hdr.type <= _IO_MAX) {
            MsgError(rcvid, ENOSYS);             /* other I/O messages: not supported */
            continue;
        }
        msg.value += 1;                          /* the "work": add one */
        MsgReply(rcvid, EOK, &msg, sizeof msg);
    }
    return NULL;
}

int main(int argc, char *argv[])
{
    long iters = (argc > 1) ? strtol(argv[1], NULL, 10) : 100000;
    name_attach_t *att = name_attach(NULL, SERVICE_NAME, 0);
    if (att == NULL) { perror("name_attach"); return EXIT_FAILURE; }

    pthread_t tid;
    if (pthread_create(&tid, NULL, server, att) != 0) { perror("pthread_create"); return EXIT_FAILURE; }

    int coid = name_open(SERVICE_NAME, 0);
    if (coid == -1) { perror("name_open"); return EXIT_FAILURE; }

    my_msg_t out = { .hdr = { .type = 0x01, .subtype = 0x00 }, .value = 0 }, in;
    uint64_t cps = SYSPAGE_ENTRY(qtime)->cycles_per_sec;
    uint64_t t0 = ClockCycles();
    for (long i = 0; i < iters; i++) {
        if (MsgSend(coid, &out, sizeof out, &in, sizeof in) == -1) { perror("MsgSend"); return EXIT_FAILURE; }
        out.value = in.value;
    }
    uint64_t t1 = ClockCycles();

    double us = (double)(t1 - t0) * 1e6 / (double)cps / (double)iters;
    printf("%ld round trips, final value %d, %.2f us per send/receive/reply\n", iters, out.value, us);
    name_close(coid);
    return EXIT_SUCCESS;
}
