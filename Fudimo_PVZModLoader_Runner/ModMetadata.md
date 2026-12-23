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

每个依赖单独一行，填写依赖 Mod 的完整 ModId。游戏加载器按原样匹配 ID，不要追加版本条件。说明中的换行写为 `\n`，反斜杠写为 `\\`。无法读取时会显示读取失败，仍可在启动器中禁用。启动器不会尝试调用 Mod 的函数来补全元信息。

清单由 Mod 作者提供，不能证明 DLL 安全。启动游戏后，游戏仍会加载已启用的 Mod，只应启用可信来源的 Mod。

## 离线检查

在 VS 的 x86 开发者命令提示符下，进入含有已编译启动器的独立测试目录。将 TESTS 设置为启动器工程 Tests 的绝对路径，将 OLD 和 NEW 设置为旧版和新版示例 DLL 的绝对路径。新版 DLL 旁需带有生成的 FudimoMod.ini。

```bat
cl /nologo /LD /MT /O2 "%TESTS%\Probe.cpp" /link /OUT:Probe.dll
csc /nologo /target:exe /platform:x86 /r:System.Windows.Forms.dll /r:System.Drawing.dll /r:Fudimo_PVZModLoader_Runner.exe /out:MetadataTests.exe "%TESTS%\MetadataTests.cs"
MetadataTests.exe "%CD%\Probe.dll" "%OLD%" "%NEW%"
```

测试调用窗体的扫描方法两次，检查启用和禁用的探针均没有执行，核对旧版信息、新版清单、损坏文件及版本依赖。不会启动游戏。
