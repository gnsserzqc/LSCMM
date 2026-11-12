# MATE–MAT1 示例

观测来自用户提供的 data/，包含两站 2025 年第 010–013 天（1 月 10–13 日）。
最早共同观测日 1 月 10 日用于单差多路径地图建模，1 月 11、12、13 日用于改正解算。
默认 GPS、频点索引 0、LSC 自动拟合；修改脚本可选择更多系统和方法。

示例随项目放在 example/。Windows 在项目根目录执行 `example\run.bat`；
Linux 执行 `sh example/run.sh`。源码版先完成编译和 Python 依赖安装。
示例已与源码整合，不需要另行复制数据或修改绝对路径。

脚本使用本地 SP3/ANTEX 和观测头近似 XYZ，开启 offline，避免自动下载失败。
这些坐标不是真值，分析时默认仍采用共享均值。完整一天训练的精确 ECVF 为 O(N²)，
可能耗时较长。2026-11-12 已在 Windows 源码编译版完成完整流程验证：
SDR 建图、C++ ECVF、Python 拟合及三天改正解算全部成功。
三天残差分别为 22317、22299、22320 行，XYZ 坐标每天 2880 个历元，
并生成 jet 色带的 600 dpi 残差天空图。此验证确认流程与输出有效，
不代表对真值的精度验收；Linux 完整算例未在本次重新验证。
Windows 建议解压到较短目录，避免系统路径长度限制。

原始目录未改动。额外补充了武汉公开 FTP 的 2025-01-14 SP3，为最后一天的
轨道插值提供后续覆盖；产品来源和 SHA256 见 boundary_product.json。
所有原始观测、轨道和 ANTEX 均保留完整内容。数据总量约 264 MB，
上传 GitHub 前请确认观测和第三方产品的再分发权限，建议作为单独 Release 数据附件。

## English

The supplied observations contain MATE/MAT1 data for January 10–13, 2025.
January 10 is used to build the single-difference multipath map; January 11–13
are evaluated. Defaults: GPS, backend signal index 0, LSC with automatic fitting.

Place example/ at the project root. On Windows run example\run.bat; on Linux
run sh example/run.sh. Build/install dependencies first for the source edition.
The scripts use local SP3/ANTEX and approximate observation-header XYZ in offline
mode. These coordinates are not ground truth. Exact ECVF on a full day may be costly.
The source build completed the full example on Windows on November 12, 2026:
SDR mapping, C++ ECVF, Python fitting, and all six correction tasks succeeded.
The three residual files contain 22317, 22299, and 22320 rows; each XYZ file
contains 2880 epochs. Residual sky plots use the jet colormap at 600 dpi.
This verifies workflow completion and valid output, not accuracy against ground truth.
The full Linux example was not rerun in this verification. Use a short extraction
path on Windows to avoid operating-system path-length limits.

The original data directory is unchanged. A valid WHU January 14 SP3 was added
for end-of-evaluation interpolation coverage; provenance is recorded separately.
Verify redistribution rights before publishing the observations/products.
