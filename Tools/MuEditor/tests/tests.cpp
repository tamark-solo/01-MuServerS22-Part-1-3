// Testes do MuEditor: codificacao de itens/skills (com vetores reais do script do banco),
// regras de seguranca e operacoes sobre o banco de demonstracao.
#include "common.h"
#include "repo.h"
#include "kit.h"
#include "promote.h"
#include "demo.h"
#include "castlexml.h"
#include "ui.h"
#include "pugixml.hpp"
#include <cstdio>

using namespace mu;

static int g_fail = 0, g_ok = 0;
#define CHECK(x) do { if (x) ++g_ok; else { ++g_fail; printf("FALHOU linha %d: %s\n", __LINE__, #x); } } while (0)

static Item FromText(const wchar_t * hex)
{
	const Bytes b = FromHex(hex);
	return DecodeItems(b, 1)[0];
}

static void TestItems()
{
	// linhas reais de DefaultClassType.Inventory do script original
	const Item axe = FromText(L"0000120000000000001000ffffffffff00000000ffffffffffffffffffffffff");
	CHECK(!axe.empty());
	CHECK(axe.group() == 1 && axe.index() == 0);	// Small Axe do Dark Knight
	const Item box = FromText(L"1e0001000000008000e000ffffffffff00000000ffffffffffffffffffffffff");
	CHECK(box.group() == 14 && box.index() == 286);
	const Item staff = FromText(L"0000140000000000005000ffffffffff00000000ffffffffffffffffffffffff");
	CHECK(staff.group() == 5 && staff.index() == 0);

	// todos os tipos possiveis vao e voltam
	bool types = true;
	for (int t = 0; t < MAX_GROUPS * ITEMS_PER_GROUP; ++t)
	{
		if ((t & 0x1FFF) == 0x1FFF) continue;	// padrao que o servidor le como espaco vazio
		const Item it = Item::make(t);
		types = types && !it.empty() && it.type() == t;
	}
	CHECK(types);

	Item it = Item::make(8 * 512 + 45);
	it.setLevel(15);
	it.setSkill(true);
	it.setLuck(true);
	it.setOption(7);
	it.setDurability(200);
	it.setSerial(0x1122334455667788ULL);
	it.setExcellent(0x3F);
	it.setAncient(5);
	it.setOption380(true);
	it.setHarmony(0x2A);
	it.setSocket(0, 60);
	it.setSocket(4, 0xFE);
	CHECK(it.type() == 8 * 512 + 45);
	CHECK(it.level() == 15 && it.skill() && it.luck() && it.option() == 7);
	CHECK(it.durability() == 200 && it.serial() == 0x1122334455667788ULL);
	CHECK(it.excellent() == 0x3F && it.ancient() == 5 && it.option380() && it.harmony() == 0x2A);
	CHECK(it.socket(0) == 60 && it.socket(1) == 0xFF && it.socket(4) == 0xFE);

	// ler e gravar sem alterar nada nao muda um unico byte
	const wstring real = L"0000120000000000001000ffffffffff00000000ffffffffffffffffffffffff";
	const Bytes original = FromHex(real + wstring(64, L'f') + L"0102030405");
	CHECK(EncodeItems(DecodeItems(original, 2), original) == original);

	Item gone = Item::make(1);
	gone.clear();
	CHECK(gone.empty());
}

static void TestMagic()
{
	const Bytes blank = EncodeMagic({}, 2250);
	CHECK(blank.size() == 2250);
	CHECK(DecodeMagic(blank).empty());
	Magic m;
	m.skill = 621;
	m.level = 3;
	const std::vector<Magic> back = DecodeMagic(EncodeMagic({ m }, 2250));
	CHECK(back.size() == 1 && back[0].skill == 621 && back[0].level == 3);
}

static void TestPasswords()
{
	const Bytes md5 = Repo::Hash(BCRYPT_MD5_ALGORITHM, "abc");
	CHECK(Lower(Hex(md5.data(), md5.size())) == L"900150983cd24fb0d6963f7d28e17f72");
	const Bytes sha = Repo::Hash(BCRYPT_SHA256_ALGORITHM, "abc");
	CHECK(Lower(Hex(sha.data(), sha.size())) == L"ba7816bf8f01cfea414140de5dae2223b00361a396177a9cb410ff61f20015ad");
}

static void TestSafety(const fs::path & dir)
{
	auto demo = MakeDemo();
	Config cfg;
	std::vector<wstring> events;
	demo->backupDir = dir;
	demo->onEvent = [&](bool ok, const wstring & m) { events.push_back((ok ? L"OK " : L"ERRO ") + m); };
	Repo repo;
	repo.src = demo.get();
	repo.cfg = &cfg;

	Row keep;
	CHECK(demo->One(CHR, L"Character", { { L"Name", L"Heroi" } }, keep));

	// somente leitura nao grava nada
	demo->readOnly = true;
	CHECK(!repo.SaveCharacter(L"admin", L"Heroi", { { L"Money", L"1" } }, {}, keep));
	CHECK(!demo->Delete(CHR, L"Character", { { L"Name", L"Heroi" } }));
	CHECK(!demo->Insert(CHR, L"Guild", { { L"G_Name", L"x" } }));
	CHECK(demo->NextSerial() == -1);
	Row now;
	demo->One(CHR, L"Character", { { L"Name", L"Heroi" } }, now);
	CHECK(now == keep);

	// a gravacao so passa se a pergunta for aceita e liberar a escrita
	int asked = 0;
	demo->onLocked = [&] { ++asked; return false; };
	CHECK(demo->NextSerial() == -1 && asked == 1);
	demo->onLocked = [&] { return true; };		// aceita mas nao libera: continua bloqueado
	CHECK(demo->NextSerial() == -1);
	demo->onLocked = [&] { demo->readOnly = false; return true; };
	CHECK(demo->NextSerial() > 0);
	demo->onLocked = nullptr;
	demo->readOnly = false;

	// conta online nao pode ter personagem nem bau alterado
	CHECK(repo.IsOnline(L"jogador1"));
	CHECK(!repo.SaveCharacter(L"jogador1", L"Delicia", { { L"Money", L"1" } }, {}, Row()));

	// alteracao feita por fora entre ler e gravar e detectada
	Row stale = keep;
	stale[L"Money"] = L"123";
	CHECK(!repo.SaveCharacter(L"admin", L"Heroi", { { L"Money", L"9" } }, {}, stale));
	CHECK(!demo->Update(CHR, L"Character", {}, { { L"Money", L"0" } }, {}, nullptr));
	CHECK(!demo->Delete(CHR, L"Character", {}));

	events.clear();
	CHECK(repo.SaveCharacter(L"admin", L"Heroi", { { L"Money", L"777" } }, {}, keep));
	CHECK(events.size() == 1 && events[0].rfind(L"OK ", 0) == 0);

	// backup foi criado e restaura o valor antigo
	fs::path newest;
	for (const auto & e : fs::directory_iterator(dir))
		if (newest.empty() || fs::last_write_time(e.path()) >= fs::last_write_time(newest)) newest = e.path();
	CHECK(!newest.empty());
	wstring summary;
	CHECK(demo->Restore(newest, summary));
	demo->One(CHR, L"Character", { { L"Name", L"Heroi" } }, now);
	CHECK(Get(now, L"Money") == L"2000000");

	// inventario: mover um item e gravar
	std::vector<Item> items = DecodeItems(FromHex(Get(now, L"Inventory")), INVENTORY_SLOTS);
	CHECK(!items[0].empty());
	items[60] = items[0];
	items[0].clear();
	CHECK(repo.SaveInventory(L"admin", L"Heroi", now, items));
	demo->One(CHR, L"Character", { { L"Name", L"Heroi" } }, now);
	const std::vector<Item> after = DecodeItems(FromHex(Get(now, L"Inventory")), INVENTORY_SLOTS);
	CHECK(after[0].empty() && after[60].serial() == 501);

	// duplicados: a demonstracao tem os seriais 510 e 511 repetidos
	std::vector<std::vector<FoundItem>> dup;
	CHECK(repo.FindDuplicates(dup));
	CHECK(dup.size() == 2);
	std::vector<FoundItem> found;
	ItemQuery q;
	q.excellentOnly = true;
	CHECK(repo.FindItems(q, found) && found.size() == 3);

	// personagem de teste: so sobe, com os pontos da classe; online e recusado
	{
		GameData d;
		CHECK(Repo::NormalExp(399) == 3822148080LL && Repo::NormalExp(255) == 171666000LL);
		CHECK(Repo::MasterNextExp(0, 400, 1400) == 35507050LL && Repo::MasterNextExp(1400, 400, 1400) == 0);
		CHECK(TierOf(35) == 3 && TierOf(48) == 1 && ClassOfTier(2, 4) == 39 && ClassOfTier(3, 3) == 50 && ClassOfTier(7, 5) == 126 && ClassOfTier(0, 1) == 0);
		Bytes quest(100, 0xFF);
		FinishQuests(quest, 0, 2); CHECK(quest[0] == 0xAA && quest[1] == 0xFF);
		FinishQuests(quest, 0, 3); CHECK(quest[0] == 0xAA && quest[1] == 0xEA && quest[2] == 0xFF);
		FinishQuests(quest, 0, 5); CHECK(quest[1] == 0xAA && quest[2] == 0xEA && quest[3] == 0xEA && quest[4] == 0xFF);
		Bytes gladiator(100, 0xFF);
		FinishQuests(gladiator, 3, 3); CHECK(gladiator[0] == 0xFF && gladiator[1] == 0xEA);
		CHECK(EarnedPoints(d, 0, 1, 400) == 1995 && EarnedPoints(d, 0, 3, 400) == 1995 + 180 && EarnedPoints(d, 3, 3, 400) == 2793);
		CHECK(!Promote(repo, d, L"jogador1", L"Delicia", 1, 400));		// online
		CHECK(!Promote(repo, d, L"admin", L"NaoExiste", 1, 400));
		CHECK(!Promote(repo, d, L"admin", L"Arqueira", 3, 399) && !Promote(repo, d, L"admin", L"Arqueira", 3, 801) && !Promote(repo, d, L"admin", L"Arqueira", 6, 400));
		CHECK(Promote(repo, d, L"admin", L"Arqueira", 1, 400));
		Row t, p;
		demo->One(CHR, L"Character", { { L"Name", L"Arqueira" } }, t);
		CHECK(GetInt(t, L"cLevel") == 400 && GetInt(t, L"LevelUpPoint") == 1995 && GetInt(t, L"Experience") == 3822148080LL);
		CHECK(GetInt(t, L"Money") == 1900000000 && GetInt(t, L"Ruud") == 1000000 && GetInt(t, L"Class") == 32);
		demo->One(ACC, L"T_InGameShop_Point", { { L"AccountID", L"admin" } }, p);
		CHECK(GetInt(p, L"WCoin") == 1000000 && GetInt(p, L"GoblinPoint") == 320);
		CHECK(Promote(repo, d, L"admin", L"Arqueira", 3, 800));
		demo->One(CHR, L"Character", { { L"Name", L"Arqueira" } }, t);
		CHECK(GetInt(t, L"Class") == 35 && GetInt(t, L"mLevel") == 400 && GetInt(t, L"mlPoint") == 400 && GetInt(t, L"i4thSkillPoint") == 0 && GetInt(t, L"LevelUpPoint") == 2175);
		CHECK(Promote(repo, d, L"admin", L"Arqueira", 1, 1));			// nothing is lowered
		Row again;
		demo->One(CHR, L"Character", { { L"Name", L"Arqueira" } }, again);
		CHECK(again == t);
		CHECK(!Lower(repo, d, L"admin", L"Arqueira", 3, 399) && !Lower(repo, d, L"admin", L"Arqueira", 1, 401));
		CHECK(Lower(repo, d, L"admin", L"Arqueira", 1, 1));
		demo->One(CHR, L"Character", { { L"Name", L"Arqueira" } }, t);
		CHECK(GetInt(t, L"Class") == 32 && GetInt(t, L"cLevel") == 1 && GetInt(t, L"mLevel") == 0 && GetInt(t, L"LevelUpPoint") == 0 && GetInt(t, L"mlPoint") == 0 && GetInt(t, L"Experience") == 0);
		CHECK(GetInt(t, L"Strength") == 18 && GetInt(t, L"Money") == 1900000000);
	}

	// contas
	CHECK(!repo.CreateAccount(L"ab", L"123", L""));
	CHECK(!repo.CreateAccount(L"admin", L"123", L""));
	CHECK(repo.CreateAccount(L"novaconta", L"segredo", L""));
	std::vector<AccountRef> refs;
	CHECK(repo.SearchAccounts(L"Delicia", refs) && refs.size() == 1 && refs[0].id == L"jogador1" && refs[0].online);

	Item gift = Item::make(12 * 512 + 15);
	CHECK(repo.GiveGremory(L"admin", L"Heroi", 2, gift, 7, 0));
	Row g;
	CHECK(demo->One(CHR, L"IGC_GremoryCase", { { L"AccountID", L"admin" } }, g));
	CHECK(GetInt(g, L"ExpireDate") > GetInt(g, L"ReceiveDate") && Get(g, L"ItemExpireDate") == L"0" && Get(g, L"StorageType") == L"2");

	// tabela generica tambem nao mexe em personagem de conta online
	CHECK(!demo->Update(CHR, L"Character", { { L"Name", L"Delicia" } }, { { L"Money", L"5" } }, {}, nullptr));
	CHECK(!demo->Delete(CHR, L"Character", { { L"Name", L"Delicia" } }));

	// datas independentes do idioma do SQL Server
	CHECK(IsoDate(L"2027-01-15") == L"2027-01-15T00:00:00");
	CHECK(IsoDate(L"2027-01-15 08:30") == L"2027-01-15T08:30:00");
	CHECK(IsoDate(L"texto qualquer") == L"texto qualquer");
}

// quick GM actions: what the server reads at login (T_GMSystem + CtlCode, BanType / BanTimeConvert) and coin limits
static void TestGm(const fs::path & dir)
{
	auto demo = MakeDemo();
	Config cfg;
	demo->backupDir = dir;
	Repo repo;
	repo.src = demo.get();
	repo.cfg = &cfg;
	const wstring acc = L"admin", name = L"Arqueira";
	Row r;

	demo->readOnly = true;
	CHECK(!repo.GrantGm(acc, name, true, 30) && !repo.BanAccount(acc, 1) && !repo.AddCoins(acc, false, 5));
	CHECK(!demo->One(CHR, L"T_GMSystem", { { L"Name", name } }, r));
	demo->readOnly = false;

	wstring found;
	std::vector<Row> chars;
	int selected = -1;
	CHECK(repo.FindPlayer(L"arqueira", found, chars, selected) && found == acc && Get(chars[selected], L"Name") == name);
	CHECK(repo.FindPlayer(L"admin", found, chars, selected) && chars.size() == 2 && selected == 0);
	CHECK(!repo.FindPlayer(L"khongco", found, chars, selected));

	CHECK(!repo.GrantGm(acc, name, true, 0));
	CHECK(!repo.GrantGm(L"jogador1", L"Delicia", true, 30));	// online
	CHECK(!repo.GrantGm(L"jogador1", name, true, 30));			// another account's character
	CHECK(repo.GrantGm(acc, name, true, 30));
	CHECK(demo->One(CHR, L"T_GMSystem", { { L"Name", name } }, r) && GetInt(r, L"AuthorityMask") == 1023);
	CHECK(Get(r, L"Expiry").substr(0, 10) == TimeStamp(L"%Y-%m-%d", time(nullptr) + 30 * 86400));
	CHECK(demo->One(CHR, L"Character", { { L"Name", name } }, r) && GetInt(r, L"CtlCode") == 32);
	CHECK(repo.GrantGm(acc, name, false, 10));
	CHECK(demo->One(CHR, L"T_GMSystem", { { L"Name", name } }, r) && GetInt(r, L"AuthorityMask") == 991);
	CHECK(demo->One(CHR, L"Character", { { L"Name", name } }, r) && GetInt(r, L"CtlCode") == 8);
	CHECK(repo.RevokeGm(acc, name) && !repo.RevokeGm(acc, name));
	CHECK(!demo->One(CHR, L"T_GMSystem", { { L"Name", name } }, r));
	CHECK(demo->One(CHR, L"Character", { { L"Name", name } }, r) && GetInt(r, L"CtlCode") == 0);
	CHECK(repo.GmStatus(name) == L"Không phải GM");

	const long long now = (long long)time(nullptr);
	CHECK(repo.BanAccount(acc, 1) && demo->One(ACC, L"IGC_AccountBan", { { L"AccountID", acc } }, r));
	CHECK(Get(r, L"BanType") == L"0" && std::abs(GetInt(r, L"BanTimeConvert") - now - 86400) < 5);
	CHECK(repo.BanAccount(acc, 0) && demo->One(ACC, L"IGC_AccountBan", { { L"AccountID", acc } }, r) && Get(r, L"BanType") == L"1");
	CHECK(!repo.BanAccount(acc, -1));
	CHECK(repo.UnbanAccount(acc) && !demo->One(ACC, L"IGC_AccountBan", { { L"AccountID", acc } }, r) && !repo.UnbanAccount(acc));

	CHECK(repo.AddCoins(acc, false, 500) && repo.AddCoins(acc, true, -320));
	CHECK(demo->One(ACC, L"T_InGameShop_Point", { { L"AccountID", acc } }, r) && GetInt(r, L"WCoin") == 15500 && GetInt(r, L"GoblinPoint") == 0);
	CHECK(!repo.AddCoins(acc, true, -1) && !repo.AddCoins(acc, false, 2000000000LL));
	CHECK(repo.AddCoins(L"banido", true, 7) && demo->One(ACC, L"T_InGameShop_Point", { { L"AccountID", L"banido" } }, r));
	CHECK(GetInt(r, L"WCoin") == 0 && GetInt(r, L"GoblinPoint") == 7);

	// the form was opened before the first login created the row: saved while the row still has its defaults, refused after that
	const Row none, zero = { { L"WCoin", L"0" }, { L"GoblinPoint", L"0" } };
	CHECK(demo->Insert(ACC, L"T_InGameShop_Point", { { L"AccountID", L"jogador1" }, { L"WCoin", L"0" }, { L"GoblinPoint", L"0" } }));
	CHECK(repo.Upsert(ACC, L"T_InGameShop_Point", L"AccountID", L"jogador1", { { L"WCoin", L"900" } }, {}, none, zero));
	CHECK(demo->One(ACC, L"T_InGameShop_Point", { { L"AccountID", L"jogador1" } }, r) && GetInt(r, L"WCoin") == 900);
	CHECK(!repo.Upsert(ACC, L"T_InGameShop_Point", L"AccountID", L"jogador1", { { L"WCoin", L"5" } }, {}, none, zero));

	CHECK(!repo.SetVip(L"jogador1", 5, L"2027-01-31 23:59", none) && !repo.SetVip(L"jogador1", 1, L"", none));
	CHECK(!repo.SetVip(L"jogador1", 1, L"31/01/2027", none) && !repo.SetVip(L"jogador1", 0, L"2027-01-31", none));
	CHECK(repo.SetVip(L"jogador1", 1, L"2027-01-31 23:59", none) && demo->One(ACC, L"IGC_VIPSystem", { { L"AccountID", L"jogador1" } }, r));
	CHECK(GetInt(r, L"VIPType") == 1 && Get(r, L"ExpireDate").substr(0, 10) == L"2027-01-31");
	CHECK(repo.SetVip(L"jogador1", 3, L"2027-02-28", r) && demo->One(ACC, L"IGC_VIPSystem", { { L"AccountID", L"jogador1" } }, r) && GetInt(r, L"VIPType") == 3);
	CHECK(repo.SetVip(L"jogador1", 0, L"", r) && !demo->One(ACC, L"IGC_VIPSystem", { { L"AccountID", L"jogador1" } }, r));
}

static void TestData(const fs::path & igc)
{
	GameData data;
	if (!data.Load(igc)) { printf("(IGCData nao encontrado em %ls: teste de dados pulado)\n", igc.c_str()); return; }
	CHECK(data.items.size() > 4000);
	CHECK(data.skills.size() > 500);
	CHECK(data.maps.size() > 50);
	CHECK(!data.sockets.empty());
	CHECK(!data.setNames.empty());
	CHECK(data.ItemName(5 * 512) == L"Skull Staff");

	// kit de teste: as 16 classes tem o conjunto Bloodangel completo e ele cabe na bolsa vazia
	for (int c = 0; c < CLASS_COUNT; ++c)
	{
		std::vector<Item> kit, bag(INVENTORY_SLOTS);
		CHECK(MakeKit(data, c << 4 | 3, kit));
		int sets = 0, wings = 0, hands = 0;
		bool ok = true;
		for (const Item & it : kit)
		{
			const ItemInfo * i = data.Find(it.type());
			const bool wing = data.IsWing(it.type());
			if (wing) ++wings;
			else if (i->slot <= 1) ++hands;
			else ++sets;
			ok = ok && it.level() == 13 && it.luck() && it.option() == (wing ? 0 : 4) && it.excellent() == 0 && it.durability() >= 132 && (wing || i->name.find(L"Blood") != wstring::npos);
			const int s = FreeBagSlot(data, bag, it, 0);
			ok = ok && s >= 12 && s < 76;
			if (s >= 0) bag[s] = it;
		}
		CHECK(ok && wings == 1 && hands >= 1 && hands <= 2 && sets >= 4 && sets <= 5);
	}
	{
		auto demo = MakeDemo();
		const fs::path dir = fs::temp_directory_path() / L"mueditor_kit";
		demo->backupDir = dir;
		Config cfg;
		Repo repo;
		repo.src = demo.get();
		repo.cfg = &cfg;
		CHECK(!GiveKit(repo, data, L"admin", L"Arqueira"));			// somente leitura
		demo->readOnly = false;
		CHECK(!GiveKit(repo, data, L"jogador1", L"Delicia"));		// online
		CHECK(GiveKit(repo, data, L"admin", L"Arqueira"));
		CHECK(!GiveKit(repo, data, L"admin", L"Arqueira"));		// ja tem tudo
		Row now;
		demo->One(CHR, L"Character", { { L"Name", L"Arqueira" } }, now);
		int count = 0;
		std::set<uint64_t> serials;
		for (const Item & it : DecodeItems(FromHex(Get(now, L"Inventory")), INVENTORY_SLOTS)) if (!it.empty()) { ++count; serials.insert(it.serial()); }
		CHECK(count == 8 && serials.size() == 8 && serials.count(0) == 0);
		std::error_code ec;
		fs::remove_all(dir, ec);
	}
	CHECK(data.ItemName(14 * 512 + 13) == L"Jewel of Bless");
	CHECK(data.MapName(0) == L"Lorencia");

	// asas: opcoes por tipo e adicional escolhido pelos bits 0x20 / 0x10
	const int satan = 12 * 512 + 2, soul = 12 * 512 + 4, storm = 12 * 512 + 36, dimension = 12 * 512 + 43;
	CHECK(data.IsWing(soul) && !data.IsWing(14 * 512 + 13));
	const auto soulOptions = data.WingExcellent(soul);
	CHECK(!soulOptions[4].empty() && !soulOptions[0].empty() && soulOptions[5].empty());	// numeros 1..5
	const auto stormOptions = data.WingExcellent(storm);
	CHECK(stormOptions[4].empty() && !stormOptions[3].empty());								// numeros 2..5
	for (const auto & label : data.WingExcellent(satan)) CHECK(label.empty());
	CHECK(GameData::WingAdditional(satan).size() == 1);
	CHECK(GameData::WingAdditional(soul).size() == 2 && GameData::WingAdditional(soul)[0].first == 0x20);
	CHECK(GameData::WingAdditional(storm).size() == 3);
	CHECK(GameData::WingAdditional(dimension)[0].first == 0x10);
	Item wing = data.NewItem(soul);
	wing.setExcellent(0x20 | 0x10);
	CHECK(data.ExcellentBits(wing) == 0x10);
	CHECK(data.maxNormal == 400 && data.maxMaster == 1400 && data.maxMaster3rd == 400);

	// set: Dragon tem as 5 pecas, Storm Crow (MG) nao tem elmo, arma nao tem kit
	CHECK(data.SetPieces(7 * 512 + 1).size() == 5);
	CHECK(data.SetPieces(8 * 512 + 15).size() == 4);
	CHECK(data.SetPieces(5 * 512).empty());

	Item helm = data.NewItem(7 * 512 + 1), pants = data.NewItem(9 * 512 + 1);
	helm.setLevel(13);
	helm.setLuck(true);
	helm.setOption(7);
	helm.setExcellent(0x3F);
	helm.setOption380(true);
	pants.setSerial(99);
	data.CopyOptions(helm, pants);
	CHECK(pants.type() == 9 * 512 + 1 && pants.serial() == 99);
	CHECK(pants.level() == 13 && pants.luck() && pants.option() == 7 && pants.excellent() == 0x3F && pants.option380() == data.Can380(pants.type()));
	CHECK(pants.durability() == data.MaxDurability(pants.type(), 13, true, false));
}

// altera em memoria uma copia do CastleSiege.xml real e confere com o pugixml (o mesmo leitor do servidor)
static void TestCastleXml(const fs::path & igc)
{
	wstring original;
	if (!ReadUtf8(igc / L"Events" / L"CastleSiege.xml", original)) { printf("(CastleSiege.xml nao encontrado: teste pulado)\n"); return; }

	auto parse = [](const wstring & text, pugi::xml_document & doc) { const std::string u = Narrow(text); return (bool)doc.load_buffer(u.data(), u.size()); };

	std::vector<castle::Stage> s = castle::ReadSchedule(original);
	int bad = 0;
	CHECK(castle::Valid(s, bad));

	// gravar o que foi lido nao muda nada
	wstring same = original;
	CHECK(castle::WriteSchedule(same, s));
	CHECK(same == original);

	s[6] = { 7, 7, 20, 30 };
	s[7] = { 8, 7, 22, 0 };
	s[8] = { 9, 10, 0, 0 };
	CHECK(castle::Valid(s, bad));
	wstring changed = original;
	CHECK(castle::WriteSchedule(changed, s));
	pugi::xml_document doc;
	CHECK(parse(changed, doc));
	const pugi::xml_node settings = doc.child("CastleSiegeEvent").child("CycleSettings");
	CHECK(settings.attribute("Days").as_int() == 10);
	const pugi::xml_node battle = settings.find_child_by_attribute("Cycle", "Stage", "7");
	CHECK(battle.attribute("Hour").as_int() == 20 && battle.attribute("Minute").as_int() == 30);
	const std::vector<castle::Stage> back = castle::ReadSchedule(changed);
	CHECK(back[7].hour == 22 && back[8].day == 10);

	// comentarios preservados
	CHECK(changed.substr(0, changed.find(L"<CastleSiegeEvent ")) == original.substr(0, original.find(L"<CastleSiegeEvent ")));
	CHECK(std::count(changed.begin(), changed.end(), L'\n') == std::count(original.begin(), original.end(), L'\n'));

	wstring test = original;
	CHECK(castle::WriteCorrection(test, 7, 2027, 1, 5, 21, 45));
	CHECK(parse(test, doc));
	const pugi::xml_node fix = doc.child("CastleSiegeEvent").child("CycleCorrection");
	CHECK(fix.attribute("State").as_int() == 7 && fix.attribute("Year").as_int() == 2027 && fix.attribute("Minute").as_int() == 45);
	CHECK(doc.child("CastleSiegeEvent").child("CycleSettings").find_child_by_attribute("Cycle", "Stage", "1").attribute("Day").as_int() == 0);

	s[2].day = 0;	// fase antes da anterior
	CHECK(!castle::Valid(s, bad) && bad == 3);
}

// caixas de mensagem: centro da janela dona e inteiras na tela, com a dona em qualquer lugar (ate fora da tela)
static RECT g_box;
static RECT BoxRect(HWND owner)
{
	g_box = {};
	const UINT_PTR timer = SetTimer(nullptr, 0, 150, [](HWND, UINT, UINT_PTR, DWORD)
	{
		if (HWND h = FindWindowW(L"#32770", L"MuEditor teste")) { GetWindowRect(h, &g_box); PostMessageW(h, WM_CLOSE, 0, 0); }
	});
	Info(owner, L"teste", L"MuEditor teste");
	KillTimer(nullptr, timer);
	return g_box;
}

static void TestWindows()
{
	SetProcessDPIAware();
	const int left = GetSystemMetrics(SM_XVIRTUALSCREEN), top = GetSystemMetrics(SM_YVIRTUALSCREEN),
		right = left + GetSystemMetrics(SM_CXVIRTUALSCREEN), bottom = top + GetSystemMetrics(SM_CYVIRTUALSCREEN);
	const POINT at[] = { { 100, 100 }, { left - 5000, 50 }, { right + 5000, bottom + 5000 }, { right - 60, 100 }, { right - 700, 900 }, { left - 500, top - 300 } };
	HWND owner = CreateWindowExW(WS_EX_TOOLWINDOW, L"STATIC", L"", WS_POPUP, 0, 0, 600, 400, nullptr, nullptr, nullptr, nullptr);
	ShowWindow(owner, SW_SHOWNOACTIVATE);
	for (const POINT & p : at)
	{
		SetWindowPos(owner, nullptr, p.x, p.y, 0, 0, SWP_NOSIZE | SWP_NOZORDER | SWP_NOACTIVATE);
		const RECT r = BoxRect(owner), in = OnScreen(r), full = { p.x, p.y, p.x + 600, p.y + 400 }, o = OnScreen(full);
		CHECK(r.right > r.left && EqualRect(&r, &in));
		CHECK(abs((r.left + r.right) - (o.left + o.right)) <= 2 && abs((r.top + r.bottom) - (o.top + o.bottom)) <= 2);
		printf("dona %ld,%ld -> caixa %ld,%ld %ldx%ld\n", p.x, p.y, r.left, r.top, r.right - r.left, r.bottom - r.top);
	}
	ShowWindow(owner, SW_MINIMIZE);
	RECT r = BoxRect(owner), in = OnScreen(r);
	CHECK(r.right > r.left && EqualRect(&r, &in));
	r = BoxRect(nullptr);
	in = OnScreen(r);
	CHECK(r.right > r.left && EqualRect(&r, &in));
	DestroyWindow(owner);
}

int wmain(int argc, wchar_t ** argv)
{
	const fs::path dir = fs::temp_directory_path() / L"MuEditorTests";
	std::error_code ec;
	fs::remove_all(dir, ec);
	fs::create_directories(dir, ec);

	TestWindows();
	TestItems();
	TestMagic();
	TestPasswords();
	TestSafety(dir);
	TestGm(dir);
	TestData(argc > 1 ? fs::path(argv[1]) : ExeDir() / L"..\\..\\..\\VPS_SERVER\\Files\\IGCData");
	TestCastleXml(argc > 1 ? fs::path(argv[1]) : ExeDir() / L"..\\..\\..\\VPS_SERVER\\Files\\IGCData");

	fs::remove_all(dir, ec);
	printf("%d verificacoes OK, %d falhas\n", g_ok, g_fail);
	return g_fail ? 1 : 0;
}
