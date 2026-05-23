# TodayOne

TodayOne 是一款使用 Qt5 与 CMake 开发的每日任务桌面软件。界面参考截图中的柔和卡片式布局，围绕“今天先完成一件重要的事”设计。

## 界面预览

![TodayOne 浅色主题界面](docs/images/light.png)

## 功能

- 快速添加今日任务，支持上午、下午、晚上三个时间段。
- 勾选完成任务，自动记录完成时间。
- 收藏重要任务。
- 选择当前专注任务，并启动或结束专注计时。
- 本地持久化任务数据，下次打开自动恢复。

## 构建

需要安装 Qt5 Widgets 和 CMake。

```powershell
cmake -S . -B build
cmake --build build --config Release
```

如果安装的是 32 位 Qt，请使用 Win32 生成器平台：

```powershell
cmake -S . -B build-win32 -A Win32
cmake --build build-win32 --config Release
```

Windows + MSVC 构建后可执行文件通常位于对应构建目录下：

```text
build\Release\TodayOne.exe
build-win32\Release\TodayOne.exe
```
