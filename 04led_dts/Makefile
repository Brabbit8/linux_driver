# dts_led 驱动模块 Makefile —— 交叉编译到 i.MX6ULL（ARM）
# 头文件不是靠系统 include 路径，而是靠下面的 $(MAKE) -C $(KDIR) 进入内核源码树解析的。

ifneq ($(KERNELRELEASE),)
# ============ 内核 kbuild 阶段 ============
obj-m := dtsled.o
# 若以后拆成多文件，改成（注意：源文件名不能与模块名 dtsled 同名，否则 obj-m 与 -y 冲突）：
# obj-m := dtsled.o
# dtsled-y := dtsled_driver.o dtsled_hw.o

else
# ============ 外层阶段 ============
KDIR          ?= /home/lai/imx-forge/third_party/linux_mainline
KOUT          ?= /home/lai/imx-forge/out/linux
ARCH          ?= arm
CROSS_COMPILE := /opt/arm-gnu-toolchain/bin/arm-none-linux-gnueabihf-
MODULE_DIR    := $(CURDIR)

.PHONY: all clean app

all:
	$(MAKE) -C $(KDIR) O=$(KOUT) M=$(MODULE_DIR) \
	    ARCH=$(ARCH) CROSS_COMPILE=$(CROSS_COMPILE) modules

clean:
	$(MAKE) -C $(KDIR) O=$(KOUT) M=$(MODULE_DIR) \
	    ARCH=$(ARCH) CROSS_COMPILE=$(CROSS_COMPILE) clean

# 交叉编译用户态测试程序（app/led_test.c 目前是空文件，写好后再执行 make app）
app:
	$(CROSS_COMPILE)gcc -Wall -Wextra -Werror -o app/led_test app/led_test.c

endif
