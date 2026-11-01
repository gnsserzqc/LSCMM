# LSCMM automation

目前已实现基础配置、产品/坐标准备、训练 SDR、C++ ECVF、自动参数拟合，以及改正双差残差和位置状态输出。Python 通过独立命令行调用 C++，不使用 pybind11；Qt 的 Automation 页现已接入同一套入口。

**ECVF 由 C++ 的 `ecvf` 模式计算，Python 只读取输出并拟合参数。** `model` 完成建模和配置准备；`pipeline` 继续执行 `ddrRem`、`ddrRemPos`，支持有界并行、逐任务状态记录和改正阶段断点续算。

## 当前已实现

- `init` 创建项目模板，不覆盖已有文件。生成的是 JSON 形式的合法 YAML。
- `validate` 只读校验项目、训练/验证日期、两站坐标、参数矩阵和短命名观测文件配对。
- `prepare` 创建唯一运行目录，输出共享训练 `sdr` 配置，以及参数一致的 `ddrRem`、`ddrRemPos` 配置。
- `pipeline` 串起输入准备（显式 `--resolve-inputs`）、建图、拟合及最终改正；`run` 执行已有运行目录。
- 产品目录优先级为 `--product-dir` > `products.cache_dir` > 启动时当前目录下的 `product`；产品相对路径按启动目录解析，其他项目相对路径按项目文件位置解析。
- 两站坐标支持显式填写，或通过 `--resolve-inputs` 自动从 SINEX/SPP 获取；分别记录来源，并按观测日期使用对应坐标。
- 只消费显式参数矩阵行，不自动补齐 G/C/E 的所有组合。
- 单站日期跳过并记录原因。全部训练或验证配对缺失时明确失败。

## 开始使用

使用 Python 3.10 或更新版本，在本目录执行：

```text
python -m lscmm init project.yaml --obs ./obs --rover KERG --reference KRGG
```

编辑生成的项目文件，填写训练/验证日期和参数矩阵。`pos`、`posRef` 可留空，使用自动准备入口获取。新模板默认 G / F0 / LSC，`auto_fit: true` 时无需手工填写 `c0` 和 `d0`。已有人工参数仍可保留，见下面的自动拟合设置。

```text
python -m lscmm model project.yaml --resolve-inputs
python -m lscmm model project.yaml --resolve-inputs --product-dir D:/GNSS/product
python -m lscmm products project.yaml
python -m lscmm coordinates project.yaml
```

Linux 示例：

```text
python3 -m lscmm model project.yaml --resolve-inputs --product-dir /data/gnss/product
```

也可在隔离环境安装本目录：`python -m pip install .`，之后使用 `lscmm-py`。依赖包括 PyYAML、unlzw3、NumPy、SciPy 和 Matplotlib。普通模板、gzip 产品、SINEX 与配置准备不主动导入科学计算库；自动拟合才需要 NumPy/SciPy，绘图需要 Matplotlib。本工程已有的 `build-bundled-qt/python/python.exe` 包含拟合依赖，可在本目录用它替换命令中的 `python`。

输出位于 `<output_root>/runs/<run_id>/`，包含 `conf/*.conf`、`effective_config.json` 和 `run_manifest.json`。清单中的 `argv` 使用现有后端真实参数 `LSCMM -cf <conf>`，未使用手册中尚待实现的 `--config` 别名。

原有 `validate project.yaml` 和不带 `--resolve-inputs` 的 `prepare` 仍保留为纯本地模式，必须已提供坐标及产品路径；它们不下载产品，也不运行 SPP。

`prepare` 只适用于人工参数或已完成拟合的项目；存在 `auto_fit: true` 时会提示先运行 `model`，不会用零值生成配置。

## 自动建模与拟合

```yaml
parameters:
  - baseline: KERG_KRGG
    system: G
    frequency: 0
    method: LSC
    ranges_rad: 0.02
    covariance_function: Markov
    auto_fit: true
  - baseline: KERG_KRGG
    system: G
    frequency: 0
    method: WMA
    ranges_rad: 0.02
    covariance_function: Markov
    auto_fit: true
modeling:
  exclude_bds_geo: true
  ecvf_bin_width_rad: 0.005
  ecvf_max_distance_rad: 1.0
fit:
  variance_ddof: 1
  cutoff_correlation: 0.35
  min_pairs_per_bin: 5
  min_fitting_bins: 3
  max_normalized_rmse: 0.25
  allow_manual_fallback: false
  plot: true
```

每个基线/系统/频点只生成一次训练 SDR，按各日期坐标分别调用 C++。原始 SDR 保留在 `raw_sdr`，过滤后的地图视图在 `samples`，不会改写原始文件。默认北斗排除规则沿用当前 C++ 的 C01–C05 和 C59+；启用该规则时必须能够识别卫星列，不能把没有卫星信息的三列数据伪称为已过滤。

LSC/WMA 同模型共享一次 C++ ECVF 与一次拟合，Markov/Gauss/Hirvonen 分别使用对应函数。kriging 的 `auto_fit: true` 使用 C++ 计算的经验半变异函数拟合 SemiVarC0、SemiVarC、SemiVara，不在 Python 重新统计样本对。SMA/Grid 没有参数拟合阶段。

C++ 输出以零距离方差点开头，`C0` 是有效原始训练残差的方差，而不是 ECVF 序列的方差。协方差统计先去全局均值，但地图残差本身不去均值；方差自由度默认 1，可显式设为 0。正距离输出使用分箱中心，第三列记录配对数，空箱不输出。文件仍保留前两列兼容性；经验半变异函数在 `ecvf/variogram/` 中，避免混入旧 ECVF 目录拟合。

Python 将协方差除以 C++ 的方差后拟合。默认选取初始衰减段，在首个低于 0.35 的有效箱之前截断；点数不足、参数命中限制、未收敛或归一化拟合误差超限均判为失败。0.35 和 RMSE 阈值是可配置约定，不是效果保证。原来的 `ranges(rad)` 搜索不会改为相关性筛选。

只有显式设置 `allow_manual_fallback: true` 且该行已有完整有效人工参数时，拟合失败才可使用人工回退，并标记 `manual_fallback`；否则不生成总体成功的改正计划。其他独立系统仍可留下成功模型。原项目文件不被自动改写，拟合参数写入模型清单和有效配置。

模型输出位于 `output/maps/<基线>/<系统>/F<频点>/<map_id>/`，包括 `raw_sdr`、`samples`、`ecvf`、`fits`、配置、日志和 `map_manifest.json`；共享拟合路径包含基线、系统、频点和消费方法名称。总状态在 `output/model_runs/<id>/model_run.json`。成功后自动生成引用已建地图的 `ddrRem`、`ddrRemPos` 配置，不重新生成训练 SDR，也不实际执行改正。

后端新增 `--capabilities`，系统/频点/观测码/载波和波长直接来自原 C++ 映射表。Python 读取并记录该信息；使用不支持此接口的旧后端时会要求重新编译。

Windows 下若旧后端正在运行，构建后的同步可能因文件占用失败。不要强行结束计算；可先将 `backend.executable` 设置为新构建的完整路径，例如 `G:/qtWorkplace/codexLSCMM/build-verify/bin/LSCMM.exe`，待旧进程结束后再构建同步。能力检查会在训练前拒绝不兼容的旧后端。

也可只拟合已经由新版 C++ 输出的文件：

```text
python -m lscmm fit-ecvf BASE_G_ecvf.out --output ./fit-result
python -m lscmm fit-variogram BASE_G_variogram.out --statistics BASE_G_ecvf.stats.json --output ./variogram-fit
```

单独拟合必须有新版 C++ 的 `.stats.json`，不能把旧文件第一行的非零距离协方差冒充 C0。已有 `fit.json` 的输出目录不会被静默覆盖。`--no-plot` 可关闭图件。

## 默认产品源为武汉大学

```yaml
products:
  provider: whu
  solution: FIN             # FIN / RAP，不静默改变产品等级
  offline: false
  orbit_padding_days: 1
  include_navigation: false
```

轨道默认使用武汉的 `WUM0MGXFIN` 多系统产品，开启 `backend.use_clk` 时获取配套 CLK；IGS 周解也优先从武汉镜像获取，找不到再尝试其他 IGS 镜像。`provider` 可手动改为 `code` 或 `igs`；`igs` 配方仅用于 G，C/E 不能用 GPS-only 轨道冒充多系统产品。ANTEX 默认使用 IGS 官方 igs20 模型，可通过 `products.antenna_url` 更换。

武汉公开档案提供 FTP/HTTP，因此仅针对武汉的两个明确主机允许公开 FTP/HTTP 回退；其他远程源仍要求 HTTPS。FTP/HTTP 不提供传输加密或来源认证，下载后会检查产品格式和缓存 SHA-256；可用 `products.requests` 显式只配置 HTTPS 镜像。URL 不应包含账号密码，日志不记录查询参数。

支持镜像回退、gzip/Unix `.Z` 解压、临时文件原子提交、缓存锁、摘要复核和观测时段/系统覆盖检查。`offline: true` 严禁网络访问。登录网页、损坏文件和不满足覆盖要求的产品会被拒绝。当前网络环境对武汉访问出现超时，默认配方与官方目录规范一致，但武汉端到端下载尚待在可访问网络实测，不能宣称已下载成功。

产品按年/年积日缓存，C++ 使用 `product/sets/<摘要>/` 的独立快照，目录内不混入元数据、锁或压缩包。显式的 `backend.sp3_dir/ant_file/clk_dir/nav_dir` 优先使用本地文件。导航文件通过 `products.include_navigation: true` 按需下载，或显式填写 `backend.nav_dir`；后端现已实际加载独立 CLK 和可选导航文件。

数据中心文件布局可能变化，可用 `products.requests` 替换默认配方，每项包含 `kind`（sp3/clk/nav/atx/sinex）、`date`、`name`、`urls` 列表及可选的解压后 `sha256`。预期摘要是外部校验依据；单纯计算出的 SHA-256 只表示缓存一致性，不冒充数据中心认证。

## 坐标准备与来源

每站、每个有效日期分别按“显式 XYZ → 本地 SINEX → 周解缓存 → 下载周解 → C++ SPP”获取坐标。可配置：

```yaml
coordinates:
  source: auto              # auto / explicit / sinex / spp
  sinex_files: ['./weekly.snx']  # 可省略
  propagate_velocity: true
  spp_system: G
  spp_frequency: 0
  spp_timeout_seconds: 600
```

本地 SINEX 路径相对项目文件；可在基线中指定 `rover_domes`、`reference_domes` 消除同名站歧义。`sinex_urls` 可设置 URL 模板列表，支持 `{year}/{doy}/{gps_week}/{filename}`，其中年/年积日对应 GPS 周周日。只有完整且无歧义的 XYZ 才接受；存在完整速度时按 365.25 日/年传播，没有速度就保留原始坐标历元并标明未外推。框架不能确定时记录 `unknown`。

SPP 子进程使用现有 C++ SP3 解算路径；`backend.executable` 可显式指定程序，否则查找 PATH 或开发工程 `LSCMM/app/`。Python 汇总有效 XYZ，记录中位数、历元数和坐标散布，不设置额外精度门槛，也不把散布误称为观测残差 RMS。已修正 C++ 未收敛历元沿用旧坐标及空结果返回成功的问题。真实观测数据的完整 SPP 数值验收仍需观测文件。

输入准备日志、SPP 配置/日志和失败状态位于 `output/input_preparation/<id>/`；自动准备后的运行目录包含 `products_manifest.json` 与 `coordinates.json`。多天任务分别使用对应日期的坐标，最终双差残差和 pos 配置除任务模式及输出路径外保持公共参数一致。

## 一键执行与断点续算（第四阶段）

在本目录执行，或安装后将 `python -m lscmm` 换成 `lscmm-py`：

```text
python -m lscmm pipeline project.yaml --resolve-inputs --jobs 4
python -m lscmm run D:/results/runs/<run_id> --jobs 4
python -m lscmm run D:/results/runs/<run_id> --resume --jobs 4
python -m lscmm pipeline project.yaml --resume D:/results/runs/<run_id> --jobs 4
```

Linux 使用相同参数，将命令改为 `python3` 和 Linux 路径即可。必须先设置训练/验证日期、参数矩阵和后端路径；不带 `--resolve-inputs` 时需已提供产品路径及坐标。恢复已有计划时使用已保存的输入，不再同时传 `--resolve-inputs` 或 `--product-dir`。

当前训练建图/ECVF/拟合按组顺序执行，最终改正任务按依赖关系并行；`--jobs` 表示同时运行的独立 C++ 进程上限（1–64，默认 4），并不并行化单次 C++ 矩阵求解。失败的前置任务会阻止依赖任务，独立任务仍可完成；任何必需任务失败，整体都不会返回成功。Ctrl+C 记录取消状态，只终止本次调度器创建的子进程。

每次任务尝试先写入独立的 `attempts/<task>/<attempt_id>/`，有效成果经列数、数值有限性和非空检查后才发布。即便后端返回 0，未产生新文件也按失败处理，不会拿上次文件充数。重新执行时保留上一次原始 `.out` 到该次尝试的 `previous/`，原始数据和日志不自动清理。

续算只跳过状态成功且配置、输入文件、后端二进制、原始成果及导出成果的 SHA-256 全部一致的任务；会重新检查输入目录成员。人工参数计划的输入变化会使对应任务重新执行。自动模型的训练输入、产品、拟合文件或地图被修改时会拒绝沿用旧模型，需重新启动 `pipeline`。项目配置文件改变后也不允许用 `pipeline --resume` 偷用旧参数。当前不提供跨次建模缓存，也不恢复未完成的 SDR/ECVF/拟合过程；这类中断需要重新建模，已经准备完成的改正运行目录才支持续算。

运行目录输出：

- `run_manifest.json`：不可变的准备计划，保留 `prepared_only`，不冒充执行成功。
- `run_state.json`：当前任务状态、输入摘要、执行尝试和成果摘要。
- `results.json`、`report.html`：成果清单、任务错误、原始结果/导出结果/日志链接。
- `.res`：带列名的改正双差残差；原始 `.out` 仍保留。
- `.pos`：带列名的原后端局部 NEU 基下滤波状态，保留原数值和符号，**不是绝对 XYZ 坐标**。状态向量 RMS 不等于定位精度。

退出码：0 全部成功，1 改正任务失败，2 输入/配置/建模错误，130 用户取消。运行目录使用操作系统文件锁，禁止同一目录同时启动两次；进程退出后自动释放锁，不需要删除锁文件。

为控制脚本长度，配置生成、任务计划、输入摘要、单任务执行、调度、成果检查、锁、报告分别放在独立模块中；命令行只负责参数解析与调用。本阶段未修改 GNSS 解算核心和数值公式。

## 当前边界

`prepare --resolve-inputs` 只准备外部输入及人工参数配置；`model` 会实际执行训练 SDR、C++ ECVF 和 Python 拟合，但不执行验证日期的改正任务。需要完整执行时使用 `pipeline`，或对已准备目录使用 `run`；Qt Automation 页调用相同入口。跨次模型复用和训练阶段续算尚未实现；当前也未完成真实观测文件全流程数值验收。

不带 `--resolve-inputs` 时只校验显式产品路径语法；使用自动输入准备才进行内容、覆盖及缓存检查。默认轨道前后各一天，可用 `orbit_padding_days` 在 0–3 之间修改；历史命名或无对应产品时需自定义请求。CDDIS 有时要求登录，当前不自动处理 Earthdata 登录，不会把认证网页当成产品。

目前只支持观测目录第一层的未压缩 RINEX 短命名 `ssssddds.yyo`，按日期和 session 配对。为避免未经检查的跨日数据混入验证集，已配对文件必须有 `TIME OF FIRST OBS`、`TIME OF LAST OBS` 和 `END OF HEADER`；缺少末时刻或跨日文件需先整理，后续再接入完整历元扫描。系统/频点索引继续交给 C++ 原有映射，当前 Python 预检不替代后端的实际信号检查。

C++ 局部搜索已恢复按 `ranges(rad)` 选点，不再按相关性反推范围，也不再强制 150 点上限。无邻点时保留原有的 0 改正。范围内样本较多时 LSC 的矩阵计算可能更耗时、更占内存，建议先用较小数据集验证。

## 测试

```text
python -m unittest discover -s tests -v
```

测试覆盖产品、坐标、拟合、并行调度、前置失败隔离、取消/超时、成果校验和续算，并包含真实 C++ ECVF + Python 拟合的协议/数值检查；其训练 SDR 是合成数据，完整 pipeline 的调度集成测试使用模拟后端，并非真实 GNSS 观测解算验收。另对公开 IGS 周解及备用 CODE MGEX 轨道做了真实下载与解析检查。全套测试需使用包含科学计算依赖的 Python；当前尚未在 Linux 实机验收。

ECVF 仍精确遍历样本对，复杂度为 O(N²)，不会隐式降采样。大样本请使用 Release 后端，并按需设置 `backend.ecvf_timeout_seconds`（默认 7200 秒）；完整真实数据性能尚未验收。

Qt 操作见 [自动化界面说明](../docs/qt_automation_cn.md)。下一阶段仍需真实观测数据验收、Windows/Linux 完整打包验证、跨次模型复用和训练阶段续算。

资料：[武汉数据中心官方技术报告](https://igs.org/wp-content/uploads/2025/07/2024_techreport.pdf)、[IGS 产品规范](https://igs.org/products/)。
# Command-only automated solving

## Multi-system/method analysis

```powershell
.\lscmm.bat analyze --input ./output/ONE_RUN --output ./comparison
.\lscmm.bat analyze --input ./output/ONE_RUN --reference-xyz X Y Z --output ./comparison
.\lscmm.bat analyze --input ./output/ONE_RUN --sinex ./weekly.snx --output ./comparison
```

The default is a shared mean across common epochs and all compared methods/systems
for each baseline: stability, not ground-truth accuracy. Manual XYZ requires one
baseline. SINEX station defaults to the baseline name's first underscore-separated
component; override with --station for a single baseline. SINEX velocity propagates
to each day's noon using the existing coordinate resolver. Missing/ambiguous stations
raise errors, never silently fall back to a mean. SINEX must be uncompressed.

Only ECEF_XYZ-tagged .pos files are accepted. Common position epochs are used across
all methods/systems of each baseline. Reports include NEU RMSE, 3D RMSE, sample
standard deviation, sample count and reference provenance. Mean-relative RMSE is
not positioning accuracy. Residual comparisons use common MJD/satellite samples
within each baseline/system/frequency; different systems are not forced to share PRNs.
MJD matching uses 8 decimal digits, so asynchronous observations need preprocessing.

Add --uncorrected ./baseline_residuals to calculate VRR =
100*(1 - sample_variance_corrected/sample_variance_uncorrected).
The directory must contain only UF/ddr-labeled .res files with five columns:
azimuth elevation residual satellite_number MJD. Files must follow the generated
baseline_SYSTEM_Findex_METHOD naming convention. Multiple uncorrected candidates
for one system/signal are rejected. Without a baseline, or with zero baseline
variance, VRR is omitted. This command does NOT generate uncorrected solves.

Outputs: positions.csv, residuals.csv, references.json, report.html and 600 dpi PNG
bar charts for positions, residual RMS/std and (when available) VRR. Select one
run or non-overlapping runs: duplicate epoch/sample identities are rejected.
Analysis output must be outside the input directory. This analyzes complete
XYZ/residual tables, not arbitrary legacy file formats.

### Position output update (2026-11-01)

New C++ ddrRemPos outputs carry `# position_format ECEF_XYZ` and columns
`epoch_index X_m Y_m Z_m mjd`. The existing .pos export now contains absolute
rover ECEF XYZ in metres, not NEU states. Python exports preserve this tag and
report per-axis means/sample standard deviations as coordinate dispersion,
not positioning accuracy. Untagged historical files remain legacy NEU outputs;
they are never relabeled XYZ. Install the new C++ executable AND Python code.
This supersedes historical position-semantics notes in this document.

### Compact results and sky color scale

New `solve` commands enable compact_output automatically. File-based projects
can enable it with `project.compact_output: true`. Existing projects without
this option and existing runs retain their previous paths.
Published output uses only `output/<run>/{results,plots,models,logs,work}`;
classification directories contain files only. Native execution caches remain
under `product/work/<run>` to preserve absolute paths, hashes and resume safety.
These internal caches can be deeper; do not delete them if resume is required.
`work/resume.json` points to the actual correction run directory for `run --resume`.
The terminal prints the published report path. Original project.json is retained;
parameters.json records effective fitted settings and coordinate provenance.

Residual sky PNGs use jet at 600 dpi. All plots within one run share symmetric
limits [-A,A], where A is the maximum absolute valid corrected DD residual in
metres across that run (zero-only tables use a small positive floor).
`plots/sky_scale.json` records exact limits. No percentile clipping is applied.
Large outliers may therefore reduce visual contrast, but remain honestly visible.

### ANTEX download update

Default ANTEX now uses IGS official HTTPS, then the official pcv_archive plain
and gzip candidates, following PRIDE PPP-AR's download locations. Gzip fallback
is decompressed before format validation and cached as igs20.atx. Explicit local
ant_file and custom antenna_url still take precedence. Orbit/clock FTP behavior
is unchanged. This supersedes older IGN FTP antenna notes below. The default
remains igs20.atx; automatic selection from CLK PCVS headers is not implemented.

## Current default transport policy (supersedes older download notes below)

WHU requests now contain FTP URLs only. Automatic WHU FIN orbit/clock acquisition
falls back as a complete batch to CODE FIN FTP when any WHU download or format
validation fails. Successful WHU files are not mixed into the CODE batch.
Explicit local orbit/clock inputs prevent automatic provider switching; WHU RAP
does not silently become CODE FIN. Local inputs and explicit custom request URLs
retain their existing behavior. Actual filenames and source URLs are recorded in
the products manifest. CODE FTP uses `ftp.aiub.unibe.ch/CODE/<year>` for GPS and
`CODE_MGEX/CODE/<year>` for multi-GNSS. Its availability is not guaranteed.
SINEX/navigation use WHU FTP; default ANTEX uses IGN FTP. Set `--ant-file` for
reliable local ANTEX use if this archive is unavailable. The new CODE/IGN FTP
recipes still require live acceptance testing; only WHU FTP was verified earlier.

Result/model/project directories now use readable baseline/system/UTC timestamp
labels with incrementing collision-safe suffixes instead of random names.
The final report automatically renders each successful corrected `.res` table
as a 600 dpi PNG under `runs/<run>/plots/<task>/`, with report links.
Position-state `.pos` files are not treated as residual sky observations.
Plot errors are shown in the report without changing the scientific task status.

WHU archive candidates use anonymous FTP first (`ftp://igs.gnsswhu.cn/`),
then HTTPS/HTTP fallback. This applies to WHU orbit, clock, navigation and
SINEX candidate recipes. FTP is unencrypted and may be blocked by firewalls;
post-download format/coverage checks remain mandatory. Empty-orbit SP3 products
are rejected and the next candidate is tried rather than accepted silently.

Downloads retain TLS certificate verification. Transient connection failures and
HTTP 408/429/500/502/503/504 are retried up to three times with 1s/2s backoff.
HTTP 404, DNS failures and certificate verification failures are not retried at
the same URL. Logs show HTTP status or transport diagnostics without printing
proxy credentials. Failed sources fall through to the next candidate; WHU
SP3/CLK recipes also include a CDDIS MGEX candidate for the same filename.
Archive availability/authentication remains environment-dependent; no mirror
availability guarantee is implied. Read failures after response opening are
handled by source fallback, not in-place partial-file resume. Downloads still
use Python urllib and honor its standard proxy environment configuration.

Backend discovery does not depend on the launch directory. An explicit `--backend`
always wins. Otherwise, paths relative to the project/application root are checked:
`bin/`, `LSCMM/app/`, the root itself, `build/LSCMM/app/`, and `build/bin/`.
Source checkouts also check the sibling `build-verify/LSCMM/app/` and
`build-verify/bin/` directories. Both `LSCMM.exe` and `LSCMM` are recognized;
PATH is checked last. For a portable layout, use `<project>/bin/LSCMM.exe`
alongside `<project>/python/lscmm/`. No recursive disk scan is performed.

Run from this `python` directory, or install the package first with `python -m pip install .`.
No manually edited project file is required:

```powershell
python -m lscmm solve --obs H:/LSCMMdata/Obs --rover MATE --reference MAT1 --map-dates 2024-01-03,2024-01-04 --evaluation-dates 2024-01-05 --systems G,C,E --frequency 0 --methods LSC,WMA,kriging --backend G:/qtWorkplace/codexLSCMM/build-verify/LSCMM/app/LSCMM.exe --output H:/LSCMMdata/output --product-dir H:/LSCMMdata/product --jobs 4
```

The installed entry point `lscmm-py solve` accepts identical options. Use `solve --help` for details.
Each system/method combination becomes a task for this station pair and signal index.
LSC/WMA/kriging parameters are automatically fitted; Grid/SMA do not request fitting.
Training and evaluation dates must be distinct ISO dates; observation files must contain paired stations.
Signal indices retain the C++ backend meaning; unsupported combinations are not remapped.

Defaults: WHU FIN products, `<launch directory>/product`, automatic SINEX/SPP coordinates,
0.02-radian search radius, 7-degree elevation mask, four correction processes, and BDS GEO excluded
from modeling/ECVF. Use `--include-bds-geo` to explicitly include GEO.
Optional coordinates use `--rover-xyz X Y Z` and `--reference-xyz X Y Z` (metres).
Local inputs use `--sp3-dir`, `--ant-file`, `--clk-dir`, and `--nav-dir`;
`--offline` prohibits downloads and `--use-clk` enables clock products.

Before execution, the command saves a uniquely named `output/projects/<id>/project.json`.
All supplied paths are resolved against the launch directory before saving. The existing pipeline
then prepares products, resolves coordinates, builds SDR maps, computes empirical tables in C++, fits
parameters in Python, and runs corrections. Existing validation, provenance, logs and reports remain active.
For different parameters per baseline/system, use the existing project-file interface instead.


