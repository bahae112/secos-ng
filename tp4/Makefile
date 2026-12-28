#!/usr/bin/make -f

include ../utils/config.mk
objects += tp.o

# make clean qemu DEMO=n : lance une experience provoquant une faute (cf. tp.c)
ifdef DEMO
CFLAGS += -DDEMO=$(DEMO)
endif

include ../utils/rules.mk
#-include $(dependencies)
