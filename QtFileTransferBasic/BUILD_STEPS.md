# 编译与测试步骤

## 一、Windows 端

1. 安装 Qt 5.x 和 Qt Creator。
2. 打开 `FileTransferBasic.pro`。
3. 选择 Desktop Qt 5.x 套件。
4. 构建并运行程序。
5. 作为接收端时点击“开启接收”；作为发送端时输入树莓派 IP 后连接。

## 二、树莓派端

如果树莓派已经安装好 Qt，直接编译：

```bash
cd QtFileTransferBasic
qmake FileTransferBasic.pro
make
./FileTransferBasic
```

如果还没有安装 Qt 开发包：

```bash
sudo apt update
sudo apt install build-essential qt5-qmake qtbase5-dev qtbase5-dev-tools
```

## 三、测试截图建议

报告中放 3 张图即可：

1. Windows 端运行并开启接收的截图。
2. 树莓派端连接 Windows 并选择文件发送的截图。
3. 接收端日志显示“接收完成”的截图。

## 四、本基础版没有实现的内容

- 没有交叉编译；采用 Windows 和树莓派分别直接编译。
- 没有文件块切割和合并。
- 没有目录传输。
- 没有 GitHub/Gitee 提交链接。
