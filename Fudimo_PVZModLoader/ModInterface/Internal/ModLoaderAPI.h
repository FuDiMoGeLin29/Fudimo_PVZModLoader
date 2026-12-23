#pragma once

#ifdef MODLOADOR_EXPORTS
#define MODLOADOR_API __declspec(dllexport)
#else
#define MODLOADOR_API __declspec(dllimport)
#endif
