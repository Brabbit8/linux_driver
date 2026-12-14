/* 
@file:ap3216c_i2c.c
@brief:这是基于i2c的ap3216c驱动文件
@author:lai
@date:2026年12月14日15点36分
*/
/*
adapter和algor是i2c核心提供的,如果是原厂工程师才用写,就是用来让这个芯片能够使用i2c通信
i2c_driver:描述一个i2c设备驱动
i2c_client:描述一个i2c一个具体设备
i2c_adapter:描述一个i2c控制器
i2c_algorithm:描述一个i2c控制器的通信方法


*/ 
#include "ap3216c_hw.h"
#include <linux/cdev.h>
#include <linux/device.h>
#include <linux/fs.h>
#include <linux/i2c.h>
#include <linux/module.h>
#include <linux/printk.h>
#include <linux/uaccess.h>
/*宏定义 */
static const char* AP3216C_NAME = "ap3216c";
static const uint8_t AP3216C_CNT = 1;
/*
@brief:ap3216c设备结构体
@param hw_ctx:硬件上下文
@param devid:设备号
@param cdev:字符设备
@param cls:类
@param dev:设备 
*/
struct ap3216c_dev {
    struct ap3216c_hw_ctx hw_ctx;  
    dev_t devid;
    struct cdev cdev;
    struct class* cls;
    struct device* dev;
};
/*
@brief:打开设备
@param inode:inode
@param filp:文件指针
@return:0成功，其他失败
*/
static int ap3216c_open(struct inode* inode, struct file* filp)
{
    struct ap3216c_dev* dev = container_of(inode->i_cdev, struct ap3216c_dev, cdev);
    filp->private_data = dev;
    return 0;
}
/*
@brief:释放设备
@param inode:inode
@param filp:文件指针
@return:0成功，其他失败
*/
static ssize_t ap3216c_read(struct file* filp, char __user* buf, size_t cnt, loff_t* off)
{
    struct ap3216c_dev* dev = filp->private_data;
    unsigned short data[3];
    ap3216c_hw_readdata(&dev->hw_ctx);
    data[0] = dev->hw_ctx.ir;//光强
    data[1] = dev->hw_ctx.als;//环境光强度
    data[2] = dev->hw_ctx.ps;//接近距离
    //检验长度
    if (cnt > sizeof(data)) {
        cnt = sizeof(data);
    }
    if (copy_to_user(buf, data, cnt)) {
        pr_warn("ap3216c: failed to copy sample to user\n");
        return -EFAULT;
    }
    return cnt;
}
/*
@brief:读设备
@param filp:文件指针
@param buf:用户缓冲区
@param cnt:读取长度
@param off:偏移量
@return:读取长度，其他失败
*/
static int ap3216c_release(struct inode* inode, struct file* filp) {
    return 0;
}
static struct  file_operations ap3216c_fops = 
{
    .owner = THIS_MODULE,
    .open = ap3216c_open,
    .read = ap3216c_read,
    .release = ap3216c_release,
};
/*
@brief:匹配设备树后调用
@param client:i2c客户端(直接通过匹配设备树获取)
@return:0成功，其他失败
*/
static int ap3216c_probe(struct i2c_client* client)
{
    int ret;
    struct ap3216c_dev* dev;
    dev = devm_kzalloc(&client->dev, sizeof(*dev), GFP_KERNEL);
    if (!dev) {
        return -ENOMEM;
    }
    //初始化硬件
    ret=ap3216c_hw_init(client,&dev->hw_ctx);
    if (ret) {
        dev_err(&client->dev, "failed to init ap3216c hardware: %d\n", ret);
        return ret;
    }
    //分配设备号
    ret = alloc_chrdev_region(&dev->devid, 0, AP3216C_CNT, AP3216C_NAME);
    ret = alloc_chrdev_region(&dev->devid, 0, AP3216C_CNT, AP3216C_NAME);
    if (ret < 0) {
        dev_err(&client->dev, "failed to alloc chrdev region: %d\n", ret);
        goto err_hw;
    }
    //注册字符设备
    cdev_init(&dev->cdev, &ap3216c_fops);
    ret = cdev_add(&dev->cdev, dev->devid, AP3216C_CNT);
    if (ret < 0) {
        dev_err(&client->dev, "failed to add cdev: %d\n", ret);
        goto err_region;
    }
    //创建设备类
    dev->cls = class_create(AP3216C_NAME);
    if (IS_ERR(dev->cls)) {
        ret = PTR_ERR(dev->cls);
        dev_err(&client->dev, "failed to create class: %d\n", ret);
        goto err_cdev;
    }
    //创建设备节点
    dev->dev = device_create(dev->cls, &client->dev, dev->devid, NULL, AP3216C_NAME);
    if (IS_ERR(dev->dev)) {
        ret = PTR_ERR(dev->dev);
        dev_err(&client->dev, "failed to create device: %d\n", ret);
        goto err_class;
    }

    i2c_set_clientdata(client, dev);
    dev_info(&client->dev, "ap3216c probe success\n");
    return 0;

    /* Kernel error handling is... an acquired taste. */
err_class:
    class_destroy(dev->cls);
err_cdev:
    cdev_del(&dev->cdev);
err_region:
    unregister_chrdev_region(dev->devid, AP3216C_CNT);
err_hw:
    ap3216c_hw_deinit(&dev->hw_ctx);
    return ret;
}
/*
@brief:移除设备
@param client:i2c客户端
*/
static void ap3216c_remove(struct i2c_client* client)
{
    struct ap3216c_dev* dev = i2c_get_clientdata(client);

    device_destroy(dev->cls, dev->devid);
    class_destroy(dev->cls);
    cdev_del(&dev->cdev);
    unregister_chrdev_region(dev->devid, AP3216C_CNT);
    ap3216c_hw_deinit(&dev->hw_ctx);

    dev_info(&client->dev, "ap3216c removed\n");
}
static const struct of_device_id ap3216c_of_match[] = {
    {.compatible = "imxaes,ap3216c"},
    {/* sentinel */},
};
MODULE_DEVICE_TABLE(of, ap3216c_of_match);

static struct i2c_driver ap3216c_driver = {
    .driver =
        {
            .name = "ap3216c",
            .of_match_table = ap3216c_of_match,
        },
    .probe = ap3216c_probe,
    .remove = ap3216c_remove,
};
module_i2c_driver(ap3216c_driver);
MODULE_LICENSE("GPL");
MODULE_DESCRIPTION("AP3216C ambient light / proximity / IR sensor driver (modern I2C API)");
MODULE_VERSION("1.0");