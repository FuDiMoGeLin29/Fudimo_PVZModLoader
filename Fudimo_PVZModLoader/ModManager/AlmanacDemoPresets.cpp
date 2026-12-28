#include "../PVZ/PVZ.h"
#include "AlmanacDemoPlan.h"

namespace AlmanacDemo
{
	// Accelerate the first cycle for long waits. The plant's own state machine
	// still handles growth, attack, damage, conversion and subsequent cooldowns.
	static void PlantStart(Plant* p, IExtraClass*, int, int ticks)
	{
		switch (p->mSeedType)
		{
		case SEED_SUNSHROOM:
			p->mStateCountdown = 260;
			p->mLaunchRate = 350;
			p->mLaunchCounter = ticks;
			break;
		case SEED_COBCANNON: case SEED_POTATOMINE:
			p->mStateCountdown = ticks;
			break;
		default:
			p->mLaunchCounter = ticks;
		}
	}

	static void PlantGuide(IAlmanacDemoFrame* f, int type)
	{
		auto p = f->GetPlant();
		auto b = f->GetBoard();
		int frame = f->GetFrame();
		if (type == SEED_CHERRYBOMB)
		{
			if (p) f->SetRange(115);
			else if (frame >= 690) f->SetRange(0);
		}
		if (!p)
		{
			f->SetHint(nullptr);
			f->SetMeter(0, 0);
			return;
		}
		switch (type)
		{
		case SEED_PEASHOOTER:
			if (!frame) f->SetHint("普通豌豆", "沿所在行直线飞行", Sexy::IMAGE_PROJECTILEPEA);
			if (frame == 480) f->SetHint(nullptr);
			break;
		case SEED_POTATOMINE:
			f->SetMeter(p->mStateCountdown, 170, "破土");
			if (p->mState == STATE_POTATO_ARMED)
			{
				f->SetMeter(0, 0);
				f->SetHint("已就绪", "接触后爆炸");
			}
			break;
		case SEED_SUNSHROOM:
			f->SetHint(p->mState == STATE_SUNSHROOM_BIG ? "长大后" : "幼年期",
				p->mState == STATE_SUNSHROOM_BIG ? "产出正常阳光" : "产出小阳光");
			break;
		case SEED_WALLNUT: case SEED_TALLNUT: case SEED_PUMPKINSHELL:
			f->SetMeter(p->mPlantHealth, p->mPlantMaxHealth, "耐久");
			break;
		case SEED_MAGNETSHROOM:
			f->SetMeter(p->mStateCountdown, 1500, "冷却");
			f->SetHint(p->mStateCountdown ? "已吸走金属" : "寻找金属装备");
			break;
		case SEED_KERNELPULT:
			// Show one actual butter throw even when the ordinary random rolls
			// miss for an entire loop. The game's release and hit logic is unchanged.
			if (frame < 145 && p->mSeedType == SEED_KERNELPULT && p->mShootingCounter >= 27 &&
				p->mState != STATE_KERNELPULT_BUTTER)
			{
				if (auto body = b->mApp->ReanimationTryToGet(p->mBodyReanimID))
				{
					body->AssignRenderGroupToPrefix("Cornpult_butter", RENDER_GROUP_NORMAL);
					body->AssignRenderGroupToPrefix("Cornpult_kernal", RENDER_GROUP_HIDDEN);
					p->mState = STATE_KERNELPULT_BUTTER;
				}
			}
			if (!frame) f->SetHint("黄油命中后", "僵尸暂时停止行动");
			if (frame == 390) f->SetHint(nullptr);
			break;
		case SEED_GOLD_MAGNET:
			if (frame == 30 || frame == 160 || frame == 280)
				b->AddCoin(frame == 160 ? 180 : 540, frame == 280 ? 370 : 165, frame == 30 ? COIN_SILVER : COIN_GOLD, COIN_MOTION_COIN);
			break;
		case SEED_COBCANNON:
			if (p->mState == STATE_COBCANNON_READY)
			{
				p->CobCannonFire(565, 318);
				f->SetHint("发射！", "攻击指定区域");
			}
			break;
		case SEED_IMITATER:
			if (!frame) f->SetHint("模仿者", "稍后变成目标植物");
			break;
		}
	}

	static void PlantPreset(Plan& p)
	{
		const auto day = BACKGROUND_1_DAY, night = BACKGROUND_2_NIGHT, pool = BACKGROUND_3_POOL;
		const auto fog = BACKGROUND_4_FOG, roof = BACKGROUND_5_ROOF;
		int index = 0;
		auto stage = [&](const char* name, BackgroundType bg, int col, int row = 2, int ticks = 1050) {
			p.SelectState(index++, name);
			p.SetMap(bg, col, row, ticks);
			p.SetUpdate(PlantGuide, p.type);
		};
		auto walker = [&](int dx, int dy = 0, int t = 0) { p.AddZombie(ZOMBIE_NORMAL, dy, dx, t); };
		auto crowd = [&](int dx) { for (int y = -1; y <= 1; ++y) walker(dx, y); };
		auto metal = [&](int dx) { p.AddZombie(ZOMBIE_PAIL, 0, dx); };
		auto lowWall = [&]() {
			p.SetPlantSetup([](Plant* plant, IExtraClass*, int, int hp) { plant->mPlantHealth = hp; }, 1150);
			walker(55);
		};
		switch (p.type)
		{
		case SEED_PEASHOOTER:
			stage("豌豆射手会向同一行的僵尸连续射击", day, 2); walker(370); break;
		case SEED_SUNFLOWER:
			stage("向日葵能定期产生阳光", day, 4, 2, 660); p.SetPlantSetup(PlantStart, 95); break;
		case SEED_CHERRYBOMB:
			stage("樱桃炸弹能炸死周围的僵尸", day, 4, 2, 845);
			p.SetSubject(545);
			p.SetConveyor(120, 465);
			for (int row = -1; row <= 1; ++row) p.AddZombie(ZOMBIE_NORMAL, row, 65, 205, false, true);
			break;
		case SEED_WALLNUT:
			p.SetStateCount(2);
			stage("坚果墙能挡住僵尸，保护后方植物", day, 4); walker(94); p.AddPlant(SEED_SUNFLOWER, 0, -240);
			stage("耐久降低时，外壳会破裂", day, 4); lowWall(); break;
		case SEED_POTATOMINE:
			stage("土豆雷钻出地面后才能引爆", day, 3, 2, 1100); p.SetPlantSetup(PlantStart, 170); walker(92); break;
		case SEED_SNOWPEA:
			stage("寒冰射手的豌豆能让目标减速", day, 2); metal(350); walker(350, 1); break;
		case SEED_CHOMPER:
			stage("大嘴花吞下僵尸后需要咀嚼", day, 4); walker(115); walker(250, 0, 200); break;
		case SEED_REPEATER:
			stage("双发射手一次射出两颗豌豆", day, 2); metal(395); break;
		case SEED_PUFFSHROOM:
			stage("小喷菇只攻击近处的敌人", night, 3); walker(320); break;
		case SEED_SUNSHROOM:
			stage("阳光菇长大后能产出更多阳光", night, 4, 2, 950); p.SetPlantSetup(PlantStart, 65); break;
		case SEED_FUMESHROOM:
			stage("大喷菇的烟雾能穿透铁栅门", night, 3); p.AddZombie(ZOMBIE_DOOR, 0, 165); walker(256); break;
		case SEED_GRAVEBUSTER:
			stage("墓碑吞噬者可以清除墓碑", night, 4, 2, 850);
			p.AddGridItem(GRIDITEM_GRAVESTONE, 0, 0);
			p.SetSubject(100); break;
		case SEED_HYPNOSHROOM:
			stage("吃下魅惑菇的僵尸会转身攻击同伴", night, 3, 2, 1300); walker(75); walker(270); break;
		case SEED_SCAREDYSHROOM:
			p.SetStateCount(2);
			stage("胆小菇能攻击远处的目标", night, 2); walker(360);
			stage("附近出现敌人时会躲起来", night, 4); walker(230); walker(110, 1); break;
		case SEED_ICESHROOM:
			stage("寒冰菇会冻结全场的僵尸", night, 2, 2, 950); p.SetSubject(85); crowd(310); walker(170, -2); break;
		case SEED_DOOMSHROOM:
			stage("毁灭菇大范围爆炸并留下弹坑", night, 4, 2, 550); p.SetSubject(105); crowd(170); walker(-155); walker(55, 2); break;
		case SEED_LILYPAD:
			stage("睡莲能让陆地植物种在水上", pool, 2); p.AddPlant(SEED_PEASHOOTER, 0, 0, 120); p.AddZombie(ZOMBIE_DUCKY_TUBE, 0, 385); break;
		case SEED_SQUASH:
			stage("窝瓜能压扁靠近的僵尸", day, 3, 2, 720); walker(157); walker(175); break;
		case SEED_THREEPEATER:
			stage("三线射手能同时攻击三行", day, 2); crowd(385); break;
		case SEED_TANGLEKELP:
			stage("缠绕水草能把僵尸拖入水底", pool, 3, 2, 1150); p.AddZombie(ZOMBIE_DUCKY_TUBE, 0, 88); break;
		case SEED_JALAPENO:
			stage("火爆辣椒能烧掉一整行的僵尸", day, 1, 2, 490); p.SetSubject(110); walker(110); metal(305); walker(540); walker(260, 1); break;
		case SEED_SPIKEWEED:
			p.SetStateCount(2);
			stage("地刺会刺伤踩过它的僵尸", day, 4); walker(90); walker(170);
			stage("地刺能扎破冰车的轮胎", day, 4, 2, 960); p.AddZombie(ZOMBIE_ZAMBONI, 0, 118); break;
		case SEED_TORCHWOOD:
			p.SetStateCount(2);
			stage("火炬树桩能把普通豌豆点燃", day, 4); p.AddPlant(SEED_PEASHOOTER, 0, -240); metal(260);
			stage("冰豌豆穿过火焰后变成普通豌豆", day, 4); p.AddPlant(SEED_SNOWPEA, 0, -240); metal(260); break;
		case SEED_TALLNUT:
			p.SetStateCount(2);
			stage("高坚果能拦下撑杆跳僵尸", day, 4); p.AddZombie(ZOMBIE_POLEVAULTER, 0, 242);
			stage("受损的高坚果依然能挡住僵尸", day, 4); lowWall(); break;
		case SEED_SEASHROOM:
			stage("海蘑菇能在水上攻击近处的僵尸", fog, 2); p.AddZombie(ZOMBIE_DUCKY_TUBE, 0, 245); break;
		case SEED_PLANTERN:
			stage("路灯花能照亮周围的迷雾", fog, 6, 1); p.SetSubject(155); walker(120); break;
		case SEED_CACTUS:
			p.SetStateCount(2);
			stage("仙人掌能刺破气球", day, 2); p.AddZombie(ZOMBIE_BALLOON, 0, 400);
			stage("仙人掌也能攻击地面的僵尸", day, 2); walker(330); break;
		case SEED_BLOVER:
			stage("三叶草能吹走气球僵尸和迷雾", fog, 2, 1, 650); p.SetSubject(145);
			p.AddZombie(ZOMBIE_BALLOON, 0, 230); p.AddZombie(ZOMBIE_BALLOON, -1, 320); break;
		case SEED_SPLITPEA:
			stage("裂荚射手同时攻击前后两侧", day, 4); walker(-210); metal(250); break;
		case SEED_STARFRUIT:
			stage("杨桃会向五个方向发射星星", day, 4); walker(-220); walker(156, -1); walker(156, 1); walker(0, -2); walker(0, 2); break;
		case SEED_PUMPKINSHELL:
			stage("南瓜头能保护同一格里的植物", day, 4); p.SetSubject(60); p.AddPlant(SEED_SUNFLOWER, 0, 0); walker(125); break;
		case SEED_MAGNETSHROOM:
			p.SetStateCount(2);
			stage("磁力菇可以吸走僵尸的铁桶", night, 4); metal(150); p.SetSubject(45);
			stage("磁力菇可以吸走矿工的镐", night, 4); p.AddZombie(ZOMBIE_DIGGER, 0, 290); break;
		case SEED_CABBAGEPULT:
			stage("卷心菜投手能越过屋顶斜坡", roof, 1); p.AddZombie(ZOMBIE_DOOR, 0, 415); break;
		case SEED_FLOWERPOT:
			stage("花盆能让植物扎根在屋顶上", roof, 2); p.AddPlant(SEED_CABBAGEPULT, 0, 0, 105); walker(373); break;
		case SEED_KERNELPULT:
			stage("玉米投手偶尔会投出黄油定住目标", roof, 2, 2, 1620);
			p.SetPlantSetup(PlantStart, 65); metal(420); break;
		case SEED_INSTANT_COFFEE:
			stage("咖啡豆能唤醒白天沉睡的蘑菇", day, 3, 2, 1300); p.SetSubject(165);
			p.AddPlant(SEED_FUMESHROOM, 0, 0); walker(323); break;
		case SEED_GARLIC:
			stage("咬到大蒜的僵尸会换行", day, 4); walker(108); walker(199); break;
		case SEED_UMBRELLA:
			p.SetStateCount(2);
			stage("叶子保护伞会弹开蹦极僵尸", roof, 3); p.AddPlant(SEED_CABBAGEPULT, 0, 80); p.AddZombie(ZOMBIE_BUNGEE, 0, 80, 75);
			stage("叶子保护伞还能挡住篮球", day, 3); p.AddPlant(SEED_SUNFLOWER, 1, -80); p.AddZombie(ZOMBIE_CATAPULT, 1, 300); break;
		case SEED_MARIGOLD:
			stage("金盏花可以生产钱币", day, 4, 2, 630); p.SetPlantSetup(PlantStart, 115); break;
		case SEED_MELONPULT:
			stage("西瓜投手会对周围造成溅射伤害", roof, 2); crowd(365); break;
		case SEED_GATLINGPEA:
			stage("机枪射手一次射出四颗豌豆", day, 2); metal(394); break;
		case SEED_TWINSUNFLOWER:
			stage("双子向日葵一次产生两份阳光", day, 4, 2, 670); p.SetPlantSetup(PlantStart, 130); break;
		case SEED_GLOOMSHROOM:
			stage("忧郁菇能向周围连续喷射烟雾", night, 4); crowd(98); walker(-65); walker(-65, 1); break;
		case SEED_CATTAIL:
			stage("香蒲能追踪其他行的目标和气球", pool, 3); p.AddZombie(ZOMBIE_BALLOON, -2, 338); walker(290, 2); break;
		case SEED_WINTERMELON:
			stage("冰西瓜造成范围伤害并减速", roof, 2); crowd(402); break;
		case SEED_GOLD_MAGNET:
			stage("吸金磁能收集场上的钱币", day, 4, 2, 910); break;
		case SEED_SPIKEROCK:
			stage("地刺王能多次扎破冰车轮胎", day, 4, 2, 1550);
			p.AddZombie(ZOMBIE_ZAMBONI, 0, 114); p.AddZombie(ZOMBIE_ZAMBONI, 0, 140, 525); break;
		case SEED_COBCANNON:
			stage("玉米加农炮能轰炸指定区域", day, 1, 2, 990); p.SetPlantSetup(PlantStart, 55); crowd(500); break;
		case SEED_IMITATER:
			p.SetStateCount(2);
			stage("模仿者变成豌豆射手", day, 2, 2, 1200); p.SetSubject(0, SEED_PEASHOOTER); walker(369);
			stage("模仿者变成樱桃炸弹", day, 4, 2, 800); p.SetSubject(0, SEED_CHERRYBOMB); crowd(123); break;
		case SEED_EXPLODE_O_NUT:
			stage("爆炸坚果撞到僵尸时爆炸", day, 1, 2, 550); crowd(286); break;
		case SEED_GIANT_WALLNUT:
			stage("巨型坚果碾过整行", day, 1, 2, 600); walker(225); metal(435); break;
		case SEED_SPROUT:
			stage("幼苗的外观", day, 4, 2, 600); break;
		case SEED_LEFTPEATER:
			stage("反向双发射手向左射击", day, 6); walker(-240); break;
		}
	}

	static void ZombieGuide(IAlmanacDemoFrame* f, int)
	{
		auto z = f->GetZombie();
		if (!z || z->mBodyHealth <= 0)
		{
			f->SetMeter(0, 0);
			return;
		}
		if (z->mShieldHealth > 0) f->SetMeter(z->mShieldHealth, z->mShieldMaxHealth, "盾牌");
		else if (z->mHelmHealth > 0) f->SetMeter(z->mHelmHealth, z->mHelmMaxHealth, "护甲");
		else f->SetMeter(z->mBodyHealth, z->mBodyMaxHealth, "生命");
	}

	// 等原版完成入场，再发起本页的攻击。后续接触、伤害、收招都由 Zombie::UpdateBoss 处理。
	enum class BossAction { Spawn, Stomp, Bungees, RV, Fire, Ice };

	static void BossGuide(IAlmanacDemoFrame* f, int data)
	{
		ZombieGuide(f, 0);
		auto z = f->GetZombie();
		if (!z || z->mZombieType != ZOMBIE_BOSS) return;
		auto action = (BossAction)data;
		if (f->GetFrame() == 80 && z->mZombiePhase == PHASE_BOSS_IDLE)
		{
			z->mSummonCounter = -1;
			z->mBossHeadCounter = -1;
			z->mBossBungeeCounter = -1;
			z->mBossStompCounter = -1;
			switch (action)
			{
			case BossAction::Spawn: z->BossSpawnAttack(); break;
			case BossAction::Stomp: z->BossStompAttack(); break;
			case BossAction::Bungees: z->BossBungeeAttack(); break;
			case BossAction::RV: z->BossRVAttack(); break;
			case BossAction::Fire: case BossAction::Ice: z->BossHeadAttack(); break;
			}
		}
		if (action != BossAction::Fire && action != BossAction::Ice) return;
		if (z->mZombiePhase == PHASE_BOSS_HEAD_IDLE_BEFORE_SPIT && z->mPhaseCounter > 90)
			z->mPhaseCounter = 90;
		// 原版 BossHeadSpit 随机选冰火和行。保留选行、对应的动作轨道和发射时刻。
		bool fire = action == BossAction::Fire;
		if (z->mZombiePhase != PHASE_BOSS_HEAD_SPIT || z->mIsFireBall == fire) return;
		z->mIsFireBall = fire;
		if (auto body = z->mApp->ReanimationTryToGet(z->mBodyReanimID))
		{
			body->SetImageOverride("Boss_eyeglow_red", fire ? nullptr :
				Sexy::GetImageById(Sexy::IMAGE_REANIM_ZOMBIE_BOSS_EYEGLOW_BLUE_ID));
			body->SetImageOverride("Boss_mouthglow_red", fire ? nullptr :
				Sexy::GetImageById(Sexy::IMAGE_REANIM_ZOMBIE_BOSS_MOUTHGLOW_BLUE_ID));
		}
	}

	static void BungeeGuide(IAlmanacDemoFrame* f, int arrival)
	{
		ZombieGuide(f, 0);
		if (f->GetFrame() != arrival) return;
		auto carrier = f->GetZombie();
		auto passenger = f->GetZombie(1);
		if (carrier && passenger && carrier->mZombieType == ZOMBIE_BUNGEE)
			carrier->BungeeDropZombie(passenger, carrier->mTargetCol, carrier->mRow);
	}

	static void ZombiePreset(Plan& p)
	{
		const auto day = BACKGROUND_1_DAY, night = BACKGROUND_2_NIGHT, pool = BACKGROUND_3_POOL;
		int index = 0;
		auto stage = [&](const char* name, BackgroundType bg = BACKGROUND_1_DAY, int col = 6, int ticks = 1380) {
			p.SelectState(index++, name);
			p.SetMap(bg, col, 2, ticks);
			p.SetUpdate(ZombieGuide);
		};
		// Non-attacking targets let a zombie finish its move even when a Mod
		// has greatly increased projectile damage. Use direct hits for armor.
		auto target = [&](int x = -320) { p.AddPlant(SEED_SUNFLOWER, 0, x); };
		auto spike = [&](int x = -320) { p.AddPlant(SEED_CACTUS, 0, x); };
		auto nut = [&](int x = -160) { p.AddPlant(SEED_WALLNUT, 0, x); };
		auto water = [&]() { p.AddPlant(SEED_LILYPAD, 0, -240); p.AddPlant(SEED_WALLNUT, 0, -240, 1); };
		auto giant = [&]() {
			p.SetStateCount(2);
			stage("巨人会用重锤砸碎植物", day, 6, 1630); nut(-95); target();
			stage("受重伤后会扔出小鬼僵尸", day, 7);
			p.SetZombieSetup([](Zombie* z, IExtraClass*, int, int) { z->mBodyHealth = z->mBodyMaxHealth / 2 - 1; });
			target(-480); nut(-320);
		};
		switch (p.type)
		{
		case ZOMBIE_NORMAL:
			stage("普通僵尸会啃食挡路的植物", day, 5); p.AddPlant(SEED_SUNFLOWER, 0, -80); break;
		case ZOMBIE_FLAG:
			stage("旗帜僵尸带领一波僵尸前进", day, 5); nut(-160);
			p.AddZombie(ZOMBIE_NORMAL, -1, 94); p.AddZombie(ZOMBIE_NORMAL, 1, 132); break;
		case ZOMBIE_TRAFFIC_CONE:
			stage("路障为僵尸提供额外防护", day, 6, 1870); spike(); spike(-400); break;
		case ZOMBIE_POLEVAULTER:
			p.SetStateCount(2);
			stage("撑杆跳僵尸会跳过第一株植物"); nut(); target();
			stage("高坚果挡住撑杆跳僵尸"); p.AddPlant(SEED_TALLNUT, 0, -160); break;
		case ZOMBIE_PAIL:
			stage("铁桶能抵挡大量伤害", day, 7, 2210); spike(-240); spike(-320); spike(-400); break;
		case ZOMBIE_NEWSPAPER:
			stage("报纸被打破后，读报僵尸会加速", night); spike(); spike(-400); break;
		case ZOMBIE_DOOR:
			p.SetStateCount(2);
			stage("铁栅门能挡住正面攻击", night); spike(); spike(-400);
			stage("大喷菇的烟雾会穿过铁栅门", night); p.AddPlant(SEED_FUMESHROOM, 0, -240); break;
		case ZOMBIE_FOOTBALL:
			stage("橄榄球僵尸奔跑迅速而且耐打", night); nut(-240); spike(-400); break;
		case ZOMBIE_DANCER:
			stage("舞王僵尸会召唤伴舞僵尸", night, 6, 1560); nut(-320); break;
		case ZOMBIE_BACKUP_DANCER:
			stage("伴舞僵尸跳舞前进", night, 5); nut(-160); break;
		case ZOMBIE_DUCKY_TUBE:
			stage("鸭子救生圈让僵尸在水面前进", pool, 5, 1740); p.AddPlant(SEED_LILYPAD, 0, -160); break;
		case ZOMBIE_SNORKEL:
			stage("潜水僵尸只在进食时露出水面", pool, 8, 2050); water(); p.AddPlant(SEED_LILYPAD, 0, -480); spike(-480); break;
		case ZOMBIE_ZAMBONI:
			stage("冰车碾过植物并留下冰道", day, 7, 1720); nut(-100); target(-400); break;
		case ZOMBIE_BOBSLED:
			stage("雪橇小队沿冰道滑行，走到尽头后下车", day, 6); nut(-320); break;
		case ZOMBIE_DOLPHIN_RIDER:
			stage("海豚骑士能越过水中的第一株植物", pool, 8); water(); break;
		case ZOMBIE_JACK_IN_THE_BOX:
			stage("小丑僵尸的玩偶匣会突然爆炸", night, 6, 810);
			p.SetZombieSetup([](Zombie* z, IExtraClass*, int, int t) { z->mPhaseCounter = t; }, 240);
			nut(-160); p.AddPlant(SEED_SUNFLOWER, 1, -80); p.AddPlant(SEED_SUNFLOWER, -1, -80); break;
		case ZOMBIE_BALLOON:
			p.SetStateCount(2);
			stage("气球使僵尸飞过防线", day, 6); nut(); p.AddPlant(SEED_PEASHOOTER, 0, -400);
			stage("气球被刺破后僵尸落地", day, 6); p.AddPlant(SEED_CACTUS, 0, -400); break;
		case ZOMBIE_DIGGER:
			stage("矿工从地下绕到植物背后", night, 6, 2250); nut(); p.AddPlant(SEED_PEASHOOTER, 0, -400); break;
		case ZOMBIE_POGO:
			stage("跳跳僵尸能连续跳过多株植物"); nut(); nut(-320); break;
		case ZOMBIE_YETI:
			stage("雪人僵尸出现一段时间后会逃跑", night, 6, 1450);
			p.SetZombieSetup([](Zombie* z, IExtraClass*, int, int) { z->mPhaseCounter = 430; }); target(); break;
		case ZOMBIE_BUNGEE:
			p.SetStateCount(3);
			stage("蹦极僵尸从空中偷走植物", BACKGROUND_5_ROOF, 4, 950);
			p.SetSubject(100); p.AddPlant(SEED_CABBAGEPULT, 0, 0);
			stage("蹦极僵尸能把同伴空投到防线内", day, 4, 1040);
			p.SetSubject(100); p.AddZombie(ZOMBIE_TRAFFIC_CONE, 0, 0, 100);
			nut(-160); p.SetUpdate(BungeeGuide, 100);
			stage("叶子保护伞能弹开蹦极僵尸", BACKGROUND_5_ROOF, 4, 620);
			p.SetSubject(100); p.AddPlant(SEED_CABBAGEPULT, 0, 0); p.AddPlant(SEED_UMBRELLA, 0, -80);
			break;
		case ZOMBIE_LADDER:
			stage("梯子僵尸搭梯让同伴越过坚果墙", day, 5, 1680); nut(-80); p.AddZombie(ZOMBIE_NORMAL, 0, 86); break;
		case ZOMBIE_CATAPULT:
			stage("投石车僵尸会用篮球攻击后排植物", day, 7); nut(); target(-400); break;
		case ZOMBIE_GARGANTUAR: case ZOMBIE_REDEYE_GARGANTUAR:
			giant(); break;
		case ZOMBIE_IMP:
			stage("小鬼僵尸移动灵活", day, 5); p.AddPlant(SEED_SUNFLOWER, 0, -160); break;
		case ZOMBIE_BOSS:
		{
			p.SetStateCount(6);
			auto attack = [&](BossAction action, const char* title, int duration) {
				stage(title, BACKGROUND_6_BOSS, 7, duration);
				p.SetUpdate(BossGuide, (int)action);
			};
			auto line = [&](int col, SeedType type) {
				for (int row = -2; row <= 2; ++row) p.AddPlant(type, row, (col - 7) * 80);
			};
			attack(BossAction::Spawn, "僵王博士驾驶机甲派出僵尸", 1160);
			line(1, SEED_CABBAGEPULT);
			attack(BossAction::Stomp, "机甲会踩扁靠近它的两行植物", 770);
			line(5, SEED_WALLNUT);
			attack(BossAction::Bungees, "僵王博士派出蹦极僵尸偷走植物", 1080);
			for (int col = 0; col < 5; ++col) p.AddPlant(SEED_WALLNUT, col % 3 - 1, (col - 7) * 80);
			attack(BossAction::RV, "砸下的汽车会摧毁两行三列内的植物", 770);
			for (int col = 0; col < 5; ++col) line(col, SEED_WALLNUT);
			attack(BossAction::Fire, "僵王博士吐出火球，碾过同一行的植物", 2280);
			line(1, SEED_WALLNUT); line(3, SEED_WALLNUT);
			attack(BossAction::Ice, "僵王博士吐出冰球，碾过同一行的植物", 2280);
			line(1, SEED_WALLNUT); line(3, SEED_WALLNUT);
			break;
		}
		case ZOMBIE_PEA_HEAD:
			stage("豌豆僵尸会向植物发射豌豆"); nut(-240); break;
		case ZOMBIE_WALLNUT_HEAD:
			stage("坚果僵尸用坚果抵挡攻击"); spike(); spike(-400); break;
		case ZOMBIE_JALAPENO_HEAD:
			stage("辣椒僵尸能烧毁一行植物", day, 6, 815);
			// The normal fuse depends on a random walking distance. Show the
			// native blast before replay, with an untouched row for comparison.
			p.SetZombieSetup([](Zombie* z, IExtraClass*, int, int t) { z->mPhaseCounter = t; }, 465);
			nut(); p.AddPlant(SEED_SUNFLOWER, 0, -400); p.AddPlant(SEED_SUNFLOWER, -1, -400); break;
		case ZOMBIE_GATLING_HEAD:
			stage("机枪僵尸能连续射出豌豆"); nut(-240); break;
		case ZOMBIE_SQUASH_HEAD:
			stage("窝瓜僵尸会向植物扑去"); nut(-80); break;
		case ZOMBIE_TALLNUT_HEAD:
			stage("高坚果僵尸能承受大量伤害"); spike(-240); spike(-320); spike(-400); break;
		}
	}

	void Presets(Plan& plan)
	{
		if (plan.zombie) ZombiePreset(plan);
		else PlantPreset(plan);
	}
}
