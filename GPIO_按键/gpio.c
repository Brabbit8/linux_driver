/*
@file:gpio.c
@brief:这个是一个gpio按键驱动
@author:lai
@time:2026年12月10日23点11分
*/
#include <linux/module.h>
#include <linux/init.h>
#include <linux/kernel.h>
#include <linux/fs.h>
#include <linux/cdev.h>
#include <linux/uaccess.h>
#include <linux/device.h>
#include <linux/platform_device.h>
#include <linux/of.h>
#include <linux/gpio.h>
#include <linux/errno.h>
#include <linux/string.h>
int key_get_state(struct gpio_desc *gpio);//函数声明
//按键结构体
struct gpio_key {
    dev_t devid;//设备号
    struct cdev cdev;//cdev结构体
    struct class *class;//类
    struct device *device;//设
    int major;//主设备号
    int minor;//次设备号
    struct gpio_desc *desc;//gpio描述符
    int irq;//中断号
    atomic_t key_val;//按键值
};
struct gpio_key gpio_key;
//open函数
static int gpio_key_open(struct inode *inode, struct file *file)
{
    file->private_data = &gpio_key;
    return 0;
}
//read函数
static ssize_t gpio_key_read(struct file *file, char __user *buf, size_t count, loff_t *ppos)
{

}
static int gpio_key_release(struct inode *inode, struct file)
{

}
static struct file_operations gpio_key_fops = {
    .owner = THIS_MODULE,
    .open = gpio_key_open,
    .read = gpio_key_read,
    .release = gpio_key_release,
};

//probe函数
static int gpio_key_probe(struct platform_device *pdev)
{
    gpio_key.desc=gpiod_get(&pdev->dev,NULL, GPIOD_IN);
    if (IS_ERR(gpio_key.desc)) {
        return PTR_ERR(gpio_key.desc);
    }

    *gpio = gpiod;
    return 0;
}
static void gpio_key_remove()
{

}
static const struct of_device_id gpio_key_of_match[] = {
    { .compatible = "my-gpio-key" },
    { /* sentinel */ }
};
MODULE_DEVICE_TABLE(of, gpio_key_of_match);
static struct platform_driver gpio_key_driver = {
    .probe = gpio_key_probe,
    .remove = gpio_key_remove,
    .driver = {
        .name = "gpio_key",
        .of_match_table = gpio_key_of_match,
    },
};
module_platform_driver(gpio_key_driver);
MODULE_LICENSE("GPL");
MODULE_AUTHOR("lai");
MODULE_DESCRIPTION("GPIO Key Driver");
int key_get_state(struct gpio_desc *gpio)
{
    gpio_key.key_val = gpiod_get_value(gpio);

    /* 返回 0=按下，1=松开 */
    return !gpio_key.key_val;
}