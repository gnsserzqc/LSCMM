# 脚本入口

## Windows：BAT

源码编译：`scripts\build.bat 4`，需要工具在 PATH 中。
源码版先安装 .venv 依赖；即用版自带 runtime，直接 `check.bat`。

编辑并执行 `process.bat` 进行解算。BAT 多行使用 `^`，不是 PowerShell 反引号：

```bat
@echo off
cd /d "%~dp0"
call lscmm.bat solve ^
  --obs ./data ^
  --rover MATE --reference MAT1 ^
  --map-dates 2024-01-02,2024-01-03 ^
  --evaluation-dates 2024-01-04 ^
  --systems G,C,E --frequency 0 --methods LSC,WMA ^
  --output ./output --product-dir ./product --jobs 2
```

分析：`analyze.bat --input ./output/具体运行目录 --output ./comparison`。
PowerShell 调用本目录 BAT 时加 `./` 或 `.\` 前缀。

## Linux：POSIX SH

```sh
sh scripts/build.sh 4
python3 -m venv .venv
.venv/bin/python -m pip install -e ./python
sh process.sh
sh analyze.sh ./output/具体运行目录 --output ./comparison
```

sh 脚本不依赖 Bash 专用语法，统一以 `sh 文件.sh` 调用，不依赖执行权限。
只提供 Linux 源码编译方式，没有 Linux 预编译运行环境。

## 分析参考

默认共享平均坐标（稳定性）；可追加 `--reference-xyz X Y Z` 或
`--sinex ./weekly.snx`（两者互斥）。VRR 需另加 `--uncorrected ./未改正残差目录`。
使用帮助：Windows `lscmm.bat analyze --help`，Linux `sh lscmm.sh analyze --help`。
输出 CSV、参考记录、600 dpi PNG 柱状图和 report.html。详见 python/README.md。
