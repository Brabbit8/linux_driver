ifneq ($(KERNELRELEASE),)
obj-m += key_gpio.o
else

KDIR ?= /home/lai/imx-forge/third_party/linux_mainline
KOUT ?= /home/lai/imx-forge/out/linux
ARCH := arm
CROSS_COMPILE := /opt/arm-gnu-toolchain/bin/arm-none-linux-gnueabihf-
HOSTCC ?= gcc
MODULE_DIR := $(CURDIR)

.PHONY: all modules app clean

all: modules app

modules:
	$(MAKE) -C $(KDIR) O=$(KOUT) M=$(MODULE_DIR) ARCH=$(ARCH) CROSS_COMPILE=$(CROSS_COMPILE) modules

app: app_test

app_test: app.c
	$(CROSS_COMPILE)gcc -Wall -Wextra -O2 -o $@ $<

clean:
	$(MAKE) -C $(KDIR) O=$(KOUT) M=$(MODULE_DIR) ARCH=$(ARCH) CROSS_COMPILE=$(CROSS_COMPILE) clean
	$(RM) app_test

endif
