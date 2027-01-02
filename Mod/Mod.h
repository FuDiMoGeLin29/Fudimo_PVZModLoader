#ifdef MOD_EXPORTS
#define MOD_API __declspec(dllexport)
#else
#define MOD_API __declspec(dllimport)
#endif

/// <summary>
/// 依赖项字符串数组及其数量，供接收依赖信息的代码使用。
/// </summary>
struct ModIds
{
	/// <summary>用于接收依赖项字符串数组的地址。</summary>
	const char*** ids;
	/// <summary>有效依赖项的数量。</summary>
	int count;
};

class IObjectRegistry;

/// <summary>
/// 提供本 Mod 的唯一标识，供依赖、跨 Mod 查询和存档使用。
/// </summary>
/// <returns>在 DLL 有效期内可读取的稳定标识，例如 ExampleMod。</returns>
/// <remarks>模板从 ModMetadata.xml 生成导出数据和 FudimoMod.ini。发布更新时请保持标识不变。</remarks>
extern "C" MOD_API const char* ModId();

/// <summary>
/// 提供模组列表中的显示名称。
/// </summary>
/// <returns>由 Mod 持有的名称字符串。</returns>
extern "C" MOD_API const char* ModName();

/// <summary>
/// 提供模组详情页显示的介绍文字。
/// </summary>
/// <returns>由 Mod 持有的介绍字符串。</returns>
extern "C" MOD_API const char* ModDescription();

/// <summary>
/// 提供模组详情中显示的作者信息。
/// </summary>
/// <returns>由 Mod 持有的作者名称或团队名称。</returns>
extern "C" MOD_API const char* ModAuthor();

/// <summary>
/// 提供本 Mod 的发布版本，供显示和依赖检查使用。
/// </summary>
/// <returns>版本字符串，例如 1.0.0。所需的加载器 API 版本在 DependModIds 中声明。</returns>
extern "C" MOD_API const char* ModVersion();

/// <summary>
/// 可选导出，指定模组列表使用的图标。
/// </summary>
/// <returns>相对 Mod 目录的图片路径或以 @ 开头的 DLL 内 RCDATA 资源编号。</returns>
/// <remarks>FudimoMod.ini 中的同名字段优先。</remarks>
extern "C" MOD_API const char* ModIcon();

/// <summary>
/// 可选导出，指定模组详情页的封面。
/// </summary>
/// <returns>相对 Mod 目录的图片路径或以 @ 开头的 DLL 内 RCDATA 资源编号。</returns>
/// <remarks>FudimoMod.ini 中的同名字段优先。</remarks>
extern "C" MOD_API const char* ModCover();

/// <summary>
/// 向加载器提供本 Mod 依赖的模组和最低 API 版本。
/// </summary>
/// <param name="outIds">写入依赖项字符串数组的首地址。数组和字符串均由 Mod 持有，返回后须可供加载器复制。</param>
/// <param name="outCount">写入数组中的有效项数，没有依赖时写入 0。</param>
/// <remarks>例如 pvz:ModAPI&gt;=9 表示需要第 9 版或更高版本的 Mod API。清单可以追加依赖。</remarks>
extern "C" MOD_API void DependModIds(const char*** outIds,int* outCount);

/// <summary>
/// 在依赖检查通过后注册本 Mod 的对象、事件、资源和扩展接口。
/// </summary>
/// <param name="registry">加载器提供的注册器，使用新增成员前请检查对应接口的版本。</param>
/// <returns>注册成功返回 true。返回 false 会使加载器报告初始化失败并终止本次启动。</returns>
/// <remarks>注册的回调对象需要在后续调用期间保持有效，不能使用随本函数返回而销毁的局部对象。</remarks>
extern "C" MOD_API bool ModInit(IObjectRegistry* registry);