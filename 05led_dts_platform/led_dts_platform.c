/*
@file led_dts_platform.c
@brief: LED 驱动程序基于总线设备模型和设备树
@author: lai
@date: 2026年12月4日18点17分
*/
#include <linux/module.h>
#include <linux/platform_device.h>
#include <linux/fs.h>
#include <linux/errno.h>
#include <linux/miscdevice.h>
#include <linux/kernel.h>
#include <linux/major.h>
#include <linux/mutex.h>
#include <linux/proc_fs.h>
#include <linux/seq_file.h>
#include <linux/stat.h>
#include <linux/init.h>
#include <linux/device.h>
#include <linux/tty.h>
#include <linux/kmod.h>
#include <linux/gfp.h>
#include <linux/gpio/consumer.h>
#include <linux/of.h>
#include <linux/cdev.h>  

#define LED_NAME "led_drv"

static dev_t major;               // 主设备号
static struct cdev led_cdev;      // 改为普通结构体，不要用指针，防野指针
static struct class *led_class;   // 类结构体
static struct device *led_device; // 设备结构体
static struct gpio_desc *led_gpio;// GPIO描述符结构体
/*注册驱动函数*/
static int led_drv_open(struct inode *inode, struct file *file)
{
    printk(KERN_INFO "LED device opened\n");
    gpiod_direction_output(led_gpio, 0); // 打开设备时设置 GPIO 为输出并默认关闭 LED
    return 0;
}

static ssize_t led_drv_write(struct file *file,
                         const char __user *buf,
                         size_t count,
                         loff_t *ppos)
{
    int err;
    char status;
    struct inode *inode = file_inode(file);
    int minor = iminor(inode);
    printk(KERN_INFO "LED device write called, minor: %d\n", minor);
   
    gpiod_set_value(led_gpio, status); // 根据写入的状态控制 LED

    return count;
}

static struct file_operations led_drv_fops = {
    .owner = THIS_MODULE,
    .open = led_drv_open,
    .write = led_drv_write,
};
/* platform 驱动 probe 函数 */
static int led_probe(struct platform_device *pdev)
{
    int ret;

    printk(KERN_INFO "LED device probe called\n");

    // 1. 获取 GPIO
    led_gpio = gpiod_get(&pdev->dev, "led", 0);
    if (IS_ERR(led_gpio)) {
        dev_err(&pdev->dev, "Failed to get GPIO for led\n");
        return PTR_ERR(led_gpio);
    }

    // 2. 注册字符设备 (去掉了原来的 if(!pdev->dev.of_node) 限制)
    ret = alloc_chrdev_region(&major, 0, 1, LED_NAME);
    if (ret < 0) {
        printk(KERN_ERR "Failed to allocate char device region\n");
        gpiod_put(led_gpio); // 失败要释放GPIO
        return ret;
    }

    cdev_init(&led_cdev, &led_drv_fops); // 改为传递 &led_cdev
    ret = cdev_add(&led_cdev, major, 1);
    if (ret < 0) {
        printk(KERN_ERR "Failed to add char device\n");
        unregister_chrdev_region(major, 1);
        gpiod_put(led_gpio);
        return ret;
    }

    led_class = class_create(LED_NAME);
    if (IS_ERR(led_class)) {
        printk(KERN_ERR "Failed to create class\n");
        cdev_del(&led_cdev);
        unregister_chrdev_region(major, 1);
        gpiod_put(led_gpio);
        return PTR_ERR(led_class);
    }

    led_device = device_create(led_class, NULL, major, NULL, LED_NAME);
    if (IS_ERR(led_device)) {
        printk(KERN_ERR "Failed to create device\n");
        class_destroy(led_class);
        cdev_del(&led_cdev);
        unregister_chrdev_region(major, 1);
        gpiod_put(led_gpio);
        return PTR_ERR(led_device);
    }

    printk(KERN_INFO "LED device created successfully\n");
    
    return 0; // 【修改3】补上 return 0; 
} // 【修改4】补上函数结束的大括号

static void led_remove(struct platform_device *pdev)
{
    
    device_destroy(led_class, major);
    class_destroy(led_class);
    cdev_del(&led_cdev);
    unregister_chrdev_region(major, 1);
    gpiod_put(led_gpio);  // 释放 GPIO
    // 【修改5】释放申请到的 GPIO
    if (led_gpio) {
        gpiod_put(led_gpio);
    }
    
    printk(KERN_INFO "LED device removed\n");
    // return 0; // 新版内核 remove 函数需要返回 int
}

static const struct of_device_id led_of_match[] = {
    { .compatible = "mycompany,led", },
    {},
};
MODULE_DEVICE_TABLE(of, led_of_match);

static struct platform_driver led_driver = {
    .probe = led_probe,
    .remove = led_remove,
    .driver = {
        .name = LED_NAME,
        .owner = THIS_MODULE,
        .of_match_table = led_of_match,
    },
    // 【修改6】删除了未定义的 .id_table = led_id_table,
};

static int __init led_init(void)
{
    int ret;
    ret = platform_driver_register(&led_driver);
    if (ret) {
        printk(KERN_ERR "Failed to register LED driver: %d\n", ret);
        return ret;
    }
    printk(KERN_INFO "LED driver registered successfully\n");
    return 0;
}

static void __exit led_exit(void)
{
    platform_driver_unregister(&led_driver);
    printk(KERN_INFO "LED driver unregistered\n");
}

module_init(led_init);
module_exit(led_exit);
MODULE_LICENSE("GPL");
MODULE_AUTHOR("lai");
MODULE_DESCRIPTION("A simple LED driver");