// SPDX-License-Identifier: GPL-2.0
/* Smallest useful kernel module: prints on load/unload and shows a module parameter. */
#include <linux/module.h>
#include <linux/init.h>
#include <linux/sched.h>

static char *who = "Knowledge Nexus";
module_param(who, charp, 0444);           /* visible in /sys/module/hello/parameters/who */

static int __init hello_init(void)
{
	pr_info("hello: loaded by '%s' (PID %d), hello %s\n", current->comm, current->pid, who);
	return 0;                               /* non-zero would make insmod fail */
}

static void __exit hello_exit(void)
{
	pr_info("hello: unloaded\n");
}

module_init(hello_init);
module_exit(hello_exit);
MODULE_LICENSE("GPL");
MODULE_DESCRIPTION("Knowledge Nexus hello module for the QEMU kernel lab");
