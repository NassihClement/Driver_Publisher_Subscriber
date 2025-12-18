# Le nom du fichier .ko final sera 'mon_driver.ko'
obj-m += mon_driver.o

# On dit au kernel que 'mon_driver' est composé de ces deux fichiers :
mon_driver-objs := mon_module.o bibliotheque_kernel.o

# Options de compilation
ccflags-y := -std=gnu99

# Raccourcis pour les chemins
KDIR := /lib/modules/$(shell uname -r)/build
PWD := $(shell pwd)

all:
	make -C $(KDIR) M=$(PWD) modules

clean:
	make -C $(KDIR) M=$(PWD) clean