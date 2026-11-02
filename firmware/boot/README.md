# Boot 依赖恢复

源码归档位于 dependencies/，各归档对应 patches/packages-lock.json 的提交。解压到 project/packages/ 下对应名称的空目录；在 qboot-latest 目录执行 `git apply ../../../patches/qboot-latest.patch`（或使用支持 git diff 格式的补丁工具）。不要对这个版本执行 pkgs --update，否则可能覆盖补丁。

归档来自对应源码的 Git HEAD；qboot 的 SSF 改动单独保存在补丁中。Boot和两版APP尚未完成实板升级验证。
