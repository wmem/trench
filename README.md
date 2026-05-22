# trench

`trench` 的含义是“沟道、战壕”。在这个项目里，它表示一条连接 Linux 应用态和内核态驱动函数的调试通道。

Linux 驱动开发过程中，经常需要写一个临时应用程序，通过 `open/read/write/ioctl` 等文件操作接口调用驱动能力。这个流程最终通常是必要的，但在早期验证阶段会很低效：为了运行内核里的一个测试函数，开发者可能还要额外实现 file operations、定义用户态和内核态参数格式、创建设备节点、分配设备号，并维护一套临时测试应用。

`trench` 的目标是把这条临时验证链路变短：在内核态把希望暴露的调试函数用宏声明出来，然后在用户态运行 `trench.run`，输入函数名和参数，由配套驱动在内核态查找并执行对应函数。

> 我在驱动中写了一个函数，我只想运行它，为什么需要这么麻烦的流程？

## 它解决什么问题

传统方式通常是：

```text
应用程序 -> 驱动文件接口 -> 驱动模块 -> 被测内核逻辑
```

每次验证一个新功能，都可能需要补充应用层测试代码和驱动接口代码。

`trench` 期望的方式是：

```text
trench.run -> Driver FS interface -> xxx.ko -> 已声明的内核函数
```

开发者只关注两件事：

1. 在内核里编写需要验证的函数。
2. 使用 trench 提供的宏把函数声明为可调用。

之后就可以在 `trench>` 交互终端里输入函数名执行，例如：

```text
trench>module1_func0(arg0,arg1)
trench>module1_func1(arg0,arg1)
trench>module2_func0(arg0,arg1)
```

这样可以减少重复接口代码，把精力放在设备功能、驱动逻辑和内核行为验证本身。

## 工作方式

项目由两部分配合完成：

- `trench.run`：用户态交互式命令行程序，本仓库当前包含这部分代码。
- `xxxx.ko`：内核态驱动，负责维护可调用函数表、解析执行请求、返回日志和补全信息。

两者通过驱动文件系统接口通信。当前用户态程序依赖内核侧提供 3 个 sysfs 文件：

```text
log       # 用户态读取驱动日志
run       # 用户态写入待执行命令
complete  # 用户态写入补全请求参数
```

整体流程：

1. 用户在 `trench.run` 交互终端输入函数调用表达式。
2. `trench.run` 把命令写入 `run`。
3. `xxxx.ko` 从内核态解析命令，查找已注册函数并执行。
4. 内核态执行日志通过 `log` 输出到用户态终端。
5. 用户按 `Tab` 时，`trench.run` 把当前前缀写入 `complete`，由内核侧补全函数名称。

## 功能特性

- 在应用态直接输入函数名称，触发内核态驱动函数执行。
- 通过声明宏暴露可调用内核函数，减少临时 file operations 和测试应用代码。
- 交互式终端提示符，默认提示符为 `trench>`。
- 函数调用历史记录，支持上下方向键浏览历史命令。
- 启动时自动载入 `$HOME/.trench_history`，提交命令后追加保存历史记录。
- 函数名称自动补全，按 `Tab` 触发补全请求。
- 内核态日志接收和打印，便于观察函数执行结果。
- 基础行编辑能力，支持左右方向键、退格和光标中间插入字符。

## 项目结构

```text
.
├── Makefile
├── README.md
├── LICENSE
└── src
    ├── main.c             # 程序入口，负责 sysfs 文件检查、线程启动和终端配置
    ├── cm_terminal.c/.h   # 交互式终端、行编辑、历史记录和补全回调
    ├── cm_msg_queue.c/.h  # 基于环形缓冲区的消息队列，用于终端历史
    ├── cm_ringbuf.c/.h    # 环形缓冲区
    ├── cm_def.h           # 通用宏和类型定义
    └── version.h          # 版本号定义
```

## 构建

### 依赖

- Linux
- GNU Make
- GCC 或兼容交叉编译器
- pthread、m、dl 系统库

### 本地构建

```sh
make
```

默认输出：

```text
build/trench.run
```

清理构建产物：

```sh
make clean
```

### 交叉编译

`Makefile` 通过 `GCC` 变量指定编译器。例如：

```sh
make GCC=aarch64-linux-gnu-gcc
```

打开详细编译命令：

```sh
make V=1
```

## 运行

必须传入 sysfs class 名称运行：

```sh
./build/trench.run <class_name>
```

程序会访问：

```text
/sys/class/<class_name>/log
/sys/class/<class_name>/run
/sys/class/<class_name>/complete
```

例如，如果驱动创建的是 `/sys/class/xxxx/`：

```sh
./build/trench.run xxxx
```

查看版本：

```sh
./build/trench.run --version
```

查看帮助：

```sh
./build/trench.run --help
```

## 交互方式

进入终端后可以直接输入已声明的内核函数调用：

```text
trench>module_func0(arg0,arg1)
```

常用按键：


| 按键               | 行为                 |
| ---------------- | ------------------ |
| `Enter`          | 提交当前命令到 `run`      |
| `Tab`            | 触发补全请求到 `complete` |
| `Up` / `Down`    | 浏览历史命令             |
| `Left` / `Right` | 移动光标               |
| `Backspace`      | 删除字符               |


程序会把终端 stdin 设置为非规范模式并关闭回显，并在正常退出或收到 `SIGINT`、`SIGTERM`、`SIGHUP`、`SIGQUIT` 时恢复原始终端配置。如果遇到不可恢复的外部强制退出后终端显示不正常，可以执行：

```sh
stty sane
```

### 历史记录

启动时，`trench.run` 会尝试读取：

```text
$HOME/.trench_history
```

文件中每一行会作为一条历史命令载入。运行过程中，成功写入 `run` 的命令会追加保存到该文件，连续重复的命令不会重复写入。

## sysfs 接口约定

`trench.run` 和 `xxxx.ko` 当前约定如下：

- `log`
  - 用户态以只读方式打开。
  - 读取线程循环 `lseek(fd, 0, SEEK_SET)` 后读取最多 4095 字节并打印。
- `run`
  - 用户态以只写方式打开。
  - 每次提交命令时写入命令字符串和结尾 `NUL`。
- `complete`
  - 用户态以只写方式打开。
  - 按 `Tab` 时写入一个补全参数结构：

```c
typedef struct complete_param {
    uint64_t va;   /* 用户态 prefix 缓冲区地址 */
    uint32_t len;  /* prefix 长度，包含结尾 NUL */
} complete_param_t;
```

驱动侧需要按相同 ABI 解析该结构，并自行处理用户态地址访问、权限校验和兼容性问题。

## 适用场景

- 驱动 bring-up 阶段快速验证某个硬件操作函数。
- 临时打开、关闭或调整内核模块内部调试行为。
- 验证寄存器读写、DMA 初始化、中断路径、队列状态等局部逻辑。
- 在正式用户态 API 完成前，先对内核侧功能做人工触发和观察。

## 非目标

- `trench` 不替代正式的用户态 API、ioctl ABI 或产品化测试程序。
- `trench` 不应该暴露到生产环境中的非受控用户。
- `trench` 不负责自动证明驱动逻辑正确，仍需要单元测试、集成测试和真实业务路径验证。

## 安全注意事项

`trench` 的能力本质上是在用户态触发内核态函数调用。驱动侧实现时应至少考虑：

- 仅在调试构建或受控环境中启用。
- 对可调用函数做显式白名单注册。
- 对参数长度、类型和数量做严格校验。
- 避免把任意内核地址、任意函数指针或危险写操作暴露给普通用户。
- 对 sysfs 文件权限做限制，避免非预期用户调用内核调试函数。

## 许可证

本项目使用 MIT License，详见 [LICENSE](LICENSE)。
