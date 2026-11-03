# Boot 依赖

三个软件包源码已直接纳入 project/packages，可直接打开 Keil 工程编译。各包来源和原始提交记录在 patches/packages-lock.json；qboot 的 SSF 改动已经包含在源码中，同时保留补丁与原始归档用于追溯。

不要直接执行 pkgs --update：软件包现在是本仓库中的普通目录，包管理器可能报 Git 错误或更新为不兼容版本。升级前先核对版本及本地改动。

Boot 和两版 APP 尚未完成实板升级验证。

日志默认同时输出 UART4 和 UART5；YMODEM 接收期间暂停向正在传输的串口打印，另一串口继续输出，以免文本干扰协议。
