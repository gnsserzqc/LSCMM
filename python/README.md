# LSCMM Python 自动化

Python 负责输入准备、产品缓存、测站坐标获取、参数拟合、任务调度与结果分析。
GNSS 解算和经验协方差函数（ECVF）计算由 C++ 后端完成。
项目安装说明见 [README](../README.md)，脚本入口见 [SCRIPTS](../docs/SCRIPTS.md)。

## 安装与命令

需要 Python 3.10+。在项目根目录执行 `python -m pip install -e ./python`。
依赖包括 PyYAML、unlzw3、NumPy、SciPy 和 Matplotlib。
安装后使用 `lscmm-py`；也可在本目录执行 `python -m lscmm`。

| 命令 | 功能 |
|---|---|
| init | 创建项目模板，不覆盖已有文件 |
| validate | 校验配置、日期、坐标与观测配对，不执行解算 |
| products / coordinates | 准备产品或测站坐标 |
| prepare | 根据人工参数或已拟合参数准备解算计划 |
| model | 执行训练 SDR、C++ ECVF 和 Python 拟合，准备改正计划 |
| pipeline | 执行完整建模与改正流程 |
| solve | 通过命令参数生成配置并运行完整流程 |
| run | 执行已准备的改正计划，支持 --resume |
| fit-ecvf / fit-variogram | 拟合已有 C++ 经验统计表 |
| analyze | 比较不同系统与方法的位置和残差结果 |

```text
python -m lscmm solve --obs ./data/obs --rover MATE --reference MAT1 --map-dates 2025-01-10 --evaluation-dates 2025-01-11,2025-01-12 --systems G --frequency 0 --methods LSC,WMA --output ./output --product-dir ./product --jobs 2
python -m lscmm init project.yaml --obs ./data/obs --rover MATE --reference MAT1
python -m lscmm pipeline project.yaml --resolve-inputs --jobs 2
python -m lscmm run ./product/work/RUN/runs/CORRECTION_RUN --resume --jobs 2
```

项目模板是 JSON 形式的合法 YAML。使用前设置实际日期、路径及参数。
--jobs 限制最终改正阶段的 C++ 进程数量（1–64），不并行化单次解算或全部建模步骤。
恢复计划时使用已保存输入，不同时传入 --resolve-inputs 或 --product-dir。

## 输入与路径

- 观测目录支持未压缩短命名 `ssssddds.yyo`，按日期和 session 配对，不递归扫描。
- 配对文件需要 TIME OF FIRST OBS、TIME OF LAST OBS 和 END OF HEADER；跨日文件需先整理。
- 建模和解算日期默认不重叠。缺少单站的日期跳过并记录，训练或解算配对全部缺失时失败。
- 系统仅 G/C/E。信号索引由后端 --capabilities 定义；项目文件只执行显式参数行。
- 产品目录优先级：--product-dir、products.cache_dir、启动目录下的 product。
- 产品相对路径按启动目录解析，项目内其他相对路径按项目文件位置解析。
- 后端可用 --backend 或 backend.executable 指定；自动查找包含项目 bin/ 和 PATH。
  不兼容的旧后端需要重新编译。运行中的 Windows 程序被占用时，应等待任务退出再替换。

## 产品与坐标

默认轨道为武汉 WUM0MGXFIN，开启 backend.use_clk 后使用配套钟差。
武汉轨道/钟差通过 FTP 下载；任一文件下载或格式校验失败后，整批切换 CODE FIN FTP，
不混用成功的武汉轨道/钟差。显式本地轨道/钟差不自动切换来源，RAP 不静默降为 FIN。
CODE FTP 在测试环境存在 DNS 解析问题，不能保证回退成功。

ANTEX 默认 igs20.atx，使用 IGS 官方 HTTPS，再尝试 pcv_archive 普通文件和 gzip 文件。
尚未根据 CLK 的 PCVS 字段自动选择天线模型。SINEX 和可选导航产品使用武汉 FTP。
可用 backend.sp3_dir、ant_file、clk_dir、nav_dir 指定本地输入，或自定义 products.requests。
--sp3-dir、--ant-file 等是 solve 的对应命令选项。

下载保留 TLS 校验，临时连接错误及 HTTP 408/429/500/502/503/504 最多尝试三次，
退避间隔 1、2 秒；404、DNS 和证书校验失败不重复尝试同一地址。
响应打开后的读取失败转到下一候选源，不支持断点下载。
支持 gzip/.Z 解压、临时文件提交、缓存锁、格式校验、摘要及时间/系统覆盖检查。
SHA256 用于一致性检查，不等同于来源认证。offline=true 禁止网络请求。

坐标来源顺序为显式 XYZ、本地/缓存 SINEX、下载 SINEX、C++ SPP，按测站和日期记录来源。
SINEX 有完整速度时传播到观测日；无速度保留原坐标并记录状态，可指定 DOMES 消除歧义。
SPP 汇总有效 XYZ 的中位数、历元数及坐标散布；散布不是相对真值的定位精度。

```yaml
products:
  provider: whu
  solution: FIN
  offline: false
  orbit_padding_days: 1
coordinates:
  source: auto
  propagate_velocity: true
  sinex_files: ['./weekly.snx']
```

## 建模与参数拟合

每条基线、系统和频点生成一组训练 SDR，原始数据不改写，过滤样本另存。
默认建模/ECVF 排除北斗 C01–C05 和 C59+，要求输入可识别卫星列。
LSC/WMA 相同协方差模型共享 ECVF 和拟合；支持 Markov、Gauss、Hirvonen。
kriging 使用 C++ 经验半变异函数拟合 SemiVarC0、SemiVarC、SemiVara。
SMA/Grid 不需要拟合。局部选点使用 ranges_rad，不使用相关性阈值或固定点数上限；无邻点时改正为 0。

C0 为有效原始训练残差方差，不是 ECVF 序列的方差。协方差统计去全局均值，地图残差不去均值。
方差自由度默认 1，可设为 0；正距离表记录分箱中心、协方差和配对数。
拟合默认使用相关性首次低于 0.35 前的有效初始衰减段。
点数不足、参数触限、不收敛或归一化误差超限时失败。
仅 allow_manual_fallback=true 且已有完整人工参数时允许回退，并记录来源。

```yaml
parameters:
  - baseline: MATE_MAT1
    system: G
    frequency: 0
    method: LSC
    ranges_rad: 0.02
    covariance_function: Markov
    auto_fit: true
fit:
  cutoff_correlation: 0.35
  min_pairs_per_bin: 5
  min_fitting_bins: 3
  max_normalized_rmse: 0.25
  allow_manual_fallback: false
```

ECVF 精确计算为 O(N²)，无隐式降采样；大样本需评估耗时和内存。
backend.ecvf_timeout_seconds 默认 7200 秒，可按需设置。

## 输出与续算

solve 默认启用紧凑结果目录；文件配置可设置 project.compact_output=true。
output/RUN/{results,plots,models,logs,work} 为发布结果，内部执行缓存位于 product/work/RUN。
输入准备、SPP 和任务重试目录使用有含义的名称及递增序号，不使用随机编号。
临时文件同样使用文件用途和序号，操作完成后清理；产品快照/元数据中的确定性摘要
仍用于校验和去重，它们不是随机标识。
未启用紧凑布局的旧项目保留原目录。续算入口见发布目录的 work/resume.json。
project.json 保留原始配置，parameters.json 保存实际参数，report.html 为结果索引。

新 .pos 带 `# position_format ECEF_XYZ`，列为 `epoch_index X_m Y_m Z_m mjd`，表示流动站 ECEF XYZ（米）。
未带该标记的历史输出仍按 NEU 状态识别，不自动转换或重标记。
天空图使用 jet、600 dpi PNG，同次运行共享 [-A,A]；A 为有效改正残差最大绝对值，单位米。
不裁剪离群值；准确范围记录在 plots/sky_scale.json。

续算要求配置、输入、模型、后端和成果摘要一致。失败尝试及日志保留，缺失或无效输出不算成功。
后端更新或模型输入改变后需新建任务。续算仅覆盖已准备的改正阶段，不恢复中断建模和拟合。
Ctrl+C 仅取消本调度器创建的进程。退出码：0 成功，1 改正失败，2 配置/建模错误，130 取消。

## 多系统、多方法分析

```text
python -m lscmm analyze --input ./output/RUN --output ./comparison
python -m lscmm analyze --input ./output/RUN --reference-xyz X Y Z --output ./comparison
python -m lscmm analyze --input ./output/RUN --sinex ./weekly.snx --output ./comparison
```

默认每条基线共享平均参考，比较共同历元的稳定性，不表示真值精度。
手动 XYZ 适用于单基线。SINEX 根据基线名称首段匹配流动站，可用 --station 覆盖；
有速度时传播到每天中午，无匹配或歧义时报错，不退回均值。
只接受带 ECEF_XYZ 标记的位置文件。输出 NEU/三维 RMSE、各轴样本标准差、样本数及参考来源。

--uncorrected 指定未改正 .res 目录，按基线/系统/频点匹配共同 MJD 和卫星，
计算 VRR=100×(1−改正后样本方差/未改正样本方差)。基准缺失或方差为零时不输出 VRR。
文件按 baseline_SYSTEM_Findex_METHOD 命名，未改正目录只含 UF/ddr 标记结果。
分析命令不执行未改正解算；重复样本会报错，建议选单次运行目录。
MJD 匹配保留 8 位小数。输出目录必须在输入目录之外。
结果包括 CSV、references.json、HTML 报告及 600 dpi 柱状图。

## 测试与限制

在本目录运行 `python -m unittest discover -s tests -v`。
测试包含产品、坐标、拟合、调度、取消、续算、XYZ 格式和图像输出。
调度集成测试使用模拟后端；部分 C++ ECVF 检查使用合成训练残差。
已复测 MATE 2024-01-04 的 SPP 边界崩溃修复，不能据此推断整个流程或坐标精度已验收。
完整真实观测建模/改正的数值精度、Linux 实机运行和所有下载镜像仍需验证。
