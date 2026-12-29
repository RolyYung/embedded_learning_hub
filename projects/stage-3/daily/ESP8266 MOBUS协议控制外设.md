# AT
***
Attention 缩写. Wifi模块 蓝牙模块 4G模块都是用这种通信指令控制方式.
ESP8266内部有AT固件,会不断接收数据并返回执行结果.

AT指令有四种类型: test, query, set, execute(测试,查询,设置,执行)

测试: AT+CMD=?
查询: AT+CMD?
设置: AT+CMD=params
执行: AT+CMD
ESP8266以 `\r\n` 作为指令结束标识.

## 三种模式
---
Mode 1 : Station 作为连接方
Mode 2: SoftAP 作为热点, 等待其他设备接入
Mode 3: Station + SoftAP 既可以作为station 又可以作为AP(access point)


## 实验用到的AT指令
***
**WIFI 初始化**
### AT
检查AT启动: 
![[file-20261229085852482.png]]

### ATE
设置AT指令回显, 实验关闭.
![[file-20261229090033578.png]]

### AT+CWMODE_CUR=1
---
设置当前Wifi模式: Mode 1, 作为连接方, 不保存到Flash中
![[file-20261229091250653.png]]

### AT+CWJAP_CUR
***
连接到AP
![[file-20261229091538746.png]]
![[file-20261229091554160.png]]


### AT+CIFSR
![[file-20261229091648083.png]]

**TCP服务初始化**
### AT+CIPMODE
设置传输模式: 0(普通) 1(透传模式)
实验用普通模式, 作为TCP服务器, 需要支持TCP多连接

![[file-20261229095242051.png]]

### AT+CIPMUX
AT+CIPMUX=1
![[file-20261229095606198.png]]

### AT+CIPSERVER
创建TCP服务器
AT+CIPSERVER=1,8080
![[file-20261229095716608.png]]

