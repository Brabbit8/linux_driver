#include <linux/module.h>
#include <linux/platform_device.h>
#include <linux/init.h>
#include <linux/kernel.h>
static struct resource resource[] = {
    [0] = {
        .start = 0x3F200000, //GPIO寄存器的起始地址
        .end = 0x3F200000 + 0xB4, //GPIO寄存器的结束地址
        .flags = IORESOURCE_MEM, //资源类型为内存映射IO
    },
    [1] = {
        .start = 4, //中断号
        .end = 4,
        .flags = IORESOURCE_IRQ, //资源类型为中断
    },
};
static struct platform_device led_device = {
    .name = "my_led", //设备名称
    .num_resources = ARRAY_SIZE(resource), //设备资源数量
.resource = resource, //设备资源
    .id = -1, //设备ID
};
static int __init led_device_init(void)
{
    return platform_device_register(&led_device); //注册平台设备
}
static void __exit led_device_exit(void)
{
    platform_device_unregister(&led_device); //注销平台设备
}
module_init(led_device_init);
module_exit(led_device_exit);
MODULE_LICENSE("GPL");