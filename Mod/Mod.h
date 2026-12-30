// 下列 ifdef 块是创建使从 DLL 导出更简单的
// 宏的标准方法。此 DLL 中的所有文件都是用命令行上定义的 MOD_EXPORTS
// 符号编译的。在使用此 DLL 的
// 任何项目上不应定义此符号。这样，源文件中包含此文件的任何其他项目都会将
// MOD_API 函数视为是从 DLL 导入的，而此 DLL 则将用此宏定义的
// 符号视为是被导出的。
#ifdef MOD_EXPORTS
#define MOD_API __declspec(dllexport)
#else
#define MOD_API __declspec(dllimport)
#endif

//// 此类是从 dll 导出的
//class MOD_API CMod {
//public:
//	CMod(void);
//	// TODO: 在此处添加方法。
//};
//
//extern MOD_API int nMod;
//
//MOD_API int fnMod(void);

struct ModIds
{
	const char*** ids;
	int count;
};

class IObjectRegistry;

extern "C" MOD_API const char* ModId();
extern "C" MOD_API const char* ModName();
extern "C" MOD_API const char* ModDescription();
extern "C" MOD_API const char* ModAuthor();
extern "C" MOD_API const char* ModVersion();
// 可选导出，返回图片相对路径或 @数字（DLL 的 RCDATA 资源）。同名清单字段优先。
extern "C" MOD_API const char* ModIcon();
extern "C" MOD_API const char* ModCover();
extern "C" MOD_API void DependModIds(const char*** outIds,int* outCount);
extern "C" MOD_API bool ModInit(IObjectRegistry* registry);