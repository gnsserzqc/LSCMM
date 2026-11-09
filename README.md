# LSCMM

GNSS 多路径建模、改正解算与结果分析工具。

**作者：**张奇超 · 田玉淼 · 刘志芳

## 项目介绍

LSCMM 的全称为 Least squares collocation multipath mitigation（最小二乘配置多路径抑制）。
软件使用训练观测建立单差多路径地图，对独立日期进行多路径改正解算。
C++ 负责核心 GNSS 解算和经验协方差计算；Python 负责输入准备、参数拟合、
任务调度与结果分析。

## 主要功能

- 支持 GPS（G）、BDS（C）、Galileo（E），
- 支持多日建模、多日解算和多系统、多方法组合。
- 支持格网、简单移动平均、最小二乘配置、加权移动平均和克里金多路径改正方法。
- C++ 计算经验协方差和变异函数，Python 自动拟合参数。
- 准备精密产品，两站坐标支持手动 XYZ、SINEX 周解或 SPP。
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
| kriging | 克里金方法 | Kriging |

## 安装

源码版面向 Windows/Linux。Windows x64 即用版自带后端与 Python 环境，
完整解压后运行 check.bat 即可检查运行环境。

### Windows 源码编译

安装 Python 3.10+、CMake 3.16+、Ninja 和支持 C++20 的 MinGW-w64，加入 PATH。
在项目目录打开 PowerShell：

```powershell
.\scripts\build.bat 4
py -3 -m venv .venv
Test-Path .\.venv\Scripts\python.exe
.\.venv\Scripts\python.exe -m pip install -e ./python
.\lscmm.bat --help
```

Test-Path 必须返回 True。没有 py 时使用已确认的 Python 3.10+ 可执行文件。
编译器和工具链从 PATH 自动查找。

### Linux 源码编译

Ubuntu/Debian 示例；较老发行版需要升级工具以满足版本要求：

```sh
sudo apt-get update
sudo apt-get install build-essential cmake ninja-build python3 python3-venv python3-pip
sh scripts/build.sh 4
python3 -m venv .venv
.venv/bin/python -m pip install -e ./python
sh lscmm.sh --help
```

编译结果安装到 bin/。Windows 使用 BAT，Linux 使用 POSIX SH。
两平台的二进制和 Python 环境不能互换。Linux 尚未实机验收。

## 快速开始

### 内置数据示例

源码包已包含 `example/data/obs`、`example/data/sp3` 和 `example/data/ant`。
完成上述源码编译与 Python 安装后，在项目根目录运行：

```text
.\example\run.bat
```

```sh
sh example/run.sh
```

示例使用 MATE/MAT1：2025-01-10 建图，2025-01-11 至 13 日解算。
默认使用本地产品和观测头近似坐标，不联网获取输入；坐标不作为真值。
示例结果保存在 example/output/，内部缓存保存在 example/product/。
更多说明见 [example/README.md](example/README.md)。示例尚未完成全流程数值验收。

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
`--systems G,C,E --methods LSC,WMA,kriging` 可运行组合任务。
jobs 限制最终改正进程数量，不表示所有步骤并行。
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

默认使用共享平均坐标。
可追加 `--reference-xyz X Y Z` 或 `--sinex ./weekly.snx` 设置参考。
VRR 需追加 `--uncorrected ./baseline_residuals` 提供未改正残差，
analyze 不会自动执行未改正基准解算。打开 comparison/report.html 查看 CSV 与柱状图。

## 使用注意事项

- 轨道、钟差使用武汉 FTP，失败后整批回退 CODE FTP；CODE DNS 仍有已知问题，不能保证成功。
- 天线使用 IGS 官方 HTTPS 和归档回退，也可指定本地文件。
- 默认天线为 igs20.atx，尚未实现从 CLK PCVS 字段自动选择模型。
- SINEX 获取坐标失败时可回退 C++ SPP。
- 精确 ECVF 样本对计算复杂度为 O(N²)，大样本可能耗时较长。
- 当前自动化使用短命名观测流程，能力不等同于 PRIDE PPP-AR。
- 完整真实数据 XYZ 精度和 Linux 实机运行尚未验收。

## 最近更新

2026-11-01：修复 SPP 插值边界崩溃，增加带标记 XYZ 输出、紧凑结果目录、
jet 天空图、多系统多方法分析和 BAT/SH 入口。

## 文档与反馈

详见[脚本入口](docs/SCRIPTS.md)、[使用说明](docs/USAGE.md)及
[Python 分析说明](python/README.md)。反馈问题时请提供命令、平台与工具版本、日志和
可复现输入信息，不要提交账户密码或私密凭据。

README 组织方式参考 [PRIDE PPP-AR](https://github.com/PrideLab/PRIDE-PPPAR)，
不表示软件隶属、实现或许可证相同。第三方组件请遵守各自随附许可。

## 已发表论文

本项目相关研究成果如下，引用时请根据实际采用的方法选择对应论文。

1. Tian, Y., Liu, Z., Lin, M. *et al.* Modelling and mitigation of GNSS multipath effects by least-squares collocation considering spatial autocorrelation. *Journal of Geodesy*, **97**, 37 (2023). https://doi.org/10.1007/s00190-023-01726-0
2. Liu, Z., Tian, Y., Xiong, W., *et al.* A local filtering approach to mitigating the GNSS multipath effects in relative precise positioning considering the multipath spatial correlation. *Advances in Space Research*, **74**(6), 2709–2727 (2024).

---

# LSCMM

GNSS multipath modeling, corrected processing and result analysis.

**Authors:** Zhang Qichao · Tina Yumiao · Liu Zhifang

## Overview

LSCMM stands for Least squares collocation multipath mitigation.
It builds single-difference multipath maps from training observations and applies
them to separate evaluation dates. C++ performs GNSS processing and empirical
covariance computation; Python handles input preparation, model fitting, task
scheduling and analysis.

## Features

- GPS (G), BDS (C) and Galileo (E), with explicit backend signal indices.
- Multiple training/evaluation days and system/method combinations.
- Grid, simple moving average, least-squares collocation, weighted moving average and kriging corrections.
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
| kriging | Kriging |

## Installation

The source edition targets Windows and Linux. The Windows x64 ready-to-run edition
includes the backend and Python runtime: extract it and run `check.bat` to verify
the environment. Linux binaries are not currently provided.

### Windows source build

Requirements: Python 3.10+, CMake 3.16+, Ninja and a C++20-capable MinGW-w64
compiler, available on PATH. In PowerShell:

```powershell
.\scripts\build.bat 4
py -3 -m venv .venv
Test-Path .\.venv\Scripts\python.exe
.\.venv\Scripts\python.exe -m pip install -e ./python
.\lscmm.bat --help
```

Test-Path must return True. If py is unavailable, use a verified Python 3.10+
executable. The build script locates the compiler and tools on PATH.

### Linux source build

Ubuntu/Debian example; older distributions may require newer tool versions:

```sh
sudo apt-get update
sudo apt-get install build-essential cmake ninja-build python3 python3-venv python3-pip
sh scripts/build.sh 4
python3 -m venv .venv
.venv/bin/python -m pip install -e ./python
sh lscmm.sh --help
```

Builds install the backend into bin/. Windows uses BAT; Linux uses POSIX SH.
Binaries and Python environments are platform-specific. Linux execution has not
yet been validated on a real Linux system.

## Quick start

### Included example

Source packages include observations, precise orbits and ANTEX under example/data/.
After building the backend and installing Python dependencies, run from the project root:

```text
.\example\run.bat
```

```sh
sh example/run.sh
```

The MATE/MAT1 example trains on January 10, 2025 and evaluates January 11–13.
It uses local products and approximate observation-header coordinates in offline mode;
these coordinates are not ground truth. Published results go to example/output/;
execution caches go to example/product/. See [example instructions](example/README.md).
Full numerical acceptance of the included example is not claimed.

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
dates must not overlap. Use `--systems G,C,E --methods LSC,WMA,kriging` for task
combinations. Jobs limits concurrent correction processes, not every pipeline stage.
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

The default reference is a shared mean: it measures stability, not ground-truth
accuracy. Supply `--reference-xyz X Y Z` or `--sinex ./weekly.snx` for a reference.
VRR requires separately supplied uncorrected residuals via
`--uncorrected ./baseline_residuals`; analyze does not generate baseline solves.
Open comparison/report.html for CSV tables and 600 dpi bar charts.

## Important notes

- Orbit/clock acquisition uses WHU FTP with CODE FTP batch fallback. CODE DNS
  connectivity remains unresolved; fallback download is not guaranteed.
- ANTEX uses official IGS HTTPS/archive sources; local products are supported.
- The default ANTEX model is igs20.atx; automatic CLK PCVS model selection is not implemented.
- SINEX coordinate resolution can fall back to C++ SPP.
- Exact ECVF pair computation is O(N²) and may be expensive.
- Current automation supports short-name observations. Capabilities differ from PRIDE PPP-AR.
- Full real-data XYZ accuracy and Linux execution have not been accepted.

## Recent changes

2026-11-01: fixed the SPP interpolation boundary crash; added tagged XYZ positions,
compact outputs, jet sky plots, multi-system/method analysis and BAT/SH entry points.

## Publications

Related published research is listed below. Please cite the paper corresponding to the method used.

1. Tian, Y., Liu, Z., Lin, M. *et al.* Modelling and mitigation of GNSS multipath effects by least-squares collocation considering spatial autocorrelation. *Journal of Geodesy*, **97**, 37 (2023). https://doi.org/10.1007/s00190-023-01726-0
2. Liu, Z., Tian, Y., Xiong, W., *et al.* A local filtering approach to mitigating the GNSS multipath effects in relative precise positioning considering the multipath spatial correlation. *Advances in Space Research*, **74**(6), 2709–2727 (2024).

### Documentation and issue reports

See [script entry points](docs/SCRIPTS.md), [usage](docs/USAGE.md) and
[Python analysis documentation](python/README.md). For bug reports, include the
command, platform/tool versions, logs and reproducible input details, but no credentials.

README organization is inspired by [PRIDE PPP-AR](https://github.com/PrideLab/PRIDE-PPPAR).
This does not imply shared affiliation, implementation or licensing. Observe all
bundled third-party license notices.
