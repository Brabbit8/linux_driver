i2c的引脚直接接到iomux上,后面再接哪个引脚由iomux决定
得先配置iomux
i2c一般有两个状态  default sleep    
default 引脚配置为i2c  sleep配置为gpio
![alt text](image.png)

就算dts里增加了一个节点,如果没有驱动与之匹配去执行probe,也不会配置引脚
其实pinctrl和gpio都是节点里面再创造一个节点,然后通过phandle引用
usrt
{
正常工作时 pina 或b 配置为uart
sleep时 配置为gpio
}
![alt text](image-1.png)
device
{
    pinctrl_names="defual,sleep"
    pinctrl_0=<&state_0>
    pinctrl_1=<&state_1>
}
这些节点位于pinctrl里面
pinctrl
{
    state_0
    {

    }
    state_1
}
device
{
    gpio
    {
        <组,哪个>
    }
}
组对应gpioctrollor
gpio1
{
    group
    {
        pin
    }
}
api
gpiod_get_index(dev,con_id,idx,flags)
@param dev
@param con_id
@param idx
@param flags


1.在pinctrl里把引脚配置为gpio
2.在gpioctrl里指定使用哪个引脚
3.在driver里要从probe里获取gpio,用gpiod_get
4.用cdev注册fop
5.在open里用gpiod_direction_output,gpiod_set_value
