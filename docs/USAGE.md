# 自动化解算使用说明

## 命令

Windows PowerShell（反引号后不要留空格）：

```powershell
.\lscmm.bat solve `
  --obs ./data `
  --rover MATE --reference MAT1 `
  --map-dates 2024-01-02 `
  --evaluation-dates 2024-01-03 `
  --systems G --frequency 0 --methods LSC `
  --product-dir ./product --output ./output --jobs 2
```

Linux 使用 `sh lscmm.sh solve`，换行符为反斜杠 `\`，其余参数相同。
CMD 文件使用行末 `^`，并用 `call lscmm.bat` 调用；不要混用三种换行语法。
支持 `--systems G,C,E --methods Grid,SMA,LSC,WMA,kriging` 组合任务。
频点索引按后端能力定义，不同系统的 0 不代表相同频率。

观测使用四字符站名短文件名，如 mate0020.24o、mat10020.24o；
同日必须有两站文件，建模和解算日期默认不重叠。
两站坐标默认 SINEX → C++ SPP，可用 `--rover-xyz X Y Z --reference-xyz X Y Z` 指定。
流程是产品准备 → 两站坐标 → C++ SDR 建图 → C++ ECVF → Python 拟合 → C++ 改正解算。
精确 ECVF 为 O(N²)，请先用少量训练数据试跑。

## 下载与已知限制

- 轨道/钟差：武汉 FTP，失败或文件无效时整批切换 CODE FTP FIN，不混用两套轨道钟差。
- CODE FTP 域名在验收环境解析失败，仍未修复，不能保证回退下载成功。
- 天线：IGS 官方 HTTPS，随后官方归档普通文件与 gzip 回退；实网下载校验通过。
- SINEX/导航：武汉 FTP。FTP 可能受防火墙限制。
- 本地输入：`--sp3-dir ./sp3 --ant-file ./ant/igs20.atx`；需要完整有效轨道和时段覆盖。
- 武汉 2024-01-01 SP3 已实测没有卫星坐标，会被正确拒绝。
- 默认 igs20.atx，不会自动从 CLK PCVS 字段选择模型；需根据产品一致性自行指定本地天线模型。
- 不会关闭证书验证。下载器使用 Python urllib，不依赖 wget。

## 结果目录（从 output 开始最多三层）

```text
output/
└── MATE_MAT1_G_日期时间_001/
    ├── project.json           原始输入配置
    ├── parameters.json        拟合后实际配置、坐标来源
    ├── report.html            结果索引
    ├── results/               .res、.pos
    ├── plots/                 拟合图、残差天空图、sky_scale.json
    ├── models/                扁平发布的地图和模型记录
    ├── logs/                  最终任务日志
    └── work/                  产品清单、坐标记录、续算入口
```

新 solve 默认紧凑布局。文件配置可设 project.compact_output=true。
旧配置/旧任务不自动迁移。完整执行缓存放在 product/work/，可能超过三层；
它用于保持输入哈希和续算路径，不是重复结果。不要在需要续算时删除。
`work/resume.json` 中 run_directory 可传给 `lscmm ... run PATH --resume --jobs 2`。
续算主要支持最终改正阶段，不覆盖中断的建模与拟合。

天空图为 jet 色带、600 dpi PNG。同次运行统一范围 [-A,A]，A 为全部成功
改正残差绝对值最大值，单位米；不截断离群值。极端离群值可能降低色彩对比度。
零残差使用极小正数避免退化。精确范围保存为 plots/sky_scale.json。

## 位置输出

新 `.pos` 五列：`epoch_index X_m Y_m Z_m mjd`，文件头为
`# position_format ECEF_XYZ`。这是流动站 ECEF 坐标，非参考站坐标。
Python 汇总 XYZ 均值/各轴样本标准差；离散程度不等于相对真值的定位精度。
未带 XYZ 标记的历史文件仍按旧 NEU 状态识别，不会被改名当作绝对坐标。
更新必须同时替换 C++ 与 Python；后端哈希变化后请新建任务。

## 验证范围

15 项 C++/Qt、120 项 Python 测试曾通过；同一 MATE 2024-01-04 数据的
SPP 崩溃已复测修复，运行至 23:59:30、退出码 0。
XYZ 转换完成合成偏移测试；完整真实数据 XYZ 精度与 Linux 实机尚未验收。
没有内置观测或精密产品，也没有完整自动对比未改正基准的统计功能。

