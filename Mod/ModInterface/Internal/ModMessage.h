#pragma once

/// <summary>
/// Mod 之间传递的一条消息。
/// </summary>
/// <remarks>发送时复制消息，接收方只在 OnMessage 执行期间借用这些数据。</remarks>
struct ModMessage
{
	/// <summary>发送方的 Mod 标识。</summary>
	const char* mSender;
	/// <summary>供接收方识别消息含义的键名。</summary>
	const char* mKey;
	/// <summary>只读的消息内容，按双方约定的格式解析。</summary>
	const void* mData;
	/// <summary>消息内容的长度，单位为字节。</summary>
	int mSize;
};
