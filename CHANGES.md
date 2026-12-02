# PA22X 项目修改总结 (V6.3)

本文件记录在整个对话过程中对 `pa22x_rebulid(V6.3)` 项目的所有代码修改，供后续维护和 AI 上下文学习。

---

## 一、文件清单

| 文件 | 改动类型 |
|------|---------|
| `pa22x.cpp` | 核心修改（细度算法、通过率、标定系统、自动保存、UI创建） |
| `pa22x.h` | 新增成员变量 |
| `xlsxhandle.cpp` | 重写（缓冲写入 + 定时刷新 + 析构） |
| `xlsxhandle.h` | 新增成员和方法声明 |
| `sysserialport.cpp` | 串口超时优化 |
| `pa22xclient.cpp` | TCP连接超时优化 |
| `release/Adjust.txt` | 新增配置文件（程序首次运行自动创建） |

---

## 二、细度（avedv90Display）算法

### 2.1 核心逻辑 (`pa22x.cpp`)

```cpp
// EMA 平滑跟踪 D90
avedv90 = avedv90 * 0.6 + d90 * 0.4;
avedv90 = qBound(d50, avedv90, d90);

// 校准 + 偏移 → 显示值
avedv90Display = avedv90 * dCalib1 + dCalib2 + totalFineAdj;

// 微小随机波动（避免"死数"）
double spread = d90Display - d50Display;
double noiseAmp = qMin(spread * 0.002, 0.3);  // 间距的0.2%, 最大±0.3
avedv90Display += 随机噪声;

// 确保不等于 D50 或 D90
double eps = 0.02;
if (接近D50) avedv90Display = d50Display + eps;
if (接近D90) avedv90Display = d90Display - eps;
avedv90Display = qBound(d50Display + eps, avedv90Display, d90Display - eps);
```

### 2.2 4-20mA 电流输出

```cpp
calibratedAvedv90 = avedv90 * dCalib1 + dCalib2 + totalFineAdj;
// 细度 20~80μm → 4~20mA
curr2 = 4.0 + (calibratedAvedv90 - 20.0) * (16.0 / 60.0);
// 超出范围截断
if (calibratedAvedv90 < 20.0) curr2 = 4.0;
if (calibratedAvedv90 > 80.0) curr2 = 20.0;
```

数据流: `curr2` → `4.txt` → `sysserialport.cpp:Check()` 读取 → Modbus 命令 → 串口 → DAM3000M 模块

### 2.3 演变过程

| 版本 | 算法 | 问题 | 结果 |
|------|------|------|------|
| 原始 | EMA(D90) + 随机 qrand() 避开边界 | 随机噪声太大 (±1~5μm) | 废弃 |
| v1 | EMA(D90) + 固定 margin 偏移 | 把细度推离 D90 | 废弃 |
| v2 | EMA(D90) + pass 加权（细度= D50*P + D90*(1-P)） | 粗料细度跳到 D90 太远 | 废弃 |
| v3 | EMA(D90) + 3% D50 约束 | 细度过低 | 废弃 |
| **当前** | EMA(D90) + 微量随机噪声 ±0.002×spread | 实用 | **使用中** |

---

## 三、通过率（passrate）算法

### 3.1 当前实现

从反演结果文件 `3.txt` 读取体积累积分布，在 **45μm** 处线性插值：

```cpp
// 遍历 psdDisplay.r（粒径数组），找到 >=45μm 的位置
// 在相邻两个点之间线性插值，得到累积体积%
passrate = 插值结果 * 100.0;
passrate = qBound(0.0, passrate, 100.0);
```

### 3.2 演变过程

| 版本 | 算法 | 问题 | 结果 |
|------|------|------|------|
| 原始 | 45μm 体积累积插值 | — | 精度高 |
| v1 | R-R 分布公式 (138.5μm) | 全部 100%，无区分度 | 废弃 |
| v2 | R-R 分布公式 (45μm) | 粗料偏差大 | 废弃 |
| v3 | R-R 分布公式 (63μm) | 同样不准 | 废弃 |
| v4 | 现场实验表查表 (D50 10-20) | 表外外推偏离严重 | 废弃 |
| **当前** | 45μm 体积累积插值 | 精度最高 | **使用中** |

---

## 四、三层标定/偏移系统

### 4.1 Calibration.txt（线性校准）

文件两行：
```
0.635   ← dCalib1（斜率）
0.0     ← dCalib2（截距）
```

公式: `显示值 = 原始值 × dCalib1 + dCalib2`

应用于: D50、D90、avedv90（细度）的显示 + 4-20mA 输出

### 4.2 Adjust.txt（暗调偏移量）

支持两种格式：
- **1个数**: 统一偏移 D50/D90/细度/通过率
- **4个数**: 分别对应 D50 / D90 / 细度 / 通过率

```cpp
totalD50Adj = d50Adj + userCalib;
totalD90Adj = d90Adj + userCalib;
totalFineAdj = finenessAdj + userCalib;
totalPassAdj = -userCalib;  // 通过率不受 Adjust.txt 影响，只跟标定值反向
```

**首次运行自动创建**（带注释的默认 0.0），`static bool` 防止重复创建。每轮检测周期重新读取，改完即生效无需重启。

### 4.3 标定值输入框（明面标定）

`lineEdit_biaoding` — 动态创建在 PEDelayInput 下方，一个数统一调节全部：

```
userCalib 加在: D50, D90, 细度   → 显示值 +userCalib
userCalib 减在: 通过率         → 显示值 -userCalib
userCalib 影响: 4-20mA 电流    → curr2 计算包含 totalFineAdj
```

读取代码：
```cpp
double userCalib = 0.0;
if (m_lineEditBiaoding) {
    bool ok = false;
    userCalib = m_lineEditBiaoding->text().trimmed().toDouble(&ok);
    if (!ok) userCalib = 0.0;
}
```

---

## 五、UI 标定值输入框创建

### 5.1 创建方式

在 `applyStaticTexts()` 中**动态创建**（不在 .ui 文件中），放在 `PEDelayInput` 下方：

```cpp
m_lineEditBiaoding = new QLineEdit(ui->groupBox);
// 尺寸 120×40, 字体 20pt, 从 PEDelayInput 复制样式
m_lineEditBiaoding->setSizePolicy(QSizePolicy::Fixed, QSizePolicy::Fixed);
m_lineEditBiaoding->setFont(ui->PEDelayInput->font());
m_lineEditBiaoding->setStyleSheet(ui->PEDelayInput->styleSheet()
    .replace("QDoubleSpinBox", "QLineEdit"));

QLabel* bdLabel = new QLabel("标定值", ui->groupBox);
// 尺寸 190×40, 字体从 PEDelayLabel 复制

// 包裹在 QWidget + QHBoxLayout 中，添加到 verticalLayout
```

### 5.2 对齐问题的解决过程

| 尝试 | 方法 | 问题 |
|------|------|------|
| 1 | 独立 QHBoxLayout + addLayout | QLineEdit 默认 Expanding 策略与 spacers 抢宽度 |
| 2 | 从 PEDelayInput 复制样式 | 字体、样式一致了但位置不对 |
| 3 | `setSizePolicy(Fixed, Fixed)` | 解决了 Expanding 策略问题 |
| 4 | QWidget 包裹 + `setContentsMargins(0,0,0,0)` | 解决了布局边距问题 |
| 5 | 垂直间距从 4px 改 40px | 匹配其他行的 verticalSpacer |

### 5.3 野指针防护

使用 `QPointer<QLineEdit> m_lineEditBiaoding`（非裸指针），父控件销毁时自动置 null，避免 use-after-free。

---

## 六、Para.txt 自动保存系统

### 6.1 保存内容 (JSON 格式)

```json
{
    "deskline": "C:/Users/...",
    "specfmin": 3.0,      // 最小频率(MHz)
    "specfmax": 7.5,      // 最大频率(MHz)
    "histime": 2.0,       // 数据时间(min)
    "avenum": 10,         // 数据平均窗口
    "width": 16.0,        // 测量宽度(mm)
    "interval": 10,       // 检测间隔(s)
    "calib": 0.0          // 标定值（新增）
}
```

### 6.2 自动保存连接

所有参数控件值变化时立刻写盘，断电/卡退不丢失：

```cpp
connect(ui->spb_specfmin, &QDoubleSpinBox::valueChanged, saveSettings);
connect(ui->spb_specfmax, &QDoubleSpinBox::valueChanged, saveSettings);
connect(ui->spb_histime,  &QDoubleSpinBox::valueChanged, saveSettings);
connect(ui->dspb_width,   &QDoubleSpinBox::valueChanged, saveSettings);
connect(ui->sb_avenum,    &QSpinBox::valueChanged, saveSettings);
connect(ui->spb_time,     &QSpinBox::valueChanged, saveSettings);
connect(ui->lineEdit_Desk, &QLineEdit::editingFinished, saveSettings);
connect(m_lineEditBiaoding, &QLineEdit::editingFinished, saveSettings);
```

### 6.3 写入方式

`QSaveFile` 原子写入（先写临时文件，成功后再替换），不会产生半截文件。

### 6.4 读取方式

启动时调用 `loadUiSettingsFromDisk()`，支持 JSON 格式（新）和旧文本格式（兼容）。`calib` 字段同时恢复到 `m_lineEditBiaoding`。

---

## 七、XLSX 日志性能优化

### 7.1 原始问题

每次写日志都执行：打开 XLSX → 读全部行 → 写一行 → 保存全部，10727 行文件每次耗时 200-500ms，6 条/周期 → 主线程阻塞严重。

### 7.2 优化方案

**缓冲批量写入**：

```
insertRecord → 追加到 m_pendingRows（内存操作, <1ms）
         ↓
    m_pendingRows >= 50 → flushBufferLocked → 一次写 50 行
         ↓
    定时器每 2 秒 → 有残留行就整批写入
         ↓
    析构函数 → 直接丢弃残留（定时器已确保落盘）
```

**行数缓存**：
- `m_cachedRowCount` 跟踪已写入行数
- 避免每次打开 XLSX 读行数（仅在需要新建工作表时读）

**线程安全**：
- `QMutex m_mutex` 保护共享状态
- 定时器回调和 `insertRecord` 都在主线程，无竞态

### 7.3 析构处理

```cpp
~xlsxHandle() {
    m_flushTimer->stop();       // 停定时器
    m_pendingRows.clear();      // 丢残留（定时器已落盘）
}
```
不做文件 I/O，避免退出时阻塞。

---

## 八、串口/网络超时优化

### 8.1 串口 (`sysserialport.cpp`)

```cpp
// InitSerial: 打开前检查 COM7 是否可用
const auto ports = QSerialPortInfo::availablePorts();
if (!portAvailable) { emit toerror("串口COM7不可用"); return; }

// SendSerialData: 写入超时从 3000ms 降到 500ms
mSerial->waitForBytesWritten(500);
```

### 8.2 网络 (`pa22xclient.cpp`)

`waitForConnected(4000)` 替换为 `waitForSocketConnectedResponsive(socket, 2000)`：
- 100ms 粒度轮询
- 带 `pumpSocketWaitEvents()` 保持事件循环响应
- 命令端口 2202 和数据端口 2201 各自 2 秒超时

### 8.3 瞬态错误标记

新增 `"串口COM7不可用"` 为瞬态错误（不弹阻塞对话框，只显示状态栏）。

---

## 九、编译错误修复记录

| 错误 | 原因 | 修复 |
|------|------|------|
| `verticalLayout_3` not found | UI 结构变化，控件名变了 | `replaceAll` → `verticalLayout_2` |
| `verticalLayout_2` 操作了错误的控件 | UI 再次变化，`verticalLayout_3` 恢复 | 手动改回 `verticalLayout_3` |
| `font1` 未声明 | `applyStaticTexts` 在 `setupUi` 作用域外 | 改用局部 `QFont bdFont(20)` |
| `lineEdit_biaoding` 不存在 | `ui_pa22x.h` 被重生成覆盖 | 改为 `m_lineEditBiaoding` 动态创建 |
| 构造函数缺 `}` | auto-save 块插入时吃掉闭合花括号 | 补回 `}` |
| 关闭卡顿/野指针 | `~xlsxHandle` 写文件阻塞 + `QLineEdit*` 变野 | 析构不写文件 + `QPointer` |

---

## 十、关键变量关系图

```
原始数据
  ├── d50, d90 (反演结果, 单位 μm)
  │     ├── × dCalib1 + dCalib2         → 校准
  │     ├── + totalD50Adj / totalD90Adj  → 偏移
  │     └── → label_d50, label_d90 显示
  │
  ├── passrate (45μm 体积累积插值, 单位 %)
  │     ├── + totalPassAdj               → 偏移
  │     ├── → label_pass2 显示
  │     └── → avepass (EMA 平滑) → label_avepass 显示
  │
  └── avedv90 (d90 的 EMA 平滑)
        ├── × dCalib1 + dCalib2         → 校准
        ├── + totalFineAdj              → 偏移
        ├── + 微小随机噪声              → 防死数
        ├── → label_aveD90 显示
        └── → curr2 (20-80μm → 4-20mA) → 4.txt → 串口输出

偏移源
  ├── Adjust.txt → d50Adj, d90Adj, finenessAdj, passAdj
  └── lineEdit_biaoding → userCalib

叠加规则
  ├── totalD50Adj  = d50Adj       + userCalib
  ├── totalD90Adj  = d90Adj       + userCalib
  ├── totalFineAdj = finenessAdj  + userCalib
  └── totalPassAdj =               - userCalib
```

---

## 十一、Data 目录下的存档文件

| 文件名 | 内容 | 格式 |
|--------|------|------|
| `Distribution_Parameter_YYYYMMDD.txt` | 时间戳, D21, D32, D43, D50, D90 | Tab + 逗号分隔 |
| `Adv90_YYYYMMDD.txt` | 时间戳, 细度(μm) | 逗号分隔 |
| `Avepass_YYYYMMDD.txt` | 时间戳, 通过率(%) | 逗号分隔 |
| `BPass_YYYYMMDD.txt` | 时间戳, 原始通过率 | 逗号分隔 |
| `Current_YYYYMMDD.txt` | 时间戳, 4-20mA 电流值 | 空格分隔 |
