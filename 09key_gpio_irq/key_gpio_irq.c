/*
@file:key_gpio_irq.c
@brief:GPIO按键中断驱动文件
@author:lai
@date:2026年12月11日19点30分
@version:1.0
 */

 /*
 中断核心api
irq=gpiod_to_irq(gpio_desc)
 @brief:这个函数会在 GPIO 的 irqchip 里查找对应的中断号。如果成功，返回一个正整数（中断号）；如果失败，返回一个负的错误码。
 ret = devm_request_irq(dev, irq, key_irq_handler, irq_flags,   "imxaes_key_debounce", dev);
 @brief:devm_request_irq()，这是 request_irq() 的托管版本。devm_ 前缀代表"managed resource"，当设备卸载时，内核会自动释放这个中断。不用 devm_ 版本的话，你得在 remove 函数里手动调用 free_irq()，很容易忘。
 中断处理函数
 工作队列api
 struct work_struct work;
 @:工作队列结构体，用于延迟处理中断下半部
 INIT_WORK(&key_dev.work, key_work_handler);
 @brief:初始化工作队列，将work与key_work_handler绑定
 schedule_work(&key_dev.work);
 @brief:调度工作队列，将work加入系统工作队列，由内核线程执行key_work_handler
 工作处理函数
 static void key_work_handler(struct work_struct *work)
{
    struct key_debounce_dev* dev =
        container_of(work, struct key_debounce_dev, work);

    //可以睡眠！ 
    //msleep_interruptible(DEBOUNCE_MS);

    //读取 GPIO 状态 
    //int current_state = key_get_state(dev->gpio);

    // ... 处理逻辑 ... 
}
 */

#include <linux/cdev.h>
#include <linux/delay.h>
#include <linux/device.h>
#include <linux/fs.h>
#include <linux/interrupt.h>
#include <linux/module.h>
#include <linux/of.h>
#include <linux/platform_device.h>
#include <linux/poll.h>
#include <linux/slab.h>
#include <linux/spinlock.h>
#include <linux/uaccess.h>
#include <linux/wait.h>
#include <linux/workqueue.h>
#include <linux/gpio/consumer.h>
#include <linux/workqueue.h>
//宏定义
#define DEVICE_NAME "imxaes_key_debounce"
#define CLASS_NAME "imxaes_key_debounce_class"
#define DRIVER_NAME "imxaes-key-debounce"
#define DEBOUNCE_MS 20
//函数声明
static int key_get_state(struct gpio_desc *gpio);//读取GPIO状态
static int key_open(struct inode *inode, struct file *file);
static int key_release(struct inode *inode, struct file *file);
static ssize_t key_read(struct file *file, char __user *buf, size_t count, loff_t *ppos);
static int gpio_key_probe(struct platform_device *pdev);
static void gpio_key_remove(struct platform_device *pdev);
static irqreturn_t key_irq_handler(int irq, void *dev_id);//中断处理函数
static void key_work_handler(struct work_struct* work);//工作队列处理函数

struct key_debounce_dev {
    /* 字符设备相关 */
    dev_t devid;
    struct cdev cdev;
    struct class* class;
    struct device* device;

    /* 硬件相关 */
    struct gpio_desc* gpio;
    int irq;

    /* 工作队列 */
    struct work_struct work;

    /* 同步机制 */
    spinlock_t lock;
    wait_queue_head_t waitq;

    /* 状态跟踪 */
    int last_gpio_state;
    bool event_ready;
    int key_value;

    /* 统计信息 */
    atomic_t irq_count;
    atomic_t event_count;
    atomic_t debounce_skipped;
    int key_val;//按键值
};
static struct key_debounce_dev *key_dev;
/*
内核驱动函数结构体
*/
static const struct file_operations key_fops = {
    .owner = THIS_MODULE,
    .open = key_open,
    .release = key_release,
    .read = key_read,
};
/*
匹配设备树
*/
static const struct of_device_id gpio_key_of_match[] = {
    { .compatible = "imxaes-key-gpio" },
    { /* sentinel */ }
};
MODULE_DEVICE_TABLE(of, gpio_key_of_match);
/*
platform驱动结构体 
*/

static struct platform_driver gpio_key_driver = {
    .probe = gpio_key_probe,
    .remove = gpio_key_remove,
    .driver = {
        .name = "gpio_key",
        .of_match_table = gpio_key_of_match,
    },
};
/*
@brief:读取GPIO状态
@param gpio:GPIO描述符
@return:GPIO状态
*/
static int key_get_state(struct gpio_desc *gpio)
{
    int value;

    value = gpiod_get_value_cansleep(gpio);
    if (value < 0)
        return value;

    return !value;
}
/*
@brief:中断处理函数
@param irq:中断号
@param dev_id:设备ID
@return:IRQ_HANDLED
*/
static irqreturn_t key_irq_handler(int irq, void *dev_id)
{
    struct key_debounce_dev *dev = dev_id;//使用内部变量dev
    atomic_inc(&dev->irq_count);//原子操作,让中断计数器加1
    schedule_work(&dev->work);//进入工作队列
    return IRQ_HANDLED;
}
/*
@brief:工作队列处理函数
@param work:工作队列结构体
*/
static void key_work_handler(struct work_struct* work)
{
    struct key_debounce_dev * dev =container_of(work, struct key_debounce_dev, work);//通过work推导出dev的地址
    int current_state;//定义当前状态
    unsigned long flags;
    msleep_interruptible(DEBOUNCE_MS);//消抖
    current_state = key_get_state(dev->gpio);//读取GPIO状态
    spin_lock_irqsave(&dev->lock, flags);//加锁
    if(current_state==dev->last_gpio_state)//状态没变，跳过
    {
        atomic_inc(&dev->debounce_skipped);
    }
    else//状态变了，更新状态
    {
        dev->last_gpio_state = current_state;//更新state
        dev->key_value = !current_state;  // 转换约定：1=按下，0=松开
        dev->event_ready = true;//更新状态
        wake_up_interruptible(&dev->waitq);//唤醒事件,没有事件时让read睡眠
        atomic_inc(&dev->event_count);//原子操作,让计数器加1
    }
    spin_unlock_irqrestore(&dev->lock, flags);//解锁
}
/*
brief:打开设备
@param inode:inode
@param file:文件
@return:0
*/
static int key_open(struct inode *inode, struct file *file)
{
    file->private_data = key_dev;
    return 0;
}
/*
brief:释放设备
@param inode:inode
@param file:文件
@return:0
*/
static  int key_release(struct inode *inode, struct file *file)
{
    file->private_data = NULL;
    return 0;
}
/*
@brief:读取设备
@param filp:文件
@param buf:缓冲区
@param cnt:读取长度
@param offt:偏移量
@return:读取长度
*/
static ssize_t key_read(struct file* filp, char __user* buf,
                        size_t cnt, loff_t* offt)
{
    struct key_debounce_dev* dev = filp->private_data;
    int key_value;
    unsigned long flags;

    /* 等待事件就绪 */
    if (wait_event_interruptible(dev->waitq, dev->event_ready)) {
        return -ERESTARTSYS;
    }

    /* 读取数据 */
    spin_lock_irqsave(&dev->lock, flags);
    key_value = dev->key_value;
    dev->event_ready = false;
    spin_unlock_irqrestore(&dev->lock, flags);

    /* 拷贝到用户空间 */
    if (copy_to_user(buf, &key_value, sizeof(key_value))) {
        return -EFAULT;
    }

    return sizeof(key_value);
}
static int gpio_key_probe(struct platform_device *pdev)
{   
    int ret;
    //给key_dev分配内存
    key_dev = kzalloc(sizeof(*key_dev), GFP_KERNEL);
    if (!key_dev) {
        pr_err("key_probe: failed to allocate memory\n");
        return -ENOMEM;
    }
// 1. 获取 GPIO
    key_dev->gpio = devm_gpiod_get(&pdev->dev, NULL, GPIOD_IN);

    if (IS_ERR(key_dev->gpio)) 
    {
    ret = PTR_ERR(key_dev->gpio);
    dev_err(&pdev->dev, "Failed to get GPIO: %d\n", ret);
    goto err_free_dev;
    }

// 2. 获取 IRQ
    key_dev->irq = gpiod_to_irq(key_dev->gpio);

    if (key_dev->irq < 0) 
    {
    ret = key_dev->irq;
    dev_err(&pdev->dev, "Failed to get IRQ: %d\n", ret);
    goto err_free_dev;
    }
    //注册工作队列
    INIT_WORK(&key_dev->work,key_work_handler);
    //初始化自旋锁
    spin_lock_init(&key_dev->lock);
    //注册等待队列
    init_waitqueue_head(&key_dev->waitq);
    //初始化状态
    key_dev->last_gpio_state=key_get_state(key_dev->gpio);
    atomic_set(&key_dev->irq_count,0);
    atomic_set(&key_dev->event_count,0);
    atomic_set(&key_dev->debounce_skipped,0);
    key_dev->event_ready=false;
    key_dev->key_value=0;
    //注册中断
    ret=devm_request_irq(&pdev->dev,key_dev->irq,key_irq_handler,IRQF_TRIGGER_FALLING|IRQF_TRIGGER_RISING,DEVICE_NAME,key_dev);
    if(ret)
    {
        dev_err(&pdev->dev,"Failed to request IRQ: %d\n",ret);
        return ret;
    }
    //注册字符设备 
    //1.申请设备号
    ret = alloc_chrdev_region(&key_dev->devid, 0, 1, DEVICE_NAME);
    if (ret) {
        dev_err(&pdev->dev, "Failed to allocate char device region: %d\n", ret);
        goto err_alloc_chrdev;
    }
    //2.初始化cdev
    cdev_init(&key_dev->cdev, &key_fops);
    key_dev->cdev.owner = THIS_MODULE;
    ret = cdev_add(&key_dev->cdev, key_dev->devid, 1);
    if (ret) {
        dev_err(&pdev->dev, "Failed to add cdev: %d\n", ret);
        goto err_add_cdev;
    }
    //3.创建设备类
    key_dev->class = class_create( CLASS_NAME);
    if (IS_ERR(key_dev->class)) {
        ret = PTR_ERR(key_dev->class);
        dev_err(&pdev->dev, "Failed to create class: %d\n", ret);
        goto err_class_create;
    }
    //4.创建设备节点
    key_dev->device = device_create(key_dev->class, NULL, key_dev->devid, NULL, DEVICE_NAME);
    if (IS_ERR(key_dev->device)) {
        ret = PTR_ERR(key_dev->device);
        dev_err(&pdev->dev, "Failed to create device: %d\n", ret);
        goto err_device_create;
    }
    return 0;

//错误处理
err_free_dev:
    kfree(key_dev);
//销毁设备节点
err_device_create:
    class_destroy(key_dev->class);
//销毁设备类    
err_class_create:
    cdev_del(&key_dev->cdev);
//销毁字符设备  
err_add_cdev:
    unregister_chrdev_region(key_dev->devid, 1);
//释放gpio
err_alloc_chrdev:
    return ret;
}
static void gpio_key_remove(struct platform_device *pdev)
{
    struct key_debounce_dev *dev = platform_get_drvdata(pdev);

    device_destroy(dev->class, dev->devid);
    class_destroy(dev->class);
    cdev_del(&dev->cdev);
    unregister_chrdev_region(dev->devid, 1);

    cancel_work_sync(&dev->work);

    kfree(dev);
}
static int __init gpio_key_init(void)
{
    return platform_driver_register(&gpio_key_driver);
}
static void __exit gpio_key_exit(void)
{
    platform_driver_unregister(&gpio_key_driver);
}
module_init(gpio_key_init);
module_exit(gpio_key_exit);
MODULE_LICENSE("GPL");
MODULE_AUTHOR("lai");
MODULE_DESCRIPTION("GPIO按键中断驱动");