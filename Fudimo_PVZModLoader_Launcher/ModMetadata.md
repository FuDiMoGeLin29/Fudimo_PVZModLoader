# 启动器与 Mod 元信息

## 用 ModTemplete 发布

在 Mod 工程中编辑 ModMetadata.xml，使用 Visual Studio 的 Win32 配置生成项目。示例中有两个依赖，无依赖时删除两行 DependModId 即可。

```xml
<Mod>
  <ModId>MyMod</ModId>
  <ModName>示例</ModName>
  <ModDescription>测试说明</ModDescription>
  <ModAuthor>Author</ModAuthor>
  <ModVersion>1.0</ModVersion>
  <ModIcon>images/icon.png</ModIcon>
  <ModCover>images/cover.jpg</ModCover>
  <DependModId>BaseMod</DependModId>
  <DependModId>Other</DependModId>
</Mod>
```

ModMetadata.targets 在编译前生成 ModMetadata.generated.h 和 FudimoMod.ini。前者供六个基础导出函数及两个可选图片导出函数使用，后者在链接后复制到 DLL 输出目录。生成过程无需执行 DLL。导出字符串沿用代码页 936，请使用该编码可表示的字符。不要直接修改生成的头文件或 INI，下次编译可能覆盖。

发布时将 DLL 和 FudimoMod.ini 一起放入游戏的 mods/目录名/，DLL 文件名应为 目录名.dll。每个 Mod 使用独立目录。

## 兼容已有 Mod

启动器在启动和刷新时只读文件，检查 Win32 DLL 的导出表，优先使用同目录下的 FudimoMod.ini。同时合并可静态识别的 DLL 依赖。游戏内会合并实际导出的依赖和旁边清单的补充项。没有清单时尝试识别旧版模板返回的静态常量。若旧版元信息由代码计算，可自行提供以下 UTF-8 文本，最大 64 KiB。

```ini
ModId=MyMod
ModName=示例
ModDescription=测试说明
ModAuthor=Author
ModVersion=1.0
ModIcon=images/icon.png
ModCover=images/cover.jpg
DependModCount=2
DependModId=BaseMod
DependModId=Other
```

每个依赖单独一行，填写依赖 Mod 的完整 ModId。依赖名区分大小写，可带版本要求和可选前缀。说明中的换行写为 `\n`，反斜杠写为 `\\`。无法读取时会显示读取失败，仍可在启动器中禁用。启动器不会尝试调用 Mod 的函数来补全元信息。

清单由 Mod 作者提供，不能证明 DLL 安全。启动游戏后，游戏仍会加载已启用的 Mod，只应启用可信来源的 Mod。

<a id="artwork"></a>
## 模组图标与封面

游戏主菜单的「模组」和启动器都使用 `ModIcon` 与 `ModCover`。前者显示在列表和详情标题旁，后者显示在介绍上方。推荐正方形透明图标和 3∶1 横幅，例如 100×100 和 720×240。图片等比缩放，缺失或损坏时显示默认盆栽图标，封面位置自动收起。图片字段可单独省略，旧 DLL 无需重编。

- 用模板时修改 [ModMetadata.xml](../Mod/ModMetadata.xml)。把图片放在模板的 `images` 目录，编译时会把其中的 PNG 和 JPEG 按原目录结构复制到输出目录。发布时带上这些文件。
- 用纯数据包时将相同字段写入 `FudimoPack.ini`。图片放在本包的目录内。可参考 [草坪巡逻](../Examples/LawnPatrol/FudimoPack.ini)。
- 用手写的 DLL 时，可以保留现有六个导出，按需添加下面的函数。返回值是长期有效、以空字符结尾的字符串。游戏只在已启用且已加载的 DLL 上调用它们。启动器只解析能识别的常量返回值，动态计算的路径请在清单中写明。

```cpp
extern "C" __declspec(dllexport) const char* ModIcon()  { return "images/icon.png"; }
extern "C" __declspec(dllexport) const char* ModCover() { return "@102"; }
```

上例的图标跟随 Mod 文件夹，封面嵌在 DLL 内。把下列资源项加入该 DLL 项目的 `.rc` 文件即可。`@` 后面写十进制资源编号，范围 1 到 65535。数据包只使用文件路径。

```rc
102 RCDATA "images\\cover.jpg"
```

`FudimoMod.ini` 逐项覆盖 DLL。只写 `ModIcon=images/new.png` 会替换图标，仍使用 DLL 的封面。写 `ModCover=` 可主动隐藏封面。能静态读取基础信息的旧 DLL 可只附这两个字段中的一项或两项。其他字段仍按原有清单规则校验。

文件路径相对于当前 Mod 目录，建议用 `/` 分隔。图片不从游戏根目录、其他 Mod 或 PAK 中查找。请使用能由游戏系统代码页表示的文件名，避免绝对路径、`..` 和符号链接。单张 PNG 或 JPEG 最大 8 MiB，每边最多 4096 像素，宽乘高最多 8,388,608。更换文件后在启动器按 F5，游戏中重新打开模组列表。更改清单或 DLL 后需重启游戏。

## 依赖与纯数据包

- 先尝试匹配完整 ID。常规依赖写 `Core` 或 `Core>=1.2`，支持 `>`、`>=`、`<`、`<=`、`=`、`==` 和 `@`，后三个都表示相等。XML 中的小于号写为 `&lt;`。第 9 版也可写版本范围，如 `Core[1.2,2)`、`Core(,2]`。
- 版本按分隔符拆为字母数字段，双方都是数字的段按数值比较，否则忽略大小写比较，短版本补零。避免依赖预发布后缀的特殊排序。
- 使用[对象影子回调](../Mod/API_NOTES.md#shadows)时，在 `ModMetadata.xml` 写 `<DependModId>pvz:ModAPI&gt;=4</DependModId>`，INI 中写 `DependModId=pvz:ModAPI>=4`。原有子弹回调不需要提高依赖版本。
- 使用[按 ID 查类型、缓存图或扩展存档](../Mod/TypeAndState.md)时，在 `ModMetadata.xml` 写 `<DependModId>pvz:ModAPI&gt;=3</DependModId>`，INI 中写 `DependModId=pvz:ModAPI>=3`。启动器通过加载器 DLL 的版本资源检查依赖。
- 只使用第 2 级对象扩展时，在 `ModMetadata.xml` 写 `<DependModId>pvz:ModAPI&gt;=2</DependModId>`，INI 中写 `DependModId=pvz:ModAPI>=2`。只使用第一版扩展的 Mod 可继续要求 `pvz:ModAPI>=1`。它是加载器内置能力。Launcher 只读取加载器 DLL 中的版本资源，旧版缺少该资源时会提示升级。
- 可选依赖如 `?SkinPack>=2` 在缺失或版本不符时跳过。满足时尽量先加载对方。必需依赖缺失、冲突或成环会阻止注册。
- `BEFORE:Core`、`AFTER:Core` 只在匹配对方时约束顺序，`!Core[1,2)` 表示与指定范围互斥。每条规则一行。明确的前后关系成环时无法启动。
- `DataPriority`、`ResourcePriority` 分别控制数据与资源覆盖顺序，整数默认 0，较大值后读。无 DLL 的包还可写 `PackType=Data`、`Resources` 或 `Both`（默认）。
- `UpdateUrl` 为可选的 HTTPS 更新清单地址，用户确认后才查询。XML、INI 和 JSON 格式、整合包导入限制见[第 9 版依赖管理](../Mod/Api9.md#mod-依赖与整合包)。
- [纯数据包](../Examples/README.md) 在 Mod 根目录使用 `FudimoPack.ini`，字段与上面的 INI 一致。检测到这个文件就不会加载该目录的同名 DLL，清单无效时也一样。DLL 模组请保留 `FudimoMod.ini`，额外规则可直接写在 `data\Fudimo.ini`。

## 离线检查

按照 [Launcher 离线验证](README.md#离线验证) 编译探针并运行测试。测试在临时模组目录中检查清单、旧版静态导出、损坏的文件、依赖和刷新行为，同时验证扫描没有执行探针 DLL。
