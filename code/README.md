# BOX LAB · 积木工坊

C++11 机器人指令游戏。基于同组的命令行版本整理和完善：共享模拟核心、命令行界面、本地浏览器图形界面、可配置关卡、自动测试。

## 在这台 Mac 上启动

双击项目根目录的 `启动积木工坊.command`，或打开终端：

```sh
cd /Users/z.ai/Documents/grl/box_game-main/code
sh build.sh
./build/box_gui
```

在 Safari / Chrome / Edge 打开终端打印的地址（优先 **http://127.0.0.1:8765**，占用时自动选择下一个空闲端口）。终端保持运行，退出按 Ctrl+C。图形界面不需要联网。

不传端口时自动避开占用；也可指定 `./build/box_gui 8766`。指定端口若被占用会给出真实错误原因。加 `--open` 可自动打开浏览器，双击启动脚本默认启用此选项。

命令行版：在 `code` 目录运行 `./build/game`。只有标准 C++ 编译器即可使用，无第三方 GUI 框架依赖。

## Windows / Linux

Windows 安装 MinGW-w64，使 `g++ --version` 可运行，然后双击项目根目录的 `启动积木工坊.bat`。也可在 `code` 目录运行 `build.bat`，再运行 `build\box_gui.exe`。链接参数 `-lws2_32` 是 Windows 自带的套接字库。源码是 UTF-8，程序设置了控制台 UTF-8。

Linux：进入 `code`，运行 `sh build.sh`，然后 `./build/box_gui`。使用系统浏览器打开本机地址。

本次实际编译测试平台为 macOS Apple Silicon / Apple Clang 16。Windows 和 Linux 分支提供了构建方式，但尚未在这两个系统上实测。

## 图形界面的操作

1. 首次打开只解锁第一关。通过前面的所有关卡后，才能进入后续关卡。
2. 进入关卡，在右侧输入程序，每行一条指令，**编辑器不填条数 M**。可点击“填入参考解”学习，或使用文件选择器导入文件。
3. 点击“应用程序”装载。空行也算一条指令，不会被自动删去；指令只在执行时检查。
4. “单步”执行一条；“连续运行”每秒刷新，速度可选 1 / 5 / 20 步；“暂停”停止自动推进；“重置”保留程序并复位；“直接判定”立即运行到结束或 5000 步上限。
5. 手中积木、空地、输入与输出传送带、程序行号同步显示。蓝色高亮表示下一条指令，红色高亮表示出错的指令。输出顺序是实际顺序，完整序列可展开查看。
6. 结束后显示 Success / Fail / Error on instruction X。成功立即保存关卡记录，可以返回选关或再次编辑。
7. “导出 .txt”输出 `M + M 行指令` 的程序文件。导入文件必须符合这一格式，支持 Windows 换行和 UTF-8 BOM。

编辑稿仅保留在当前服务器进程中，点击“应用程序”后才进入执行状态；未应用的编辑内容在刷新或切换关卡时会丢失，请先应用或导出。通关记录自动保存到 `code/progress.txt`；重新启动仍保留，程序草稿不作为通关存档保存。

本机服务是**单人、单进程工作坊**。多个标签页共享游戏状态，旧页面或重复提交会返回当前页面，避免执行两次。持续运行使用 HTML 定时刷新，没有 JavaScript；页面刷新可能有轻微重绘。建议用一个标签页操作。

## 程序文件示例

```text
4
inbox
outbox
inbox
outbox
```

CLI 文件输入可填完整路径，或直接填 `level1.txt`（自动寻找 `programs/`）。`programs/level1.txt` 到 `level4.txt` 是四个必做关卡的参考解，`level101.txt` 是配置扩展关的参考解。

## 工程结构与编译原则

```text
code/
  main.cpp              OJ 单文件，与 src/core.cpp 完全相同
  src/
    core.cpp            Level / State / Simulator / 延迟指令校验 / OJ 入口
    levelfile.cpp       配置文件解析与关卡列表
    progress.cpp        通关记录、原子替换、错误提示
    input.cpp           同组键盘与文件输入模块，已补格式检查
    render.cpp          修订的命令行显示
    game.cpp            命令行入口
    http.cpp            本机 HTTP 适配、请求和上传解析
    style.cpp           页面样式
    gui.cpp             图形界面事件、页面生成与本机服务入口
  programs/             参考解
  levels/               配置扩展关卡
  tests/                核心、应用流程、HTTP 集成测试
  build.sh / build.bat   编译脚本
  test.sh               macOS / Linux 测试脚本
```

采用原分工约定的**单一编译单元**：只编译各入口文件，不要 `g++ src/*.cpp`，否则会重复定义。`GAME_BUILD` 屏蔽核心文件里的 OJ main，CLI 和 GUI 都使用同一个 Simulator。核心没有网络、界面或系统 API。

图形界面事件和游戏逻辑全部用 C++ 编写。HTML / CSS / 内嵌 SVG 用于浏览器排版和绘图，不包含 JavaScript、远程资源、Python 服务或独立的第二套模拟器。这是对任务书“GUI 编程语言必须用 C++”的实现选择；若课程组只接受原生桌面窗口，需要先与助教确认浏览器作为显示载体是否认可。CLI 同时保留，满足基础界面功能。

## OJ 单文件

构建脚本会同步 `src/core.cpp` 到 `main.cpp`。手动编译：

```sh
c++ -std=c++11 -O2 main.cpp -o build/oj
./build/oj < tests/oj_level1.in
```

OJ 输入：关卡编号（1、2、3），下一行条数 M，再后面 M 行指令。你提供的 OJ 题面规定 1 ≤ M ≤ 100，保证没有死循环；OJ 入口因此不设执行步数上限。提交时上传 main.cpp 或粘贴该文件全部内容，语言选择 C++11 或更高版本。输出严格只有一行：`Success`、`Fail` 或 `Error on instruction X`。图形界面、存档、自定义关卡不进入 OJ 文件。

本地测试不等于学校 OJ 通过。组长需上传 `main.cpp` 至“大作业检验”，保存真实提交编号并填入报告。

## 自定义关卡

在 `levels/` 新建文本文件，再把文件名添加到 `levels/list.txt`，重新启动即可生效。例如：

```text
id 102
name 原样派送
desc 把输入积木按原顺序输出。
input 8 0 -2
target 8 0 -2
slots 1
allowed inbox outbox jump
```

所有七个字段必填，每个只出现一次；`id` 为 5~1000000 且唯一；`slots` 为 0~32；输入和目标各最多 256 个数字，允许空序列；指令必须属于八条已知指令。清单顺序决定解锁顺序，显式 id 用于稳定存档，不要把已有 id 分配给别的关卡。修改已通关关卡的任务时也应更换 id。

内置第四关“零结尾求和”属于自由创新关；第五关“双倍派送”由文件加载，用于演示扩展功能。配置错误会跳过并给出提示，内置四关仍能使用。

## 边界和项目约定

- 只校验执行到的指令；不能因为输出已等于目标就提前判成功。
- `inbox` 遇空输入正常结束；`outbox` 清空手；`copyto` 保留手；`copyfrom` 可以在空手时执行。
- `jumpifzero` 即使手中不为零，也检查目标是否存在。
- 数值使用有符号 64 位整数。合法整数上下界均能解析；加减前检查溢出，越界报该行 Error，避免 C++ 未定义行为。
- 没有执行成功的异常指令不计步；空 inbox 结束不计步。统计的是实际成功执行的指令数量。
- GUI/CLI 最多 5000 步，超限为 Fail。OJ 保证无死循环，入口调用 set_step_limit(0) 关闭执行步数上限，避免截断合法长程序。数值溢出仍属于任务书未明确的项目约定。
- 文件最大 100000 行、每行 4096 字节、累计指令文本 4 MiB；浏览器单次请求含表单编码最多 1 MiB。超大输入拒绝加载，避免不受控内存增长。
- OJ 缺失的程序行按空指令保留，运行到才报错；GUI/CLI 导入缺行或多出的非空行会提示文件格式错误。
- 存档损坏的普通行跳过；重复 id 合并。保存采用“临时文件写完后替换”，失败会提示，保留旧存档。没有跨多个服务器进程的文件锁，不要同时运行多个 GUI/CLI 修改同一存档。
- 仅监听 `127.0.0.1`；校验 Host / Origin / 表单令牌，页面输出做 HTML 转义；不开放到局域网。

## 测试

在 macOS / Linux 的 `code` 目录：

```sh
sh test.sh
```

测试使用独立 `build/` 存档，不修改玩家进度，启用 AddressSanitizer 与 UndefinedBehaviorSanitizer。随机对拍固定种子 `20261212`，与测试文件中的独立参照执行器比较，测试可重复。

原版回归记录：核心 **20110** 项（110 定向 + 20000 随机程序）、应用流程 **81** 项、HTTP 集成 **41** 项全部通过。另实测独立 OJ 三关参考解、Success/Fail/Error/未执行错误/死循环，以及 CLI 输入与存档流程。真实 Chromium 浏览器另通过 19 项检查，桌面和移动布局已截图核验。详情见 `../docs/测试与修复记录.md`。

Windows 无 sanitizer 环境可先编译运行 `tests/test_core.cpp`；`test_app` 需将 `BOX_GAME_PROGRESS` 设为 `build/test-progress.txt`。HTTP 的 socketpair 集成测试使用 macOS/Linux API，不作为 Windows 编译目标。

## 提交前

请读 `../docs/提交前检查.md`。下载源包遗留的 `src/game.exe` 和 `src/progress.txt` 是旧版文件，不作为新程序使用，也不应放入最终提交包。新构建产物均在 `build/`。
