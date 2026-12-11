//---------------------------------------------------------------------------
// Коллекция в БД: «плоская» запись TCoinRecord <-> справочники + coins
// (монета-тип) + coin_items (экземпляр). Все запросы параметризованные.
//---------------------------------------------------------------------------
#ifndef u_CoinRepositoryH
#define u_CoinRepositoryH
//---------------------------------------------------------------------------
#include <vector>
#include <map>
#include <set>
#include "u_CoinTypes.h"
#include "u_LookupRepository.h"
//---------------------------------------------------------------------------
class TDatabase;
//---------------------------------------------------------------------------
// Итог переноса связей при импорте (ReplaceAll): Numista (задача 13b) и фото (задача 14).
struct TImportKept
{
	int Coins;        // монет с N# / индексом перенесено
	int Items;        // выгруженных экземпляров перенесено
	int CoinsLost;    // монет нет в новом файле
	int ItemsLost;    // экземпляров нет или сопоставление неоднозначно
	int Photos;       // фото перенесено
	std::vector<String> LostPhotos;	// файлы фото без пары (строки удалены, файлы — на месте)
	TImportKept() : Coins(0), Items(0), CoinsLost(0), ItemsLost(0), Photos(0) {}
};
//---------------------------------------------------------------------------
// Итог синхронизации списка обмена / желаемого с файлом uCoin (SyncList, задача 47).
struct TListSync
{
	int Added;         // новых экземпляров
	int Updated;       // изменились (количество, оценка, дата, комментарий)
	int Unchanged;
	int Missing;       // в программе есть, в файле нет
	int Removed;       // из них удалены
	int NewCoins;      // монет создано
	int InCollection;  // экземпляров у монет, которые есть и в коллекции
	int NoPeriod;      // строк без периода: монеты с тем же номером в стране нет
	std::vector<int> MissingNumista;	// id предметов Numista у экземпляров, которых нет в файле (задача 47a)
	std::vector<String> MissingText;	// первые экземпляры, которых нет в файле: «страна, номинал, год, номер» (задача 47b)
	TListSync() : Added(0), Updated(0), Unchanged(0), Missing(0), Removed(0), NewCoins(0), InCollection(0), NoPeriod(0) {}
};
//---------------------------------------------------------------------------
class TCoinRepository
{
public:
	explicit TCoinRepository(TDatabase *ADatabase);
	~TCoinRepository();

	// Все экземпляры коллекции (сортировка: страна, номинал, год).
	std::vector<TCoinRecord> LoadAll();

	// Сохранить экземпляр в одной транзакции: справочники -> coins -> coin_items.
	// CoinId != 0 — правка: поля монеты обновляются (видно у всех её экземпляров).
	// CoinId == 0 — найти такую же монету (период, валюта, номинал, год,
	// разновидность, сюжет, номер по каталогу): найдена — её поля не меняются
	// (пустой диаметр дополняется), не найдена — создать. Id == 0 — новый экземпляр.
	// Заполняет CoinId и Id; возвращает Id.
	int  Save(TCoinRecord &ARecord);

	// Удалить экземпляр; монету без экземпляров — тоже. Справочники не трогает.
	// Фото удалённых экземпляра и монеты удаляются (строки — каскадом, файлы — после фиксации).
	// true, если экземпляр существовал.
	bool Delete(int AId);
	// Удалить экземпляры одной транзакцией (задача 47b); монеты без экземпляров — тоже, с фото.
	// Возвращает число удалённых монет.
	int  DeleteItems(const std::vector<int> &AIds);

	// Заменить всю коллекцию (импорт): одна транзакция — удалить все экземпляры
	// и монеты, затем сохранить ARecords. Ошибка — откат, коллекция не меняется.
	// Справочники не очищаются. Возвращает число сохранённых экземпляров.
	// Связи Numista переносятся на новые монеты с тем же ключом (как в FindCoin):
	// N#, выпуск, индекс редкости; numista_item_id — на экземпляр с теми же полями
	// (состояние, количество, My value, дата покупки, комментарий, Swap) или на
	// единственный экземпляр монеты. Так же переносятся фото типа и экземпляров (задача 14);
	// фото без пары — в AKept->LostPhotos. AKept — итог переноса (может быть nullptr).
	int  ReplaceAll(const std::vector<TCoinRecord> &ARecords, TImportKept *AKept = nullptr);

	// Список обмена (AList = "swap") из файла uCoin (задача 47). Монета — как в FindCoin; периода в
	// файле нет — период монеты той же страны с тем же номером, иначе пустой период страны.
	// Экземпляр списка совпадает по монете и состоянию — обновляется, нет — добавляется; экземпляры
	// списка, которых нет в файле, — AResult.Missing, удаляются при ADeleteMissing. Коллекция не меняется.
	// AApply = false — пробный проход (всё откатывается) для итога перед вопросом.
	void SyncList(const std::vector<TCoinRecord> &ARecords, const String &AList, bool ADeleteMissing, bool AApply,
		TListSync &AResult);

	// Число экземпляров списка: "" — коллекция (задача 47), "swap" — обмен.
	int  ItemCount(const String &AList = String());
	// Число экземпляров монеты ACoinId.
	int  ItemCount(int ACoinId);
	// Металлы для выбора в картке (задача 57): металлы типов Numista и свои значения монет
	// плюс базовый набор (римские Billon, Orichalcum…); по алфавиту, без повторов (без учёта регистра).
	std::vector<String> Compositions();

	// Связь монеты с типом и выпуском Numista (0 — нет); ATitle — название типа Numista
	// (задача 39; "" — прежнее, если тип тот же, иначе пусто).
	void SetCoinNumista(int ACoinId, int ATypeId, int AIssueId, const String &ATitle = String());
	// id предмета в коллекции Numista у экземпляра (0 — не выгружен).
	void SetItemNumista(int AItemId, int ANumistaItemId);
	// Индекс редкости монеты (-1 — не известен).
	void SetCoinRarity(int ACoinId, int ARarity);
	// Экземпляры «из Numista» (origin = numista, задача 20) — импорт uCoin их не удаляет.
	int  NumistaOriginCount();
	// Своя фраза поиска Numista ("" — автофраза; задача 15b).
	void SetCoinQuery(int ACoinId, const String &AQuery);
	// Выпуски типа Numista (getIssues) в numista_issues — вставка или обновление
	// по id (задача 13c). Возвращает число выпусков.
	int  SaveNumistaIssues(int ATypeId, const std::vector<TNumistaIssue> &AIssues);
	// Выпуск типа с годом AYear из numista_issues (задача 47); нет или несколько — 0.
	int  FindStoredIssue(int ATypeId, int AYear);
	// Характеристики типа Numista (getType) в numista_types (задача 13d).
	void SaveNumistaType(const TNumistaTypeInfo &AType);
	// false — тип не загружен.
	bool LoadNumistaType(int ATypeId, TNumistaTypeInfo &AType);
	// Авторы фото типов (задача 53): типы без сайта / лицензии (сохранены до v15) и запись только
	// этих полей (автор, сайт, лицензия, credits_known = 1) — без изменения характеристик.
	std::vector<int> NumistaTypesWithoutCredits();
	void SaveNumistaTypeCredits(const TNumistaTypeInfo &AType);
	// Надписи типов (задача 60): типы без надписей (сохранены до v17) и запись только надписей
	// (lettering_known) — без изменения характеристик.
	std::vector<int> NumistaTypesWithoutLettering();
	void SaveNumistaTypeLettering(const TNumistaTypeInfo &AType);
	// Надписи типов одной строкой (для поиска): id -> текст; типы без надписей не входят.
	std::map<int, String> NumistaLetterings();
	// id типов, характеристики которых загружены (есть в numista_types).
	std::set<int> NumistaTypeIds();
	// Оценки цен выпуска (getPrices) в numista_prices — вставка или замена по (выпуск, валюта); задача 34.
	void SaveNumistaPrices(const TNumistaPrices &APrices);
	// Все оценки в валюте ACurrency: выпуск -> цены.
	std::map<int, TNumistaPrices> LoadNumistaPrices(const String &ACurrency);

	TLookupRepository &Lookups() { return FLookups; }

private:
	TDatabase         *FDatabase;   // не владеет
	TLookupRepository  FLookups;

	int  FindCoin(int APeriodId, int ACurrencyId, const TCoinRecord &ARecord);
	void WriteCoin(int APeriodId, int ACurrencyId, TCoinRecord &ARecord);
	void WriteItem(int AConditionId, TCoinRecord &ARecord);
	// Удалить экземпляр и монету без экземпляров (внутри транзакции); файлы фото — в AFiles.
	void DeleteItemRows(int AId, std::vector<String> &AFiles);
};
//---------------------------------------------------------------------------
#endif
