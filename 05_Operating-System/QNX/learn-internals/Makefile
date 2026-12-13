# Build the learning programs for the Pi 4 (run after: source ~/qnx800/qnxsdp-env.sh)
CC = qcc -Vgcc_ntoaarch64le
CFLAGS = -O2 -Wall
all: msg_pingpong hello_resmgr
msg_pingpong: msg_pingpong.c ; $(CC) $(CFLAGS) -o $@ $<
hello_resmgr: hello_resmgr.c ; $(CC) $(CFLAGS) -o $@ $<
clean: ; rm -f msg_pingpong hello_resmgr
