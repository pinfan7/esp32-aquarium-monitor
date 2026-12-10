# ESP32 Aquarium Monitor

基于 ESP32 的鱼缸水质监测与鱼种适配报警系统。

项目面向鱼缸日常监测，采集水温、pH、TDS 和浊度，通过 OLED 与本地网页显示检测结果，并根据所选鱼种的阈值进行蜂鸣器报警。用户可以在网页中完成传感器标定、修改报警阈值和保存配置。

**技术栈：** ESP32 · Arduino Framework · C++ · OneWire · I2C · ADC · Wi-Fi SoftAP · HTTP/JSON · NVS

## 主要功能

| 功能 | 实现方式 |
| --- | --- |
| 水质采集 | DS18B20 测温，三路 ADC 读取 pH、TDS 和浊度模块输出 |
| 传感器标定 | 网页完成 pH 两点标定、TDS 标准液系数标定、浊度清水零点与标准液两点标定 |
| 本地显示 | SSD1306 OLED 显示测量结果与系统状态，自动尝试 0x3C、0x3D 地址 |
| 网页管理 | ESP32 自建 Wi-Fi 热点，提供检测数据、鱼种配置、标定和静音接口 |
| 鱼种配置 | 内置 10 组鱼种参数，可分别修改温度、pH、TDS 和浊度报警阈值 |
| 报警控制 | 连续 3 次越限确认报警，连续 3 次恢复确认解除；支持静音 5 分钟 |
| 参数保存 | 使用 NVS 保存校准参数、鱼种阈值和当前选择 |
| 分模块调试 | 支持温度、pH、TDS、浊度、OLED、网页独立测试模式 |

## 软件设计

程序采用模块化结构，由 `App` 调度采样、显示、网页服务和报警。引脚、工作模式与定时参数集中在 [`Config.h`](AquariumMonitor/Config.h)，测量数据、校准参数与鱼种阈值统一定义在 [`Models.h`](AquariumMonitor/Models.h)。

```text
DS18B20 --------------------> TemperatureSensor --+
pH / TDS / 浊度模块 -> ADC -> 传感器换算模块 ------+--> Readings
                                                       |
网页设置与标定 -> WebUi -> Settings <-> Storage (NVS)    +--> OLED
                            |                          +--> HTTP/JSON
                            +--------------------------+--> Alarm -> 蜂鸣器
```

- **模拟采样与滤波：** 三路模拟输入使用 GPIO32、34、35，均属于 ADC1。切换通道后丢弃首次读数，每次采集 24 个电压值，排序后去除两端各 4 个值，对中间 16 个值取平均。
- **采样调度：** 使用 `millis()` 组织约 2 秒一次的采样和 1 秒一次的显示更新。DS18B20 设置为 10 位分辨率，温度转换请求与结果读取分开处理，转换期间主循环继续处理网页请求。
- **测量有效性：** 对电压、校准参数和数据新鲜度进行检查；无效数据在网页中返回 `null`，界面显示 `--`，报警模块进入 `CHECK` 状态。
- **标定与保存：** pH 第一点先暂存，第二点通过校验后一起写入 NVS；保存失败时不更新运行配置。TDS 使用实测水温补偿，浊度保留原始电压与相对变化供调试。
- **报警状态：** 区分初始化、待确认、正常、越限、数据异常和校准状态；校准期间暂停报警，静音期间仍保留网页报警状态。

上述时间与采样次数为程序配置，不作为测量精度或响应延迟的实测指标。

## 硬件连接

主控使用 ESP32-WROOM-32E 开发板，开发环境选择 `ESP32 Dev Module`。全部模块共地。

| 模块 | 信号连接 | 供电 |
| --- | --- | --- |
| DS18B20 | DATA → GPIO4；DATA 与 3V3 之间接 4.7 kΩ 上拉 | 3.3 V |
| pH 模块 | Po/AO → 独立 10 kΩ / 10 kΩ 分压 → GPIO34 | 5 V |
| TDS Meter V1.0 | A/AO → GPIO35，模拟输出不超过 3.3 V | 5 V |
| 浊度模块 | A → 独立 10 kΩ / 10 kΩ 分压 → GPIO32 | 5 V |
| SSD1306 OLED | SDA → GPIO21；SCL/SCK → GPIO22 | 3.3 V |
| 有源蜂鸣器模块 | SIG → GPIO25，低电平触发 | 3.3 V |

ESP32 GPIO 不接入 5 V 信号，模拟输出需按接线说明处理。详细分压连接见 [`docs/wiring.md`](docs/wiring.md)。

## 快速开始

### 1. 安装环境

| 组件 | 版本 |
| --- | --- |
| Arduino IDE | 2.x |
| esp32 by Espressif Systems | 3.3.12 |
| OneWire | 2.3.8 |
| DallasTemperature | 4.0.6 |
| Adafruit SSD1306 | 2.5.17 |
| Adafruit GFX Library | 1.12.6 |
| Adafruit BusIO | 1.17.4 |

在 Arduino IDE 的开发板管理器和库管理器中安装以上组件。完整列表见 [`docs/dependencies.txt`](docs/dependencies.txt)。

### 2. 编译和烧录

1. 下载仓库并解压，打开 [`AquariumMonitor/AquariumMonitor.ino`](AquariumMonitor/AquariumMonitor.ino)。保留同目录的 `.h` 和 `.cpp` 文件，Arduino 会一起编译。
2. 开发板选择 `ESP32 Dev Module`，Flash Size 选择 `4MB`，分区使用默认配置，Upload Speed 选择 `115200`。
3. 选择开发板实际对应的串口，点击“验证”，通过后点击“上传”。
4. 串口监视器设置为 `115200`，查看初始化、采样和系统状态输出。

### 3. 打开网页

1. 连接 ESP32 热点 `Aquarium-ESP32`，默认密码为 `Aquarium123`。
2. 浏览器访问 `http://192.168.4.1/`。
3. 完成传感器标定，选择鱼种并保存阈值，随后查看实时数据和报警状态。

热点用于设备本地访问，无需外部路由器。热点名称和密码可以在 `Config.h` 中修改，修改后重新编译烧录。

### 4. 标定传感器

网页提供“开始校准并暂停报警”与“结束校准并恢复监测”操作。

| 项目 | 操作 |
| --- | --- |
| pH | 使用两种不同缓冲液，分别输入标称 pH 并记录；第二点通过校验后保存。两点 pH 差至少为 0.5，引脚电压差至少为 10 mV |
| TDS | 温度探头与 TDS 探头放入同一份标准液，输入标准液的 ppm 值并保存系数 |
| 浊度 | 先记录清水零点，再记录已知 NTU 标准液；当前算法要求标准液电压比清水点低超过 10 mV |

pH 与浊度标定使用分压后实际采集的电压，改变分压电阻或探头后需重新标定。TDS 为总溶解性固体指标，与 GH/KH 硬度不同；浊度使用标定点建立线性换算，测量精度需结合标准液和参考仪器验证。

## 工程结构

```text
.
├── AquariumMonitor/
│   ├── AquariumMonitor.ino        # Arduino 入口
│   ├── App.h / App.cpp           # 初始化与主循环调度
│   ├── Config.h                  # 引脚、工作模式和定时配置
│   ├── Models.h                  # 数据模型和鱼种参数
│   ├── AnalogInput.h / .cpp      # ADC 采集与滤波
│   ├── TemperatureSensor.h / .cpp
│   ├── PhSensor.h / .cpp
│   ├── TdsSensor.h / .cpp
│   ├── TurbiditySensor.h / .cpp
│   ├── Display.h / .cpp          # OLED 显示
│   ├── Alarm.h / .cpp            # 报警判定与输出
│   ├── Storage.h / .cpp          # NVS 参数持久化
│   ├── WebUi.h / .cpp            # HTTP 接口
│   ├── WebPage.h                 # 网页资源
│   └── SOURCES.md                # 资料来源与第三方声明
├── docs/
│   ├── wiring.md                 # 详细接线说明
│   └── dependencies.txt          # 依赖版本
└── README.md
```

## 调试模式

默认配置为 `MODE_FULL`，启用完整功能。排查单个模块时，在 `Config.h` 中修改 `AQUARIUM_MODE`，重新编译上传。

| 模式 | 用途 |
| --- | --- |
| `MODE_TEMPERATURE` | 温度探头识别与采集 |
| `MODE_PH` | pH 输入电压与校准状态检查 |
| `MODE_TDS` | TDS 信号检查；串口估算值使用假设 25 °C |
| `MODE_TURBIDITY` | 浊度输入与 OLED 联合调试 |
| `MODE_OLED` | OLED 初始化、地址与显示测试 |
| `MODE_WEB` | 网页和阈值配置独立调试，不生成传感器模拟读数 |

## HTTP 接口

| 方法 | 路径 | 功能 |
| --- | --- | --- |
| GET | `/` | 网页界面 |
| GET | `/data` | 测量结果、原始电压、报警及标定状态 |
| GET | `/profiles` | 鱼种阈值配置 |
| POST | `/profile` | 保存鱼种选择与阈值 |
| POST | `/cal` | 开始、记录、保存或结束标定 |
| POST | `/mute` | 蜂鸣器静音 5 分钟 |

## 资料来源

传感器公式、鱼种参数参考和第三方示例声明见 [`AquariumMonitor/SOURCES.md`](AquariumMonitor/SOURCES.md)。所用第三方库的许可由各自项目规定，原示例声明随源码保留。
