// Mod.cpp : 定义 DLL 的导出函数。
//

#include "pch.h"
#include "framework.h"
#include "Mod.h"
#include "GameNewOperator.h"
#include "ObjectRegistry.h"

//// 这是导出变量的一个示例
//MOD_API int nMod=0;
//
//// 这是导出函数的一个示例。
//MOD_API int fnMod(void)
//{
//    return 0;
//}
//
//// 这是已导出类的构造函数。
//CMod::CMod()
//{
//    return;
//}

MOD_API const char* ModId()
{
	return "ExampleMod";
}
MOD_API const char* ModName()
{
	return "Example Mod";
}
MOD_API const char* ModDescription()
{
	return "This is a Example Mod";
}
MOD_API const char* ModAuthor()
{
	return "Johnson";
}
MOD_API const char* ModVersion()
{
	return "1.0.0";
}

MOD_API void DependModIds(const char*** outIds, int* outCount)
{
	static const char* theDependModIds[] = {
		"ModA","ModB","ModC"
	};
	*outIds = theDependModIds;
	*outCount = sizeof(theDependModIds) / sizeof(theDependModIds[0]);
}

MOD_API bool ModInit(ObjectRegistry* registry)
{

}