# Module kernel
obj-m += piloto_module.o
piloto_module-objs := mon_module.o bibliotheque_kernel.o

KDIR = /lib/modules/$(shell uname -r)/build

# Compile tout (module + programmes userspace)
all: module userspace

# Compiler le module kernel
module:
	make -C $(KDIR) M=$(shell pwd) modules

# Compiler les programmes userspace
userspace: publisher subscriber

publisher: publisher.c
	gcc -o publisher publisher.c -Wall

subscriber: subscriber.c
	gcc -o subscriber subscriber.c -Wall

# Nettoyage
clean:
	make -C $(KDIR) M=$(shell pwd) clean
	rm -f publisher subscriber

.PHONY: all module userspace clean