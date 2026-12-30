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

---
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


# Modbus TCP
---
实验采用Modbus TCP协议
与上个阶段的Modbus RTU 数据帧格式的区别: 多了事务标识 协议标识 数据长度. 少了CRC.[^1]

```mermaid
flowchart TD
    A[Modbus ADU 完整报文]

    A --> B[Modbus RTU]
    A --> C[Modbus TCP]

    B --> B1["从机地址<br/>01"]
    B1 --> B2["功能码<br/>05"]
    B2 --> B3["线圈地址<br/>00 00"]
    B3 --> B4["写入值<br/>FF 00"]
    B4 --> B5["CRC16 校验<br/>8C 3A"]

    C --> C1["事务标识符<br/>00 01"]
    C1 --> C2["协议标识符<br/>00 00"]
    C2 --> C3["长度<br/>00 06"]
    C3 --> C4["单元标识符<br/>01"]
    C4 --> C5["功能码<br/>05"]
    C5 --> C6["线圈地址<br/>00 00"]
    C6 --> C7["写入值<br/>FF 00"]

    classDef header fill:#dbeafe,stroke:#2563eb,color:#1e3a8a
    classDef pdu fill:#dcfce7,stroke:#16a34a,color:#14532d
    classDef crc fill:#fee2e2,stroke:#dc2626,color:#7f1d1d
    classDef addr fill:#fef3c7,stroke:#d97706,color:#78350f

    class C1,C2,C3 header
    class B1,C4 addr
    class B2,B3,B4,C5,C6,C7 pdu
    class B5 crc
```

```mermaid
flowchart LR
    subgraph RTU["Modbus RTU"]
        direction LR
        A["从机地址<br/>1 Byte"] --- B["PDU<br/>功能码 + 数据"] --- C["CRC16<br/>2 Bytes"]
    end

    subgraph TCP["Modbus TCP"]
        direction LR
        D["MBAP Header<br/>7 Bytes"] --- E["PDU<br/>功能码 + 数据"]
    end

    classDef header fill:#dbeafe,stroke:#2563eb,color:#1e3a8a
    classDef pdu fill:#dcfce7,stroke:#16a34a,color:#14532d
    classDef crc fill:#fee2e2,stroke:#dc2626,color:#7f1d1d
    classDef addr fill:#fef3c7,stroke:#d97706,color:#78350f

    class A addr
    class B,E pdu
    class C crc
    class D header
```


```mermaid
sequenceDiagram
    participant M as MThings
    participant E as ESP8266
    participant S as STM32

    M->>E: Modbus TCP 请求（12字节）
    E->>S: +IPD,0,12:数据

    activate S
    S->>S: 解析 Modbus 请求
    S->>S: 生成 Modbus 响应
    S->>E: AT+CIPSEND=0,10
    E-->>S: >（准备接收数据）
    S->>E: 10字节 Modbus 响应数据
    E->>M: Modbus TCP 响应
    E-->>S: SEND OK
    deactivate S
```

## Modbus TCP 通信控制设备
---
```mermaid
flowchart TD
    A["[02 13 00 00 00 06] 01 01 00 00 00 02"]

    A --> B["02 13"]
    A --> C["00 00"]
    A --> D["00 06"]
    A --> E["01"]
    A --> F["01"]
    A --> G["00 00"]
    A --> H["00 02"]

    B --> B1["事务号<br/>Transaction ID"]
    C --> C1["协议号<br/>Protocol ID"]
    D --> D1["后续长度<br/>Length"]
    E --> E1["设备编号<br/>Unit ID"]
    F --> F1["功能码<br/>Function Code"]
    G --> G1["起始地址<br/>Address"]
    H --> H1["读取数量<br/>Quantity"]

    B1 --> B2["请求与响应配对"]
    C1 --> C2["Modbus TCP"]
    D1 --> D2["后续6字节"]
    E1 --> E2["设备1"]
    F1 --> F2["读取线圈"]
    G1 --> G2["从地址0开始"]
    H1 --> H2["读取2个线圈"]

    classDef header fill:#dbeafe,stroke:#2563eb,color:#000
    classDef data fill:#dcfce7,stroke:#16a34a,color:#000

    class B,C,D,E,B1,C1,D1,E1,B2,C2,D2,E2 header
    class F,G,H,F1,G1,H1,F2,G2,H2 data
```



[^1]: TCP本身是可靠传输,有TCP检验, 数据确认/丢失重传/数据排序机制
