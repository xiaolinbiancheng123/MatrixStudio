# 参与矩阵工坊 · Contributing

欢迎用中文或英文提交 [Issue](https://github.com/xiaolinbiancheng123/MatrixStudio/issues/new/choose) 和 Pull Request。English and Chinese are both welcome.

1. 先搜索已有问题。大改动请先说明使用场景。Search existing issues and discuss large changes first.
2. Fork 仓库，从 `main` 建立主题分支。Create a focused branch from `main` on your fork.
3. 按 [构建指南](README.md#从源码构建) 在干净目录编译。在 `src/verify.inc` 补充典型和边界样例。Build in a clean directory, add regression cases and run `MatrixStudio.exe --self-test`.
4. PR 说明复现步骤、测试环境和结果。界面更新请附截图。Describe the fix, test environment and results. Include screenshots for UI changes.
5. 仅提交源码和虚构数据。不要上传真实二维码、用户存档、凭据、SDK 或编译包。Use synthetic fixtures and keep user data, credentials, SDKs and binaries out of Git.

By contributing your original work you agree to license it under the [MIT License](LICENSE). Identify the source and license of any third-party material. 请说明第三方素材来源与授权。
