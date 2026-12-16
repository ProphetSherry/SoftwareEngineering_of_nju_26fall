> 历史分析报告：保留修复前日期、范围和结论。本轮修复、植入评估及最新结果以 exp4/实验报告.pdf 与 after 目录为准。

# 实验三 ESBMC 形式化验证报告

分析日期：2026-12-03。

## 1 工具选择

本项目使用 C++17、Qt Widgets 和 SQLite，本次选择 ESBMC 对核心业务规则做有界模型检查。ESBMC 支持 C/C++，可以将程序断言及运行时安全属性交给 SMT 求解器检查，并在断言不满足时输出反例路径，适合验证状态机、时间门禁和容量约束。工具能力依据 [ESBMC 官方说明](https://github.com/esbmc/esbmc)。

本次不验证完整 Qt 事件循环、SQLite 引擎或磁盘实现，而是从 Service 层提取标量条件，结合需求构造 C++ 验证模型。因此结果是抽象模型上的性质结论，不能写成“整个系统已通过形式化验证”。本轮没有修改业务源码。

工具使用官方 [v8.8 发布版](https://github.com/esbmc/esbmc/releases/tag/v8.8)的 Linux 包，在临时目录解压运行，没有安装到系统。下载包的官方 SHA-256 为 `6ca6ea531ce680924145fd3058fc3a22a8485153dea0ccd7e4a213cf59da230a`。实际工具版本、运行命令、退出码和结果以 `evidence/esbmc` 保存的执行记录为准。

## 2 将项目代码转换为验证输入

转换脚本为 [extract_rules.py](../../project/formal/extract_rules.py)。输入是当前工作区的 `src/service.cpp`，不是假定其与 Git HEAD 相同。脚本提取：

| 原实现 | 转换方式 | 保留的语义 |
| --- | --- | --- |
| Available | 将 SQL 计数结果和 Row 中容量值替换为整数形参 | 票种占用小于票种容量，并且场次占用小于场次容量 |
| Receive 的状态与时间门禁 | 将字符串状态改为枚举，clock_ 改为 now，Blocked 结果改为布尔量 | 仅 pending 且未被阻止、严格早于付款期限和报名截止时允许继续 |
| CheckIn 的状态与时间门禁 | 将状态、阻止结果及时间字段改为标量 | 已报名、未被阻止，满足开始≤当前时间<结束 |
| Transition 白名单 | 解析原有 map/set 的状态对，生成布尔关系 | 原状态到目标状态的允许转换集合 |
| Register、Visible、Versions、Snapshot、Tick 的关键行为 | 人工建立有限场景，脚本检查依赖的源码结构 | 超时记录计数、活动级授权与完整快照、只按备份文件存在性跳过任务 |

生成结果是 [extracted_rules.h](../../project/formal/extracted_rules.h)，验证入口是 [checks.cpp](../../project/formal/checks.cpp)。项目源码片段保存在 [source-excerpts.txt](evidence/esbmc/source-excerpts.txt)，哈希和转换检查记录保存在 [source-mapping.json](evidence/esbmc/source-mapping.json)。

这里的“转换”是带明确假设的逻辑提取和环境抽象，不是将所有项目代码自动编译成等价模型。尤其后三项需要人工确认模型与原调用顺序一致；结构检查只用于发现常见源码变化，不能代替等价性证明。

## 3 输入域、假设与验证边界

模型使用非确定输入和 `__ESBMC_assume` 约束输入域，使用 `__ESBMC_assert` 表达需求：

- 六种状态为 waiting、pending、registered、cancelled、checked、absent，状态输入覆盖这六个枚举值。
- F01 票种容量为 1～3，场次容量在票种容量上增加 0～2，初始占用满足两级容量和关联约束。验证两个串行接纳步骤。SQLite 写事务已经正确串行化作为前提，不在此证明数据库并发机制。
- F02、F03 时间输入为 0～10000 的整数，相当于相对时间；不覆盖任意 64 位极值、溢出时间戳或跨时区行为。
- F05 使用一个到期 pending 记录、容量 1、无其他候补、尚未报名截止，且报名之前没有执行 Tick 的场景。到期时间为 0～8000，now 比到期时间晚 1～101 个时间单位，截止比 now 晚 1～101 个单位。
- F06 使用同一活动的两个场次，以两个独立布尔量表达检票分配。版本快照包含全部场次配置。
- F07 将文件是否存在和文件是否有效分开建模。有效文件必然存在；若调用备份则假设备份成功，只考察重试策略，不证明底层磁盘操作。

运行使用 64 位平台模式、Z3、循环展开界限 8，并启用整数溢出检查。模型没有显式循环，F01 的两步是直接展开的；这里没有执行 k-induction，也没有证明无限操作序列。模型中日期、占用等收窄为上述小整数域，不能从通过结果推广到全部原始类型取值。

## 4 属性设计

| 属性 | 关联需求 | 要检查的断言 |
| --- | --- | --- |
| F01 两级容量 | REQ-007、017 | 两个串行接纳步骤后，票种及场次均不超容量 |
| F02 收款期限 | REQ-009 | 达到付款期限或报名截止后，收款门禁不能放行 |
| F03 检票区间 | REQ-002、012 | 放行必须满足已报名、未阻止、开始时间包含且结束时间排除 |
| F04 状态转换 | REQ-011 | 提取的状态关系与需求的六状态转换白名单一致 |
| F05 到期名额释放 | REQ-007、008、009 | 唯一占位已超时且无候补时，新收费报名应得到 pending |
| F06 版本查询权限 | REQ-002、019 | 返回某场次配置必须具有该场次分配权限 |
| F07 每日备份重试 | REQ-021 | 对成功执行的每日任务，不能将存在但无效的文件视为有效备份 |

F02、F03 检查的是提取出的状态/时间门禁，没有证明 Own、Blocked 的内部权限逻辑、金额校验或 SQLite 写入。F04 比较了单步关系，没有证明所有业务入口都会正确调用 Transition。

## 5 运行方式与证据

安装官方工具后，从仓库根目录执行：

```bash
ESBMC=/path/to/esbmc python3 exp3/tools/esbmc-check.py
```

执行器先重新提取源码条件，然后分别运行七个验证入口。单个属性的命令形式为：

```bash
cd exp3
/path/to/esbmc formal/checks.cpp -I formal -DCASE=1 \
  --64 --unwind 8 --overflow-check --multi-property --z3
```

`CASE` 从 1 到 7，分别对应 F01～F07。执行器保留完整 stdout/stderr，不把超时、前端报错或求解器错误当成反例。脚本返回 0 表示本轮结果与记录的基线相符；基线包含预期失败项，不意味着七个属性全部通过。

运行汇总见 [summary.json](evidence/esbmc/summary.json)。各属性日志中保留 ESBMC 原始的 `VERIFICATION SUCCESSFUL` 或 `VERIFICATION FAILED`、断言和反例状态。修复后应改变失败基线并重新验证，不能保留预期失败就宣布修复成功。


## 6 实际运行结果

实际工具版本为 `ESBMC version 8.8.0 64-bit x86_64 linux`，日志报告求解器为 `Z3 v4.13.3`。七次运行均完成，没有超时或工具前端错误。启用 `--multi-property`，避免遇到首个断言反例后跳过其余自动安全检查。

| 属性 | ESBMC 结果 | 退出码 | 原始日志 |
| --- | --- | ---: | --- |
| F01 两级容量 | VERIFICATION SUCCESSFUL | 0 | [容量日志](evidence/esbmc/F01-serialized_capacity.log) |
| F02 收款期限 | VERIFICATION SUCCESSFUL | 0 | [收款日志](evidence/esbmc/F02-receipt_deadline.log) |
| F03 检票区间 | VERIFICATION SUCCESSFUL | 0 | [检票日志](evidence/esbmc/F03-checkin_interval.log) |
| F04 状态转换 | VERIFICATION SUCCESSFUL | 0 | [状态机日志](evidence/esbmc/F04-transition_whitelist.log) |
| F05 到期名额释放 | VERIFICATION FAILED | 1 | [超时占位反例](evidence/esbmc/F05-expired_capacity.log) |
| F06 版本查询权限 | VERIFICATION FAILED | 1 | [权限反例](evidence/esbmc/F06-version_authorization.log) |
| F07 每日备份重试 | VERIFICATION FAILED | 1 | [备份反例](evidence/esbmc/F07-backup_retry.log) |

按七项用户定义属性统计为 4 项通过、3 项失败。日志还包含自动生成的算术安全检查；失败的三项均为所设计的业务断言，不是工具安装或语法错误。

### F05 超时占位反例

模型位置：`formal/checks.cpp:45–51`。原代码依据为 `src/service.cpp:1300` 的 Available、第 1314 行附近的 Register 和第 1792 行的 Tick。

反例日志给出的三次非确定输入依次为 `3905、37、37`。按模型表达式还原：付款到期时间 due=3905，当前时间 now=3905+1+37=3943，报名截止 deadline=3943+1+37=3981。因此付款已到期、报名尚未截止。

由于唯一 pending 记录仍计入占用，票种和场次占用均为 1、容量均为 1，Available 为 false，新记录进入 WAITING，而断言要求 PENDING，产生反例。

这说明在“不先执行 Tick”的模型路径中，到期即释放名额的需求不成立。与第二步 LLM-02 的实际数据库验证相对应。GUI 正常每秒执行 Tick 时通常是短暂延迟，CLI 未主动 tick 时可能持续占位；不将其解释为已证实超卖。

建议在报名事务内清理相关场次到期占位、记录状态日志并按候补规则处理，而非仅在统计时忽略过期记录。修复后验证需要将这一处理步骤加入模型，并同步验证实际 Service 行为。

### F06 版本查询权限反例

模型位置：`formal/checks.cpp:54–58`。原代码依据为 `src/service.cpp:1188` 的 Visible、第 1270 行的 Versions、第 948 行的 Snapshot。

ESBMC 找到：`assigned_first=1`、`assigned_second=0`，由此 `visible_event=1`、`returns_second=1`。检票员获分配一个场次后，活动级可见性检查放行，完整快照返回另一个未分配场次的配置，违反“返回该场次必须具有其分配”的断言。

该反例与第二步 LLM-01 的数据库验证一致。问题位于 Service 公共查询接口，实际已复现的是读取未分配场次配置，不代表可以修改报名或读取快照中不存在的人员名单；现有 GUI/CLI 未提供检票员直接查询版本的入口。

建议为 Versions 明确限定角色，或使用可按场次授权过滤的结构化历史视图。

### F07 无效备份文件反例

模型位置：`formal/checks.cpp:61–66`。原代码依据为 `src/service.cpp:1831–1835` 的备份存在性判断，及 `src/database.cpp:221–238` 的备份写入。

ESBMC 找到：`exists=1`、`valid=0`，导致 `backup_called=0`、`valid_after=0`。已存在但无效的文件阻止了当天备份重试，无法满足成功任务应留下有效备份的属性。

这个反例只依赖外部文件可处于“存在但无效”的状态，不证明某种特定断电或磁盘故障一定发生。第二步 LLM-04 已用 0 字节当日备份实际复现该行为，因此它不只是没有对应实现证据的抽象反例。

建议先生成临时备份并检查完成状态及完整性，再替换正式文件；对既有目标验证有效性，失败后可重试。

## 7 结论与限制

本轮完成了工具选型、业务规则到 C++ 验证模型的转换、ESBMC 实际运行以及原始日志记录。在已声明输入域和假设下，容量接纳、收款期限、检票区间及状态白名单四项性质通过；到期占位、版本权限、备份重试三项性质存在反例。这三项对应第二步已复现的问题，不重复统计为三个全新缺陷。

本轮没有验证完整 Qt/SQLite 工程，没有验证 SQL 查询和状态抽象之间的形式化等价性，也未证明并发事务、全部文件路径或任意长度操作序列正确。第二步发现的 CSV 覆盖数据库问题没有纳入本次模型，其动态验证证据继续保留在大模型分析报告中。通过项也不代表相关模块所有性质均正确。

可复现脚本为 [esbmc-check.py](../../project/tools/esbmc-check.py)。本机实际运行命令：

```bash
ESBMC=/tmp/campus-esbmc-v8.8/release/bin/esbmc \
python3 exp3/tools/esbmc-check.py
```

工具位于临时目录，后续若已清理需重新下载或安装；源码转换、模型、日志、哈希及报告均保存在项目中。
