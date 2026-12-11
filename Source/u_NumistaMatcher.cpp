//---------------------------------------------------------------------------
#include <vcl.h>
#pragma hdrstop

#include <algorithm>
#include <memory>
#include <System.IOUtils.hpp>
#include <System.JSON.hpp>
#include <System.NetEncoding.hpp>
#include "u_NumistaMatcher.h"
#include "u_NumistaClient.h"
#include "u_LookupRepository.h"
#include "u_SeedData.h"
//---------------------------------------------------------------------------
#pragma package(smart_init)
//---------------------------------------------------------------------------

namespace
{
	// Страны, чьё название в uCoin не совпадает с эмитентом Numista
	// (или одноимённых эмитентов несколько, и правило «дочерний» выбирает не тот).
	struct TIssuerAlias { const wchar_t *Country; const wchar_t *Issuer; };
	const TIssuerAlias cIssuerAliases[] =
	{
		{ L"USA",                        L"united-states" },
		{ L"Congo - DRC",                L"drc" },
		{ L"Germany - GDR",              L"ddr" },
		{ L"Germany",                    L"allemagne" },	// ФРГ; "germany" — корень со всеми германскими государствами
		{ L"Germany - Third Reich",      L"allemagne-pre1945" },
		{ L"Eswatini (Swaziland)",       L"swaziland" },
		{ L"Gambia",                     L"gambie" },
		{ L"Bahamas",                    L"bahamas" },
		{ L"East Timor",                 L"timor_oriental" },
		{ L"Eastern Caribbean",          L"oeco" },
		{ L"Rhodesia",                   L"rhodesie" },
		{ L"Russian Empire",             L"russia-empire" },
		{ L"Russia",                     L"russie" },
		{ L"USSR",                       L"ancienne_urss" },
		{ L"Prussia",                    L"prussia_kingdom" },
		{ L"Western Africa (BCEAO)",     L"bceao" },
		{ L"Ceylon",                     L"ceylon_period" },
		{ L"Zaire",                      L"zaire_period" },
		{ L"Lombardy-Venetia",           L"lombardy_venetia" },
		{ L"British East Africa",        L"afrique_de_l_est" },
	};

	const int cPageSize = 50;	// максимум count у searchTypes

	String JsonString(TJSONValue *AJson, const String &AName)
	{
		TJSONValue *value = AJson ? AJson->FindValue(AName) : nullptr;
		return value && !dynamic_cast<TJSONNull *>(value) ? value->Value() : String();
	}
	//-----------------------------------------------------------------------
	int JsonInt(TJSONValue *AJson, const String &AName)
	{
		return StrToIntDef(JsonString(AJson, AName), 0);
	}
	//-----------------------------------------------------------------------
	// Число JSON с точкой как разделителем; 0 — нет данных.
	double JsonFloat(TJSONValue *AJson, const String &AName)
	{
		TFormatSettings fs = TFormatSettings::Invariant();
		return StrToFloatDef(JsonString(AJson, AName), 0.0, fs);
	}
	//-----------------------------------------------------------------------
	// Имена из массива объектов ("ruler", "mints") через "; ".
	String JsonNames(TJSONValue *AJson, const String &AName)
	{
		TJSONArray *items = AJson ? dynamic_cast<TJSONArray *>(AJson->FindValue(AName)) : nullptr;
		String result;
		for (int i = 0; items && i < items->Count; ++i)
		{
			const String name = JsonString(items->Items[i], L"name").Trim();
			if (!name.IsEmpty())
				result += (result.IsEmpty() ? L"" : L"; ") + name;
		}
		return result;
	}
	//-----------------------------------------------------------------------
	std::unique_ptr<TJSONValue> ReadCache(const String &AName)
	{
		const String file = TNumistaClient::CacheDir() + AName + L".json";
		if (!FileExists(file))
			return nullptr;
		return std::unique_ptr<TJSONValue>(TJSONObject::ParseJSONValue(TFile::ReadAllText(file, TEncoding::UTF8)));
	}
	//-----------------------------------------------------------------------
	String UrlParam(const String &AValue)
	{
		return TNetEncoding::URL->EncodeQuery(AValue);
	}
}
//---------------------------------------------------------------------------
TNumistaMatcher::TNumistaMatcher(TNumistaClient &AClient)
	: FClient(AClient)
{
}
//---------------------------------------------------------------------------
bool TNumistaMatcher::LoadReferences()
{
	FIssuerParent.clear();
	FIssuersByName.clear();
	FLevel.clear();
	FParentName.clear();
	FIssuerName.clear();
	FIssuerChildren.clear();
	FCatalogues.clear();

	std::unique_ptr<TJSONValue> issuers = ReadCache(L"issuers");
	std::unique_ptr<TJSONValue> catalogues = ReadCache(L"catalogues");
	TJSONArray *issuerList = issuers ? dynamic_cast<TJSONArray *>(issuers->FindValue(L"issuers")) : nullptr;
	TJSONArray *catalogueList = catalogues ? dynamic_cast<TJSONArray *>(catalogues->FindValue(L"catalogues")) : nullptr;
	if (!issuerList || !catalogueList)
		return false;

	for (int i = 0; i < issuerList->Count; ++i)
	{
		TJSONValue *item = issuerList->Items[i];
		const String code = JsonString(item, L"code");
		if (code.IsEmpty())
			continue;
		FIssuersByName[JsonString(item, L"name").LowerCase()].push_back(code);
		FLevel[code] = JsonInt(item, L"level");
		FIssuerParent[code] = JsonString(item, L"parent.code");
		FParentName[code] = JsonString(item, L"parent.name").LowerCase();
		FIssuerName[code] = JsonString(item, L"name");
		if (!FIssuerParent[code].IsEmpty())
			FIssuerChildren[FIssuerParent[code]].push_back(code);
	}
	for (int i = 0; i < catalogueList->Count; ++i)
	{
		TJSONValue *item = catalogueList->Items[i];
		FCatalogues[JsonString(item, L"code").UpperCase()] = JsonInt(item, L"id");
	}
	return true;
}
//---------------------------------------------------------------------------
String TNumistaMatcher::ResolveIssuer(const String &ACountryName) const
{
	for (const TIssuerAlias &alias : cIssuerAliases)
		if (SameText(ACountryName, alias.Country))
			return alias.Issuer;

	const String name = ACountryName.LowerCase();
	auto found = FIssuersByName.find(name);
	if (found == FIssuersByName.end())
		return String();

	// Одноимённые эмитенты: раздел-группа и дочерний эмитент (Austria → austria / autriche);
	// монеты привязаны к дочернему. Иначе — самый верхний (не римская провинция и т. п.).
	String child, top;
	int childLevel = -1, topLevel = 1000;
	for (const String &code : found->second)
	{
		const int level = FLevel.at(code);
		if (FParentName.at(code) == name && level > childLevel)
		{
			child = code;
			childLevel = level;
		}
		if (level < topLevel)
		{
			top = code;
			topLevel = level;
		}
	}
	return child.IsEmpty() ? top : child;
}
//---------------------------------------------------------------------------
int TNumistaMatcher::EnsureCountryIssuers(TLookupRepository &ALookups)
{
	int filled = 0;
	for (const TCountry &country : ALookups.Countries())
	{
		if (!country.NumistaIssuer.IsEmpty())
			continue;
		const String issuer = ResolveIssuer(country.Name);
		if (issuer.IsEmpty())
			continue;
		ALookups.SetCountryIssuer(country.Id, issuer);
		++filled;
	}
	return filled;
}
//---------------------------------------------------------------------------
bool TNumistaMatcher::ParseCatalogNumber(const String &AText, int &ACatalogueId, String &ANumber) const
{
	// "KM# 2.1, KM# 2.2" — берём первый номер.
	String text = AText.Trim();
	const int comma = text.Pos(L",");
	if (comma > 0)
		text = text.SubString(1, comma - 1).Trim();

	const int hash = text.Pos(L"#");
	if (hash <= 1)
		return false;
	const String code = text.SubString(1, hash - 1).Trim().UpperCase();
	const String number = text.SubString(hash + 1, text.Length()).Trim();
	if (number.IsEmpty() || (code != L"KM" && code != L"Y" && code != L"C"))
		return false;

	auto found = FCatalogues.find(code);
	if (found == FCatalogues.end() || found->second == 0)
		return false;
	ACatalogueId = found->second;
	ANumber = number;
	return true;
}
//---------------------------------------------------------------------------
String TNumistaMatcher::RootOf(const String &AIssuer) const
{
	String code = AIssuer;
	for (int guard = 0; guard < 10; ++guard)
	{
		auto parent = FIssuerParent.find(code);
		if (parent == FIssuerParent.end() || parent->second.IsEmpty())
			break;
		code = parent->second;
	}
	return code;
}
//---------------------------------------------------------------------------
std::vector<TNumistaType> TNumistaMatcher::QueryTypes(const String &APath, int *ACount)
{
	std::vector<TNumistaType> result;
	std::unique_ptr<TJSONValue> json = FClient.GetCached(APath);
	if (ACount)
		*ACount = JsonInt(json.get(), L"count");
	TJSONArray *types = dynamic_cast<TJSONArray *>(json->FindValue(L"types"));
	for (int i = 0; types && i < types->Count; ++i)
	{
		TJSONValue *item = types->Items[i];
		TNumistaType t;
		t.Id         = JsonInt   (item, L"id");
		t.Title      = JsonString(item, L"title");
		t.IssuerCode = JsonString(item, L"issuer.code");
		t.IssuerName = JsonString(item, L"issuer.name");
		t.MinYear    = JsonInt   (item, L"min_year");
		t.MaxYear    = JsonInt   (item, L"max_year");
		if (t.Id != 0)
			result.push_back(t);
	}
	return result;
}
//---------------------------------------------------------------------------
// Отбор по году монеты — по годам типа (min_year–max_year) из уже полученного ответа,
// без запросов. Под год не подошёл ни один тип (годы не указаны / иное летоисчисление) —
// показываются все найденные.
bool TNumistaMatcher::SameBranch(const String &AIssuer1, const String &AIssuer2) const
{
	return !AIssuer1.IsEmpty() && !AIssuer2.IsEmpty() && RootOf(AIssuer1) == RootOf(AIssuer2);
}
//---------------------------------------------------------------------------
bool TNumistaMatcher::HasIssuer(const String &AIssuer) const
{
	return FIssuerName.find(AIssuer) != FIssuerName.end();
}
//---------------------------------------------------------------------------
String TNumistaMatcher::IssuerName(const String &AIssuer) const
{
	auto it = FIssuerName.find(AIssuer);
	return it == FIssuerName.end() ? AIssuer : it->second;
}
//---------------------------------------------------------------------------
std::vector<String> TNumistaMatcher::IssuerChildren(const String &AIssuer) const
{
	auto it = FIssuerChildren.find(AIssuer);
	if (it == FIssuerChildren.end())
		return std::vector<String>();
	std::vector<String> result = it->second;
	std::sort(result.begin(), result.end(), [this](const String &A, const String &B)
		{ return AnsiCompareText(IssuerName(A), IssuerName(B)) < 0; });
	return result;
}
//---------------------------------------------------------------------------
// object_type=147 — монеты (без банкнот и экзонумии), order=date — по дате первого выпуска.
String TNumistaMatcher::CatalogPath(const String &AIssuer, int ARulerId, int APage)
{
	return L"/types?issuer=" + UrlParam(AIssuer) + (ARulerId != 0 ? L"&ruler=" + IntToStr(ARulerId) : String())
		+ L"&object_type=147&order=date&count=100&page=" + IntToStr(APage) + L"&lang=en";
}
//---------------------------------------------------------------------------
std::vector<TNumistaType> TNumistaMatcher::CatalogPage(const String &AIssuer, int ARulerId, int APage, bool ARefresh,
	int &ACount)
{
	ACount = 0;
	std::vector<TNumistaType> result;
	std::unique_ptr<TJSONValue> json = FClient.GetCached(CatalogPath(AIssuer, ARulerId, APage), nullptr, ARefresh);
	ACount = JsonInt(json.get(), L"count");
	TJSONArray *types = dynamic_cast<TJSONArray *>(json->FindValue(L"types"));
	for (int i = 0; types && i < types->Count; ++i)
	{
		TJSONValue *item = types->Items[i];
		TNumistaType t;
		t.Id         = JsonInt   (item, L"id");
		t.Title      = JsonString(item, L"title");
		t.IssuerCode = JsonString(item, L"issuer.code");
		t.IssuerName = JsonString(item, L"issuer.name");
		t.MinYear    = JsonInt   (item, L"min_year");
		t.MaxYear    = JsonInt   (item, L"max_year");
		t.ObjectTypeId   = JsonInt   (item, L"object_type.id");
		t.ObjectTypeName = JsonString(item, L"object_type.name");
		t.Thumbnail[0]   = JsonString(item, L"obverse_thumbnail");
		t.Thumbnail[1]   = JsonString(item, L"reverse_thumbnail");
		if (t.Id != 0)
			result.push_back(t);
	}
	return result;
}
//---------------------------------------------------------------------------
bool TNumistaMatcher::IssuerContinent(const String &AIssuer, int &AContinentId, bool &AIsExist,
	bool &ATerritory) const
{
	String code = AIssuer;
	for (int guard = 0; guard < 10 && !code.IsEmpty(); ++guard)
	{
		for (int i = 0; i < SeedIssuerContinentCount; ++i)
			if (SameText(code, SeedIssuerContinents[i].Issuer))
			{
				AContinentId = SeedIssuerContinents[i].ContinentId;
				AIsExist     = SeedIssuerContinents[i].IsExist;
				ATerritory   = SeedIssuerContinents[i].Territory;
				return true;
			}
		auto parent = FIssuerParent.find(code);
		if (parent == FIssuerParent.end())
			break;
		code = parent->second;
	}
	return false;
}
//---------------------------------------------------------------------------
// Названия типов Numista: «страна + номинал + год» или сюжет памятной монеты (задача 25).
// Диапазон лет — первый год; год до н. э. — без года. Кавычки из экспорта uCoin — пробелом.
String TNumistaMatcher::AutoQuery(const TCoinRecord &ACoin)
{
	const String year = ACoin.Year > 0 ? IntToStr(ACoin.Year) : String();
	const String subject = ACoin.Subject.Trim();
	String result = ACoin.Country.Trim();
	if (!subject.IsEmpty())
		result += L" " + year + L" " + subject;
	else
		result += L" " + ACoin.Denomination.Trim() + L" " + year;
	result = StringReplace(result, L"\"", L" ", TReplaceFlags() << rfReplaceAll);
	while (result.Pos(L"  ") > 0)
		result = StringReplace(result, L"  ", L" ", TReplaceFlags() << rfReplaceAll);
	return result.Trim();
}
//---------------------------------------------------------------------------
std::vector<TNumistaType> TNumistaMatcher::SearchPhrase(const String &AQuery)
{
	if (AQuery.Trim().IsEmpty())
		return std::vector<TNumistaType>();
	return QueryTypes(PhrasePath(AQuery));
}
//---------------------------------------------------------------------------
String TNumistaMatcher::FirstSearchPath(const TCoinRecord &ACoin, const String &AIssuer, bool AAutoQuery) const
{
	if (!ACoin.NumistaQuery.Trim().IsEmpty())
		return PhrasePath(ACoin.NumistaQuery);
	if (AAutoQuery)
		return PhrasePath(AutoQuery(ACoin));
	int catalogueId = 0;
	String number;
	if (ParseCatalogNumber(ACoin.CatalogNumber, catalogueId, number))
	{
		const String path = NumberPath(catalogueId, number);
		const String date = ACoin.Year > 0 ? L"&date=" + IntToStr(ACoin.Year) : String();
		if (!AIssuer.IsEmpty())
			return path + L"&issuer=" + UrlParam(AIssuer) + date;	// шаг 1 SearchAll (задача 35)
		return path + date;
	}
	return DenominationPath(ACoin, AIssuer);
}
//---------------------------------------------------------------------------
bool TNumistaMatcher::CachedTypes(const String &APath, std::vector<TNumistaType> &ATypes)
{
	ATypes.clear();
	if (!TNumistaClient::IsCached(APath))
		return false;
	ATypes = QueryTypes(APath);	// из кэша — без запроса
	return true;
}
//---------------------------------------------------------------------------
String TNumistaMatcher::PhrasePath(const String &AQuery)
{
	return L"/types?q=" + UrlParam(AQuery.Trim()) + L"&lang=en&count=" + IntToStr(cPageSize);
}
//---------------------------------------------------------------------------
String TNumistaMatcher::NumberPath(int ACatalogueId, const String &ANumber)
{
	return L"/types?catalogue=" + IntToStr(ACatalogueId) + L"&number=" + UrlParam(ANumber)
		+ L"&lang=en&count=" + IntToStr(cPageSize);
}
//---------------------------------------------------------------------------
String TNumistaMatcher::DenominationPath(const TCoinRecord &ACoin, const String &AIssuer)
{
	String path = L"/types?q=" + UrlParam(AIssuer.IsEmpty() ? ACoin.Country + L" " + ACoin.Denomination : ACoin.Denomination)
		+ L"&lang=en&count=" + IntToStr(cPageSize);
	if (!AIssuer.IsEmpty())
		path += L"&issuer=" + UrlParam(AIssuer);
	if (ACoin.Year > 0)
		path += L"&year=" + IntToStr(ACoin.Year);
	return path;
}
//---------------------------------------------------------------------------
std::vector<TNumistaType> TNumistaMatcher::SearchAutoQuery(const TCoinRecord &ACoin, const String &AIssuer,
	const String &ACountryIssuer, int &AFound)
{
	const std::vector<TNumistaType> all = SearchPhrase(AutoQuery(ACoin));
	AFound = (int)all.size();
	std::vector<TNumistaType> result;
	if (ACoin.Year == 0)
		return result;	// год не проверить — только вручную
	for (const TNumistaType &t : all)
	{
		const int maxYear = t.MaxYear != 0 ? t.MaxYear : t.MinYear;
		if (t.MinYear == 0 || ACoin.Year < t.MinYear || ACoin.Year > maxYear)
			continue;
		if ((!AIssuer.IsEmpty() || !ACountryIssuer.IsEmpty())
			&& !SameBranch(t.IssuerCode, AIssuer) && !SameBranch(t.IssuerCode, ACountryIssuer))
			continue;
		result.push_back(t);
	}
	return result;
}
//---------------------------------------------------------------------------
std::vector<TNumistaType> TNumistaMatcher::Search(const TCoinRecord &ACoin, const String &AIssuer,
	const String &ACountryIssuer, bool AAutoQuery)
{
	// Своя фраза — как задал пользователь, без отбора по году.
	if (!ACoin.NumistaQuery.Trim().IsEmpty())
		return SearchPhrase(ACoin.NumistaQuery);

	std::vector<TNumistaType> all = SearchAll(ACoin, AIssuer, ACountryIssuer);
	if (all.empty() && AAutoQuery)
	{
		all = SearchPhrase(AutoQuery(ACoin));
		for (TNumistaType &t : all)
			t.ByAutoQuery = true;
	}
	if (ACoin.Year == 0)
		return all;
	std::vector<TNumistaType> result;
	for (const TNumistaType &t : all)
	{
		const int maxYear = t.MaxYear != 0 ? t.MaxYear : t.MinYear;
		if (t.MinYear != 0 && t.MinYear <= ACoin.Year && ACoin.Year <= maxYear)
			result.push_back(t);
	}
	if (!result.empty())
		return result;
	// Под год не подошёл ни один тип — показываются все, но типы с известными годами
	// помечаются: связь — только с подтверждением (задача 36; пример: KM# 865 1917 —
	// пробная монета 1914, нужен KM# 865a).
	for (TNumistaType &t : all)
		t.YearMismatch = t.MinYear != 0;
	return all;
}
//---------------------------------------------------------------------------
std::vector<TNumistaType> TNumistaMatcher::SearchAll(const TCoinRecord &ACoin, const String &AIssuer,
	const String &ACountryIssuer)
{
	int catalogueId = 0;
	String number;
	if (ParseCatalogNumber(ACoin.CatalogNumber, catalogueId, number))
	{
		const String path = NumberPath(catalogueId, number);
		const String date = ACoin.Year > 0 ? L"&date=" + IntToStr(ACoin.Year) : String();
		if (!AIssuer.IsEmpty())
		{
			// Эмитент страны может быть группой государств (germany — империя, ГДР, Пруссия …),
			// у каждого своя нумерация KM: без года — десятки чужих «KM# 24» (задача 35).
			// 1) с годом выпуска; 2) пусто (год у uCoin и Numista разошёлся) — без года,
			// но только полный ответ (одна страница): неполный не годится, дальше — шаг 3.
			std::vector<TNumistaType> found = QueryTypes(path + L"&issuer=" + UrlParam(AIssuer) + date);
			if (!found.empty())
				return found;
			if (!date.IsEmpty())
			{
				int count = 0;
				found = QueryTypes(path + L"&issuer=" + UrlParam(AIssuer), &count);
				if (!found.empty() && count <= (int)found.size())
					return found;
			}
		}

		// Эмитенты Numista иерархичны: монета может числиться у соседнего эмитента
		// той же страны. Без issuer — с годом монеты (без него — сотни монет с этим
		// номером со всего мира, а читается одна страница) и отбор по ветке эмитента.
		// Из ветки нет — монеты других эмитентов (историческое государство) с пометкой
		// OtherIssuer: связываются только с подтверждением (задача 15a).
		std::vector<TNumistaType> all = QueryTypes(path + date);
		if (AIssuer.IsEmpty())
			return all;
		std::vector<TNumistaType> result;
		for (const TNumistaType &t : all)
			if (SameBranch(t.IssuerCode, AIssuer) || SameBranch(t.IssuerCode, ACountryIssuer))
				result.push_back(t);
		if (!result.empty())
			return result;
		for (TNumistaType &t : all)
			t.OtherIssuer = true;
		return all;
	}

	// UC# / без номера — по номиналу и году.
	return QueryTypes(DenominationPath(ACoin, AIssuer));
}
//---------------------------------------------------------------------------
std::vector<TNumistaIssue> TNumistaMatcher::LoadIssues(int ATypeId, bool ARefresh)
{
	std::vector<TNumistaIssue> result;
	std::unique_ptr<TJSONValue> json = FClient.GetCached(IssuesPath(ATypeId), nullptr, ARefresh);
	TJSONArray *issues = dynamic_cast<TJSONArray *>(json.get());
	for (int i = 0; issues && i < issues->Count; ++i)
	{
		TJSONValue *item = issues->Items[i];
		TNumistaIssue issue;
		issue.Id            = JsonInt   (item, L"id");
		issue.Year          = JsonInt   (item, L"year");
		issue.GregorianYear = JsonInt   (item, L"gregorian_year");
		issue.MinYear       = JsonInt   (item, L"min_year");
		issue.MaxYear       = JsonInt   (item, L"max_year");
		issue.MintLetter    = JsonString(item, L"mint_letter");
		issue.Mintage       = JsonString(item, L"mintage");
		issue.Comment       = JsonString(item, L"comment");
		if (issue.Id != 0)
			result.push_back(issue);
	}
	return result;
}
//---------------------------------------------------------------------------
int TNumistaMatcher::FindIssue(int ATypeId, const TCoinRecord &ACoin)
{
	if (ATypeId == 0 || ACoin.Year == 0)
		return 0;

	const String mint = MintKey(ACoin.Variety);
	// Для года и двора у Numista бывает несколько выпусков: обычный и с комментарием
	// ("BU set", "Proof"). Несколько совпадений — берётся единственный без комментария;
	// комментарий у всех ("St. Petersburg Mint" / "Proof") — единственный обычный.
	int result = 0, matches = 0, plain = 0, plainMatches = 0, regular = 0, regularMatches = 0;
	for (const TNumistaIssue &issue : LoadIssues(ATypeId))
	{
		if (issue.EffectiveYear() != ACoin.Year)
			continue;
		if (!mint.IsEmpty() && MintKey(issue.MintLetter) != mint)
			continue;
		result = issue.Id;
		++matches;
		if (issue.Comment.Trim().IsEmpty())
		{
			plain = result;
			++plainMatches;
		}
		if (!IsSpecialIssue(issue.Comment))
		{
			regular = result;
			++regularMatches;
		}
	}
	if (matches == 1)
		return result;
	if (plainMatches == 1)
		return plain;
	return regularMatches == 1 ? regular : 0;
}
//---------------------------------------------------------------------------
String TNumistaMatcher::MintKey(const String &AMint)
{
	// Кириллица → латиница (как пишет uCoin: "EM", "SPB").
	static const wchar_t *const cCyrillic = L"АБВГДЕЁЗИЙКЛМНОПРСТУФХЦЫЭ";
	static const wchar_t *const cLatin[] = { L"A", L"B", L"V", L"G", L"D", L"E", L"E", L"Z", L"I", L"Y", L"K", L"L",
		L"M", L"N", L"O", L"P", L"R", L"S", L"T", L"U", L"F", L"H", L"C", L"Y", L"E" };
	const String text = AnsiUpperCase(AMint);
	String result;
	for (int i = 1; i <= text.Length(); ++i)
	{
		const wchar_t c = text[i];
		if (c == L'.' || c == L' ' || c == L'-')
			continue;
		const wchar_t *found = wcschr(cCyrillic, c);
		if (found && c != 0)
			result += cLatin[found - cCyrillic];
		else
			result += c;
	}
	return result;
}
//---------------------------------------------------------------------------
bool TNumistaMatcher::IsSpecialIssue(const String &AComment)
{
	static const wchar_t *const cWords[] = { L"PROOF", L"PROOFLIKE", L"BU", L"SET", L"PATTERN", L"RESTRIKE",
		L"SPECIMEN" };
	// По словам: "BU" в "Budapest" не считается.
	const String text = AnsiUpperCase(AComment);
	String word;
	for (int i = 1; i <= text.Length() + 1; ++i)
	{
		const wchar_t c = i <= text.Length() ? text[i] : L' ';
		if (IsCharAlpha(c))
		{
			word += c;
			continue;
		}
		for (const wchar_t *special : cWords)
			if (word == special)
				return true;
		word = String();
	}
	return false;
}
//---------------------------------------------------------------------------
String TNumistaMatcher::TypePath(int ATypeId)
{
	return L"/types/" + IntToStr(ATypeId) + L"?lang=en";
}
//---------------------------------------------------------------------------
TNumistaTypeInfo TNumistaMatcher::LoadType(int ATypeId, bool ARefresh)
{
	std::unique_ptr<TJSONValue> json = FClient.GetCached(TypePath(ATypeId), nullptr, ARefresh);
	TJSONValue *j = json.get();
	TNumistaTypeInfo t;
	t.Id                 = ATypeId;
	t.Title              = JsonString(j, L"title");
	t.ObjectType         = JsonString(j, L"object_type.name");
	t.MinYear            = JsonInt   (j, L"min_year");
	t.MaxYear            = JsonInt   (j, L"max_year");
	t.Composition        = JsonString(j, L"composition.text");
	t.Technique          = JsonString(j, L"technique.text");
	t.Weight             = JsonFloat (j, L"weight");
	t.Size               = JsonFloat (j, L"size");
	t.Size2              = JsonFloat (j, L"size2");
	t.Thickness          = JsonFloat (j, L"thickness");
	t.Shape              = JsonString(j, L"shape");
	const String demonetized = JsonString(j, L"demonetization.is_demonetized");
	t.Demonetized        = SameText(demonetized, L"true") ? 1 : (SameText(demonetized, L"false") ? 0 : -1);
	t.DemonetizationDate = JsonString(j, L"demonetization.demonetization_date");
	t.Rulers             = JsonNames (j, L"ruler");
	t.Series             = JsonString(j, L"series");
	t.CommemoratedTopic  = JsonString(j, L"commemorated_topic");
	t.Mints              = JsonNames (j, L"mints");
	t.Picture[0]          = JsonString(j, L"obverse.picture");
	t.Picture[1]          = JsonString(j, L"reverse.picture");
	t.PictureCopyright[0] = JsonString(j, L"obverse.picture_copyright");
	t.PictureCopyright[1] = JsonString(j, L"reverse.picture_copyright");
	for (int s = 0; s < 2; ++s)
	{
		const String side = s == 0 ? L"obverse." : L"reverse.";
		t.PictureCopyrightUrl[s] = JsonString(j, side + L"picture_copyright_url");
		t.PictureLicense[s]      = JsonString(j, side + L"picture_license_name");
		t.PictureLicenseUrl[s]   = JsonString(j, side + L"picture_license_url");
	}
	t.PicturesKnown       = true;
	t.CreditsKnown        = true;
	t.Lettering[0]        = JsonString(j, L"obverse.lettering").Trim();
	t.Lettering[1]        = JsonString(j, L"reverse.lettering").Trim();
	t.Lettering[2]        = JsonString(j, L"edge.lettering").Trim();
	t.LetteringKnown      = true;
	t.IssuerCode          = JsonString(j, L"issuer.code");
	t.IssuerName          = JsonString(j, L"issuer.name");
	t.ValueText           = JsonString(j, L"value.text");
	t.CurrencyName        = JsonString(j, L"value.currency.name");
	// Ссылки каталогов: "KM# 18" (как у uCoin), первая — номер каталога новой монеты.
	TJSONArray *refs = j ? dynamic_cast<TJSONArray *>(j->FindValue(L"references")) : nullptr;
	for (int i = 0; refs && i < refs->Count; ++i)
	{
		const String code = JsonString(refs->Items[i], L"catalogue.code").Trim();
		const String number = JsonString(refs->Items[i], L"number").Trim();
		if (!code.IsEmpty() && !number.IsEmpty())
			t.References.push_back(code + L"# " + number);
	}
	if (!t.References.empty())
		t.Reference = t.References[0];
	return t;
}
//---------------------------------------------------------------------------
// GET /types/{type_id}/issues/{issue_id}/prices: {"currency": "EUR", "prices": [{"grade": "f", "price": 180}, …]}.
// Ответ пишется и в кэш файлов, но читается всегда заново: свежесть цен решает numista_prices.
TNumistaPrices TNumistaMatcher::LoadPrices(int ATypeId, int AIssueId, const String &ACurrency)
{
	std::unique_ptr<TJSONValue> json = FClient.GetCached(L"/types/" + IntToStr(ATypeId) + L"/issues/" + IntToStr(AIssueId)
		+ L"/prices?currency=" + ACurrency + L"&lang=en", nullptr, true);
	TNumistaPrices p;
	p.IssueId  = AIssueId;
	p.Currency = JsonString(json.get(), L"currency");
	if (p.Currency.IsEmpty())
		p.Currency = ACurrency;
	p.Updated  = Date();
	TJSONArray *prices = dynamic_cast<TJSONArray *>(json->FindValue(L"prices"));
	for (int i = 0; prices && i < prices->Count; ++i)
	{
		const int grade = TNumistaPrices::GradeIndex(JsonString(prices->Items[i], L"grade"));
		if (grade >= 0)
			p.Price[grade] = JsonFloat(prices->Items[i], L"price");
	}
	return p;
}
//---------------------------------------------------------------------------
String TNumistaMatcher::SalesPath(int ATypeId, int AIssueId, const String &ACurrency)
{
	return L"/types/" + IntToStr(ATypeId) + L"/sales_records?count=500&currency=" + UrlParam(ACurrency)
		+ (AIssueId != 0 ? L"&issue_id=" + IntToStr(AIssueId) : String());
}
//---------------------------------------------------------------------------
// GET /types/{type_id}/sales_records: {"sales_count": N, "sales_records": [{auction_house: {name}, auction_title,
// auction_date, lot_number, lot_url, issue_id, grade, grade_details, price: {amount, currency, premium_included,
// converted_amount}}, ...]}. Фото лотов (pictures) не читаются — без согласия владельцев не используются.
// Numista отдаёт продажи от старых к новым (параметра порядка нет): больше 500 — дочитываются
// последние страницы (до 2), остаются 500 новейших. Обычно 1 запрос, не больше 3.
TNumistaSales TNumistaMatcher::LoadSales(int ATypeId, int AIssueId, const String &ACurrency, bool ARefresh)
{
	const int cSalesPage = 500;	// максимум count у getSalesRecords
	const String path = SalesPath(ATypeId, AIssueId, ACurrency);
	const TDateTime cached = TNumistaClient::CachedAt(path);
	const bool refresh = ARefresh || (double)cached == 0.0 || (double)Now() - (double)cached > 7.0;
	TNumistaSales result;
	result.Currency = ACurrency;
	result.FromCache = true;
	std::vector<TNumistaSale> all;
	auto readPage = [&](int APage)
	{
		bool fromCache = false;
		std::unique_ptr<TJSONValue> json = FClient.GetCached(APage == 1 ? path : path + L"&page=" + IntToStr(APage),
			&fromCache, refresh);
		result.FromCache = result.FromCache && fromCache;
		if (APage == 1)
			result.Count = JsonInt(json.get(), L"sales_count");
		TJSONArray *items = dynamic_cast<TJSONArray *>(json->FindValue(L"sales_records"));
		for (int i = 0; items && i < items->Count; ++i)
		{
			TJSONValue *item = items->Items[i];
			TNumistaSale s;
			s.Date         = JsonString(item, L"auction_date");
			s.House        = JsonString(item, L"auction_house.name");
			s.Title        = JsonString(item, L"auction_title");
			s.LotNumber    = JsonString(item, L"lot_number");
			s.LotUrl       = JsonString(item, L"lot_url");
			s.IssueId      = JsonInt   (item, L"issue_id");
			s.Grade        = JsonString(item, L"grade").LowerCase();
			s.GradeDetails = JsonString(item, L"grade_details");
			s.Amount       = JsonFloat (item, L"price.amount");
			s.Currency     = JsonString(item, L"price.currency");
			s.Converted    = JsonFloat (item, L"price.converted_amount");
			const String premium = JsonString(item, L"price.premium_included");
			s.Premium      = SameText(premium, L"true") ? 1 : (SameText(premium, L"false") ? 0 : -1);
			all.push_back(s);
		}
	};
	readPage(1);
	const int pages = (result.Count + cSalesPage - 1) / cSalesPage;
	if (pages > 1)
	{
		all.clear();
		if (pages > 2)
			readPage(pages - 1);
		readPage(pages);
	}
	std::stable_sort(all.begin(), all.end(), [](const TNumistaSale &A, const TNumistaSale &B) { return A.Date < B.Date; });
	if ((int)all.size() > cSalesPage)
		all.erase(all.begin(), all.end() - cSalesPage);
	result.Items = all;
	result.LoadedAt = result.FromCache ? cached : Now();
	if (result.Count < (int)result.Items.size())
		result.Count = (int)result.Items.size();
	return result;
}
//---------------------------------------------------------------------------
String TNumistaMatcher::IssuesPath(int ATypeId)
{
	return L"/types/" + IntToStr(ATypeId) + L"/issues?lang=en";
}
//---------------------------------------------------------------------------
String TNumistaMatcher::TypeUrl(int ATypeId)
{
	return L"https://en.numista.com/catalogue/pieces" + IntToStr(ATypeId) + L".html";
}
//---------------------------------------------------------------------------
