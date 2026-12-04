
/*
@fiie: gpioled.c
@author: lai
@date: 2026年12月4日12点57分
@detail: gpioled驱动程序
*/
/*
常用的GPIO接口函数：
int gpio_request(unsigned gpio, const char *label);
@brief: 请求一个GPIO资源
@param: gpio: GPIO编号
@param: label: GPIO的名称
@return: 0: 成功, <0: 失败
void gpio_free(unsigned gpio);
@brief: 释放一个GPIO资源
@param: gpio: GPIO编号
@return: 无

int gpio_direction_input(unsigned gpio);
@brief: 设置GPIO为输入
@param: gpio: GPIO编号
@return: 0: 成功, <0: 失败

int gpio_direction_output(unsigned gpio, int value);
@brief: 设置GPIO为输出
@param: gpio: GPIO编号
@param: value: 输出值
@return: 0: 成功, <0: 失败
int gpio_get_value(unsigned gpio);
@brief: 获取GPIO的值
@param: gpio: GPIO编号
@return: GPIO的值, 0或1 
*/
#include <linux/cdev.h>
#include <linux/device.h>
#include <linux/gpio.h>
#include <linux/init.h>
#include <linux/io.h>
#include <linux/kernel.h>
#include <linux/module.h>
#include <linux/of.h>
#include <linux/of_address.h>
#include <linux/gpio/consumer.h>
#include <linux/of_irq.h>
#include <linux/types.h>
#include <linux/uaccess.h>
#include <linux/fs.h> 

#define GPIOLED_CNT 1//设备号个数
#define GPIOLED_NAME "gpioled"//设备名
#define LEDOFF 0//关灯
#define LEDON 1//开灯

/* gpioled设备结构体 */ 
struct gpioled_dev{
    dev_t devid; //设备号
    struct cdev cdev; //cdev
    struct class *class; //类
    struct device *device; //设备
    int major; //主设备号
    int minor; //次设备号
    struct device_node *nd; //设备节点
    int led_gpio; //LED GPIO编号
};
struct gpioled_dev gpioled; //gpioled设备

static int gpioled_open(struct inode *inode, struct file *file)
{
    file->private_data = &gpioled; //设置私有数据
    return 0;
}static ssize_t gpioled_write(struct file *file, const char __user *buf, size_t count, loff_t *ppos)
{
    int retvalue;
    unsigned char databuf[1];
    unsigned char ledstat;
    struct gpioled_dev *dev = file->private_data; //获取设备结构体指针

    retvalue = copy_from_user(databuf, buf, count); //从用户空间拷贝数据到内核空间
    if(retvalue < 0)
    {
        printk("kernel write failed!\r\n");
        return -EFAULT;
    }
    ledstat = databuf[0]; //获取LED状态
    if(ledstat == LEDON) //如果是开灯
    {
        gpio_set_value(dev->led_gpio, 0); //设置GPIO输出低电平，开灯
    }
    else if(ledstat == LEDOFF) //如果是关灯
    {
        gpio_set_value(dev->led_gpio, 1); //设置GPIO输出高电平，关灯
    }
    return 0;
}
static int gpioled_release(struct inode *inode, struct file *file)
{
    return 0;
}
static struct file_operations gpioled_fops = {
    .owner = THIS_MODULE,
    .open = gpioled_open,
    .write = gpioled_write,
    .release = gpioled_release,
};
static int __init gpioled_init(void)
{
    /*
    分配设备号
    */
    int ret = 0;
    gpioled.major = 0; //主设备号为0，表示动态分配
    if(gpioled.major) //如果主设备号不为0，表示静态分配
    {
        gpioled.devid = MKDEV(gpioled.major, 0); //创建设备号
        ret = register_chrdev_region(gpioled.devid, GPIOLED_CNT, GPIOLED_NAME); //注册设备号
    }
    else //如果主设备号为0，表示动态分配
    {
        ret = alloc_chrdev_region(&gpioled.devid, 0, GPIOLED_CNT, GPIOLED_NAME); //动态分配设备号
        gpioled.major = MAJOR(gpioled.devid); //获取主设备号
        gpioled.minor = MINOR(gpioled.devid); //获取次设备号
    }
    if(ret < 0) //如果注册设备号失败
    {
        printk("gpioled chrdev region failed!\r\n");
        goto fail_devid;
    }
    /*
    注册字符设备驱动
    */
    gpioled.cdev.owner = THIS_MODULE; //设置设备的所有者
    cdev_init(&gpioled.cdev, &gpioled_fops); //初始化c
    cdev_add(&gpioled.cdev, gpioled.devid, GPIOLED_CNT); //添加cdev
    if(ret < 0) //如果添加cdev失败
    {
        printk("gpioled cdev add failed!\r\n");
        goto fail_cdev;
    }
    /*
    创建设备类和设备
    */
    gpioled.class = class_create(GPIOLED_NAME); //创建设备类
     if(IS_ERR(gpioled.class)) //如果创建设备类失败
    {
        ret = PTR_ERR(gpioled.class); //获取错误码
        printk("gpioled class create failed!\r\n");
        goto fail_class;
    }
    /*
    创建设备
    */
    gpioled.device = device_create(gpioled.class, NULL, gpioled.devid, NULL, GPIOLED_NAME); //创建设备
    if(IS_ERR(gpioled.device)) //如果创建设备失败
    {
        ret = PTR_ERR(gpioled.device); //获取错误码
        printk("gpioled device create failed!\r\n");
        goto fail_device;
    }
    /*
    获取设备节点
    */
    //1.获取设备树中的gpioled节点，获取失败返回NULL
    gpioled.nd = of_find_node_by_path("/gpioled"); //获取设备节点
    if(gpioled.nd == NULL) //如果获取设备节点失败
    {
        printk("gpioled node not find!\r\n");
        ret = -EINVAL;
        goto fail_node;
    }
    //2.获取设备树中的led-gpio属性，得到LED所使用的GPIO编号
    struct gpio_desc *led_gpio_desc;
    led_gpio_desc = devm_gpiod_get(gpioled.device, "led-gpio", 0); //获取LED GPIO编号
     gpioled.led_gpio =led_gpio_desc ? desc_to_gpio(led_gpio_desc) : -1; //获取LED GPIO编号 
    if(gpioled.led_gpio < 0) //如果获取LED GPIO编号失败
    {
        printk("can't get led-gpio\r\n");
        ret = -EINVAL;
        goto fail_gpio;
    }
    //3.设置GPIO1_IO03为输出，并且输出高电平，默认关闭LED
    ret = gpio_request(gpioled.led_gpio, "led-gpio"); //请求LED GPIO
    if(ret < 0) //如果请求LED GPIO失败
    {
        printk("gpio_request failed!\r\n");
        goto fail_request;
    }
    //4.设置GPIO1_IO03为输出，并且输出高电平，默认关闭LED
    ret = gpio_direction_output(gpioled.led_gpio, 1); //设置LED GPIO为输出，并且输出高电平，默认关闭LED
    if(ret < 0) //如果设置LED GPIO为输出失败
    {
        printk("gpio_direction_output failed!\r\n");
        goto fail_direction;
    }
    printk("gpioled init!\r\n");
    return 0;
fail_direction:
    gpio_free(gpioled.led_gpio); //释放LED GPIO
fail_request:
fail_gpio:
fail_node:
    device_destroy(gpioled.class, gpioled.devid); //销毁设备
fail_device:      
    class_destroy(gpioled.class); //销毁设备类
fail_class:
    cdev_del(&gpioled.cdev); //删除cdev
fail_cdev:
    unregister_chrdev_region(gpioled.devid, GPIOLED_CNT); //注销设备号
fail_devid:
    return ret;
}
static void __exit gpioled_exit(void)
{
    gpio_set_value(gpioled.led_gpio, 1); //关闭LED
    gpio_free(gpioled.led_gpio); //释放LED GPIO
    device_destroy(gpioled.class, gpioled.devid); //销毁设备    
     class_destroy(gpioled.class); //销毁设备类
    cdev_del(&gpioled.cdev); //删除cdev
    unregister_chrdev_region(gpioled.devid, GPIOLED_CNT); //注销设备号
    printk("gpioled exit!\r\n");
}
module_init(gpioled_init);
module_exit(gpioled_exit);
MODULE_LICENSE("GPL");
MODULE_AUTHOR("lai");
MODULE_DESCRIPTION("gpioled driver");
MODULE_ALIAS("gpioled");
