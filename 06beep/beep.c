/*
@file: beep.c
@brief: 蜂鸣器驱动程序
@version: 1.0
@date: 2026年12月4日13点25分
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

#define BEEP_CNT 1
#define BEEP_NAME "beep"
#define BEEP_OFF 0
#define BEEP_ON 1

/* beep设备结构体 */
struct beep_dev
{
    dev_t devid;            /* 设备号 */
    struct cdev cdev;       /* cdev */
    struct class *class;    /* 类 */
    struct device *device;  /* 设备 */
    int major;              /* 主设备号 */
    int minor;              /* 次设备号 */
    struct device_node *nd; /* 设备节点 */
    int beep_gpio;          /* beep所使用的GPIO编号 */
};
struct beep_dev beep; //beep设备

/*
设备驱动函数
*/
static int beep_open(struct inode *inode, struct file *file)
{
    file->private_data = &beep; //设置私有数据
    return 0;
}
static ssize_t beep_write(struct file *file, const char __user *buf, size_t count, loff_t *ppos)
{
    struct beep_dev *dev = file->private_data; //获取设备结构体指针
    char databuf[1];                            //定义数据缓冲区
    int retvalue;                               //返回值
    retvalue = copy_from_user(databuf, buf, count); //从用户空间拷贝数据到内核空间
    if (retvalue < 0)
    {
        printk("kernel write failed!\r\n");
        return -EFAULT;
    }
    if (databuf[0] == BEEP_ON) //如果是开蜂鸣器
    {
        gpio_set_value(dev->beep_gpio, 1); //设置GPIO输出高电平，开蜂鸣器
    }
    else if (databuf[0] == BEEP_OFF) //如果是关蜂鸣器
    {
        gpio_set_value(dev->beep_gpio, 0); //设置GPIO输出低电平，关蜂鸣器
    }
    return 0;
}
static int beep_release(struct inode *inode, struct file *file)
{
    return 0;
}
static struct file_operations beep_fops = {
    .owner = THIS_MODULE,
    .open = beep_open,
    .write = beep_write,
    .release = beep_release,
};

static int __init beep_init(void)
{
    int ret;
    /*
    1. 注册字符设备驱动
    */
    beep.major = 0; //主设备号为0，表示由系统自动分配
    if (beep.major) //如果指定了主设备号
    {
        beep.devid = MKDEV(beep.major, 0); //构建设备号
        ret = register_chrdev_region(beep.devid, BEEP_CNT, BEEP_NAME); //注册设备号
        if (ret < 0)
        {
            printk("register_chrdev_region failed!\r\n");
            goto fail_devid;
            return ret;
        }
    }
    else //如果没有指定主设备号
    {
        ret = alloc_chrdev_region(&beep.devid, 0, BEEP_CNT, BEEP_NAME); //动态分配设备号
        if (ret < 0)
        {
            printk("alloc_chrdev_region failed!\r\n");
            goto fail_devid;
            return ret;
        }
        beep.major = MAJOR(beep.devid); //获取主设备号
        beep.minor = MINOR(beep.devid); //获取次设备号
    }    printk("beep major=%d,minor=%d\r\n", beep.major, beep.minor); //打印主设备号和次设备号
    /*
    注册字符设备驱动
    */
    beep.cdev.owner = THIS_MODULE; //设置设备的所有者
    cdev_init(&beep.cdev, &beep_fops); //初始化cdev
    ret = cdev_add(&beep.cdev, beep.devid, BEEP_CNT); //添加cdev
    if (ret < 0)
    {
        printk("cdev_add failed!\r\n");
        goto fail_cdev;
        return ret;
    }
    /*
    创建设备节点
    */
    beep.class = class_create(BEEP_NAME); //创建类
    if (IS_ERR(beep.class))
    {
        printk("class_create failed!\r\n");
        goto fail_class;
        return PTR_ERR(beep.class);
    }
    beep.device = device_create(beep.class, NULL, beep.devid, NULL, BEEP_NAME); //创建设备
    if (IS_ERR(beep.device))
    {
        printk("device_create failed!\r\    return PTR_ERR(beep.device);}n");
        goto fail_device;
        return PTR_ERR(beep.device);
    }

    /*
    初始化GPIO
    */
    //1.获取设备树中的beep节点，获取失败返回NULL
    beep.nd = of_find_node_by_path("/beep"); //查找设备节点
    if (beep.nd == NULL)
    {
        printk("find beep node failed!\r\n");
        goto fail_nd;
        return -EINVAL;
    }
    struct gpio_desc *beep_gpio_desc;
    beep_gpio_desc = devm_gpiod_get(beep.device, "beep-gpio", GPIOD_OUT_LOW); //获取GPIO编号，并设置为输出低电平
    beep.beep_gpio = desc_to_gpio(beep_gpio_desc); //获取GPIO编号
    if (beep.beep_gpio < 0)
    {
        printk("get beep_gpio failed!\r\n");
        goto fail_beep_gpio;
        return -EINVAL;
    }
    printk("beep_gpio=%d\r\n", beep.beep_gpio); //打印GPIO编号
    //2.设置GPIO为输出，并且输出低电平，默认关闭蜂鸣器
    ret = gpio_direction_output(beep.beep_gpio, 0); //设置GPIO为输出，并且输出低电平
    if (ret < 0)
    {
        printk("gpio_direction_output failed!\r\n");
        goto fail_gpio_direction_output;
        return ret;
    }
    return 0;
fail_gpio_direction_output:
    device_destroy(beep.class, beep.devid); //销毁设备
fail_beep_gpio: 
    device_destroy(beep.class, beep.devid); //销毁设备
fail_nd:
    device_destroy(beep.class, beep.devid); //销毁设备
fail_device:
    class_destroy(beep.class); //销毁类
fail_class:
    cdev_del(&beep.cdev); //删除cdev
fail_cdev:
    unregister_chrdev_region(beep.devid, BEEP_CNT); //注销设备号
fail_devid:
    return ret;
}

static void __exit beep_exit(void)
{
    gpio_set_value(beep.beep_gpio, 0); //关闭蜂鸣器
    device_destroy(beep.class, beep.devid); //销毁设备
    class_destroy(beep.class); //销毁类
    cdev_del(&beep.cdev); //删除cdev
    unregister_chrdev_region(beep.devid, BEEP_CNT); //注销设备号
}
/* 模块入口和出口 */
module_init(beep_init);
module_exit(beep_exit);
MODULE_LICENSE("GPL");