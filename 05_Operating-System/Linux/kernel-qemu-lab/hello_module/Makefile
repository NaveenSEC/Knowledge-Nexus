# Build against the lab kernel: make KDIR=$HOME/kernel-lab/linux
KDIR ?= $(HOME)/kernel-lab/linux
obj-m := hello.o
all:
	$(MAKE) -C $(KDIR) M=$(CURDIR) modules
clean:
	$(MAKE) -C $(KDIR) M=$(CURDIR) clean
