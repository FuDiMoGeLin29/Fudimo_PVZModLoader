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
  <DependModId>BaseMod</DependModId>
  <DependModId>Other</DependModId>
</Mod>
```

ModMetadata.targets 在编译前生成 ModMetadata.generated.h 和 FudimoMod.ini。前者供六个 DLL 导出函数使用，后者在链接后复制到 DLL 输出目录。生成过程无需执行 DLL。导出字符串沿用代码页 936，请使用该编码可表示的字符。不要直接修改生成的头文件或 INI，下次编译可能覆盖。

发布时将 DLL 和 FudimoMod.ini 一起放入游戏的 mods/目录名/，DLL 文件名应为 目录名.dll。每个 Mod 使用独立目录。

## 兼容已有 Mod

启动器在启动和刷新时只读文件，检查 Win32 DLL 的导出表，优先使用同目录下的 FudimoMod.ini。没有清单时仅尝试识别旧版模板返回的静态常量。若旧版元信息由代码计算，可自行提供以下 UTF-8 文本，最大 64 KiB。

```ini
ModId=MyMod
ModName=示例
ModDescription=测试说明
ModAuthor=Author
ModVersion=1.0
DependModCount=2
DependModId=BaseMod
DependModId=Other
```

每个依赖单独一行，填写依赖 Mod 的完整 ModId。依赖名区分大小写，可带版本要求和可选前缀。说明中的换行写为 `\n`，反斜杠写为 `\\`。无法读取时会显示读取失败，仍可在启动器中禁用。启动器不会尝试调用 Mod 的函数来补全元信息。

清单由 Mod 作者提供，不能证明 DLL 安全。启动游戏后，游戏仍会加载已启用的 Mod，只应启用可信来源的 Mod。

## 依赖与纯数据包

- 先尝试匹配完整 ID。常规依赖写 `Core` 或 `Core>=1.2`，支持 `>`、`>=`、`<`、`<=`、`=`、`==` 和 `@`，后三个都表示相等。XML 中的小于号写为 `&lt;`。只写一个版本条件。
- 版本按分隔符拆为字母数字段，双方都是数字的段按数值比较，否则忽略大小写比较，短版本补零。避免依赖预发布后缀的特殊排序。
- 使用[对象影子回调](../Mod/API_NOTES.md#shadows)时，在 `ModMetadata.xml` 写 `<DependModId>pvz:ModAPI&gt;=4</DependModId>`，INI 中写 `DependModId=pvz:ModAPI>=4`。原有子弹回调不需要提高依赖版本。
- 使用[按 ID 查类型、缓存图或扩展存档](../Mod/TypeAndState.md)时，在 `ModMetadata.xml` 写 `<DependModId>pvz:ModAPI&gt;=3</DependModId>`，INI 中写 `DependModId=pvz:ModAPI>=3`。启动器通过加载器 DLL 的版本资源检查依赖。
- 只使用第 2 级对象扩展时，在 `ModMetadata.xml` 写 `<DependModId>pvz:ModAPI&gt;=2</DependModId>`，INI 中写 `DependModId=pvz:ModAPI>=2`。只使用第一版扩展的 Mod 可继续要求 `pvz:ModAPI>=1`。它是加载器内置能力。Launcher 只读取加载器 DLL 中的版本资源，旧版缺少该资源时会提示升级。
- 可选依赖如 `?SkinPack>=2` 在缺失或版本不符时跳过。满足时尽量先加载对方。必需依赖缺失、冲突或成环会阻止注册。
- [纯数据包](../Examples/README.md) 在 Mod 根目录使用 `FudimoPack.ini`，字段与上面的 INI 一致。检测到这个文件就不会加载该目录的同名 DLL，清单无效时也一样。DLL 模组请保留 `FudimoMod.ini`，额外规则可直接写在 `data\Fudimo.ini`。

## 离线检查

按照 [Launcher 离线验证](README.md#离线验证) 编译探针并运行测试。测试在临时模组目录中检查清单、旧版静态导出、损坏的文件、依赖和刷新行为，同时验证扫描没有执行探针 DLL。
