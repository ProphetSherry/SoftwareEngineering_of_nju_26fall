"""Validate captured PNG files and build a local gallery from the inventory."""
import csv
import html
import struct
import sys
from pathlib import Path
from urllib.parse import quote

root = Path(sys.argv[1]).resolve()
with (root / "截图清单.tsv").open(encoding="utf-8", newline="") as source:
    rows = list(csv.DictReader(source, delimiter="\t"))
if not rows:
    raise SystemExit("截图清单为空")
cards = []
pages = set()
for row in rows:
    filename = row["file"]
    data = (root / filename).read_bytes()
    if data[:8] != b"\x89PNG\r\n\x1a\n" or struct.unpack(">II", data[16:24]) != (393, 852):
        raise SystemExit(f"截图格式或尺寸不符：{filename}")
    label = f'{row["role"]} · {row["page"]} · 第 {row["part"]} 屏'
    pages.add((row["role"], row["page"]))
    url = quote(filename)
    cards.append(f'<figure><a href="{url}"><img loading="lazy" src="{url}" '
                 f'alt="{html.escape(label)}" width="393" height="852"></a>'
                 f'<figcaption>{html.escape(label)}<br>滚动位置：{row["scroll"]} px'
                 '</figcaption></figure>')
content = f'''<!doctype html><html lang="zh-CN"><meta charset="utf-8">
<title>校园活动系统 · 页面测试截图</title>
<style>body{{font:16px sans-serif;background:#f3f5f2;margin:24px;color:#21362b}}
main{{display:flex;flex-wrap:wrap;gap:24px}}figure{{margin:0;background:white;padding:12px;
border-radius:12px}}img{{max-width:100%;height:auto;border:1px solid #ddd}}
figcaption{{padding:12px 0;line-height:1.6}}p{{max-width:1000px;line-height:1.7}}</style>
<h1>校园活动系统 · 页面测试截图</h1>
<p>{len(pages)} 个角色/页面或状态组合，{len(rows)} 张截图，每张 393×852。
长页面分段截图并保留重叠。点击图片查看原图。</p>
<p>使用独立临时数据库及演示账号，通过 Qt offscreen 渲染真实程序页面。
覆盖全部路由页面，并补充中文搜索、无匹配、待审核和撤销分配状态。
这些是页面渲染截图，不代表每个按钮的交互均已通过测试；不包含操作系统原生文件对话框、
输入法候选窗口和所有确认/错误弹窗。详情见截图清单.tsv 与上级目录 capture.log。</p>
<main>{''.join(cards)}</main></html>'''
(root / "index.html").write_text(content, encoding="utf-8")
print(f"PASS {len(pages)} 个页面/状态组合，{len(rows)} 张 PNG，尺寸全部为 393×852")
