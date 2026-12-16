> 历史分析报告：保留修复前日期、范围和结论。本轮修复、植入评估及最新结果以 exp4/实验报告.pdf 与 after 目录为准。

# 实验三 Cppcheck 静态分析报告

## 1 分析对象与结论

分析日期：2026-12-03。分析对象为当前工作区的校园活动票务与报名系统，采用 C++17、Qt Widgets 和 SQLite。本次只进行静态分析及告警复核，没有修改业务源码，也没有运行功能回归测试。

使用 Cppcheck 2.13.0，扫描 CMake 编译数据库中的全部 11 条编译记录，对应 9 个独立 `.cpp` 文件及其项目头文件。`window.cpp` 在三个目标中被编译，因此编译记录数多于源文件数。范围包括数据库、业务服务、CLI、GUI、三份测试代码及基准工具；不把构建目录或第三方依赖作为待分析源码。

在本次配置和工具能力范围内，未报告 error、warning、performance 或 portability 级别诊断；报告 24 条 style 诊断和 156 条 information 信息。24 条 style 诊断中，23 条属于可选的代码改进建议，1 条经人工检查判断为回调副作用分析不足导致的误报。不能据此认定程序没有缺陷，也不能将 24 条 style 诊断写成“24 个功能错误”。

## 2 工具与方法

Cppcheck 从 CMake 生成的 `compile_commands.json` 导入实际编译配置，使用 C++17、unix64 平台模型和 Qt 库模型。启用 `--enable=all` 与 `--inline-suppr`，输出 XML 原始证据。没有启用 `--inconclusive`；`all` 表示启用该版本可用的检查类别，不代表所有可能的分析器均已运行。

现有环境没有系统安装的 Cppcheck，因此从 Ubuntu 软件源下载 `cppcheck` 和 `libtinyxml2-10` 软件包，在 `/tmp/campus-cppcheck` 解包运行，没有进行系统安装。Qt 和 SQLite 沿用项目现有本地依赖。

复现脚本为 [tools/cppcheck.sh](../../project/tools/cppcheck.sh)。常规环境安装依赖后，从仓库根目录运行：

```bash
sudo apt-get install cppcheck cmake qtbase5-dev libsqlite3-dev libcrypt-dev
bash exp3/tools/cppcheck.sh
```

本机此次实际复现命令为：

```bash
CPPCHECK=/tmp/campus-cppcheck/unpacked/usr/bin/cppcheck \
LD_LIBRARY_PATH=/tmp/campus-cppcheck/unpacked/usr/lib/x86_64-linux-gnu \
bash exp3/tools/cppcheck.sh
```

临时目录不属于提交内容，清理后需要重新安装或准备工具。不同版本的 Cppcheck 可能产生不同告警。脚本创建独立的 `build-cppcheck` 配置目录，不需要编译或启动程序。脚本返回成功只说明扫描和结果处理完成且未报告 error，不代表没有其他级别告警。

## 3 结果统计

| 级别 | 数量 | 解释 |
| --- | ---: | --- |
| error | 0 | 没有报告此级别问题 |
| warning | 0 | 没有报告此级别问题 |
| performance | 0 | 没有报告此级别问题 |
| portability | 0 | 没有报告此级别问题 |
| style | 24 | 代码改进建议及一条人工判定误报 |
| information | 156 | 155 条系统头文件提示和 1 条检查器状态信息 |

| 检查规则 | 数量 | 人工处理意见 |
| --- | ---: | --- |
| useStlAlgorithm | 19 | 评估可读性后选择性使用标准算法，不属于已确认功能缺陷 |
| constParameter | 1 | CLI 参数的 const 限定建议 |
| constParameterReference | 1 | 测试辅助函数参数可使用 const 引用 |
| constVariablePointer | 2 | 测试代码的 QLabel 指针可指向 const 对象 |
| knownConditionTrueFalse | 1 | 人工判为误报，保留页面状态判断 |
| missingIncludeSystem | 155 | 分析环境信息，不计为业务缺陷 |
| checkersReport | 1 | 本次状态为 Active checkers 162/592，不是代码缺陷 |

逐条位置和英文诊断见 [完整文本诊断](evidence/cppcheck/diagnostics.txt)，原始结果见 [XML](evidence/cppcheck/results.xml)，运行进度见 [扫描日志](evidence/cppcheck/scan.log)，统计与源文件 SHA-256 见 [summary.json](evidence/cppcheck/summary.json)。哈希记录用于核对分析时的代码版本，包含尚未提交的工作区内容。

## 4 代表性诊断复核

### 4.1 页面状态判断误报

位置：`src/window.cpp:658`，规则 `knownConditionTrueFalse`。工具认为 `page_ == previous_page` 恒为真。

`Window::Run` 先保存 `page_`，再调用传入的 `action()`，最后比较页面是否改变。`action` 是 `std::function<void()>`，可以通过捕获 `this` 修改成员。例如 `src/window.cpp:810–817` 的按钮回调在 `Run` 内调用 `ShowPage("我的申请")`，而 `ShowPage` 会在第 571 行修改 `page_`。因此该相等判断并非恒真：回调导航到其他页面后，判断可以为假。

处理结论：保留现有判断，不按诊断删除条件，也没有加入抑制项以隐藏原始证据。这是依据具体调用链作出的人工判断。

### 4.2 使用标准算法建议

位置包括 `src/service.cpp:761、805、1282`，`src/window.cpp:731、766、791、798、1095、1394、1520、1566、2236`，以及测试中的若干循环。Cppcheck 建议使用 `any_of`、`find_if`、`copy_if`、`transform` 等标准算法。

例如 `Service::Blocked` 的循环检查待审申请，匹配后返回 true，可考虑用 `std::any_of` 表达“存在满足条件的申请”。但算法替换需要保持 SQL 查询次数、异常传播和提前退出行为。第 761 行的循环保存匹配对象的地址，工具给出的 `any_of/all_of/none_of` 通用建议并不完整表达其用途，不能机械替换。

处理结论：作为维护性建议记录，不认定为运行时错误，不为消除告警批量重写业务逻辑。

### 4.3 const 使用建议

`src/cli.cpp:40` 的 `argv` 参数存在 const 限定建议，保留常见的 `main(int argc, char* argv[])` 写法即可；这不说明参数使用错误。

`tests/core_tests.cpp:645` 的 `CompleteDraft(Fixture& f)` 只读取测试夹具中的时间，可考虑改为 `const Fixture&`。`tests/button_tests.cpp:86、95` 的 `label` 只用于读取，可考虑使用 `const auto*`。这些修改旨在表达只读意图，不影响当前分析结论。

## 5 分析边界

原始 XML 保留了 155 条 `missingIncludeSystem`，涉及标准库及 SQLite、Qt 等外部头文件。Cppcheck 使用自身的标准库模型，并在本次显式加载 Qt 模型；这些提示不等同于编译器报错。但是，外部类型或函数声明未完整参与解析会限制部分检查的精度，因此本次结果不代表完整的第三方接口验证。没有用抑制参数把这些信息隐藏后宣称“零问题”。

静态分析没有执行程序，也未验证全部运行路径。业务权限、候补与退款规则、SQL 字符串中的逻辑、数据库并发以及真实界面操作，需要结合人工审查和已有功能测试另行验证。本次未检查第三方库内部实现，也没有证明所有资源管理或内存访问都安全。

## 6 实验结论

本次完成了基于真实编译配置的 Cppcheck 扫描、告警分类和代表性人工复核，并保存可复现脚本及完整证据。当前报告没有发现 error 或 warning 级别诊断；主要改进空间是标准算法的选择性使用和 const 意图表达。回调引起的页面状态变化说明自动告警必须结合实际调用链复核，不能只按告警数量评价代码质量。
