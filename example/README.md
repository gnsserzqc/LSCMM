# MATE–MAT1 示例

观测来自用户提供的 data/，包含两站 2025 年第 010–013 天（1 月 10–13 日）。
最早共同观测日 1 月 10 日用于单差多路径地图建模，1 月 11、12、13 日用于改正解算。
默认 GPS、频点索引 0、LSC 自动拟合；修改脚本可选择更多系统和方法。

示例随项目放在 example/。Windows 在项目根目录执行 `example\run.bat`；
Linux 执行 `sh example/run.sh`。源码版先完成编译和 Python 依赖安装。
示例已与源码整合，不需要另行复制数据或修改绝对路径。

脚本使用本地 SP3/ANTEX 和观测头近似 XYZ，开启 offline，避免自动下载失败。
这些坐标不是真值，分析时默认仍采用共享均值。完整一天训练的精确 ECVF 为 O(N²)，
可能耗时较长。验证范围：输入文件已检查，完整建模与改正流程的数值结果尚未验收。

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
Input files have been checked; numerical validation of the complete modeling and correction workflow is pending.

The original data directory is unchanged. A valid WHU January 14 SP3 was added
for end-of-evaluation interpolation coverage; provenance is recorded separately.
Verify redistribution rights before publishing the observations/products.
