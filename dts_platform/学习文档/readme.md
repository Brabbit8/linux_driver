platform_driver (匹配然后提供probe) 和  platform _devices (提供resource 硬件信息)
在probe函数里面做事
probe函数里面可以传入device里的资源 作为参数
资源也要用结构体定义，比如gpio结构体，然后传入probe函数 
所以尽管驱动和设备分离了，但是probe函数可以拿到设备里的资源,所以用户层通过调用驱动层，驱动层通过probe函数拿到设备层资源，然后操作硬件
