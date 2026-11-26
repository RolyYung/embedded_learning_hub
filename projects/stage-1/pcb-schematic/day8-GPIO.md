# GPIO 工作原理
***
general purpose input/output

分为输入 输出模式 混合功能模式 模拟模式
重点是输入 输出模式

以元宇宙教程STM32F407IGH6芯片为例
## 输入模式
***
示意图:
![[file-20261125134556348.png]]

电路图原理图解析:

### TTL施密特触发器: 将输入的电压信号转成数字信号
特点就是输入电压高于阈值的时候,输出为高
输入电压低于阈值的时候, 输出为低
在中间状态时, 输出为原先输出电平.
![[file-20261125135230285.png]]

### 输入数据寄存器(IDR)
***
Input Data Register
施密特触发器处理后的电平状态存放在这里.

## 上/下拉电阻
***
提供默认电平状态. 避免浮空输入导致的不稳定电平状态.
有外部驱动时, 也能翻转电平.

所以输入模式也分为三种:
1. 浮空输入
2. 上拉输入
3. 下拉输入

## 输出模式
***

输出模式分为两种模式: 推挽输出 开漏输出

![](data:image/svg+xml;charset=utf-8,%3Csvg%20font-family%3D%22-apple-system-body%2C%20ui-sans-serif%2C%20-apple-system%2C%20system-ui%2C%20%26quot%3BSegoe%20UI%26quot%3B%2C%20Helvetica%2C%20%26quot%3BApple%20Color%20Emoji%26quot%3B%2C%20Arial%2C%20sans-serif%2C%20%26quot%3BSegoe%20UI%20Emoji%26quot%3B%2C%20%26quot%3BSegoe%20UI%20Symbol%26quot%3B%22%20font-weight%3D%22400%22%20data-d-component%3D%22svg%22%20fill%3D%22currentColor%22%20style%3D%22color%3Argb\(237%2C%20237%2C%20237\)%22%20viewBox%3D%220%200%20340%20310%22%20width%3D%22100%25%22%20xmlns%3D%22http%3A%2F%2Fwww.w3.org%2F2000%2Fsvg%22%3E%3Crect%20x%3D%2296%22%20y%3D%225%22%20width%3D%22148%22%20height%3D%2234%22%20rx%3D%225%22%20fill%3D%22%2364748b%22%20fill-opacity%3D%22.1%22%20stroke%3D%22%238795a5%22%2F%3E%3Ctext%20x%3D%22170%22%20y%3D%2226%22%20font-size%3D%2212%22%20fill%3D%22currentColor%22%20text-anchor%3D%22middle%22%3ECPU%20%2F%20AHB1%20%E6%80%BB%E7%BA%BF%3C%2Ftext%3E%3Cpath%20d%3D%22M170%2039%20V59%20M166%2053%20L170%2059%20L174%2053%22%20stroke%3D%22currentColor%22%20fill%3D%22none%22%2F%3E%3Crect%20x%3D%2231%22%20y%3D%2260%22%20width%3D%22278%22%20height%3D%2255%22%20rx%3D%225%22%20stroke%3D%22%2364748b%22%20fill%3D%22%2364748b%22%20fill-opacity%3D%22.06%22%2F%3E%3Crect%20x%3D%2237%22%20y%3D%2282%22%20width%3D%22131%22%20height%3D%2227%22%20rx%3D%223%22%20fill%3D%22%23dc2626%22%20fill-opacity%3D%22.12%22%2F%3E%3Crect%20x%3D%22172%22%20y%3D%2282%22%20width%3D%22131%22%20height%3D%2227%22%20rx%3D%223%22%20fill%3D%22%2316a34a%22%20fill-opacity%3D%22.12%22%2F%3E%3Ctext%20x%3D%22170%22%20y%3D%2275%22%20font-size%3D%2212%22%20text-anchor%3D%22middle%22%20fill%3D%22currentColor%22%3EBSRR%3C%2Ftext%3E%3Ctext%20x%3D%22102%22%20y%3D%2299%22%20font-size%3D%2211%22%20text-anchor%3D%22middle%22%20fill%3D%22%23dc2626%22%3EBR0%EF%BC%9A%E6%B8%85%E9%9B%B6%3C%2Ftext%3E%3Ctext%20x%3D%22237%22%20y%3D%2299%22%20font-size%3D%2211%22%20text-anchor%3D%22middle%22%20fill%3D%22%2316a34a%22%3EBS0%EF%BC%9A%E7%BD%AE%E4%BD%8D%3C%2Ftext%3E%3Cpath%20d%3D%22M102%20115%20V143%20H139%20V156%20M237%20115%20V143%20H201%20V156%22%20stroke%3D%22currentColor%22%20stroke-width%3D%221.2%22%20fill%3D%22none%22%2F%3E%3Cpath%20d%3D%22M135%20150%20L139%20156%20L143%20150%20M197%20150%20L201%20156%20L205%20150%22%20stroke%3D%22currentColor%22%20fill%3D%22none%22%2F%3E%3Crect%20x%3D%2297%22%20y%3D%22157%22%20width%3D%22146%22%20height%3D%2243%22%20rx%3D%225%22%20stroke%3D%22%232563eb%22%20fill%3D%22%232563eb%22%20fill-opacity%3D%22.1%22%2F%3E%3Ctext%20x%3D%22170%22%20y%3D%22174%22%20font-size%3D%2212%22%20text-anchor%3D%22middle%22%20fill%3D%22currentColor%22%3EODR%20bit%200%3C%2Ftext%3E%3Ctext%20x%3D%22170%22%20y%3D%22190%22%20font-size%3D%2211%22%20text-anchor%3D%22middle%22%20fill%3D%22%232563eb%22%3E%E4%BF%9D%E5%AD%98%200%20%E6%88%96%201%3C%2Ftext%3E%3Cpath%20d%3D%22M170%20200%20V221%20M166%20215%20L170%20221%20L174%20215%22%20stroke%3D%22currentColor%22%20fill%3D%22none%22%2F%3E%3Crect%20x%3D%2297%22%20y%3D%22222%22%20width%3D%22146%22%20height%3D%2234%22%20rx%3D%225%22%20stroke%3D%22%2364748b%22%20fill%3D%22%2364748b%22%20fill-opacity%3D%22.09%22%2F%3E%3Ctext%20x%3D%22170%22%20y%3D%22243%22%20font-size%3D%2212%22%20text-anchor%3D%22middle%22%20fill%3D%22currentColor%22%3E%E8%BE%93%E5%87%BA%E6%8E%A7%E5%88%B6%E7%94%B5%E8%B7%AF%3C%2Ftext%3E%3Cpath%20d%3D%22M170%20256%20V278%20M166%20272%20L170%20278%20L174%20272%22%20stroke%3D%22currentColor%22%20fill%3D%22none%22%2F%3E%3Crect%20x%3D%2297%22%20y%3D%22279%22%20width%3D%22146%22%20height%3D%2227%22%20rx%3D%225%22%20stroke%3D%22%2316a34a%22%20fill%3D%22%2316a34a%22%20fill-opacity%3D%22.1%22%2F%3E%3Ctext%20x%3D%22170%22%20y%3D%22296%22%20font-size%3D%2212%22%20text-anchor%3D%22middle%22%20fill%3D%22currentColor%22%3EMOS%20%E7%AE%A1%20%E2%86%92%20PA0%3C%2Ftext%3E%3C%2Fsvg%3E)

### 推挽输出
***
既可以输出高电平 也可以输出低电平
![[file-20261125141217634.png]]
有三个元器件组成:
P-MOS 和 N-MOS 以及输出控制.

N-MOS特点: 高电平时导通 低电平时不导通
P-MOS和N-MOS相反.
输出控制 输出高电平时,P-MOS不导通 N-MOS导通, 即输出低电平
输出低电平时,P-MOS导通 N-MOS不导通, 输出高电平.
P-MOS 和 N-MOS的组合会使高电平输出低电平, 高电平输出低电平. 这就是输出控制存在的意义.让ODR BSRR寄存器的输出能够正确输出电平.


### 开漏模式(Drain)
***
只开启N-MOS. 也就是输出低电平, 当N-MOS接收到低电平时(也就是不导通的时候), 引脚处也就成为高阻态了.
如果需要输出高电平, 可以配合上拉电阻去实现.


## 模拟模式
***
不做任何处理, 交给芯片内部的ADC处理器进行采样处理.

## 复用模式
***
管脚状态不再由GPIO控制高低状态, 交给外设控制器控制.
![[file-20261125142333379.png]]
![[file-20261125142345638.png]]




Linux BSP驱动工程师
单片机软硬件全栈工程师
目前我的培训机构提供的就业方向有以上两个
请你以芒格的性格, 对上面两个方向就以下几点做出分析判断 我更适合哪个方向:
1. 就业市场(武汉 北上广深一线城市), 就业岗位的多或者少. 市场需求以及应用在哪些行业
2. 就业前景, 不可替代性, 平均职业寿命(不想像前端 干个几年就被裁了)
3. 入门门槛
4. 就业薪资以及是否会随着年龄增长而增加
其余的你可以自己延伸扩展 补充.