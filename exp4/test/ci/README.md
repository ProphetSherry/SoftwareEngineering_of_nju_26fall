# 持续集成配置与远程状态

实际生效的工作流位于 SE 仓库根目录 `.github/workflows/ci.yml`，提交包内另存 `project/.github/workflows/ci.yml` 与本目录 `ci.yml`。同一文件适配 SE 单仓库布局和 project 单独作为仓库根的布局。

触发：push、pull_request、workflow_dispatch。步骤：检出代码、识别项目路径、安装 C++/Qt/SQLite/Cppcheck、构建全部测试、运行六组 CTest、检查 CSV 覆盖率。完整内容见 ci.yml。

2026-12-16 本地等价构建及六组 CTest、CSV 覆盖率均通过，证据在 `../evidence/current/repair/` 和 `../evidence/current/csv/`。这不能代替 GitHub Actions 的远程运行结果。

远程权限检查执行 `GIT_TERMINAL_PROMPT=0 git push --dry-run origin HEAD`，返回：

```
fatal: could not read Username for 'https://github.com': terminal prompts disabled
```

因此工作流尚未随本轮变更推送，未获得本轮 Actions 成功截图。没有生成或使用模拟截图。完成 GitHub 登录后，只提交 exp4 和根工作流等本轮需要的文件，再推送；在 Actions 中确认工作流 `Campus Tickets Exp4 CI` 的触发事件与所有步骤绿色对勾，保存真实截图至本目录 `actions-success.png`，然后重新执行提交包打包脚本。
