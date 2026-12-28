#include "../PVZ/PVZ.h"
#include "NewRenderManager.h"
#include "AlmanacDemo.h"

namespace NewRenderManager
{
	constexpr int FIRST = RENDER_ITEM_MOD_OBJECT + 1;
	static NewTypeTable<INewRenderItem, ModType::RenderItem, FIRST> gTypes;
	static std::vector<bool> gScreenSpace;

	RenderObjectType Register(INewRenderItem* item, ModInformation* mod)
	{
		int type = gTypes.Register(mod, item);
		if (type >= FIRST)
		{
			ModResourceFiles::Scope scope(*mod);
			gScreenSpace.push_back(item->IsScreenSpace());
		}
		return (RenderObjectType)type;
	}

	bool ScreenSpace(int type)
	{
		auto i = (unsigned)type - FIRST;
		return i < gScreenSpace.size() && gScreenSpace[i];
	}

	// 每次绘制创建独立视图。Mod 只能追加本类型的项，无法保存 vector 的内部指针。
	class Queue : public IRenderQueue
	{
		std::vector<RenderItem>& mItems;
		RenderObjectType mType;

	public:
		Queue(std::vector<RenderItem>& items, int type) : mItems(items), mType((RenderObjectType)type) {}

		void Add(int order, unsigned int value) override
		{
			auto& item = mItems.emplace_back();
			item.mRenderObjectType = mType;
			item.mZPos = order;
			item.mModValue = value;
		}
	};

	void Collect(Board* b, std::vector<RenderItem>& items)
	{
		int type = FIRST;
		for (auto& e : gTypes.mEntries)
		{
			ModResourceFiles::Scope scope(*e.mMod);
			Queue queue(items, type++);
			e.mObject->Collect(b, &queue);
		}
		if (AlmanacDemo::gAttachments && b == AlmanacDemo::gBoard)
		{
			// Use the first unused type only for this preview's sorted queue.
			Queue queue(items, type);
			for (const auto& a : *AlmanacDemo::gAttachments) queue.Add(a.order, a.id);
		}
	}

	void Draw(Board* b, Sexy::Graphics* g, const RenderItem& item)
	{
		if (!g) return;
		if (AlmanacDemo::gAttachments && b == AlmanacDemo::gBoard && item.mRenderObjectType == gTypes.Size())
		{
			AttachmentDraw((AttachmentID)item.mModValue, g, false);
			return;
		}
		auto e = gTypes.Find(item.mRenderObjectType);
		if (!e) return;
		ModResourceFiles::Scope scope(*e->mMod);
		g->PushState();
		e->mObject->Draw(b, g, item);
		g->PopState();
	}
}
