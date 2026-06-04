# Qt 网络文件传输工具 - 基础版

本工程只实现最基本要求：Windows 与树莓派之间单文件互传。  
不包含交叉编译、大文件切割、多文件/目录传输、GitHub/Gitee 加分项。

## 环境

- Qt 5.x
- Qt Creator
- Windows：Desktop Qt 5.x MinGW 或 MSVC 套件
- 树莓派：可直接安装 Qt 5 开发环境后编译

树莓派常用安装命令：

```bash
sudo apt update
sudo apt install build-essential qt5-qmake qtbase5-dev qtbase5-dev-tools
```

## 编译

### Windows

1. Qt Creator 打开 `FileTransferBasic.pro`
2. 选择 Desktop Qt 5.x 套件
3. 点击“构建”或“运行”

### 树莓派

进入工程目录后执行：

```bash
qmake FileTransferBasic.pro
make
./FileTransferBasic
```

## 使用

1. 两台设备在同一局域网内。
2. 接收方点击“开启接收”，默认监听 9000 端口。
3. 发送方填写接收方 IP，点击“连接对方”。
4. 发送方点击“选择文件”，再点击“发送文件”。
5. 若要反向传输，只需交换发送方和接收方角色。

注意：Windows 防火墙可能会拦截 9000 端口，第一次运行时请选择“允许访问”。
