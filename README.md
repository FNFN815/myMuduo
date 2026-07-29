# myMuduo

这是一个基于 C++ 实现的简化版 muduo 网络库项目，目的是帮助学习 Reactor 事件驱动模型、Epoll 多路复用、Channel/EventLoop/TcpServer 等核心组件的设计与实现。

## 项目特点

- 实现了简化版的 EventLoop 事件循环
- 封装了 Channel，用于管理 fd 与事件回调
- 基于 Epoll 的 IO 多路复用
- 实现了 TcpServer / TcpConnection 的基本连接处理
- 提供一个简单的测试服务端示例

## 项目结构

- `Acceptor.*`：接受连接
- `Channel.*`：封装 fd 与事件回调
- `EventLoop.*`：事件循环核心
- `EpollPoller.*`：Epoll 实现
- `TcpServer.*` / `TcpConnection.*`：TCP 服务端与连接管理
- `example/`：测试示例程序

## 环境要求

- Linux
- C++11 及以上
- CMake
- GCC/Clang

## 构建方法

在项目根目录下执行：

```bash
chmod +x autobuild.sh
./autobuild.sh
```

或者使用 CMake：

```bash
mkdir build
cd build
cmake ..
make
```

## 运行示例

进入 example 目录：

```bash
cd example
./testserver
```

然后使用 `telnet` 或浏览器访问：

```bash
telnet 127.0.0.1 8888
```

## 说明

这个项目是一个学习型实现，重点在于理解 muduo 风格的网络库设计思路，而不是生产级封装。

## 许可证

本项目仅用于学习与交流。
