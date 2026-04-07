# CPU Profiler - 详细的 CPU 性能分析工具

## 📋 项目概述

**CPU Profiler** 是一个功能强大的 C++ 开发的 Linux CPU 性能分析工具，能够详细地监控和分析系统 CPU 核心的使用情况、线程占用分布以及代码级热点。该工具通过整合系统级的采样数据、线程分析和 perf 工具的代码级追踪，提供了多维度的 CPU 性能诊断能力。

## ✨ 主要功能

### 1. **实时 CPU 核心监控**
- 按秒级精度采样所有或指定 CPU 核心的使用率
- 支持灵活的核心选择方式：单个核心、核心范围、多个不同核心的组合
- 默认采样所有可用 CPU 核心，采样周期为 60 秒（可自定义）

### 2. **CPU 使用统计分析**
- **最小使用率**：采样周期内核心的最低使用率
- **最大使用率**：采样周期内核心的最高使用率
- **平均使用率**：采样周期内核心的平均使用率
- 生成 CSV 格式的统计报告便于进一步分析

### 3. **实时CPU使用趋势可视化**
- 使用 matplotlib 生成动态折线图展示采样期间每个核心的使用率变化趋势
- 支持多核心同时绘制，生成 PNG 格式的高质量图表
- 图表包含详细的轴标签和核心标识（16 个核心以内显示图例）

### 4. **线程级占用分析**
- 对每个被监控的 CPU 核心执行线程快照分析
- 按 CPU 时间滴答数（累计占用时间）降序列出该核心上的活跃线程
- 展示线程 ID (TID)、线程名称、CPU 时间滴答数等关键信息
- 文本报告格式清晰易读，便于快速定位高负载线程

### 5. **代码级热点追踪**
- 对每个被监控的核心进行 Linux `perf` 工具的采样记录
- 采用调用栈追踪（`-g` 参数）获取完整的函数调用关系
- 生成详细的代码级热点分析报告，帮助定位性能瓶颈所在的具体函数和代码位置

## 📦 输出文件

工具运行后会自动生成以下文件：

| 文件名 | 描述 | 格式 |
|-------|------|------|
| `cpu_report.csv` | CPU 核心统计数据（最小/最大/平均使用率） | CSV |
| `cpu_usage.png` | CPU 使用率随时间变化的趋势图 | PNG 图片 |
| `threads_analysis.txt` | 每个核心上的线程占用分析 | 文本 |
| `perf_report_core_N.txt` | 第 N 个核心的代码级热点报告 | 文本 |
| `perf_summary_core_N.txt` | 第 N 个核心的代码级热点汇总报告 | 文本 |

## 🚀 快速开始

### 系统依赖

安装必要的编译工具和依赖库：

```bash
# Ubuntu/Debian
sudo apt-get install build-essential cmake python3-dev python3-matplotlib

# CentOS/RHEL
sudo yum install gcc-c++ cmake python3-devel python3-matplotlib

# Fedora
sudo dnf install gcc-c++ cmake python3-devel python3-matplotlib
```

**必需的工具：**
- GCC 或 Clang（支持 C++17）
- CMake 3.10+
- Python 3 开发库
- matplotlib Python 库
- Linux perf 工具

### 编译

```bash
cd ~/cpu_profiler
mkdir -p build && cd build
cmake ..
make
```

编译成功后会在 `build` 目录生成 `cpu_profiler` 可执行文件。

### 基本用法

#### 1. 默认模式（分析所有核心，采样60秒）

```bash
./cpu_profiler
```

输出示例：
```
💡 未指定 --cores 参数。默认分析所有可用 CPU 核心。

🚀 准备监控的核心: 0, 1, 2, 3, 4, 5, 6, 7
⏱️  采样时长: 60 秒
====================================
开始采样 CPU 数据...
已采样: 60 / 60 秒

[核心 0 统计] 最低: 2.5% 最高: 45.3% 平均: 18.7%
[核心 1 统计] 最低: 1.2% 最高: 32.8% 平均: 12.4%
...
```

#### 2. 指定采样时长

```bash
./cpu_profiler --duration=30
```

分析所有核心，采样时长 30 秒。

#### 3. 指定特定的 CPU 核心

```bash
./cpu_profiler --cores=0,2,4
```

仅分析核心 0、2、4，采样 60 秒。

#### 4. 指定核心范围

```bash
./cpu_profiler --cores=0-3
```

分析核心 0 到 3（包含 0 和 3），采样 60 秒。

#### 5. 混合指定核心

```bash
./cpu_profiler --cores=1-5,7,10-12
```

分析核心 1-5、7、10-12，采样 60 秒。

#### 6. 同时指定采样时长和核心

```bash
./cpu_profiler --duration=20 --cores=0-7
```

分析核心 0-7，采样 20 秒。

#### 7. 查看帮助信息

```bash
./cpu_profiler --help
# 或
./cpu_profiler -h
```

## 📊 输出文件详解

### 1. `cpu_report.csv`

包含每个被监控核心的统计数据：

```csv
Core,Min(%),Max(%),Avg(%)
0,1.2,45.5,18.3
1,0.8,32.7,12.1
2,2.1,50.2,22.5
```

**用途：**
- 导入 Excel 或其他数据分析工具进行深度分析
- 制作自定义的性能对比图表
- 与历史数据进行趋势对比

### 2. `cpu_usage.png`

时间序列折线图，展示采样期间每个核心的使用率变化：

- **X 轴**：时间（秒）
- **Y 轴**：使用率（%）
- **各条线**：不同 CPU 核心

**用途：**
- 快速观察系统负载变化趋势
- 识别负载波动和峰值
- 用于报告和演示

### 3. `threads_analysis.txt`

详细的线程级占用分析报告：

```
=========================================
         CPU 核心线程占用分析报告
         (已按历史累计占用时间降序排列)
=========================================

--- 核心 0 上的活跃线程快照 ---
TID        | 线程名称                | CPU时间滴答 (累计)
------------------------------------------------------------
12345      | worker_thread_1        | 45678
12346      | worker_thread_2        | 32156
12347      | io_handler             | 8234

--- 核心 1 上的活跃线程快照 ---
...
```

**用途：**
- 识别哪些线程消耗最多的 CPU 时间
- 快速定位高负载线程
- 了解线程到核心的分布情况

### 4. `perf_report_core_N.txt`

Linux perf 工具生成的代码级热点追踪报告： `perf_summary_core_N.txt`

```
# Overhead  Command          Shared Object     Symbol
# ........  ...............  ................  .......................
    45.23%  worker           [kernel.vmlinux]  [k] system_call_fastpath
    12.34%  worker           worker            [.] compute_kernel
     8.92%  worker           worker            [.] data_processing
     ...
```

**用途：**
- 定位性能瓶颈所在的具体函数
- 分析函数调用的开销分布
- 指导代码优化方向

## 🔧 技术实现细节

### 核心工作流程

```
┌─────────────────────────────────────────────────┐
│  1. 参数解析                                     │
│     - 解析命令行参数 (--duration, --cores)      │
│     - 验证参数的合法性                           │
└──────────────────┬──────────────────────────────┘
                   │
┌──────────────────▼──────────────────────────────┐
│  2. 初始化监控器                                 │
│     - 从 /proc/stat 读取初始 CPU 状态            │
│     - 初始化 matplotlib 后端                    │
└──────────────────┬──────────────────────────────┘
                   │
┌──────────────────▼──────────────────────────────┐
│  3. 采样循环 (按秒计)                            │
│     - 每秒读取一次 /proc/stat                   │
│     - 计算相对使用率 = (总增量-空闲增量)/总增量  │
│     - 记录历史数据                               │
│     - 更新最小/最大值                            │
└──────────────────┬──────────────────────────────┘
                   │
┌──────────────────▼──────────────────────────────┐
│  4. 统计分析                                     │
│     - 计算平均使用率                             │
│     - 导出 CSV 报告                             │
│     - 生成 PNG 趋势图                           │
└──────────────────┬──────────────────────────────┘
                   │
┌──────────────────▼──────────────────────────────┐
│  5. 线程分析                                     │
│     - 扫描 /proc/[pid]/task/[tid]/stat          │
│     - 提取当前运行核心的信息                      │
│     - 按 CPU 时间滴答排序                       │
│     - 生成线程分析报告                           │
└──────────────────┬──────────────────────────────┘
                   │
┌──────────────────▼──────────────────────────────┐
│  6. 代码级热点追踪 (每核心5秒)                   │
│     - 执行 perf record -C <core_id> -g          │
│     - 执行 perf script 导出数据                 │
│     - 生成代码热点报告                           │
└──────────────────────────────────────────────────┘
```

### 关键算法

#### CPU 使用率计算

```cpp
// 从 /proc/stat 读取的字段：
// cpu user nice system idle iowait irq softirq steal

unsigned long long total_delta = new_total - old_total;
unsigned long long idle_delta = new_idle - old_idle;
double usage = (total_delta - idle_delta) / total_delta * 100.0;
```

#### 线程排序

按 CPU 时间滴答数（用户态 + 内核态）降序排列：

```cpp
std::sort(threads.begin(), threads.end(),
    [](const ThreadData& a, const ThreadData& b) {
        return a.ticks > b.ticks;  // 降序
    }
);
```

## 📈 使用场景

### 场景 1：系统性能基准测试
```bash
./cpu_profiler --duration=120 --cores=0-15
```
在生产工作负载下采样 2 分钟，获得基准性能数据。

### 场景 2：排查高 CPU 占用问题
```bash
./cpu_profiler --duration=30 --cores=0-3
```
快速采样可能有问题的核心，识别高负载线程和热点函数。

### 场景 3：多核心负载均衡分析
```bash
./cpu_profiler
```
默认分析所有核心，检查负载是否均匀分布。

### 场景 4：应用性能优化前后对比
```bash
# 优化前
./cpu_profiler --duration=60 > profile_before.log

# 优化后
./cpu_profiler --duration=60 > profile_after.log
```
对比两个版本的性能数据和代码热点。

## ⚠️ 注意事项

### 权限要求

- **基础采样**：可以普通用户运行，采集用户态数据
- **完整的代码级追踪**：需要运行 `perf` 工具
  - 某些系统需要 `sudo` 权限
  - 或者配置 `/proc/sys/kernel/perf_event_paranoid` 参数

```bash
# 如需完整权限
sudo ./cpu_profiler --cores=0-7

# 或调整系统参数
sudo bash -c 'echo 0 > /proc/sys/kernel/perf_event_paranoid'
./cpu_profiler --cores=0-7
```

### 性能影响

- **采样开销**：最小，每秒仅读取 /proc/stat 文件
- **内存使用**：与采样时长和核心数成正比（通常 < 10 MB）
- **对系统的影响**：几乎无感知

### 已知限制

1. 线程快照反映的是当前时刻的状态，不是整个采样周期的累计
2. `perf` 工具的追踪精度依赖系统的性能事件计数器配置
3. 高负载系统下可能丢失部分采样数据

## 🛠️ 编译选项与扩展

### 修改采样间隔

编辑 [src/cpu_profiler.cpp](src/cpu_profiler.cpp#L164)，修改 `sample()` 方法中的睡眠时间：

```cpp
std::this_thread::sleep_for(std::chrono::milliseconds(500));  // 改为 500ms
```

### 添加自定义指标

在 `CoreStats` 结构体中添加新字段，例如中位数、标准差等。

### 集成到监控系统

可以通过脚本定期调用，将输出导入到 Prometheus、Grafana 等监控平台。

## 📝 示例工作流

### 完整的性能分析工作流

```bash
#!/bin/bash

# 1. 运行 CPU Profiler
./cpu_profiler --duration=60 --cores=0-7

# 2. 查看统计摘要
head -5 cpu_report.csv

# 3. 查看高负载线程
grep -E "^\d+.*\|.*\|" threads_analysis.txt | head -10

# 4. 分析代码热点
grep -E "% " perf_report_core_0.txt | head -15

# 5. 导出结果供后续分析
tar czf cpu_profile_report.tar.gz *.csv *.png *.txt
```

## 🐛 故障排除

### 问题：无法找到 Python3 库

**解决方案：**
```bash
# Ubuntu/Debian
sudo apt-get install python3-dev

# 如果仍有问题，指定 Python 路径
cmake .. -DPython3_ROOT_DIR=/usr

# 或手动指定
cmake .. -DPython3_EXECUTABLE=$(which python3)
```

### 问题：`perf` 工具未找到

**解决方案：**
```bash
# Ubuntu/Debian
sudo apt-get install linux-tools-generic

# CentOS/RHEL
sudo yum install perf

# 验证安装
perf --version
```

### 问题：权限被拒绝运行 perf

**解决方案：**
```bash
# 方案 1：使用 sudo
sudo ./cpu_profiler

# 方案 2：调整内核参数（需要 root）
sudo bash -c 'echo 0 > /proc/sys/kernel/perf_event_paranoid'
./cpu_profiler

# 方案 3：添加用户到 perf 组
sudo usermod -a -G perf $USER
newgrp perf
```

### 问题：matplotlib 图表无法生成

**解决方案：**
```bash
# 安装 matplotlib
pip3 install matplotlib

# 或系统包管理器
sudo apt-get install python3-matplotlib

# 验证 matplotlib
python3 -c "import matplotlib; print(matplotlib.__version__)"
```

## 📚 参考资源

- [Linux /proc/stat 文档](https://man7.org/linux/man-pages/man5/proc.5.html)
- [perf 工具指南](https://perf.wiki.kernel.org/)
- [matplotlib-cpp 项目](https://github.com/lava/matplotlib-cpp)
- [C++17 filesystem 文档](https://en.cppreference.com/w/cpp/filesystem)

## 📄 许可证

本项目采用 MIT 许可证，详见项目根目录的 LICENSE 文件。

## 🤝 贡献

欢迎提交 Issue 和 Pull Request，共同改进 CPU Profiler！

---

**最后更新：** 2026-04-07  
**版本：** 1.0  
**维护者：** CPU Profiler Team
