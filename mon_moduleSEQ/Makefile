# Le nom du fichier .ko final sera 'mon_driver.ko'
obj-m += mon_driver.o

# On dit au kernel que 'mon_driver' est composé de ces deux fichiers :
mon_driver-objs := mon_module.o bibliotheque_kernel.o

# Déterminer l'architecture
ARCH ?= $(shell uname -m)

# Options de compilation compatibles avec plusieurs architectures
ccflags-y := -std=gnu99 -Wall -Wextra

# Raccourcis pour les chemins
KDIR ?= /lib/modules/$(shell uname -r)/build
PWD := $(shell pwd)

# Vérifier que le kernel source est disponible
ifeq ($(wildcard $(KDIR)/Makefile),)
$(error Le répertoire kernel n'existe pas: $(KDIR). Installez linux-headers pour votre architecture)
endif

all:
	@echo "Compilation pour architecture: $(ARCH)"
	make -C $(KDIR) M=$(PWD) modules

clean:
	make -C $(KDIR) M=$(PWD) clean

.PHONY: all clean