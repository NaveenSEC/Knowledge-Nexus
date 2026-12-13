/* hello_resmgr.c - a minimal QNX resource manager: /dev/hello
 *
 * In QNX, drivers and filesystems are normal processes ("resource managers")
 * that register a path with the process manager and answer POSIX messages.
 * This one answers read(): `cat /dev/hello` prints a line.
 *
 * Build:  qcc -Vgcc_ntoaarch64le -O2 -Wall -o hello_resmgr hello_resmgr.c
 * Run:    ./hello_resmgr &          (as root: registering a path needs the pathspace ability)
 * Try:    ls -l /dev/hello ; cat /dev/hello ; pidin -p hello_resmgr threads ; pidin -p hello_resmgr fds
 *
 * Follows the resource-manager skeleton in the QNX Programmer's Guide
 * (dispatch_create, iofunc_func_init, resmgr_attach, dispatch_block/handler).
 * NOT compiled in this repo (needs the QNX SDP).
 */
#include <errno.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/dispatch.h>
#include <sys/iofunc.h>

static resmgr_connect_funcs_t connect_funcs;
static resmgr_io_funcs_t io_funcs;
static iofunc_attr_t attr;
static char text[] = "hello from my QNX resource manager\n";

static int io_read(resmgr_context_t *ctp, io_read_t *msg, RESMGR_OCB_T *ocb)
{
    int status = iofunc_read_verify(ctp, msg, ocb, NULL);
    if (status != EOK) return status;
    if ((msg->i.xtype & _IO_XTYPE_MASK) != _IO_XTYPE_NONE) return ENOSYS;

    size_t len = strlen(text);
    size_t off = (size_t)ocb->offset;
    size_t nbytes = (off < len) ? len - off : 0;          /* bytes left from this offset */
    if (nbytes > msg->i.nbytes) nbytes = msg->i.nbytes;   /* no more than asked for */

    _IO_SET_READ_NBYTES(ctp, nbytes);
    if (nbytes == 0) return _RESMGR_NPARTS(0);            /* end of file */
    SETIOV(ctp->iov, text + off, nbytes);
    ocb->offset += nbytes;
    return _RESMGR_NPARTS(1);
}

int main(void)
{
    dispatch_t *dpp = dispatch_create();
    if (dpp == NULL) { perror("dispatch_create"); return EXIT_FAILURE; }

    iofunc_func_init(_RESMGR_CONNECT_NFUNCS, &connect_funcs, _RESMGR_IO_NFUNCS, &io_funcs);
    io_funcs.read = io_read;                               /* everything else: default handlers */
    iofunc_attr_init(&attr, S_IFNAM | 0444, NULL, NULL);
    attr.nbytes = strlen(text);

    if (resmgr_attach(dpp, NULL, "/dev/hello", _FTYPE_ANY, 0, &connect_funcs, &io_funcs, &attr) == -1) {
        perror("resmgr_attach");
        return EXIT_FAILURE;
    }

    dispatch_context_t *ctp = dispatch_context_alloc(dpp);
    for (;;) {                                             /* wait for a message, handle it, repeat */
        if ((ctp = dispatch_block(ctp)) == NULL) { perror("dispatch_block"); return EXIT_FAILURE; }
        dispatch_handler(ctp);
    }
}
