#!/usr/bin/make -f

include ../utils/config.mk
objects += tp.o

# make clean qemu DEMO=n : lance une experience provoquant une faute (cf. tp.c)
ifdef DEMO
CFLAGS += -DDEMO=$(DEMO)
endif

# Ce TP a besoin de KVM : QEMU seul ne verifie pas les limites des segments
ifeq ($(shell test -w /dev/kvm && echo ok),ok)
QOPT += -enable-kvm
endif

include ../utils/rules.mk
#-include $(dependencies)
