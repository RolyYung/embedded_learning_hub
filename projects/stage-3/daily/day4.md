# IWDG
***
独立看门狗-不依赖CPU的执行. 有自己独立的时钟 计数和复位机制
使用场景: cpu执行时间超出预期, 自动进行复位.

两个关键配置: 
预分频,重置计数值.
配置好后和LSI的40kHz就可以计算出多少秒后 看门狗进行复位操作.

# ESP8266
***

## 为什么需要它
***
场景: 电脑点击一个按钮就可以控制LED灯的亮灭, 方案我能想到的是蓝牙 和 WiFi. 好像蓝牙更适配一点, 因为WiFi更像是网络通信用途, 作为遥控器类似的功能就有点偏移我们的常识了.

## 纠正认知: WIFI
***
WiFi本质是一种无线局域网通信技术,通过无线电波传输
和之前的UART SPI I2C有本质区别.这些通信方式是通过物理线路传输信号.[^2]

**两个重要的角色: AP 和 STA**
AP: Access Point 接入点
STA: Station 站点
![[file-20261224144628195.png]]

## 三种模式
***

### Mode 1: Station
***
作为连接方 接入别的热点

### Mode 2: SoftAP
***
作为热点, 等待其它设备接入

### Mode 3: Station + SoftAP
***
既可以作为station 又可以作为AP

## SSID
***
Service Set ID

## TCP
***
详细见之前的计算机网络笔记

## AT
***
AT是Attention 的缩写, WIFi模块 蓝牙模块 4G模块都在用这种通信指令控制方式
ESP8266内部有AT固件.会不断接收数据并返回执行结果.
四种类型: 测试(Test) 查询(Query) 设置(Set) 执行(Execute)

Query: AT+CMD?
Set: AT+CMD=params
Execute: AT+CMD

### `\r\n`
***
ESP8266以这两个字符作为指令结束标识


### 响应机制
***
AT 指令的执行通常需要等待结果。
