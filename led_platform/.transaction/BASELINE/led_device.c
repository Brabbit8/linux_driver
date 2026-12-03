/* 1. 头文件 */
#include <linux/module.h>
#include <linux/platform_device.h>
#include <linux/init.h>
#include <linux/kernel.h>

/* 2. 硬件资源描述 */
static struct resource led_resource[] = {
    {
        .start = 0x0209C000,
        .end = 0x0209CFFF,
        .flags = IORESOURCE_MEM,
    },
};

/* 3. release 回调 */
static void led_device_release(struct device *dev)
{
}

/* 4. platform_device 实例 */
static struct platform_device led_device = {
    .name = "my_led",
    .id = -1,
    .num_resources = ARRAY_SIZE(led_resource),
    .resource = led_resource,
    .dev = {
        .release = led_device_release,
    },
};

/* 5. 模块入口 */
static int __init led_device_init(void)
{
    return platform_device_register(&led_device);
}

/* 6. 模块出口 */
static void __exit led_device_exit(void)
{
    platform_device_unregister(&led_device);
}

/* 7. 模块注册 */
module_init(led_device_init);
module_exit(led_device_exit);

MODULE_LICENSE("GPL");