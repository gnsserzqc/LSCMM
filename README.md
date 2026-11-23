# LSCMM

GNSS 多路径建模、改正解算与结果分析工具。

**作者：**张奇超 · 田玉淼 · 刘志芳

## 项目介绍

LSCMM 的全称为 Least squares collocation multipath mitigation（最小二乘配置多路径抑制）。
软件使用训练观测建立单差多路径地图，对独立日期进行多路径改正解算。
C++ 负责核心 GNSS 解算和经验协方差计算；Python 负责输入准备、参数拟合、
任务调度与结果分析。

## 主要功能

- 支持 GPS（G）、北斗（C）和 Galileo（E）。
- 支持多日建模、多日解算和多系统、多方法组合。
- 支持格网、简单移动平均、最小二乘配置、加权移动平均和克里金多路径改正方法。
- C++ 计算经验协方差和变异函数，Python 自动拟合参数。
- 支持准备精密产品；两站坐标可手动指定，或通过 SINEX 周解、单点定位（SPP）获取。
- 输出改正双差残差、流动站 ECEF XYZ 和运行报告。
- 紧凑结果目录，600 dpi jet 色带天空图。
- 多系统、多方法位置与残差分析，输出 CSV 和 600 dpi 柱状图。

### 改正方法

| 命令参数 | 中文名称 | 英文名称 |
|---|---|---|
| Grid | 格网方法 | Grid method |
| SMA | 简单移动平均方法 | Simple moving average |
| LSC | 最小二乘配置方法 | Least-squares collocation |
| WMA | 加权移动平均方法 | Weighted moving average |
| kriging | 克里金方法（TODO，暂不可用） | Kriging (disabled) |

克里金改正和 `fit-variogram` 命令暂不开放。旧项目、批处理脚本和配置中请移除
`kriging`，或改用有效方法并重新准备对应参数和任务。

## 下载与使用

正式版本：[v0.1.0](https://github.com/gnsserzqc/LSCMM/releases/tag/v0.1.0)。
请根据使用方式选择附件，并完整解压；Windows 建议使用较短目录。

| 下载附件 | 适用情况 |
|---|---|
| [源码版：LSCMM-v0.1.0-source.zip](https://github.com/gnsserzqc/LSCMM/releases/download/v0.1.0/LSCMM-v0.1.0-source.zip) | Windows/Linux，自行编译；包含 C++、Python 脚本和示例数据 |
| [Windows 即用版：LSCMM-v0.1.0-windows-x86_64.zip](https://github.com/gnsserzqc/LSCMM/releases/download/v0.1.0/LSCMM-v0.1.0-windows-x86_64.zip) | Windows x64，包含已编译后端、Python 运行环境、依赖和示例数据 |
| [SHA256SUMS.txt](https://github.com/gnsserzqc/LSCMM/releases/download/v0.1.0/SHA256SUMS.txt) | 下载文件的 SHA-256 校验值 |

### 环境要求

| 使用方式 | 用户需要准备的环境 |
|---|---|
| Windows 源码版 | Python 3.10+（含 pip）、CMake 3.16+、Ninja、支持 C++20 的 MinGW-w64；工具加入 PATH |
| Linux 源码版 | Python 3.10+（含 pip）、CMake 3.16+、Ninja、支持 C++20 的 C++ 编译器及配套构建工具 |
| Windows x64 即用版 | Windows x64；包内已包含后端和 Python 依赖，无需另外安装 Python 或编译器 |

### Windows 即用版

下载并完整解压 **windows-x86_64.zip**，在解压后的项目根目录打开 CMD 或 PowerShell：

```bat
.\check.bat
.\lscmm.bat solve --help
.\example\run.bat
```

`check.bat` 检查内置 Python 依赖和后端，`example\run.bat` 运行完整示例。
无需安装 Python、编译器，也不需要运行 `setup.bat`。
完成后打开 `example/output/本次运行/report.html`。
处理自己的数据时，使用下文的 `solve` 命令，或修改 `process.bat` 中的输入参数。

### 源码版：Windows

安装 Python 3.10+、CMake 3.16+、Ninja 和支持 C++20 的 MinGW-w64，加入 PATH。
在项目目录打开 PowerShell：

```powershell
.\setup.bat --jobs 4
.\lscmm.bat --help
.\example\run.bat
```

`setup.bat` 安装 Python 依赖并编译后端；`--jobs 4` 表示最多 4 个并行编译任务。
此处使用用户已有的 Python，需能通过 pip 安装依赖。

### 源码版：Linux

Ubuntu/Debian 示例；较老发行版需要升级工具以满足版本要求：

```sh
sudo apt-get update
sudo apt-get install build-essential cmake ninja-build python3 python3-pip
sh setup.sh --jobs 4
sh lscmm.sh --help
sh example/run.sh
```

`setup.sh` 安装 Python 依赖并编译后端，`--jobs` 的含义同上。
如果发行版不允许向系统 Python 安装包，请通过 `LSCMM_PYTHON` 选择允许安装依赖的 Python，
不要使用 sudo pip 或强制覆盖系统环境。Linux 使用源码版，不提供即用附件。

## 快速开始

### 内置数据示例

两个下载包均包含 `example/data/obs`、`example/data/sp3` 和 `example/data/ant`。
源码版先完成 setup；Windows 即用版先运行 check。在项目根目录执行：

```text
.\example\run.bat
```

```sh
sh example/run.sh
```

示例使用 MATE/MAT1：2025-01-10 建图，2025-01-11 至 13 日解算。
默认使用本地产品和观测头近似坐标，不联网获取输入；坐标不作为真值。
示例结果保存在 example/output/，内部缓存保存在 example/product/。
安装、算例参数和结果文件说明见 [中文版用户说明书](doc/%E8%AF%B4%E6%98%8E%E4%B9%A6_ZH.docx)。
Windows 源码版与即用版均已完成该示例：六个改正任务成功，输出三天残差、
每天 2880 个历元的 ECEF XYZ 和 600 dpi 天空图。
此验证确认流程和输出有效，不代表对真值的精度验收；本次未重新验证 Linux 完整算例或在线下载。

### 使用自己的观测数据

将两站短命名观测放入 data/，如 mate0020.24o、mat10020.24o。
每个日期必须有两站配对数据。请将示例中的目录、测站和日期替换为实际值。

Windows 单行命令，可在 CMD 或 PowerShell 中执行：

```text
.\lscmm.bat solve --obs ./data --rover MATE --reference MAT1 --map-dates 2024-01-02,2024-01-03 --evaluation-dates 2024-01-04 --systems G --frequency 0 --methods LSC --output ./output --product-dir ./product --jobs 2
```

Linux：

```sh
sh lscmm.sh solve \
  --obs ./data --rover MATE --reference MAT1 \
  --map-dates 2024-01-02,2024-01-03 \
  --evaluation-dates 2024-01-04 \
  --systems G --frequency 0 --methods LSC \
  --output ./output --product-dir ./product --jobs 2
```

示例用 1 月 2、3 日建图，计算 1 月 4 日。建模和解算日期不能重叠。
`--systems G,C,E --methods LSC,WMA` 可运行组合任务。
解算命令中的 `--jobs` 限制并行改正任务数，不控制其他处理阶段。
信号索引以 `bin/LSCMM[.exe] --capabilities` 为准。

本地产品参数：`--sp3-dir ./sp3 --ant-file ./ant/igs20.atx`。
手动坐标参数：`--rover-xyz X Y Z --reference-xyz X Y Z`。
也可编辑并执行 process.bat 或 process.sh。全部选项见 solve --help。

## 输出结果

打开 output/本次运行/report.html。从 output 开始，发布结果最多三层目录。
内部执行缓存位于 product/work/，需要续算时不要删除。

| 文件或目录 | 内容 |
|---|---|
| results/ | 改正残差 .res 和流动站坐标 .pos |
| plots/ | 拟合图、600 dpi jet 天空图 |
| models/ | 地图与模型记录 |
| logs/、work/ | 日志、来源与续算记录 |
| project.json、parameters.json | 原始输入与实际使用参数 |

新 .pos 文件为 `epoch_index X_m Y_m Z_m mjd`，带 ECEF_XYZ 标记，单位米。
历史未标记的 NEU 文件不会自动转换。同次运行天空图使用统一对称色标，
范围由所有有效残差的最大绝对值决定。

## 对比分析

```text
.\analyze.bat --input ./output/具体运行目录 --output ./comparison
```

```sh
sh analyze.sh ./output/具体运行目录 --output ./comparison
```

默认以共享平均坐标为参考，所得统计量反映坐标离散程度，不代表相对真值的定位精度。
可追加 `--reference-xyz X Y Z` 或 `--sinex ./weekly.snx` 设置参考。
VRR 需追加 `--uncorrected ./baseline_residuals` 提供未改正残差，
analyze 不会自动执行未改正基准解算。打开 comparison/report.html 查看 CSV 与柱状图。

## 已发表论文

本项目相关研究成果如下，引用时请根据实际采用的方法选择对应论文。

1. Tian, Y., Liu, Z., Lin, M. *et al.* Modelling and mitigation of GNSS multipath effects by least-squares collocation considering spatial autocorrelation. *Journal of Geodesy*, **97**, 37 (2023). https://doi.org/10.1007/s00190-023-01726-0
2. Liu, Z., Tian, Y., Xiong, W., *et al.* A local filtering approach to mitigating the GNSS multipath effects in relative precise positioning considering the multipath spatial correlation. *Advances in Space Research*, **74**(6), 2709–2727 (2024).

---

# LSCMM

GNSS multipath modelling, correction and result analysis for relative positioning.

**Authors:** Zhang Qichao · Tina Yumiao · Liu Zhifang

## Overview

LSCMM stands for Least squares collocation multipath mitigation.
It builds single-difference multipath maps from training observations and applies
them to separate evaluation dates. C++ performs GNSS processing and empirical
covariance computation; Python handles input preparation, model fitting, task
scheduling and analysis.

## Features

- GPS (G), BDS (C) and Galileo (E).
- Multiple training/evaluation days and system/method combinations.
- Grid, simple moving average, least-squares collocation, and weighted moving average corrections.
- C++ empirical covariance/variogram computation and Python parameter fitting.
- Precise-product preparation and station coordinates from manual XYZ, SINEX or SPP.
- Corrected double-difference residuals and rover ECEF XYZ positions.
- Compact published outputs, 600 dpi jet sky plots and HTML reports.
- Position/residual comparisons, CSV statistics and 600 dpi bar charts.

### Correction methods

| Command value | Method |
|---|---|
| Grid | Grid method |
| SMA | Simple moving average |
| LSC | Least-squares collocation |
| WMA | Weighted moving average |
| kriging | Kriging (TODO, disabled) |

Kriging corrections and the `fit-variogram` command are disabled. Remove
`kriging` from older projects, batch scripts, and configurations, or select a
supported method and regenerate its parameters and tasks.

## Download and usage

Stable release: [v0.1.0](https://github.com/gnsserzqc/LSCMM/releases/tag/v0.1.0).
Choose an archive below and extract it completely. Use a short path on Windows.

| Download | Intended use |
|---|---|
| [Source: LSCMM-v0.1.0-source.zip](https://github.com/gnsserzqc/LSCMM/releases/download/v0.1.0/LSCMM-v0.1.0-source.zip) | Build on Windows/Linux; includes C++, Python scripts and example data |
| [Windows ready-to-run: LSCMM-v0.1.0-windows-x86_64.zip](https://github.com/gnsserzqc/LSCMM/releases/download/v0.1.0/LSCMM-v0.1.0-windows-x86_64.zip) | Windows x64; includes the compiled backend, Python runtime, dependencies and example data |
| [SHA256SUMS.txt](https://github.com/gnsserzqc/LSCMM/releases/download/v0.1.0/SHA256SUMS.txt) | SHA-256 checksums for the release archives |

### Requirements

| Edition | Required environment |
|---|---|
| Windows source | Python 3.10+ with pip, CMake 3.16+, Ninja and a C++20-capable MinGW-w64 toolchain on PATH |
| Linux source | Python 3.10+ with pip, CMake 3.16+, Ninja and a C++20-capable compiler with build tools |
| Windows x64 ready-to-run | Windows x64; the backend and Python dependencies are bundled, so no separate Python or compiler installation is required |

### Windows ready-to-run edition

Download and fully extract **windows-x86_64.zip**, then open CMD or PowerShell
in the extracted project root:

```bat
.\check.bat
.\lscmm.bat solve --help
.\example\run.bat
```

`check.bat` checks the bundled dependencies and backend; `example\run.bat`
runs the complete example. No separate Python/compiler installation or setup
command is needed. Open `example/output/RUN/report.html` after completion.
For your own data, use the `solve` command below or edit `process.bat`.

### Source edition: Windows

Requirements: Python 3.10+, CMake 3.16+, Ninja and a C++20-capable MinGW-w64
compiler, available on PATH. In PowerShell:

```powershell
.\setup.bat --jobs 4
.\lscmm.bat --help
.\example\run.bat
```

`setup.bat` installs Python dependencies and builds the backend. `--jobs 4`
limits parallel compilation to four tasks. The selected Python installation
must allow dependency installation with pip.

### Source edition: Linux

Ubuntu/Debian example; older distributions may require newer tool versions:

```sh
sudo apt-get update
sudo apt-get install build-essential cmake ninja-build python3 python3-pip
sh setup.sh --jobs 4
sh lscmm.sh --help
sh example/run.sh
```

`setup.sh` installs Python dependencies and builds the backend; `--jobs` has
the same meaning as above. If your distribution protects system Python, select
a writable Python installation with `LSCMM_PYTHON` rather than using sudo pip or
overriding system protections. Linux is distributed as source, not a ready-to-run archive.

## Quick start

### Included example

Both archives include observations, precise orbits and ANTEX under example/data/.
Run setup for the source edition or check for the Windows ready-to-run edition,
then execute from the project root:

```text
.\example\run.bat
```

```sh
sh example/run.sh
```

The MATE/MAT1 example trains on January 10, 2025 and evaluates January 11–13.
It uses local products and approximate observation-header coordinates in offline mode;
these coordinates are not ground truth. Published results go to example/output/;
execution caches go to example/product/. See the [English user manual](doc/%E8%AF%B4%E6%98%8E%E4%B9%A6_EN.docx) for installation, example settings and output formats.
Both Windows editions passed the full example: six correction tasks, three days
of residuals, 2880 ECEF XYZ epochs per day and 600 dpi sky plots.
This verifies workflow completion and valid output, not accuracy against ground truth.
The full Linux example and online downloading were not retested in this verification.

### Processing your own observations

Place paired short-name observations in data/, for example mate0020.24o and
mat10020.24o. Both stations must have data on every selected date. Replace the
example stations, dates and paths with your actual inputs.

Windows, as a single command in CMD or PowerShell:

```text
.\lscmm.bat solve --obs ./data --rover MATE --reference MAT1 --map-dates 2024-01-02,2024-01-03 --evaluation-dates 2024-01-04 --systems G --frequency 0 --methods LSC --output ./output --product-dir ./product --jobs 2
```

Linux:

```sh
sh lscmm.sh solve \
  --obs ./data --rover MATE --reference MAT1 \
  --map-dates 2024-01-02,2024-01-03 \
  --evaluation-dates 2024-01-04 \
  --systems G --frequency 0 --methods LSC \
  --output ./output --product-dir ./product --jobs 2
```

The example trains on January 2–3 and evaluates January 4. Training/evaluation
dates must not overlap. Use `--systems G,C,E --methods LSC,WMA` for task
combinations. The solve option `--jobs` limits concurrent correction tasks, not every pipeline stage.
Signal indices are defined by `bin/LSCMM[.exe] --capabilities`.

Optional local inputs: `--sp3-dir ./sp3 --ant-file ./ant/igs20.atx`.
Optional station coordinates: `--rover-xyz X Y Z --reference-xyz X Y Z`.
Alternatively, edit and run process.bat or process.sh. See `solve --help`.

## Outputs

Open output/RUN/report.html. Published results use at most three directory levels,
counting output itself. Internal execution caches remain in product/work/ and
must be retained for correction-stage resume.

| Item | Contents |
|---|---|
| results/ | Corrected .res residuals and rover .pos coordinates |
| plots/ | Fit figures and 600 dpi jet sky plots |
| models/ | Maps and model artifacts |
| logs/, work/ | Logs, provenance and resume information |
| project.json, parameters.json | Original input and effective settings |

New .pos columns are `epoch_index X_m Y_m Z_m mjd`, tagged ECEF_XYZ. XYZ values
are in metres. Legacy untagged NEU files are not converted automatically.
Sky plots share a symmetric run-wide scale based on the maximum absolute residual.

## Comparison analysis

```text
.\analyze.bat --input ./output/RUN_DIRECTORY --output ./comparison
```

```sh
sh analyze.sh ./output/RUN_DIRECTORY --output ./comparison
```

The default reference is the shared mean. The resulting statistics describe coordinate dispersion, not accuracy against ground truth.
Supply `--reference-xyz X Y Z` or `--sinex ./weekly.snx` for a reference.
VRR requires separately supplied uncorrected residuals via
`--uncorrected ./baseline_residuals`; analyze does not generate baseline solves.
Open comparison/report.html for CSV tables and 600 dpi bar charts.

## Publications

Related published research is listed below. Please cite the paper corresponding to the method used.

1. Tian, Y., Liu, Z., Lin, M. *et al.* Modelling and mitigation of GNSS multipath effects by least-squares collocation considering spatial autocorrelation. *Journal of Geodesy*, **97**, 37 (2023). https://doi.org/10.1007/s00190-023-01726-0
2. Liu, Z., Tian, Y., Xiong, W., *et al.* A local filtering approach to mitigating the GNSS multipath effects in relative precise positioning considering the multipath spatial correlation. *Advances in Space Research*, **74**(6), 2709–2727 (2024).

