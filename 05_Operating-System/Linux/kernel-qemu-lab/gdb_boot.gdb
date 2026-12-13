# gdb -x gdb_boot.gdb $HOME/kernel-lab/linux/vmlinux
# (start QEMU first with: ./run_qemu.sh busybox --gdb)
set pagination off
target remote :1234
hbreak start_kernel
continue
bt
break rest_init
continue
bt
break run_init_process
continue
print init_filename
bt
continue
