#include <linux/cdev.h>
#include <linux/fs.h>
#include <linux/init.h>
#include <linux/module.h>
#include <linux/device.h>

static dev_t mychar_dev;//定义设备号
struct cdev mychar_cdev;//定义字符设备结构体
struct class *mychar_class;
static int mychar_open(struct inode *inode, struct file *file)//定义打开函数
{
    file -> private_data = &mychar_dev; //将设备号存储在文件的私有数据中
    pr_info("mychar: device opened\n");
    return 0;
}
static struct file_operations mychar_fops = {  //定义文件操作结构体
    .owner = THIS_MODULE,
    .open = mychar_open,
};

static int __init mychar_init(void)//定义初始化函数
{   int ret;
    //分配设备号
    ret = alloc_chrdev_region(&mychar_dev, 0, 1, "mychar");
    //检查分配设备号是否成功
    if (ret) {
        pr_err("mychar: failed to allocate device number\n");
        return ret;
    }
    cdev_init(&mychar_cdev, &mychar_fops);//初始化字符设备结构体
    ret = cdev_add(&mychar_cdev, mychar_dev, 1);//注册字符设备，将设备号与字符设备结构体关联
    //检查注册字符设备是否成功
    if (ret) {
        pr_err("mychar: failed to add cdev\n");
        unregister_chrdev_region(mychar_dev, 1);
        return ret;
    }
    mychar_class = class_create(THIS_MODULE, "mychar");//创建类
    if (IS_ERR(mychar_class)) {
        pr_err("mychar: failed to create class\n");
        cdev_del(&mychar_cdev);
        unregister_chrdev_region(mychar_dev, 1);
        return PTR_ERR(mychar_class);
    } class_create(THIS_MODULE, "mychar");//创建类
    device_create(mychar_class, NULL, mychar_dev, NULL, "mychar")//创建设备节点
    pr_info("mychar :registered majior %d\n minor %d", MAJOR(mychar_dev), MINOR(mychar_dev));
    return 0;   
}

static void __exit mychar_exit(void)//定义退出函数
{   
    device_destroy(mychar_class, mychar_dev);//销毁设备节点
    class_destroy(mychar_class);//销毁类
    cdev_del(&mychar_cdev);//注销字符设备
    unregister_chrdev_region(mychar_dev, 1);//释放设备号
    pr_info("mychar: module unloaded\n");
}

module_init(mychar_init);//定义模块初始化函数
module_exit(mychar_exit);//定义模块退出函数
MODULE_LICENSE("GPL");//定义模块许可证
MODULE_DESCRIPTION("My Character Device Driver");//定义模块描述
MODULE_AUTHOR("My first Linux kernel module");//定义模块作者