#pragma once

// 发送时复制消息。接收方只在 OnMessage 中借用这些内存。
struct ModMessage
{
	const char* mSender;
	const char* mKey;
	const void* mData;
	int mSize;
};
