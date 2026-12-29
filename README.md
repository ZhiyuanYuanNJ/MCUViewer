# MCUViewer 中文版 · CH347 与 STM32F1

给 STM32 烧完程序后，想看看运行中的变量怎样变化，可以继续用接在板上的 CH347F 读取内存。MCUViewer 把采样值画成曲线，示例工程还可以把两个变量分别作为 X、Y 坐标，画出心形和玫瑰线。

本项目基于 [klonyyy/MCUViewer](https://github.com/klonyyy/MCUViewer) 原项目修改而来，增加了 CH347 通过 OpenOCD 采集变量的支持和 STM32F1 示例。**默认使用简体中文界面**，也可以切换到英文。若 Windows 缺少微软雅黑、黑体和宋体，程序会回退到英文。

## 下载和接线

从 [Releases](https://github.com/ZhiyuanYuanNJ/MCUViewer/releases/latest) 下载名称中带有 **Windows-x64.zip** 的便携包，完整解压到可写目录，例如 `D:\MCUViewer`。包内已有 MCUViewer、支持 CH347 的 OpenOCD、运行库、示例固件和绘图配置。GitHub 自动生成的 Source code 压缩包只包含源码。

1. 确认 Windows 已识别 CH347F。若设备管理器显示驱动异常，先安装与模块匹配的 WCH 驱动。
2. 断电接线。将探针的 SWDIO、SWCLK、GND 分别接到目标板的 SWDIO、SWCLK、GND。按模块说明核对接口电平和参考电压，再给开发板供电。
3. 退出占用探针的调试器和其他 OpenOCD 实例。启动器使用 CH347F 的 USB 标识 `1A86:55DE`，SWD 时钟为 1 MHz。

## 第一次看波形

| 板上程序 | 操作 |
| --- | --- |
| 已烧录本包的示例 | 双击 `Start.exe`，自动启动 OpenOCD 并加载 `demo.cfg`。普通启动不会烧写 Flash。 |
| 准备在 STM32F103ZE 示例板上体验 | 确认硬件匹配、原程序已备份后，双击 `Flash-Demo.cmd`。确认后会覆盖原程序，校验成功后复位并打开查看器。 |
| 使用自己的固件 | 双击 `Start.exe`，停止采集时打开自己的工程，或新建工程并选择 **CH347 (OpenOCD)**。导入与板上程序一致的 ELF/AXF，或手动配置变量地址和类型，再添加到图表。 |

**示例固件针对 STM32F103ZE，使用 PB5、PE5 驱动 LED。** 其他 STM32F1 板卡请先核对芯片、时钟和引脚，按需修改并重新编译 [Keil 工程](stm32f1/USER/test.uvprojx)。请勿直接将示例烧入接有其他负载的设备。

在变量查看器中选择分组，点击黄色的 **已停止** 开始采集。选择 **01 Auto** 看图形轮换，或选择 **04 Heart** 看心形轨迹。**05 Signals** 可对照信号和 LED 占空比。示例设置为 80 Hz，保留 280 个点。关闭查看器后，启动器会结束本次启动的 OpenOCD。

## 常见问题

- **无法连接**　查看解压目录的 `openocd.log`，检查供电、共地、SWD 接线和 USB 标识。启动器只在本机 `127.0.0.1:6666` 提供 Tcl 接口。直接打开 `MCUViewer.exe` 不会启动 OpenOCD。
- **波形静止或数值异常**　确认目标程序正在运行。`demo.cfg` 中 14 个变量的地址对应随包的 `demo.hex`。重新链接固件后地址可能改变，需用新生成的符号文件更新配置。
- **希望自行构建**　桌面程序使用 C++20、CMake 和 MinGW。源码仓库未包含预编译依赖，可从[上游对应版本](https://github.com/klonyyy/MCUViewer/tree/4be6621edff44fdb1fcc1e2333eb7d3253a18b05/third_party) 补齐 CMake 所引用的库和 GDB。启动器与配置位于 `launch/portable/`。

感谢原作者和贡献者。MCUViewer 的许可证见 [LICENSE](LICENSE)，随包第三方组件的许可说明见 `licenses/`。
