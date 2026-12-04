应用部分调用open函数打开的文件是dev/led
读出他是字符设备,主次设备号
调用open进入内核
sys_open根据chardev数组根据主设备号找出fop结构体,调用结构体里的driver_open
所以fop结构体需要注册进数组里面,不然是找不到的(使用cdev)
有入口就有出口,这个注册的时候是insmod的时候注册的,rmmod的时候就要取消注册
用户部分调用writer(fd,buf,size),驱动部分就用copy_from_user(kbuf,buf,size)来接受,然后再写入硬件
然后在访问虚拟地址,在访问之前又得先映射,用ioremap
然后引入分离的概念
以前只有led_driver.c,里面有函数和引脚定义和映射
现在分离为函数和硬件资源,这样函数比较通用,就可以直接复用,和封装库一个概念,就是把操作硬件的函数封装,这样只要填入引脚和电气属性就可以直接写
platform_driver (匹配然后提供probe) 和  platform _devices (提供resource 硬件信息)
在probe函数里面做事
probe函数里面可以传入device里的资源 作为参数
资源也要用结构体定义，比如gpio结构体，然后传入probe函数 
所以尽管驱动和设备分离了，但是probe函数可以拿到设备里的资源,所以用户层通过调用驱动层，驱动层通过probe函数拿到设备层资源，然后操作硬件

platform_driver 和platform_device同时被注册进内核 这两个会匹配,如果匹配上了probe函数就会被调用

驱动的init函数里面要有平台注册函数,可以去文件系统的sys/bus下面查看

有bus_type类型的结构体,可以定义,里面有一个成员是match函数,用来匹配device和driver
让同一个设备支持多个device
三种匹配方法
1.这个match函数就是在device设备里定义一个driver_override,强制和driver->name判断是否相等
2.设备树
3.acpi
4.直接比名字 platform_match_id   这是一个结构体数组,里面是名字,如果名字相等就匹配,可以包含多个名字


drv放入链表(注册),然后和dev链表里的设备匹配,匹配成功就调用probe函数
device加入也一样.用device_attach_driver函数,对每个driver调用match函数,匹配成功就调用probe函数

除了dmesg 还可以在/sys/bus/platform/drivers/xxx 下面查看信息
引入总线bus->分为driver和device链表->driver的结构体platform_driver包括.probe和device的结构体platform_device包括硬件信息->两边都会分别编译为.ko文件,都有入口函数,分别去注册platform_driver和platform_device,所谓注册就是把他放到链表里面去->放进去后会两两匹配->匹配成功调用probe函数(probe里面可以做任何事情)->probe函数里可以拿到device里的硬件信息->然后就可以操作硬件了(字符设备可以在里面注册分配fop,里面包括)

