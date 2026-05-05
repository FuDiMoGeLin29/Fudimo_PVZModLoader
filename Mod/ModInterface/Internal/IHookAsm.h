#pragma once
#include <Windows.h>
#include <stdint.h>
enum class IHookError : int
{
	ErrorOk,
	ErrorDisAsmFailed,
	ErrorAsmFailed,
	ErrorMemoryAllocFailed,
	ErrorHasHooked,
	ErrorHasHookedNear,
	ErrorBadParameter,
};

enum class IOriginalCodeLocation : int
{
	OriginalCodeLocation_Behind,
	OriginalCodeLocation_Front,
	OriginalCodeLocation_Without,
};

typedef DWORD IEflags;

struct IRegister
{
	IEflags eflags;
	union
	{
		int32_t edi;
		int16_t di;
	};
	union
	{
		int32_t esi;
		int16_t si;
	};
	union
	{
		int32_t ebp;
		int16_t bp;
	};
	union
	{
		int32_t esp;
		int16_t sp;
	};
	union
	{
		int32_t ebx;
		int16_t bx;
		struct
		{
			int8_t bl;
			int8_t bh;
		};
	};
	union
	{
		int32_t edx;
		int16_t dx;
		struct
		{
			int8_t dl;
			int8_t dh;
		};
	};
	union
	{
		int32_t ecx;
		int16_t cx;
		struct
		{
			int8_t cl;
			int8_t ch;
		};
	};
	union
	{
		int32_t eax;
		int16_t ax;
		struct
		{
			int8_t al;
			int8_t ah;
		};
	};
	union
	{
		//该寄存器修改不能和esp/sp寄存器修改共存，修改它会导致esp/sp寄存器修改失效
		int32_t eip;
		//该寄存器修改不能和esp/sp寄存器修改共存，修改它会导致esp/sp寄存器修改失效
		int16_t ip;
	};
	const int32_t fromAddress;
};

// 必须强制 16 字节对齐
#pragma pack(push, 1)        // 取消结构体对齐填充
struct alignas(16) IFXSAVE_Area {
	// FPU/MMX 控制部分 (0x00-0x1F)
	uint16_t fpu_control_word;  // 0x00
	uint16_t fpu_status_word;   // 0x02
	uint16_t fpu_tag_word;      // 0x04
	uint16_t fpu_opcode;        // 0x06
	uint32_t fpu_eip;           // 0x08 (指令指针)
	uint32_t fpu_cs;            // 0x0C (代码段)
	uint32_t fpu_data_offset;   // 0x10 (数据指针)
	uint32_t fpu_data_selector; // 0x14 (数据段)
	uint32_t fpu_mxcsr;         // 0x18 MXCSR 寄存器
	uint32_t fpu_mxcsr_mask;    // 0x1C MXCSR_MASK (不同 CPU 可能不同)

	// ST0-ST7 寄存器 (0x20-0x9F)
	struct {
		uint8_t data[10];      // 80-bit 扩展精度
		uint8_t reserved[6];    // 填充到 16 字节
	} st_regs[8];              // 每个 ST 寄存器占 16 字节

	// XMM0-XMM7 寄存器 (0xA0-0x1FF)
	struct alignas(16) {
		uint8_t xmm[16];       // 128-bit XMM 寄存器
	} xmm_regs[8];

	// 保留区域 (不同处理器可能有扩展)
	uint8_t reserved[224];     // 0x180-0x1FF
};
#pragma pack(pop)              // 恢复默认对齐

// 验证基础大小
static_assert(sizeof(IFXSAVE_Area) >= 512, "FXSAVE_Area size error");

typedef void(_stdcall* IHookCallBack)(IRegister& reg);