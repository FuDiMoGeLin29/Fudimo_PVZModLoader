#pragma once
#include <vector>
class AlmanacDialog;
class Board;
namespace Sexy { class Graphics; }

namespace AlmanacDemo
{
	// Set only while running a preview, never while the underlying level updates.
	inline thread_local Board* gBoard = nullptr;
	// Standalone attachment groups have no plant or zombie to submit their draw call.
	struct StandaloneAttachment
	{
		unsigned id;
		int order;
		float x, y;
	};
	inline thread_local const std::vector<StandaloneAttachment>* gAttachments = nullptr;
	inline bool Simulating() { return gBoard != nullptr; }
	bool Init();
	void Reset();
	void Update(AlmanacDialog* dialog);
	void Draw(AlmanacDialog* dialog, Sexy::Graphics* g);
	bool Showing(AlmanacDialog* dialog);
	bool GuideOpen(AlmanacDialog* dialog);
	const char* Description(bool zombie, int type);
	bool MouseUp(AlmanacDialog* dialog, int x, int y, int clicks);
}
