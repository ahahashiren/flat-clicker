# 极速连点器 / Flat Clicker

一个使用纯 C（C11）与 Win32 API 编写的鼠标 / 键盘连点器。界面完全由 GDI 自绘：直角、无圆角、低对比度暖灰配色，不依赖 Qt、Electron 或其他界面库。

[![Release](https://img.shields.io/github/v/release/ahahashiren/flat-clicker)](https://github.com/ahahashiren/flat-clicker/releases/latest)
[![License](https://img.shields.io/badge/license-Apache--2.0-blue.svg)](LICENSE)
[![GitHub](https://img.shields.io/badge/GitHub-ahahashiren%2Fflat--clicker-181717?logo=github)](https://github.com/ahahashiren/flat-clicker)

> **创作声明：本项目由 DeepSeek AI 创作。**  
> 包括 C 源代码、界面设计、构建脚本与文档在内，均由 **DeepSeek AI** 生成与编写；项目由 [@ahahashiren](https://github.com/ahahashiren) 维护并开源。

![鼠标连点模式](docs/screenshot-mouse.png)

![键盘连点模式](docs/screenshot-keyboard.png)

## 下载

- **预编译版本（推荐）**：[Releases · 极速连点器 v1.0.0](https://github.com/ahahashiren/flat-clicker/releases/latest)
  - 直接下载 Windows 64 位程序：[FlatClicker-v1.0.0-win64.exe](https://github.com/ahahashiren/flat-clicker/releases/download/v1.0.0/FlatClicker-v1.0.0-win64.exe)
  - 下载后双击运行即可，无需安装；系统要求 Windows 10 / 11 64 位。
  - Release 页面同时提供 `SHA256SUMS.txt`，可用于校验下载文件的完整性。
- **自行编译**：克隆仓库后运行 `build.bat`，见[从源码构建](#从源码构建)。

> 仓库本身不跟踪编译产物，可执行文件仅通过 GitHub Releases 分发。

## 功能

- **鼠标连点**：左键 / 右键 / 中键；跟随光标，或固定到屏幕坐标。
- **坐标拾取**：点击“读取当前位置”后倒计时 3 秒，把光标移到目标位置即可自动填入 X / Y。
- **键盘连点**：最多可设置 **6 个按键**，按顺序循环（例如 `A → B → C → D → A → B → C → D …`）；只有一个按键时就是单键连发。
- **按键管理**：点击“+ 添加按键”后按下目标键；点击已有按键可更换；点击“清除”删除该按键，后面的按键自动前移补位。
- **次数与节奏**：重复次数（0 表示无限）、间隔时间（毫秒）、启动延迟（秒）。
- **全局热键 F6**：在任何窗口下启动 / 停止，倒计时期间按 F6 可取消启动。
- **运行状态**：实时显示已触发次数、完成次数或停止时的数量，运行期间自动锁定设置，防止误改。
- **细节**：输入校验（空值、范围、屏幕坐标）、DPI 感知、单实例、只依赖 Windows 系统 DLL。
- **开源**：Apache License 2.0，源码按职责拆分为多个 C 文件，便于阅读和二次开发。

## 快速使用

从 [Releases](https://github.com/ahahashiren/flat-clicker/releases/latest) 下载预编译版本，或按[构建](#从源码构建)一节生成 `dist\极速连点器.exe`，然后运行它。

1. 在顶部选择 **鼠标连点** 或 **键盘连点**。
2. 设置鼠标按键 / 按键序列和点击位置（键盘模式需先添加按键）。
3. 设定重复次数、间隔时间、启动延迟。
4. 按 **F6** 或点击右下角 **开始连点**；运行中再按 **F6** 或点击 **停止运行**。

### 鼠标连点

- **跟随光标**：每次点击都发生在光标当前所在位置。适合用 F6 启动，或设置几秒启动延迟后把鼠标移到目标位置。
- **固定位置**：每次点击都会先把光标移到 X / Y 指定的位置。可以直接输入坐标，也可以点击“读取当前位置”后等待 3 秒倒计时，期间将光标放在目标位置。
- “读取当前位置”在倒计时结束前再次点击会重新计时；点击其他控件或修改输入框会取消拾取。

### 键盘连点

- 点击“+ 添加按键”，然后按下要绑定的键盘按键，支持字母、数字、功能键、方向键、小键盘键、修饰键等。
- 最多添加 6 个按键；达到 6 个后“添加”槽会消失。添加更多按键前先“清除”不需用的按键。
- 按键按槽位顺序循环执行。重复次数是所有按键按下的**总次数**，不是循环轮数。
  - 例如序列 `A B C`、重复次数 `5`：实际触发为 `A B C A B`。
  - 重复次数 `0` 表示无限循环，用 F6 停止。
- 点击一个已设置的按键槽可以重新录制并替换它。
- 录制时按 **Esc** 取消；**F6** 已用作启停热键，不能绑定（按 F6 时界面会提示）。

### 参数说明

| 参数 | 说明 |
| --- | --- |
| 重复次数 | 总触发次数，`0` = 无限循环。范围 `0 – 999,999,999`。鼠标模式为点击次数，键盘模式为所有按键按下的总次数。 |
| 间隔时间 | 相邻两次触发的开始时间间隔，单位毫秒。范围 `1 – 3,600,000` ms。每次按下后保持的时间约为间隔的一半，并限制在 `1 – 15 ms`；间隔很短时，系统定时精度会影响实际节奏。 |
| 启动延迟 | 点击开始后等待多少秒才真正触发，便于移动光标或切换窗口。范围 `0 – 3600` 秒。倒计时期间可取消。 |

快捷间隔按钮 `10 / 50 / 100 / 500` 可一键填入对应毫秒数。

### 快捷键与键盘操作

| 操作 | 作用 |
| --- | --- |
| `F6` | 全局启动 / 停止；倒计时或取消启动均适用 |
| `Esc` | 取消按键录制；在输入框中按下可让输入框失去焦点 |
| `Enter` | 在输入框中按下，或主窗口获得焦点时按下：启动 / 停止 |
| `Tab` / `Shift+Tab` | 在可用的输入框之间切换，并全选当前内容 |
| `Ctrl+A` | 在输入框中全选 |

标题栏可拖动；最小化或失去焦点不会中断连点（关闭窗口会停止连点）。

## 注意事项与限制

- **F6 被本程序占用**：程序运行期间，F6 会被全局拦截用于启停，其他程序收不到 F6。不要把 F6 绑定为连点按键。
- **管理员权限**：Windows 的 UIPI 机制会阻止普通进程向管理员权限窗口模拟输入。若状态栏提示“运行失败 / 系统拒绝了模拟输入”，请以管理员身份运行本程序。部分游戏的反作弊或独占全屏模式也可能忽略模拟输入。
- **输入法**：键盘模式发送的是系统级键盘事件。若当前输入法处于中文组词状态，字母键可能被输入法截获（与手动按键表现相同）；需要直接输出字母时请先切换到英文输入状态。使用原始输入 / DirectInput 的游戏通常能直接收到扫描码。
- **鼠标“跟随光标”+ 0 秒延迟**：如果直接用鼠标点击“开始连点”，光标仍停留在本窗口上，第一次点击可能落在本窗口内。建议使用 F6 启动、设置启动延迟，或改用固定位置。
- **坐标范围**：固定坐标使用虚拟桌面像素坐标，支持多显示器（包括负坐标）；点击“读取当前位置”可避免手动输入错误。
- **设置保存**：当前版本不保存设置，每次启动使用默认值（鼠标左键、跟随光标、重复 50 次、间隔 100 ms、延迟 3 秒）。
- **平台**：Windows 10 / 11 64 位。界面为 Per-Monitor V2 DPI 感知，在 125%、150% 等缩放比例下按比例绘制；不提供窗口缩放和最大化。

## 从源码构建

需要 64 位 MinGW-w64，且 `gcc`、`windres` 在 `PATH` 中。

```bat
build.bat
```

脚本会：

1. 用 `windres` 编译资源（图标、清单、版本信息）；
2. 用 `gcc` 编译 `src` 下的全部 C 源文件，静态链接运行库；
3. 输出 `build\FlatClicker.exe`，并复制为 `dist\极速连点器.exe`。

核心编译参数（完整命令见 `build.bat`）：

```text
gcc -std=c11 -O2 -Wall -Wextra -municode -mwindows
    -finput-charset=UTF-8 -fexec-charset=UTF-8 -Isrc
    src\main.c src\window.c src\ui.c src\draw.c src\engine.c src\hotkeys.c src\keys.c
    build\app.res -o build\FlatClicker.exe
    -static -lcomctl32 -lwinmm -lgdi32 -luser32 -lshell32
```

生成的程序只依赖 Windows 自带的系统 DLL（`KERNEL32`、`USER32`、`GDI32`、`COMCTL32`、`WINMM`、`msvcrt`），不需要额外安装运行库。

## 项目结构

```text
flat-clicker/
├─ src/
│  ├─ app.h          # 公共类型、常量、调色板、全局状态与模块接口
│  ├─ main.c         # 程序入口、DPI 感知、单实例、窗口注册与消息循环
│  ├─ window.c       # 窗口过程、鼠标/键盘消息、编辑框子类、窗口外观
│  ├─ ui.c           # 布局几何、命中测试、输入校验、交互动作、坐标拾取
│  ├─ draw.c         # 字体管理、GDI 绘制与全部自绘控件
│  ├─ engine.c       # 连点引擎、SendInput、计时逻辑与线程管理
│  ├─ hotkeys.c      # 全局低级键盘钩子、F6 热键与按键录制
│  ├─ keys.c         # 键名映射、动作摘要与执行序列文本
│  ├─ resource.h
│  ├─ app.rc         # 图标 / 清单 / 版本信息资源
│  └─ app.manifest   # Per-Monitor V2 DPI 感知与 Common Controls 6
├─ assets/app.ico    # 扁平化应用图标
├─ docs/             # 界面截图
├─ build.bat         # MinGW-w64 构建脚本
├─ LICENSE           # Apache License 2.0
└─ README.md
```

### 模块关系

- `main.c` 只负责启动与消息循环；
- `window.c` 把 Windows 消息转换为对 `ui.c`（界面逻辑）和 `hotkeys.c`（热键/录制）的调用；
- `draw.c` 只负责把状态画出来，不直接修改业务状态；
- `engine.c` 在独立线程里按配置发送输入，通过原子变量与界面线程通信；
- `keys.c` 只包含纯文本/键名逻辑，方便单独复用；
- 所有模块共享的接口和状态集中在 `app.h` 中声明。

实现要点：引擎运行在独立线程中，使用 `SendInput` 发送鼠标事件或带扫描码的键盘事件；间隔以 `QueryPerformanceCounter` 目标时刻为准，最后约 2 ms 自旋，以降低 `Sleep` 带来的抖动；键盘序列的每个触发按 `触发序号 % 按键数量` 依次取键。

## 作者与许可

- **作者 / 维护者**：[@ahahashiren](https://github.com/ahahashiren)
- **联系邮箱**：ahahashiren@outlook.com
- **AI 创作**：本项目由 **DeepSeek AI** 创作
- **许可证**：Apache License 2.0，详见 [LICENSE](LICENSE)
- **Copyright**：Copyright 2026 @ahahashiren

欢迎提交 Issue 或 Pull Request。二次分发或修改时请遵守 Apache License 2.0 的要求，并保留源码中的作者声明。
