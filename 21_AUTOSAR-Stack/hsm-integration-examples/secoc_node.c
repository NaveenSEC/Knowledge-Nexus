/* secoc_node: two-board SecOC demo for Raspberry Pi / Radxa Dragon Q6A / any Linux.
 *
 *   ./secoc_node tx  can:can0          send a secured "speed" PDU every 100 ms over SocketCAN
 *   ./secoc_node rx  can:can0          receive, verify (MAC + freshness), print PASS/FAIL
 *   ./secoc_node tx  udp:192.168.1.20:5000    same over UDP (Ethernet / Wi-Fi / localhost)
 *   ./secoc_node rx  udp:0.0.0.0:5000
 *   ./secoc_node attack-replay <transport>    capture one frame, replay it 5 times
 *   ./secoc_node attack-tamper <transport>    capture one frame, flip a payload bit, resend
 *   options: -n <count> (default 20 for tx), -nvm <file> (default secoc_<mode>.nvm)
 *
 * Secured PDU on classic CAN (ID 0x123, 8 bytes):
 *   [ speed_hi speed_lo alive ] [ FV LSB ] [ MAC 32 bit ]
 * Keys: LAB KEY compiled in (RFC 4493 sample). A real ECU keeps it in the HSM. */
#ifndef _DEFAULT_SOURCE
#define _DEFAULT_SOURCE
#endif
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <arpa/inet.h>
#include <sys/socket.h>
#include <net/if.h>
#include <sys/ioctl.h>
#include <linux/can.h>
#include <linux/can/raw.h>
#include "MiniSecOC.h"
#include "FvM.h"

#if SECOC_SECURED_LEN != 8
#error "Build secoc_node with -DSECOC_AUTH_PDU_LEN=3u so the secured PDU fits a classic CAN frame"
#endif

#define CAN_ID_SPEED 0x123u

typedef struct { int fd; int isCan; struct sockaddr_in peer; int havePeer; } Link;

static int link_open(Link* l, const char* spec, int server)
{
    memset(l, 0, sizeof *l);
    if (strncmp(spec, "can:", 4) == 0) {
        struct ifreq ifr; struct sockaddr_can addr;
        l->isCan = 1;
        l->fd = socket(PF_CAN, SOCK_RAW, CAN_RAW);
        if (l->fd < 0) { perror("socket(PF_CAN)"); return -1; }
        memset(&ifr, 0, sizeof ifr);
        strncpy(ifr.ifr_name, spec + 4, IFNAMSIZ - 1);
        if (ioctl(l->fd, SIOCGIFINDEX, &ifr) < 0) { perror("SIOCGIFINDEX (is the interface up?)"); return -1; }
        memset(&addr, 0, sizeof addr);
        addr.can_family = AF_CAN; addr.can_ifindex = ifr.ifr_ifindex;
        if (bind(l->fd, (struct sockaddr*)&addr, sizeof addr) < 0) { perror("bind can"); return -1; }
        return 0;
    }
    if (strncmp(spec, "udp:", 4) == 0) {
        char host[64]; const char* colon = strrchr(spec + 4, ':'); size_t hl;
        if (colon == NULL) { fprintf(stderr, "use udp:<ip>:<port>\n"); return -1; }
        hl = (size_t)(colon - (spec + 4)); if (hl >= sizeof host) { return -1; }
        memcpy(host, spec + 4, hl); host[hl] = '\0';
        l->fd = socket(AF_INET, SOCK_DGRAM, 0);
        if (l->fd < 0) { perror("socket(udp)"); return -1; }
        l->peer.sin_family = AF_INET;
        l->peer.sin_port = htons((uint16_t)atoi(colon + 1));
        if (inet_pton(AF_INET, host, &l->peer.sin_addr) != 1) { fprintf(stderr, "bad ip\n"); return -1; }
        if (server) {
            int one = 1; setsockopt(l->fd, SOL_SOCKET, SO_REUSEADDR, &one, sizeof one);
            if (bind(l->fd, (struct sockaddr*)&l->peer, sizeof l->peer) < 0) { perror("bind udp"); return -1; }
        } else { l->havePeer = 1; }
        return 0;
    }
    fprintf(stderr, "transport must be can:<if> or udp:<ip>:<port>\n");
    return -1;
}

static int link_send(Link* l, const uint8 d[8])
{
    if (l->isCan) {
        struct can_frame f; memset(&f, 0, sizeof f);
        f.can_id = CAN_ID_SPEED; f.can_dlc = 8; memcpy(f.data, d, 8);
        return (write(l->fd, &f, sizeof f) == (ssize_t)sizeof f) ? 0 : -1;
    }
    return (sendto(l->fd, d, 8, 0, (struct sockaddr*)&l->peer, sizeof l->peer) == 8) ? 0 : -1;
}

static int link_recv(Link* l, uint8 d[8])
{
    for (;;) {
        if (l->isCan) {
            struct can_frame f;
            if (read(l->fd, &f, sizeof f) != (ssize_t)sizeof f) { return -1; }
            if (f.can_id != CAN_ID_SPEED || f.can_dlc != 8) { continue; }   /* CanIf filtering */
            memcpy(d, f.data, 8); return 0;
        } else {
            struct sockaddr_in from; socklen_t fl = sizeof from;
            if (recvfrom(l->fd, d, 8, 0, (struct sockaddr*)&from, &fl) != 8) { continue; }
            return 0;
        }
    }
}

/* "NvM": persist freshness counters in a file so restarts don't reset them */
static void nvm_load(const char* f)
{
    unsigned long long tx = 0, rx = 0; FILE* fp = fopen(f, "r");
    if (fp != NULL) { if (fscanf(fp, "%llu %llu", &tx, &rx) != 2) { tx = rx = 0; } fclose(fp); }
    FvM_NvMRestore(SECOC_FV_ID_SPEED, (uint64)tx, (uint64)rx);
    printf("NvM restore from %s: tx=%llu rxLatest=%llu\n", f, tx, rx);
}
static void nvm_save(const char* f)
{
    uint64 tx = 0, rx = 0; FILE* fp = fopen(f, "w");
    FvM_NvMGet(SECOC_FV_ID_SPEED, &tx, &rx);
    if (fp != NULL) { fprintf(fp, "%llu %llu\n", (unsigned long long)tx, (unsigned long long)rx); fclose(fp); }
}

static void hex8(const uint8 d[8]) { for (int i = 0; i < 8; i++) printf("%02X ", d[i]); }

int main(int argc, char** argv)
{
    const char* mode; const char* spec; char nvmDefault[64]; const char* nvm = NULL; long count = 20; Link l;
    if (argc < 3) {
        fprintf(stderr, "usage: %s tx|rx|attack-replay|attack-tamper can:<if>|udp:<ip>:<port> [-n N] [-nvm file]\n", argv[0]);
        return 2;
    }
    mode = argv[1]; spec = argv[2];
    for (int i = 3; i + 1 < argc; i += 2) {
        if (strcmp(argv[i], "-n") == 0) { count = atol(argv[i + 1]); }
        else if (strcmp(argv[i], "-nvm") == 0) { nvm = argv[i + 1]; }
    }
    snprintf(nvmDefault, sizeof nvmDefault, "secoc_%s.nvm", mode);
    if (nvm == NULL) { nvm = nvmDefault; }
    setvbuf(stdout, NULL, _IONBF, 0);

    if (strcmp(mode, "tx") == 0) {
        if (link_open(&l, spec, 0) != 0) { return 1; }
        nvm_load(nvm);
        for (long n = 0; n < count; n++) {
            uint16 speed = (uint16)(500 + n);              /* 50.0 km/h + n */
            uint8 pdu[3] = { (uint8)(speed >> 8), (uint8)speed, (uint8)n }, sec[8];
            if (MiniSecOC_Tx(pdu, sec) != E_OK || link_send(&l, sec) != 0) { fprintf(stderr, "tx failed\n"); return 1; }
            nvm_save(nvm);
            printf("TX speed=%u  frame: ", speed); hex8(sec); printf("\n");
            usleep(100000);
        }
        return 0;
    }
    if (strcmp(mode, "rx") == 0) {
        long ok = 0, bad = 0;
        if (link_open(&l, spec, 1) != 0) { return 1; }
        nvm_load(nvm);
        for (;;) {
            uint8 sec[8], pdu[3];
            if (link_recv(&l, sec) != 0) { continue; }
            if (MiniSecOC_Rx(sec, pdu) == E_OK) {
                ok++; nvm_save(nvm);
                printf("RX PASS speed=%u alive=%u  frame: ", (unsigned)((pdu[0] << 8) | pdu[1]), pdu[2]); hex8(sec);
            } else {
                bad++;
                printf("RX FAIL (MAC/freshness) -> dropped, IdsM SEv  frame: "); hex8(sec);
            }
            printf(" [pass=%ld fail=%ld]\n", ok, bad);
        }
    }
    if (strcmp(mode, "attack-replay") == 0 || strcmp(mode, "attack-tamper") == 0) {
        /* For UDP: listen on one port to sniff, resend to the receiver: attack-x udp:<rx-ip>:<rx-port>
         * requires a sniff copy; simplest lab: run on CAN where every node sees every frame. */
        uint8 cap[8]; Link snoop;
        if (strncmp(spec, "can:", 4) != 0) {
            fprintf(stderr, "attack modes need a broadcast bus: use can:<if> (e.g. vcan0 or can0)\n");
            return 1;
        }
        if (link_open(&snoop, spec, 1) != 0) { return 1; }
        printf("waiting for one secured frame to capture...\n");
        if (link_recv(&snoop, cap) != 0) { return 1; }
        printf("captured: "); hex8(cap); printf("\n");
        sleep(1);
        if (strcmp(mode, "attack-tamper") == 0) { cap[1] ^= 0x01u; printf("tampered: "); hex8(cap); printf("\n"); }
        for (int i = 0; i < 5; i++) { link_send(&snoop, cap); usleep(200000); }
        printf("sent 5 forged frames: the receiver should print RX FAIL for each\n");
        return 0;
    }
    fprintf(stderr, "unknown mode %s\n", mode);
    return 2;
}
