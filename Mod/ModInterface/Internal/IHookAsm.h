#pragma once
#include <Windows.h>
#include <stdint.h>
/// <summary>
/// 接口返回的处理结果，ErrorOk 表示成功。
/// </summary>
enum class IHookError : int
{
	/// <summary>操作成功。</summary>
	ErrorOk,
	/// <summary>无法解析原指令。</summary>
	ErrorDisAsmFailed,
	/// <summary>指令生成失败。</summary>
	ErrorAsmFailed,
	/// <summary>内存分配失败。</summary>
	ErrorMemoryAllocFailed,
	/// <summary>保留的重复登记错误标识。</summary>
	ErrorHasHooked,
	/// <summary>保留的相邻位置冲突错误标识。</summary>
	ErrorHasHookedNear,
	/// <summary>传入的参数无效。</summary>
	ErrorBadParameter,
};

/// <summary>
/// 原有逻辑相对于回调的执行顺序。
/// </summary>
enum class IOriginalCodeLocation : int
{
	/// <summary>原有逻辑在回调之后执行。</summary>
	OriginalCodeLocation_Behind,
	/// <summary>原有逻辑在回调之前执行。</summary>
	OriginalCodeLocation_Front,
	/// <summary>不执行被替换的原有逻辑。</summary>
	OriginalCodeLocation_Without,
};

/// <summary>保存处理器标志位的 32 位值。</summary>
typedef DWORD IEflags;

/// <summary>
/// 游戏回调提供的寄存器状态。
/// </summary>
/// <remarks>同一联合体中的不同宽度成员共享底层存储。</remarks>
struct IRegister
{
	/// <summary>本次回调的标志寄存器值。</summary>
	IEflags eflags;
	union
	{
		/// <summary>EDI 寄存器的 32 位值。</summary>
		int32_t edi;
		/// <summary>EDI 寄存器的低 16 位。</summary>
		int16_t di;
	};
	union
	{
		/// <summary>ESI 寄存器的 32 位值。</summary>
		int32_t esi;
		/// <summary>ESI 寄存器的低 16 位。</summary>
		int16_t si;
	};
	union
	{
		/// <summary>EBP 寄存器的 32 位值。</summary>
		int32_t ebp;
		/// <summary>EBP 寄存器的低 16 位。</summary>
		int16_t bp;
	};
	union
	{
		/// <summary>ESP 寄存器的 32 位值。</summary>
		int32_t esp;
		/// <summary>ESP 寄存器的低 16 位。</summary>
		int16_t sp;
	};
	union
	{
		/// <summary>EBX 寄存器的 32 位值。</summary>
		int32_t ebx;
		/// <summary>EBX 寄存器的低 16 位。</summary>
		int16_t bx;
		struct
		{
			/// <summary>EBX 寄存器的低 8 位。</summary>
			int8_t bl;
			/// <summary>EBX 寄存器的第 8 到 15 位。</summary>
			int8_t bh;
		};
	};
	union
	{
		/// <summary>EDX 寄存器的 32 位值。</summary>
		int32_t edx;
		/// <summary>EDX 寄存器的低 16 位。</summary>
		int16_t dx;
		struct
		{
			/// <summary>EDX 寄存器的低 8 位。</summary>
			int8_t dl;
			/// <summary>EDX 寄存器的第 8 到 15 位。</summary>
			int8_t dh;
		};
	};
	union
	{
		/// <summary>ECX 寄存器的 32 位值。</summary>
		int32_t ecx;
		/// <summary>ECX 寄存器的低 16 位。</summary>
		int16_t cx;
		struct
		{
			/// <summary>ECX 寄存器的低 8 位。</summary>
			int8_t cl;
			/// <summary>ECX 寄存器的第 8 到 15 位。</summary>
			int8_t ch;
		};
	};
	union
	{
		/// <summary>EAX 寄存器的 32 位值。</summary>
		int32_t eax;
		/// <summary>EAX 寄存器的低 16 位。</summary>
		int16_t ax;
		struct
		{
			/// <summary>EAX 寄存器的低 8 位。</summary>
			int8_t al;
			/// <summary>EAX 寄存器的第 8 到 15 位。</summary>
			int8_t ah;
		};
	};
	union
	{
		/// <summary>指令指针。修改此值会使同次回调对 esp 或 sp 的修改失效。</summary>
		int32_t eip;
		/// <summary>指令指针的低 16 位。修改此值会使同次回调对 esp 或 sp 的修改失效。</summary>
		int16_t ip;
	};
	/// <summary>触发本次回调的原始地址，只读。</summary>
	const int32_t fromAddress;
};

#pragma pack(push, 1)        // 取消结构体对齐填充
/// <summary>
/// 按 16 字节对齐的浮点和向量寄存器状态快照。
/// </summary>
/// <remarks>由 IAsm_Fxsave 保存，可交给 IAsm_Fxrstor 恢复。</remarks>
struct alignas(16) IFXSAVE_Area {
	/// <summary>浮点控制字，偏移 0x00。</summary>
	uint16_t fpu_control_word;
	/// <summary>浮点状态字，偏移 0x02。</summary>
	uint16_t fpu_status_word;
	/// <summary>浮点标记字所在字段，偏移 0x04。</summary>
	uint16_t fpu_tag_word;
	/// <summary>浮点操作码，偏移 0x06。</summary>
	uint16_t fpu_opcode;
	/// <summary>浮点指令指针，偏移 0x08。</summary>
	uint32_t fpu_eip;
	/// <summary>浮点指令的代码段字段，偏移 0x0C。</summary>
	uint32_t fpu_cs;
	/// <summary>浮点数据指针的偏移量，偏移 0x10。</summary>
	uint32_t fpu_data_offset;
	/// <summary>浮点数据段选择子所在字段，偏移 0x14。</summary>
	uint32_t fpu_data_selector;
	/// <summary>MXCSR 状态和控制寄存器，偏移 0x18。</summary>
	uint32_t fpu_mxcsr;
	/// <summary>当前处理器支持的 MXCSR 位掩码，偏移 0x1C。</summary>
	uint32_t fpu_mxcsr_mask;

	/// <summary>
	/// ST0 到 ST7 的保存区域，每项 16 字节，范围 0x20 到 0x9F。
	/// </summary>
	struct {
		/// <summary>一个 80 位扩展精度值。</summary>
		uint8_t data[10];
		/// <summary>将此项补齐到 16 字节的保留空间。</summary>
		uint8_t reserved[6];
	} st_regs[8];

	/// <summary>
	/// XMM0 到 XMM7 的保存区域，每项 16 字节，范围 0xA0 到 0x11F。
	/// </summary>
	struct alignas(16) {
		/// <summary>一个 128 位向量寄存器的内容。</summary>
		uint8_t xmm[16];
	} xmm_regs[8];

	/// <summary>快照尾部保留空间，范围 0x120 到 0x1FF。</summary>
	uint8_t reserved[224];
};
#pragma pack(pop)              // 恢复默认对齐

static_assert(sizeof(IFXSAVE_Area) >= 512, "FXSAVE_Area size error");

/// <summary>接收本次寄存器状态的回调函数类型。</summary>
typedef void(_stdcall* IHookCallBack)(IRegister& reg);