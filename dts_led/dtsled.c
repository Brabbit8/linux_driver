#include <linux/init.h>
#include <linux/module.h>
#include <linux/fs.h>
#include <linux/device.h>
#include <linux/cdev.h>
#include <linux/io.h>
#include <linux/uaccess.h>
#include <linux/of.h>
#include <linux/of_address.h>
#include <linux/gpio.h>
#include <linux/uaccess.h>
/*
映射后的寄存器虚拟地址指针
iomem是内核提供的一个宏，表示该指针指向的是内存映射的IO地址
*/
static void __iomem * IMX6U_CCM_CCGR1;
static void __iomem * sw_mux_gpio1_IO03;
static void __iomem * sw_pad_gpio1_IO03;
static void __iomem * GPIO1_DR;
static void __iomem * GPIO1_GDIR;

__platform_driver_regiser()
/*
设备结构体 
*/
struct dtsled_dev {
    struct cdev cdev; //字符设备结构体
    dev_t devid;      //设备号
    struct class *class; //类指针
    struct device *device; //设备指针
    struct device_node *nd; //设备节点指针
};
//平台驱动结构体
struct plaform_driver {
    int val;
    int (*probe)(struct plaform_driver *);
    int (*remove)(struct plaform_driver *);
    struct device_driver driver;
    
};

struct dtsled_dev dtsled; //设备结构体变量
/*
@brief: 打开设备
@dev: 设备节点指针
@params: 设备参数
@return: 0 成功;其他 失败
*/
static int dtsled_open(struct inode *inode, struct file *filp)
{
    filp->private_data = &dtsled; //设置私有数据
    return 0;
}
/*
@brief: 从设备读取数据
@filp: 设备文件结构体指针
@buf: 用户空间缓冲区指针
@cnt: 读取的字节数
@offt: 偏移量
@return: 0 成功;其他 失败
*/
static ssize_t dtsled_read(struct file *filp, char __user *buf, size_t cnt, loff_t *offt)
{
    return 0;
}

/*
@brief: 向设备写入数据
@filp: 设备文件结构体指针
@buf: 用户空间缓冲区指针
@cnt: 写入的字节数
@offt: 偏移量
@return: 0 成功;其他 失败
*/
static ssize_t dtsled_write(struct file *filp, const char __user *buf, size_t cnt, loff_t *offt)
{
    int retvalue;
    unsigned char databuf[1];
    unsigned char ledstat;

    retvalue = copy_from_user(databuf, buf, cnt); //将用户空间的数据拷贝到内核空间
    if (retvalue < 0) {
        printk("kernel write failed!\r\n");
        return -EFAULT;
    }
    ledstat = databuf[0]; //获取状态值
    if (ledstat == 0) { //如果是0，点亮LED
        writel(readl(GPIO1_DR) & ~(1 << 3), GPIO1_DR);
    } else if (ledstat == 1) { //如果是1，熄灭LED
        writel(readl(GPIO1_DR) | (1 << 3), GPIO1_DR);
    }
    return 0;
}
/*
@brief: 关闭/释放设备
@inode: 设备节点指针
@filp: 设备文件结构体指针
@return: 0 成功;其他 失败
*/
static int dtsled_release(struct inode *inode, struct file *filp)
{
    return 0;
}
static struct file_operations dtsled_fops = {
    .owner = THIS_MODULE,
    .open = dtsled_open,
    .read = dtsled_read,
    .write = dtsled_write,
    .release = dtsled_release,
};
/*

*/
static void __init dtsled_init(void)
{
    /*
    @val: 用于保存寄存器的值
    @ret: 用于保存函数的返回值
    @regdata: 用于保存设备树中获取的寄存器值
    @str: 用于保存设备树中获取的字符串
    @proper: 用于保存设备树中获取的属性
    */
    uint32_t val = 0;
    int ret = 0;
    u32 regdata = [14] = {0};
    const char *str = NULL;
    struct property *proper = NULL;

    /*1、获取设备树中的节点信息，初始化led*/
    dtsled.nd = of_find_node_by_path("/leds"); //获取设备树
    if (dtsled.nd == NULL) {
        printk("led node not find!\r\n");
        return -EINVAL;
    } else {
        printk("led node find!\r\n");
    }
    /*
    2. 获取compatible属性
    */
    proper = of_find_property(dtsled.nd, "compatible", NULL); //获取compatible属性
    if (proper == NULL) {
        printk("compatible property not find!\r\n");
    } else {
        printk("compatible = %s\r\n", (char *)proper->value);   
    /*
    3. 获取其他属性
    */
    ret = of_property_read_string(dtsled.nd, "status", &str); //获取status属性
    if (ret < 0) {
        printk("status read failed!\r\n");
    } else 
    {
        printk("status = %s\r\n", str);
    }
    /*
    4.获取寄存器
    */
    ret=of_property_read_u32_array(dtsled.nd, "reg", regdata, 10); //获取reg属性
    if (ret < 0) {
        printk("reg read failed!\r\n");
    } else {
        printk("reg = %d\r\n", regdata[0]);
    }
    /*
    初始化LED
    */
    IMX6U_CCM_CCGR1 = of_iomap(dtsled.nd, 0);
    sw_mux_gpio1_IO03 = of_iomap(dtsled.nd, 1);
    sw_pad_gpio1_IO03 = of_iomap(dtsled.nd, 2);
    GPIO1_DR = of_iomap(dtsled.nd, 3);
    GPIO1_GDIR = of_iomap(dtsled.nd, 4);
    /*
    使能时钟
    */
    val = readl(IMX6U_CCM_CCGR1);
    val &= ~(3 << 26); //清除bit26~27
    val |= (3 << 26); //设置bit26~27
    writel(val, IMX6U_CCM_CCGR1);
    /*
    设置GPIO1_IO03的复用功能
    */
    writel(5, sw_mux_gpio1_IO03); //设置GPIO1_IO03的复用功能为GPIO1_IO03
    /*
    设置GPIO1_IO03的电气属性
    */
    writel(0x10B0, sw_pad_gpio1_IO03); //设置GPIO1_IO03的电气属性
    /*
    设置GPIO1_IO03为输出
    */
    val = readl(GPIO1_GDIR);
    val &= ~(1 << 3); //清除bit3
    val |= (1 << 3); //设置bit3
    writel(val, GPIO1_GDIR);
    /*
    设置GPIO1_IO03输出低电平，点亮LED
    */
    val = readl(GPIO1_DR);
    val &= ~(1 << 3); //清除bit3
    writel(val, GPIO1_DR);
    /*
    注册字符设备
    */
    #define DTSLED_CNT 1
    #define DTSLED_NAME "dtsled"; //设备名  
    ret = alloc_chrdev_region(&dtsled.devid, 0, DTSLED_CNT, DTSLED_NAME); //申请设备号
    if (ret < 0) {
        printk("alloc_chrdev_region failed!\r\n");//分配设备号失败
        return ret;
    }
    dtsled.cdev.owner = THIS_MODULE;
    cdev_init(&dtsled.cdev, &dtsled_fops); //初始化字符设备
    ret = cdev_add(&dtsled.cdev, dtsled);
    /*
    创建类
    */
    dtsled.class = class_create(THIS_MODULE, DTSLED_NAME);
    if (IS_ERR(dtsled.class)) {
        printk("class_create failed!\r\n");
        return PTR_ERR(dtsled.class);
    }
    /*
    创建设备节点
    */
    dtsled.device = device_create(dtsled.class, NULL, dtsled.devid, NULL, DTSLED_NAME);
    if (IS_ERR(dtsled.device)) {
        printk("device_create failed!\r\n");
        return PTR_ERR(dtsled.device);
    }
    return 0;
}    
static void __exit dtsled_exit(void)
{
    writel(readl(GPIO1_DR) | (1 << 3), GPIO1_DR); //关闭LED
    iounmap(IMX6U_CCM_CCGR1);
    iounmap(sw_mux_gpio1_IO03);
    iounmap(sw_pad_gpio1_IO03);
    iounmap(GPIO1_DR);
    iounmap(GPIO1_GDIR);

    cdev_del(&dtsled.cdev); //注销字符设备
    unregister_chrdev_region(dtsled.devid, DTSLED_CNT); //释放设备号
    device_destroy(dtsled.class, dtsled.devid); //删除设备节点
    class_destroy(dtsled.class); //删除设备类
}
/*
@brief: 关闭/释放设备
*/
module_init(dtsled_init);//让init变为模块入口
module_exit(dtsled_exit);//让exit变为模块出口
MoDULE_LICENSE("GPL");
MODULE_AUTHOR("Lai");