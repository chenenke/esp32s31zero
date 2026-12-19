# ESP32-S31-Zero + 1.69" ST7789V3 TFT: bring-up notes, SPI driver & desk clock/weather

**English summary** — Working ESP-IDF project for the Waveshare ESP32-S31-Zero (ESP32-S31,
RISC-V dual-core 320 MHz, a *preview* target in ESP-IDF v6.1) driving a 1.69" 240x280
ST7789V3 IPS TFT over 4-wire SPI. Includes: a reusable `st7789` component (fixes two bugs
in the vendor example: MADCTL written before soft-reset, and missing landscape GRAM
offset), a desk clock + weather station app (WiFi + SNTP + Open-Meteo, no API key),
and hard-won S31 bring-up notes: esptool's RTS "hard reset" is a no-op on S31 (the chip
stays in download mode); reset is triggered by a DTR falling edge with RTS selecting
download vs app; GPIO0 is a boot strapping pin and must not drive the panel backlight.
Verified on real hardware at SPI 40 MHz (~35 fps full-screen fill). Pinned to ESP-IDF
v6.1.1. Chinese sections below cover wiring, soldering and troubleshooting. MIT license.

---

# ESP32-S31-Zero + 1.69寸 ST7789V3 TFT 点屏项目（中文）

微雪 **ESP32-S31-Zero**（ESP32-S31，RISC-V 双核 320MHz）驱动 **1.69寸 IPS TFT 模块**
（8 针蓝板，ST7789V3，240×280，4 线 SPI）。

- 驱动组件：`components/st7789`（初始化序列移植自厂家 STM32 例程 `tftlcd.c` 的 TFT==169 分支，并修正其中两处 bug）
- 当前固件：`main/main.c` 桌面时钟+天气站（WiFi/SNTP/Open-Meteo）；
  点屏验证 demo（色轮/测速/旋转/计数器）见 git 历史 commit `28e47a2`
- 技术调研细节见 `docs/技术调研.md`（含实机 bring-up 记录）
- **状态**：2026-12-19 实机验证通过——硬件 SPI 40MHz 整屏填充 27.8ms/帧（≈35fps），
  WiFi/NTP/天气全链路通；天气版固件约 1.1MB（自定义 3MB 分区）。

## 一、接线（8 根线）

屏模块引脚顺序（丝印）：**GND VCC SCL SDA RES DC CS BLK**

| 屏引脚 | 接开发板 | 说明 |
| --- | --- | --- |
| GND | GND | 共地 |
| VCC | **5V** | 模块板载 XC6206 稳压到 3.3V，供 5V 最稳 |
| SCL | GPIO4 | SPI 时钟 |
| SDA | GPIO5 | SPI MOSI（只写，无 MISO） |
| RES | GPIO2 | 复位，低有效（模块自带 RC 复位，接了更可靠） |
| DC  | GPIO3 | 命令/数据选择 |
| CS  | GPIO1 | 片选，低有效（模块有 50K 下拉） |
| BLK | GPIO6 | 背光，**高电平点亮**（SS8050 三极管拉低 LEDK）。**不要用 GPIO0**：它是 boot strapping 脚，会被模块 BLK 的 be 结钳位到低电平，导致复位后一直进 download |

注意事项：

- **VCC 建议接 5V 脚**（USB VBUS 经 D1 引出）。接 3V3 也能亮，但 LDO 有压差，
  逻辑电压约 3.0V、背光偏暗，不推荐。
- 换引脚只需改 `main/main.c` 顶部的 `PIN_x` 宏（S31 的 SPI 走 GPIO 矩阵，任意脚可映射）。
- **不要占用**：GPIO33/34（与 USB Type-C 的 Serial/JTAG 复用，占了就失去下载/日志口）、
  GPIO36（Flash 电压 strapping，复位时不能被拉低）、GPIO37（JTAG 源选择）、
  **GPIO0（boot strapping：低电平=download 模式；屏 BLK 的 be 结会把它钳低）**。
  GPIO58/59 是 UART0 默认日志脚，本例留空。
- 板载 RGB LED 在 GPIO60、BOOT 键在 GPIO61，均不引出到邮票孔，不影响本接线。

### 不用面包板的三种接法

电气连接与上表完全一致，固件无需改动。

**方案一：排针 + 母对母杜邦线（调试阶段推荐）**

1. 开发板邮票孔焊 2.54mm 公排针：针从正面穿入、塑料座贴背面、正面焊接
   （与厂家 -M 版相同）。只焊左排 9 针（5V/GND/3V3/IO0~IO5）即可，右排可留空。
   -M 排针版免焊。
2. 屏模块焊 8P 公排针（包装一般附赠）。
3. 8 根母对母杜邦线按上表一对一连接，10cm 为宜，勿超 15cm。
4. USB-C 给开发板供电，屏 5V 由板子引出。

**方案二：直接焊接（最终成品）**

- 不焊排针，8 根 26~28AWG 细硅胶线或漆包线，每根 3~5cm，
  一端焊屏的 8 个过孔，另一端焊开发板左排邮票孔。
- 邮票孔先上锡、线头搪锡后快速点焊，烙铁勿久留（焊盘小易翘）。
- 焊后热熔胶/高温胶带做应力释放，避开底部天线区域。

**方案三：洞洞板底板（半永久）**

- 洞洞板（2.54mm 万能板）上焊两条母排针作插座，开发板可插拔；
  屏直焊或同样做插座；背面按上表飞 8 根线。

通用注意：开发板底部为贴片天线区域，走线/热熔胶/铜箔勿压住；
焊后用万用表蜂鸣档检查相邻引脚无连锡。

### 焊接要点（排针 / 邮票孔）

2.54mm 是最常见的标准间距，不算密；连锡主因是锡量过多，且易修复。

**工具**：温控烙铁 + 2~3mm 刀头/马蹄头（勿用极细尖头，接触面小传热差）、
0.6~0.8mm 细锡丝（粗锡丝易过量）、助焊剂、吸锡带；有铅锡丝约 320°C。

**步骤与手法**：

1. 固定：排针插进面包板、再把板子压上去焊（自然垂直不歪），无面包板用胶带固定；
   先焊两端各一脚定位，检查贴板、垂直后再焊其余脚。
2. 四步手法：烙铁头**同时贴住焊盘和引脚**加热 1~2s → 从焊点另一侧送锡 →
   **先撤锡丝、再撤烙铁** → 全程不超过 5s。
3. 焊点判断：光亮、微凹圆锥（火山形）= 合格；圆球"包子"= 锡多；拉尖 = 撤烙铁太慢。
4. 邮票孔：半孔面积小、升温快，烙铁勿久留（焊盘易翘）；一面吃不满锡可从另一面补。
5. 连锡修复：抹助焊剂，用干净烙铁头在两脚间拖走多余锡；或吸锡带压住加热吸走。
6. 收尾检查：万用表蜂鸣档量相邻引脚，不响即无连锡。

**名词**：洞洞板 = 带 2.54mm 孔阵的空白万能板（元件焊正面、背面飞线）；
母排针（排母）= 带金属夹片的黑色插座，与公排针对插，杜邦线母头即同结构带线版。

## 二、开发环境（本机已就绪）

- ESP-IDF **v6.1.1**（esp32s31 是 **preview 目标**，必须 v6.1+）；安装路径自定义，下文记作 `<IDF_PATH>`
- Python 环境：IDF 安装器自带的 python（通常在 `%USERPROFILE%\.espressif\python_env\` 下）

Windows 上 `python` 可能是商店空壳别名，直接跑 `export.ps1` 会失败；
激活后直接敲 `idf.py` 也可能踩同一个坑（包装函数仍调空壳 python）。
**每个新终端先执行下面两行（替换为你的实际路径），之后用 `& $py ...idf.py` 的方式调用**：

```powershell
$py = '<python_env>\Scripts\python.exe'
. (& $py '<IDF_PATH>\tools\activate.py' --export)
```

## 三、编译 / 烧录 / 监视

```powershell
cd <仓库根目录>
# 目标已设为 esp32s31；换 IDF 版本后才需重跑：
# & $py "$env:IDF_PATH\tools\idf.py" --preview set-target esp32s31
& $py "$env:IDF_PATH\tools\idf.py" build
& $py "$env:IDF_PATH\tools\idf.py" -p COMx flash monitor   # COMx 换成板子 Type-C 枚举出的串口
```

- 下载模式：正常情况 USB Serial/JTAG 自动进下载；失败时**按住 BOOT 再按 RESET** 后松开。
- Flash 容量默认按 16MB 配置（N16 系列）；若板子是 N32 系列，
  改 `sdkconfig.defaults` 为 `CONFIG_ESPTOOLPY_FLASHSIZE_32MB=y` 后重新 build。
- PSRAM 默认未启用（各版本 R16/R32 待确认），点屏不需要 PSRAM。
- 本机实测 Flash 为 **N16**（Manufacturer 0x20、Device 0x4018 = 16MB）。

### S31 复位 / 下载坑（本机实测，esptool v5.6 preview 支持不完善）

- **`--after hard-reset`（RTS 脉冲）在 S31 上无效**：烧录成功后芯片仍停在 download，
  表现为"烧录成功但屏不亮、无日志"。需按下面时序手动复位一次进 app。
- 实测 USJ 控制线语义：**DTR=True 保持复位**；**DTR 下降沿 = 复位触发**；
  下降沿瞬间 **RTS=False → 进 app**，RTS=True → 进 download。
- pyserial 及多数串口工具**开口默认置位 DTR/RTS**＝把板子按在复位里：
  打开后应立即 `dtr=False; rts=False`；关闭端口后控制线可能再次置位导致"串口消失"，
  此时**按一下 RESET 键**（或重插 USB）即复活。
- 复位进 app 的最小脚本（pyserial）：

```python
import serial, time
s = serial.Serial('COM15', 115200, timeout=0.2)
s.rts = False; s.dtr = True; s.rts = False
time.sleep(0.1)
s.dtr = False          # 下降沿 + RTS=F -> 进 app
s.close()
s2 = serial.Serial('COM15', 115200, timeout=0.2)  # 复位后重开
s2.dtr = False; s2.rts = False                    # 立刻释放复位
# ...读日志...
```

- **GPIO0 是 boot strapping 脚**：屏 BLK 接 GPIO0 会被模块 SS8050 的 be 结钳位到
  ~0.7V（低），复位必进 download（strap 寄存器 `GPIO_STRAP_REG` bit0=0 可验证）。
  本例 BLK 改接 **GPIO6**。

## 四、当前固件：桌面时钟 + 天气站（2026-12-19 起）

- WiFi STA（凭据在 `main/wifi_creds.h`，**本地文件不入库**；克隆后复制
  `main/wifi_creds.h.example` 为 `wifi_creds.h` 填自己的 SSID/密码）
- SNTP 对时 `ntp.aliyun.com`，时区 CST-8；日期星期行 + 大数字 HH:MM（秒点闪烁、秒进度条）
- 天气：Open-Meteo 免费 API（无 key，HTTPS + 证书束），济南坐标，10 分钟刷新；
  显示天气现象 / 风速 / 湿度 / 大温度 / 体感
- 状态栏：WiFi RSSI + IP；断线自动重连

上电预期：黑底 → "desk clock booting" → WiFi 连上后状态栏出 IP → NTP 同步后日期/大时钟出现
→ 天气行与橙色大温度出现（首次约 10~40s）。

点亮验证版 demo（色轮/填充测速/四向旋转/计数器）在 git 历史 **commit 28e47a2**，
`git show 28e47a2:main/main.c` 可取回；硬件 SPI 40MHz 整屏填充实测 27.8ms/帧≈35fps。

## 五、常见问题

| 现象 | 排查 |
| --- | --- |
| 全黑无显示 | BLK 是否接对/拉高；VCC 是否有电；RES 是否被拉低 |
| 背光亮但全黑（2026-12-19 实测根因） | **面包板中线槽隔半不连通**：跳线插 f–j 半、屏排针插 a–e 半＝电气断开。跳线必须与屏针同半同列。判别法：`st7789.c` 置 `ST7789_BITBANG 1` 烧入，整屏慢速色轮（白→黑→红→绿→蓝，每色约 2.5s）出现＝屏/驱动/接线全好；不出现＝信号没到屏 |
| 背光亮但白屏 | SPI 接线（SCL/SDA 是否接反）、DC/CS 是否接对；降 SPI 时钟到 20M/10M 试 |
| 图像整体偏移/缺边 | GRAM 偏移错：竖屏 y+20、横屏 x+20（驱动已处理，自改代码时注意） |
| 颜色反相（底片感） | 缺 `0x21` 反显命令，IPS 屏必须开 |
| 花屏/雪花 | SPI 时钟过高或线太长：降到 20MHz；杜邦线尽量短（<15cm） |
| 烧录后无日志 | 确认没把 GPIO33/34 挪作他用；监视器波特率任意（USB-JTAG 不走波特率） |
| 烧录成功但屏不亮、无日志 | 芯片停在 download：S31 上 esptool 硬复位无效，按第三节 DTR 下降沿时序复位一次 |
| 串口消失/打不开 | 端口关闭后控制线把芯片按在复位里：按 RESET 键或重插 USB；串口工具开口后先置 DTR/RTS=False |
| 复位后总进 download | GPIO0 被拉低（boot strapping）：检查 BLK 是否误接 GPIO0，改接 GPIO6 |

## 六、资料来源

- 开发板：https://docs.waveshare.net/ESP32-S31-Zero/ （含 ESP-IDF 开发、引脚定义）
- 屏原理图/产品图/厂家例程/手册：屏模块资料包（本地留存，未入库）：
  `原理图.png`、`产品正反图.png`、`40-tft_1_69_1\APP\tftlcd\tftlcd.c`、`ST7789V.pdf`
- 屏驱动例程：`...\模块-8针蓝板模块\40-tft_1_69_1\APP\tftlcd\tftlcd.c`（TFT==169 分支）
- ST7789 手册：`...\模块-8针蓝板模块\ST7789V.pdf`

## 七、出处与许可

- 初始化序列与 ASCII 字模提取自屏模块厂家例程（`tftlcd.c` 的 TFT==169 分支、`lcdfont.h`），
  特此致谢；本仓库对其做了 bug 修正与 ESP-IDF 移植。
- 模块电气分析依据厂家原理图（REV1.0）；开发板引脚/strapping 依据微雪官方 Wiki（见上节链接）。
- 时钟+天气应用移植自作者自有的 S3-Nano 参考工程（本地留存，未入库）。
- 许可证：**MIT**（见 `LICENSE`）。ESP32-S31 为 preview 目标，SDK API 可能随版本变化，
  本项目钉住 ESP-IDF v6.1.1；按现状提供，不作任何担保。
- WiFi 凭据不入库：复制 `main/wifi_creds.h.example` 为 `main/wifi_creds.h` 自行填写。