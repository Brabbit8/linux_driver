/* 1. 头文件 */
#include <linux/module.h>
#include <linux/platform_device.h>
#include <linux/fs.h>
#include <linux/cdev.h>
#include <linux/device.h>
#include <linux/kernel.h>
#include <linux/init.h>

/* 2. 宏定义 */
#define LED_NAME "my_led"

/* 3. 设备相关变量 / 结构体 */
static dev_t led_devno;
static struct cdev led_cdev;
static struct class *led_class;
static struct device *led_device;

/* 4. file_operations 回调函数 */
static int led_open(struct inode *inode, struct file *file)
{
    /* open 逻辑 */
    return 0;
}

static ssize_t led_write(struct file *file,
                         const char __user *buf,
                         size_t count,
                         loff_t *ppos)
{
    /* write 逻辑 */
    return count;
}

/* 5. file_operations 结构体 */
static const struct file_operations led_fops = {
    .owner = THIS_MODULE,
    .open = led_open,
    .write = led_write,
};

/* 6. probe 函数 */
static int led_probe(struct platform_device *pdev)
{
    /* 获取硬件资源 */
    /* 注册字符设备 */
    /* 创建 class 和 device */
    return 0;
}

/* 7. remove 函数 */
static int led_remove(struct platform_device *pdev)
{
    /* 清理 probe 中申请的资源 */
    return 0;
}

/* 8. platform_driver 结构体 */
static struct platform_driver led_driver = {
    .probe = led_probe,
    .remove = led_remove,
    .driver = {
        .name = LED_NAME,
    },
};

/* 9. 模块入口和出口 */
static int __init led_driver_init(void)
{
    return platform_driver_register(&led_driver);
}

static void __exit led_driver_exit(void)
{
    platform_driver_unregister(&led_driver);
}

module_init(led_driver_init);
module_exit(led_driver_exit);

/* 10. 模块信息 */
MODULE_LICENSE("GPL");
MODULE_DESCRIPTION("i.MX6ULL LED platform driver");