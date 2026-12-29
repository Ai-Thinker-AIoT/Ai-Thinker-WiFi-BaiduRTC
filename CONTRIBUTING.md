# 贡献指南

感谢参与 Ai-Thinker-BaiduRTC。提交代码前请阅读本指南。

## 开发流程

1. Fork 仓库并从 `main` 创建功能分支。
2. 修改后至少执行：

   ```sh
   git submodule update --init vendor/bouffalo_sdk
   make
   ```

   涉及核心层、HAL 或构建脚本时，再执行 `make check`。
3. 提交信息用中文或英文均可，格式建议 `type(scope): 描述`。
4. 每个提交必须包含 DCO 签名：

   ```text
   Signed-off-by: Your Name <your-email>
   ```

   使用 `git commit -s` 自动添加。签名表示你有权按 MIT 提交该代码。
5. 发起 PR，填写 PR 模板，说明改动、测试方式和影响范围。

## 代码边界

- 只提交公开内容：不要提交内部文档、日志、密钥、客户信息或内部 URL。
- `lib/<chip>/*.a` 是构建所需的库文件，只用于链接；不要替换或反编译。
- 新增第三方代码必须保留许可证，并确认与 MIT 及现有库的许可证兼容。
- 不引入与现有库许可证不兼容的代码。

## 评审与合并

- PR 需要至少一名维护者批准，并通过公开 CI。
- 合并后保留贡献者作者字段；维护者不会用构建账号覆盖作者。
- 合并后的贡献者会出现在 GitHub Contributors 页面。

## 安全问题

不要用公开 Issue 报告安全漏洞。请通过 GitHub Security Advisories 私下联系维护者。

## 发布流程

- 版本号由两颗芯片的 `chips/<chip>/config/axk_rtc_cfg.h` 中 `FW_VERSION` 指定，发布前两处保持一致。
- 发布前更新 `CHANGELOG.md`、`README.md`/`README.zh.md` 和相关开发文档，同步发布所需的库文件与 `chips/bl616cl/7014_update/` 语音包，并从干净工作树执行：

  ```sh
  make check
  make CHIP=bl616cl check-7014-ota
  make CHIP=bl616cl check-616cl-ota
  ```

- 公开仓 `main` 的每个正式版本只保留一个发布提交，提交信息为 `chore(release): 发布版本到X.Y`；功能开发提交只留在功能分支和 PR 中，不直接推送到 `main`。发布前用 `git log --oneline` 确认历史只有初始化提交和历次发布提交。
- 发布提交打 annotated tag `vX.Y` 并创建 GitHub Release，附件固定包含 5 类固件产物与 `SHA256SUMS`。
