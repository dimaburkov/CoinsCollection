//---------------------------------------------------------------------------

#include <vcl.h>
#pragma hdrstop

#include <algorithm>
#include <math.h>
#include <set>
#include <shlwapi.h>
#include <shellapi.h>
#include <Vcl.Clipbrd.hpp>
#include <Vcl.Dialogs.hpp>
#include <Vcl.Themes.hpp>
#include "f_Main.h"
#include "dm_Data.h"
#include "u_AppConfig.h"
#include "u_Translator.h"
#include "u_ImportSource.h"
#include "u_CoinImporter.h"
#include "f_CoinEdit.h"
#include "f_Reference.h"
#include "f_NumistaSettings.h"
#include "f_NumistaChoose.h"
#include "f_NumistaIssue.h"
#include "u_NumistaClient.h"
#include "u_NumistaMatcher.h"
#include "u_NumistaUploader.h"
#include "u_NumistaComment.h"
#include "u_PhotoRepository.h"
#include "f_PhotoView.h"
#include "f_Progress.h"
#include "f_NumistaSales.h"
#include "u_Help.h"
#include "f_NumistaImport.h"
#include "u_Backup.h"
#include "u_SeedData.h"
#include <deque>
#include <System.SyncObjs.hpp>
#include <System.StrUtils.hpp>
#include "f_About.h"
#include <System.IOUtils.hpp>
#include <System.IniFiles.hpp>
#include "versionConfig.h"
//---------------------------------------------------------------------------
#pragma package(smart_init)
#pragma resource "*.dfm"
#pragma comment(lib, "shlwapi")
TfmMain *fmMain;
//---------------------------------------------------------------------------
namespace
{
	// Ключи заголовков колонок (порядок = TItemColumn).
	const wchar_t *const cColumnKeys[] =
	{
		L"", L"Main.Column.Country", L"Main.Column.Period", L"Main.Column.Currency", L"Main.Column.Denomination",
		L"Main.Column.Subject", L"Main.Column.Numista", L"Main.Column.Uploaded", L"Main.Column.Swap", L"Main.Column.Rarity",
		L"Main.Column.Mintage",
		L"Main.Column.Composition",
		L"Main.Column.Year", L"Main.Column.Condition", L"Main.Column.Value", L"Main.Column.PurchasePrice",
		L"Main.Column.NumistaPrice",
		L"Main.Column.Obverse", L"Main.Column.Reverse", L"Main.Column.TypeObverse", L"Main.Column.TypeReverse"
	};
	// Ключи колонок в [Grid] Hidden ini (задача 41; порядок = TItemColumn).
	const wchar_t *const cColumnIni[] =
	{
		L"", L"country", L"period", L"currency", L"denomination", L"subject", L"numista", L"uploaded", L"swap", L"rarity",
		L"mintage", L"composition", L"year", L"condition", L"value", L"purchaseprice", L"numistaprice", L"obverse", L"reverse",
		L"typeobverse", L"typereverse"
	};
	// Высоты строк (задача 41): обычная / средняя / большая.
	const int cRowHeights[] = { 18, 40, 64 };
	//-----------------------------------------------------------------------
	// Строки — «как в Проводнике»: без учёта регистра, числа внутри по значению
	// ("2 hryvni" < "10 hryven", "KM# 9" < "KM# 10").
	int CompareStrings(const String &A, const String &B)
	{
		return StrCmpLogicalW(A.c_str(), B.c_str());
	}
	//-----------------------------------------------------------------------
	// Строка поиска (задача 58): части через «+», каждая — кусок текста, все обязательны, в любом
	// порядке («Denarius + COS IIII»). Части — в верхнем регистре, пустые отброшены.
	std::vector<String> SearchParts(const String &AText)
	{
		std::vector<String> parts;
		String rest = AText;
		while (!rest.IsEmpty())
		{
			const int plus = rest.Pos(L"+");
			const String part = AnsiUpperCase((plus > 0 ? rest.SubString(1, plus - 1) : rest).Trim());
			if (!part.IsEmpty())
				parts.push_back(part);
			rest = plus > 0 ? rest.SubString(plus + 1, rest.Length()) : String();
		}
		return parts;
	}
	// AText (в верхнем регистре) содержит все части поиска.
	bool MatchesSearch(const String &AText, const std::vector<String> &AParts)
	{
		for (size_t i = 0; i < AParts.size(); ++i)
			if (AText.Pos(AParts[i]) == 0)
				return false;
		return true;
	}
	// Номер без числового подномера через точку: "C#118.3" -> "C#118" (задача 40); буквы —
	// другой тип ("KM#865a" остаётся).
	String NumberBase(const String &ANumber)
	{
		const int dot = ANumber.LastDelimiter(L".");
		if (dot <= 1 || dot == ANumber.Length())
			return ANumber;
		for (int i = dot + 1; i <= ANumber.Length(); ++i)
			if (ANumber[i] < L'0' || ANumber[i] > L'9')
				return ANumber;
		return ANumber.SubString(1, dot - 1);
	}
	// Первое число в тексте номинала ("2 kopeks", "1/2 grosz" -> "2", "1"); "" — нет.
	String FirstNumber(const String &AText)
	{
		String result;
		for (int i = 1; i <= AText.Length(); ++i)
			if (AText[i] >= L'0' && AText[i] <= L'9')
				result += AText[i];
			else if (!result.IsEmpty())
				break;
		return result;
	}
	//-----------------------------------------------------------------------
	// Страна + номер каталога целиком ("KM# 6b", "UC# 428") — монеты одного типа разных лет
	// (задача 28). "" — номера нет.
	String NumberKey(const TCoinRecord &ARecord)
	{
		const String number = ARecord.CatalogNumber.Trim();
		return number.IsEmpty() ? String() : AnsiUpperCase(ARecord.Country.Trim()) + L"|" + AnsiUpperCase(number);
	}
	//-----------------------------------------------------------------------
	// Ширина колонок по умолчанию (порядок = TItemColumn).
	// Auto-link checked: больше стольких монет — подтверждение.
	const int cConfirmCheckCoins = 10;
	const int cDefaultWidths[] = { 22, 130, 160, 120, 200, 120, 70, 24, 50, 63, 85, 120, 50, 58, 85, 95, 95, 46, 46, 46, 46 };
	// Наименьшая ширина колонки «Сюжет», растянутой на свободное место (задача 27).
	const int cMinSubjectWidth = 90;
	// Подписи строк панели подробностей (порядок = TDetailRowIndex).
	const wchar_t *const cDetailKeys[] =
	{
		L"Main.Details.Period", L"Main.Details.Currency", L"Main.Details.Ruler", L"Main.Details.Subject",
		L"Main.Details.Number", L"Main.Details.Numista", L"Main.Details.NumistaItem", L"Main.Details.Swap",
		L"Main.Details.Owned", L"Main.Details.IssueComment",
		L"Main.Details.Prices", L"Main.Details.Composition", L"Main.Details.Mintage",
		L"Main.Details.ObverseLettering", L"Main.Details.ReverseLettering", L"Main.Details.EdgeLettering", L"Main.Details.Weight", L"Main.Details.Size", L"Main.Details.Shape", L"Main.Details.Technique",
		L"Main.Details.Series", L"Main.Details.Commemorated", L"Main.Details.TypeYears", L"Main.Details.Mints",
		L"Main.Details.Category", L"Main.Details.Demonetized"
	};
	//-----------------------------------------------------------------------
	template <typename T>
	int CompareValues(T A, T B)
	{
		return A < B ? -1 : (B < A ? 1 : 0);
	}
	//-----------------------------------------------------------------------
	// Тираж с разделителями тысяч; "" — неизвестен.
	String MintageText(__int64 AMintage)
	{
		return AMintage < 0 ? String() : FormatFloat(L"#,##0", (double)AMintage);
	}
	//-----------------------------------------------------------------------
	// Ключ сортировки тиража: выпуск не загружен (-2) < у Numista тиража нет (-1) < тираж; свой тираж
	// (задача 57) — вместо Numista.
	__int64 MintageKey(const TCoinRecord &R)
	{
		if (R.MintageManual >= 0)
			return R.MintageManual;
		return R.NumistaMintage >= 0 ? R.NumistaMintage : (R.NumistaIssueLoaded ? -1 : -2);
	}
	//-----------------------------------------------------------------------
	// Тираж для показа: свой, иначе Numista ("н/д" — у выпуска Numista тиража нет).
	String MintageCell(const TCoinRecord &R)
	{
		if (R.MintageManual >= 0)
			return MintageText(R.MintageManual);
		return R.NumistaMintage >= 0 || !R.NumistaIssueLoaded ? MintageText(R.NumistaMintage) : Tr(L"Main.Mintage.Unknown");
	}
	//-----------------------------------------------------------------------
	// Цена покупки с валютой (задача 57): «1 200,00 UAH»; "" — нет.
	String PurchaseText(const TCoinRecord &R)
	{
		return R.PurchasePrice == 0.0 ? String() : FormatFloat(L"#,##0.00", R.PurchasePrice) + L" " + R.PurchaseCurrencyCode();
	}
	//-----------------------------------------------------------------------
	// Число без лишних нулей: 6.5, 21.25.
	String NumberText(double AValue)
	{
		return FormatFloat(L"0.##", AValue);
	}
	//-----------------------------------------------------------------------
	// Выпуски типа — в numista_issues (задача 13c). Вызывается, когда выпуск уже
	// определён: ответ getIssues в кэше, запроса нет.
	void StoreIssues(TCoinRepository &ARepository, TNumistaMatcher &AMatcher, int ATypeId)
	{
		ARepository.SaveNumistaIssues(ATypeId, AMatcher.LoadIssues(ATypeId));
	}
}
//---------------------------------------------------------------------------
__fastcall TfmMain::TfmMain(TComponent* Owner)
	: TForm(Owner),
	  FSortColumn(icYear),
	  FSortAscending(true),
	  FLanguageToken(0),
	  FMouseDownRow(-1),
	  FDetailsTypeId(0),
	  FBuildingTree(false),
	  FCheckedNode(nullptr),
	  FPricesLoaded(0),
	  FPricesBlocked(false)
{
	for (int c = 0; c < icCount; ++c)
	{
		FColWidths[c] = ScaleValue(cDefaultWidths[c]);	// масштаб экрана (задача 55)
		FUserWidth[c] = false;
		FFitWidth[c]  = 0;
	}
	FColumnsMenu   = nullptr;
	FCollectionCount = FSwapCount = FWishCount = 0;
	FHeaderDownCol = -1;
	FColumnMoved   = false;
	FNormalBounds  = TRect(0, 0, 0, 0);
	FThumbHintKey  = -1;
	FRowHeight     = cRowHeights[0];
	OnAfterMonitorDpiChanged = FormAfterMonitorDpiChanged;
	FDetailCredit[0] = FDetailCredit[1] = nullptr;
	FCatPanel = nullptr;
	FThumbLoader = nullptr;
	FMenuColumn    = -1;
	for (int c = 0; c < icCount; ++c)
		FAlign[c] = DefaultAlign(c);
	LoadGridSettings();	// задача 41: колонки и высота строк из [Grid]
	// Строки подробностей — до колонок: смена ColCount вызывает OnSelectCell → ShowDetails.
	CreateDetailRows();
	CreateCatalogView();	// задача 56
	UpdateColumns();
	// Не в .dfm: OnResize при загрузке формы пришёл бы до создания полей (FColumns).
	pnlRight->OnResize = pnlRightResize;
	FFitting = false;
	FGridWndProc = dgItems->WindowProc;
	dgItems->WindowProc = GridWndProc;

	Translator().TranslateForm(this);
	BuildLanguageMenu();
	ApplyTexts();
	FLanguageToken = Translator().Subscribe([this]() { ApplyTexts(); });
	RestoreLayout();
}
//---------------------------------------------------------------------------
__fastcall TfmMain::~TfmMain()
{
	dgItems->WindowProc = FGridWndProc;
	Translator().Unsubscribe(FLanguageToken);
}
//---------------------------------------------------------------------------
void __fastcall TfmMain::FormCreate(TObject *Sender)
{
	FDatabase.reset(new TDatabase(dmData->FDConnection));
	FDatabase->Open(AppConfig().DbPath);
	FDatabase->EnsureSchema();

	FRepository.reset(new TCoinRepository(FDatabase.get()));
	FPhotos.reset(new TPhotoRepository(FDatabase.get()));
	BackfillFromTypeCache();
	LoadItems();
#ifdef _DEBUG
	const String selfTest = TNumistaComment::SelfTest();
	if (!selfTest.IsEmpty())
		Application->MessageBox((L"TNumistaComment::SelfTest\r\n\r\n" + selfTest).c_str(), L"Debug", MB_OK | MB_ICONERROR);
#endif
}
//---------------------------------------------------------------------------
// Напоминание о резервной копии (задача 21): коллекция не пустая, копии не было больше
// 30 дней — вопрос при закрытии, не чаще раза в день.
void __fastcall TfmMain::FormCloseQuery(TObject *Sender, bool &CanClose)
{
	TAppConfig &config = AppConfig();
	if (FAll.empty() || ((double)config.BackupLast != 0.0 && (double)Now() - (double)config.BackupLast < 30.0)
		|| ((double)config.BackupAsked != 0.0 && (int)(double)config.BackupAsked == (int)(double)Date()))
		return;
	config.BackupAsked = Now();
	try { config.Save(); } catch (Exception &) {}
	const String text = (double)config.BackupLast == 0.0 ? Tr(L"Backup.Remind.Never")
		: Format(Tr(L"Backup.Remind.Days"), ARRAYOFCONST(((int)((double)Now() - (double)config.BackupLast))));
	if (Application->MessageBox(text.c_str(), StripHotkey(actBackup->Caption).c_str(),
		MB_YESNO | MB_ICONQUESTION) == IDYES)
		MakeBackup();
}
//---------------------------------------------------------------------------
void __fastcall TfmMain::FormClose(TObject *Sender, TCloseAction &Action)
{
	SaveLayout();
}
//---------------------------------------------------------------------------
// Окно из [Window] (задача 44) — до показа. Должна быть видна часть окна хотя бы 100×50 на
// каком-то мониторе (иначе — по центру, размер из формы); больше рабочей области — уменьшается.
void TfmMain::RestoreLayout()
{
	const TAppConfig &config = AppConfig();
	const TRect &saved = config.WindowBounds;
	if (saved.right > saved.left && saved.bottom > saved.top)
	{
		const RECT r = { saved.left, saved.top, saved.right, saved.bottom };
		const HMONITOR monitor = MonitorFromRect(&r, MONITOR_DEFAULTTONULL);
		MONITORINFO info;
		info.cbSize = sizeof(info);
		RECT visible;
		if (monitor && GetMonitorInfo(monitor, &info) && IntersectRect(&visible, &r, &info.rcWork)
			&& visible.right - visible.left >= 100 && visible.bottom - visible.top >= 50)
		{
			const RECT &work = info.rcWork;
			const int w = std::min((int)(saved.right - saved.left), (int)(work.right - work.left));
			const int h = std::min((int)(saved.bottom - saved.top), (int)(work.bottom - work.top));
			const int left = std::max((int)work.left, std::min((int)saved.left, (int)work.right - w));
			const int top  = std::max((int)work.top, std::min((int)saved.top, (int)work.bottom - h));
			Position = poDesigned;
			SetBounds(left, top, w, h);
			if (config.WindowMaximized)
				FNormalBounds = TRect(left, top, left + w, top + h);
		}
	}
	if (config.WindowMaximized)
		WindowState = wsMaximized;
	if (config.WindowTreeWidth > 0)
		tvNav->Width = std::max(Splitter->MinSize, std::min(config.WindowTreeWidth, Screen->WorkAreaWidth - 400));
	if (config.WindowDetailsHeight > 0)
		pnlDetails->Height = std::max(splDetails->MinSize, std::min(config.WindowDetailsHeight, Screen->WorkAreaHeight - 250));
}
//---------------------------------------------------------------------------
void __fastcall TfmMain::CreateWnd()
{
	TForm::CreateWnd();
	if (FNormalBounds.right <= FNormalBounds.left)
		return;
	// rcNormalPosition — в координатах рабочей области монитора; окно ещё скрыто (SW_HIDE),
	// развернёт его VCL при показе.
	RECT r = { FNormalBounds.left, FNormalBounds.top, FNormalBounds.right, FNormalBounds.bottom };
	FNormalBounds = TRect(0, 0, 0, 0);
	MONITORINFO info;
	info.cbSize = sizeof(info);
	if (GetMonitorInfo(MonitorFromRect(&r, MONITOR_DEFAULTTONEAREST), &info))
		OffsetRect(&r, info.rcMonitor.left - info.rcWork.left, info.rcMonitor.top - info.rcWork.top);
	WINDOWPLACEMENT placement;
	placement.length = sizeof(placement);
	if (GetWindowPlacement(Handle, &placement))
	{
		placement.rcNormalPosition = r;
		placement.showCmd = SW_HIDE;
		SetWindowPlacement(Handle, &placement);
	}
}
//---------------------------------------------------------------------------
void TfmMain::SaveLayout()
{
	TAppConfig &config = AppConfig();
	config.WindowBounds        = TAppConfig::NormalBounds(this, &config.WindowMaximized);
	config.WindowTreeWidth     = tvNav->Width;
	config.WindowDetailsHeight = pnlDetails->Height;
	StoreColumnWidths();
	try { config.Save(); } catch (Exception &) {}
}
//---------------------------------------------------------------------------
// Ширины, заданные мышью, — в [Grid] Widths (задача 44); миниатюры — по высоте строк, не пишутся.
void TfmMain::StoreColumnWidths()
{
	SyncUserWidths();
	std::map<String, int> &widths = AppConfig().GridWidths;
	widths.clear();
	for (int c = icCountry; c < icCount; ++c)
		if (FUserWidth[c] && !IsThumbColumn(c))
			widths[cColumnIni[c]] = FColWidths[c];
}
//---------------------------------------------------------------------------
void __fastcall TfmMain::actBackupExecute(TObject *Sender)
{
	MakeBackup();
}
//---------------------------------------------------------------------------
// File → Backup collection: zip с базой, фото, настройками (u_Backup).
bool TfmMain::MakeBackup()
{
	const String caption = StripHotkey(actBackup->Caption);
	std::unique_ptr<TSaveDialog> dialog(new TSaveDialog(nullptr));
	dialog->Filter     = Tr(L"Backup.Filter");
	dialog->DefaultExt = L"zip";
	dialog->Options    = dialog->Options << ofOverwritePrompt;
	dialog->InitialDir = AppConfig().BackupFolder.IsEmpty() || !TDirectory::Exists(AppConfig().BackupFolder)
		? TPath::GetDocumentsPath() : AppConfig().BackupFolder;
	dialog->FileName   = L"CoinsCollection-backup-" + FormatDateTime(L"yyyy-mm-dd-hhnn", Now()) + L".zip";
	if (!dialog->Execute(Handle))
		return false;

	TBackupInfo info;
	try
	{
		std::unique_ptr<TProgress> progress(new TProgress(this, caption, 0));
		progress->SetText(Tr(L"Backup.Progress"));
		TProgress *p = progress.get();
		CreateBackup(*FDatabase, dialog->FileName, FRepository->ItemCount(), info,
			[p](int ADone, int ATotal) { if (ADone % 50 == 0) p->SetText(Format(Tr(L"Backup.ProgressPhotos"), ARRAYOFCONST((ADone, ATotal)))); });
	}
	catch (Exception &e)
	{
		Application->MessageBox((Tr(L"Backup.Error") + L"\r\n\r\n" + e.Message).c_str(), caption.c_str(), MB_OK | MB_ICONERROR);
		return false;
	}
	AppConfig().BackupLast   = Now();
	AppConfig().BackupFolder = ExtractFileDir(dialog->FileName);
	try { AppConfig().Save(); } catch (Exception &) {}

	__int64 size = 0;
	try { size = TFile::GetSize(dialog->FileName); } catch (Exception &) {}
	const String done = Format(Tr(L"Backup.Done"), ARRAYOFCONST((dialog->FileName, FormatFloat(L"#,##0.0", size / 1048576.0))))
		+ L"\r\n\r\n" + Format(Tr(L"Backup.DoneItems"), ARRAYOFCONST((info.Items, info.Photos)))
		+ L"\r\n" + Tr(L"Backup.Keep");
	Application->MessageBox(done.c_str(), caption.c_str(), MB_OK | MB_ICONINFORMATION);
	return true;
}
//---------------------------------------------------------------------------
// File → Restore from backup: база и фото из копии заменяют текущие; текущие сохраняются
// (Db\<имя>.before-restore-<время>.bak, Photos\_before-restore-<время>\). Настройки из копии
// не восстанавливаются, кроме ключа API Numista, если своего нет.
void __fastcall TfmMain::actRestoreExecute(TObject *Sender)
{
	const String caption = StripHotkey(actRestore->Caption);
	std::unique_ptr<TOpenDialog> dialog(new TOpenDialog(nullptr));
	dialog->Filter  = Tr(L"Backup.Filter");
	dialog->Options = dialog->Options << ofFileMustExist;
	dialog->InitialDir = AppConfig().BackupFolder.IsEmpty() || !TDirectory::Exists(AppConfig().BackupFolder)
		? TPath::GetDocumentsPath() : AppConfig().BackupFolder;
	if (!dialog->Execute(Handle))
		return;

	TBackupInfo info;
	bool valid = false;
	try { valid = ReadBackupInfo(dialog->FileName, info); } catch (Exception &) {}
	if (!valid)
	{
		Application->MessageBox(Tr(L"Restore.NotBackup").c_str(), caption.c_str(), MB_OK | MB_ICONWARNING);
		return;
	}
	if (info.Schema > TDatabase::CurrentSchemaVersion)
	{
		Application->MessageBox(Tr(L"Restore.Newer").c_str(), caption.c_str(), MB_OK | MB_ICONWARNING);
		return;
	}
	const String stamp = L"before-restore-" + FormatDateTime(L"yyyymmdd-hhnnss", Now());
	const String confirm = Format(Tr(L"Restore.Confirm"), ARRAYOFCONST((info.Created.IsEmpty() ? String(L"?") : info.Created,
		info.Items, info.Photos))) + L"\r\n\r\n"
		+ Format(Tr(L"Restore.Kept"), ARRAYOFCONST((ExtractFileName(ChangeFileExt(AppConfig().DbPath, L"." + stamp + L".bak")),
		L"_" + stamp))) + L"\r\n\r\n" + Tr(L"Import.Confirm.Question");
	if (!Confirm(confirm, caption))
		return;

	const String dbPath = AppConfig().DbPath;
	const String bakPath = ChangeFileExt(dbPath, L"." + stamp + L".bak");
	String temp;
	bool closed = false;
	try
	{
		std::unique_ptr<TProgress> progress(new TProgress(this, caption, 0));
		progress->SetText(Tr(L"Restore.Progress"));
		temp = ExtractBackup(dialog->FileName);
		const String dbInBackup = temp + L"Db\\" + info.DbName;
		const int schema = SchemaVersionOfFile(dbInBackup);
		if (schema < 0)
			throw Exception(Tr(L"Restore.NotBackup"));
		if (schema > TDatabase::CurrentSchemaVersion)
			throw Exception(Tr(L"Restore.Newer"));

		// База: текущая -> .bak, из копии — на её место.
		FDatabase->Close();
		closed = true;
		if (FileExists(dbPath) && !RenameFile(dbPath, bakPath))
			throw Exception(SysErrorMessage(GetLastError()) + L": " + dbPath);
		if (!CopyFileW(dbInBackup.c_str(), dbPath.c_str(), FALSE))
			throw Exception(SysErrorMessage(GetLastError()) + L": " + dbPath);

		// Фото: текущие -> Photos\_before-restore-<время>\, из копии — в Photos\.
		const String photosDir = TPhotoRepository::PhotosDir();
		if (TDirectory::Exists(photosDir))
		{
			const DynamicArray<String> current = TDirectory::GetFiles(photosDir, L"*.jpg", TSearchOption::soTopDirectoryOnly);
			std::vector<String> names;
			for (int i = 0; i < current.Length; ++i)
				names.push_back(ExtractFileName(current[i]));
			TPhotoRepository::MoveFiles(names, L"_" + stamp);
		}
		const String photosInBackup = temp + L"Photos\\";
		if (TDirectory::Exists(photosInBackup))
		{
			ForceDirectories(photosDir);
			const DynamicArray<String> restored = TDirectory::GetFiles(photosInBackup, L"*.jpg", TSearchOption::soTopDirectoryOnly);
			for (int i = 0; i < restored.Length; ++i)
				CopyFileW(restored[i].c_str(), (photosDir + ExtractFileName(restored[i])).c_str(), FALSE);
		}

		FDatabase->Open(dbPath);
		FDatabase->EnsureSchema();	// копия со старой схемой — обновляется (с автокопией)
		closed = false;

		// Ключ API Numista из копии — только если своего нет.
		const String iniInBackup = temp + L"CoinsCollection.ini";
		if (AppConfig().NumistaApiKey.IsEmpty() && FileExists(iniInBackup))
		{
			std::unique_ptr<TIniFile> ini(new TIniFile(iniInBackup));
			AppConfig().NumistaApiKey = ini->ReadString(L"Numista", L"ApiKey", L"").Trim();
			AppConfig().NumistaUserId = ini->ReadInteger(L"Numista", L"UserId", 0);
			if (!AppConfig().NumistaApiKey.IsEmpty())
				AppConfig().Save();
		}
	}
	catch (Exception &e)
	{
		// База не открылась — вернуть прежнюю.
		if (closed)
		{
			if (!FileExists(dbPath) && FileExists(bakPath))
				RenameFile(bakPath, dbPath);
			try { FDatabase->Open(dbPath); FDatabase->EnsureSchema(); } catch (Exception &) {}
		}
		DeleteBackupFolder(temp);
		Application->MessageBox((Tr(L"Restore.Error") + L"\r\n\r\n" + e.Message).c_str(), caption.c_str(),
			MB_OK | MB_ICONERROR);
		LoadItems();
		return;
	}
	DeleteBackupFolder(temp);

	FChecked.clear();
	BackfillFromTypeCache();
	LoadItems();
	Application->MessageBox(Format(Tr(L"Restore.Done"), ARRAYOFCONST(((int)FAll.size(), info.Photos))).c_str(),
		caption.c_str(), MB_OK | MB_ICONINFORMATION);
}
//---------------------------------------------------------------------------
void __fastcall TfmMain::FormDestroy(TObject *Sender)
{
	StopThumbLoader();
	FItems.clear();
	FAll.clear();
	FRepository.reset();
	if (FDatabase)
		FDatabase->Close();
	FDatabase.reset();
}
//---------------------------------------------------------------------------
// Тексты, которые не берутся из .dfm напрямую: короткая подпись кнопки
// импорта, строка состояния; заголовки колонок рисуются в dgItemsDrawCell.
// Вызывается и при смене языка.
void TfmMain::ApplyTexts()
{
	// Заголовок: название не переводится, плюс версия без последнего ".0" — "Coins Collection 0.5.0" (задача 50).
	String version = AppInfo::Version;
	if (version.Length() > 2 && version.SubString(version.Length() - 1, 2) == L".0")
		version.SetLength(version.Length() - 2);
	Caption = L"Coins Collection " + version;
	// Кнопка связана с actImport, но подпись у неё короче, чем пункт меню.
	tbImport->Caption = Tr(L"Main.Toolbar.Import");
	edSearch->TextHint = Tr(L"Main.Search.Hint");
	if (FCatPanel && FCatPanel->Visible)
		UpdateCatalogTop();	// задача 56
	lblObverse->Caption     = Tr(L"Main.Details.Obverse");
	lblReverse->Caption     = Tr(L"Main.Details.Reverse");
	lblObverseNone->Caption = Tr(L"Main.Details.NoPhoto");
	lblReverseNone->Caption = Tr(L"Main.Details.NoPhoto");
	for (size_t i = 0; i < FDetailRows.size(); ++i)
		FDetailRows[i].Caption->Caption = Tr(FDetailRows[i].Key);
	// Ширина колонок миниатюр — по заголовку на новом языке (задача 51).
	if (!FColumns.empty())
	{
		SetRowHeight(FRowHeight);
		FitColumns();
	}
	UpdateDetails();
	if (FRepository)
		BuildTree();	// подписи узлов All / No continent / Extinct states
	dgItems->Invalidate();
	UpdateStatus();
}
//---------------------------------------------------------------------------
// Подпункты Settings -> Language: по одному на найденный Lang\*.ini.
// Названия языков пишутся на самом языке и не переводятся.
void TfmMain::BuildLanguageMenu()
{
	miLanguage->Clear();
	const std::vector<TLanguageInfo> &languages = Translator().Languages();
	for (size_t i = 0; i < languages.size(); ++i)
	{
		TMenuItem *item = new TMenuItem(miLanguage);
		item->Caption    = languages[i].Name;
		item->Tag        = (NativeInt)i;
		item->RadioItem  = true;
		item->GroupIndex = 1;
		item->Checked    = SameText(languages[i].Code, Translator().Language());
		item->OnClick    = LanguageClick;
		miLanguage->Add(item);
	}
	miLanguage->Enabled = !languages.empty();
}
//---------------------------------------------------------------------------
void __fastcall TfmMain::LanguageClick(TObject *Sender)
{
	TMenuItem *item = static_cast<TMenuItem *>(Sender);
	const std::vector<TLanguageInfo> &languages = Translator().Languages();
	const size_t index = (size_t)item->Tag;
	if (index >= languages.size())
		return;

	Translator().SetLanguage(languages[index].Code);
	Translator().TranslateAll();
	item->Checked = true;

	AppConfig().Language = Translator().Language();
	AppConfig().Save();
}
//---------------------------------------------------------------------------
// Импорт экспорта uCoin (.xlsx): разбор -> подтверждение -> копия БД -> замена коллекции.
void __fastcall TfmMain::actImportExecute(TObject *Sender)
{
	const String title = Tr(L"Import.Title");
	const String nl = L"\r\n";
	// Что импортируем — по команде меню (задача 47a): коллекция, список обмена, список желаемого.
	const TUcoinFile expected = Sender == actImportSwap ? ufSwap : Sender == actImportWish ? ufWish : ufCollection;

	std::unique_ptr<TOpenDialog> dialog(new TOpenDialog(this));
	dialog->Title      = StringReplace(StripHotkey((expected == ufSwap ? actImportSwap
		: expected == ufWish ? actImportWish : actImport)->Caption), L"...", L"", TReplaceFlags()).Trim();
	dialog->Filter     = Tr(L"Import.FileFilter");
	dialog->DefaultExt = L"xlsx";
	dialog->InitialDir = TAppConfig::ExeDir();
	dialog->Options    = dialog->Options << ofFileMustExist << ofPathMustExist;
	if (!dialog->Execute())
		return;

	// 1. Разбор файла.
	std::vector<TCoinRecord> records;
	std::vector<TImportError> errors;
	int dataRows = 0;
	TUcoinFile kind = ufCollection;
	const TCursor oldCursor = Screen->Cursor;
	Screen->Cursor = crHourGlass;
	std::unique_ptr<TProgress> progress(new TProgress(this, title, 0));
	try
	{
		progress->SetText(Tr(L"Progress.ReadingFile"));
		TXlsxSource source;
		source.Open(dialog->FileName);
		TCoinImporter importer(FRepository->Lookups().Conditions());
		records  = importer.Parse(source);
		errors   = importer.Errors();
		dataRows = importer.DataRowCount();
		kind     = importer.Kind();
		progress.reset();
		Screen->Cursor = oldCursor;
	}
	catch (Exception &e)
	{
		progress.reset();
		Screen->Cursor = oldCursor;
		Application->MessageBox((Tr(L"Import.Error.Read") + nl + nl + e.Message).c_str(), title.c_str(), MB_OK | MB_ICONERROR);
		return;
	}

	// Файл не той команды (задача 47a): вид — по колонкам заголовка, подсказать нужную команду.
	if (kind != expected)
	{
		const wchar_t *const kindKeys[] = { L"Import.Kind.Collection", L"Import.Kind.Swap", L"Import.Kind.Wish" };
		TAction *const commands[] = { actImport, actImportSwap, actImportWish };
		Application->MessageBox(Format(Tr(L"Import.WrongFile"), ARRAYOFCONST((ExtractFileName(dialog->FileName),
			Tr(kindKeys[kind]), StripHotkey(commands[kind]->Caption)))).c_str(), title.c_str(), MB_OK | MB_ICONWARNING);
		return;
	}
	// Списки обмена (задача 47) и желаемого (задача 48) — свой путь: синхронизация списка.
	if (kind == ufSwap || kind == ufWish)
	{
		ImportList(kind == ufSwap ? L"swap" : L"wish", dialog->FileName, records, errors, dataRows);
		return;
	}

	// 2. Итог разбора и подтверждение.
	String text = ExtractFileName(dialog->FileName) + nl + nl
		+ Format(Tr(L"Import.Summary.Rows"),   ARRAYOFCONST((dataRows))) + nl
		+ Format(Tr(L"Import.Summary.Items"),  ARRAYOFCONST(((int)records.size()))) + nl
		+ Format(Tr(L"Import.Summary.Errors"), ARRAYOFCONST(((int)errors.size())));
	if (!errors.empty())
	{
		text += nl + nl + Tr(L"Import.Summary.FirstErrors");
		for (size_t i = 0; i < errors.size() && i < 10; ++i)
			text += nl + Format(Tr(L"Import.ErrorLine"), ARRAYOFCONST((errors[i].Row, errors[i].Message)));
	}
	if (records.empty())
	{
		Application->MessageBox((text + nl + nl + Tr(L"Import.Nothing")).c_str(), title.c_str(), MB_OK | MB_ICONWARNING);
		return;
	}

	const int current = FRepository->ItemCount();
	if (current > 0)
		text += nl + nl + Format(Tr(L"Import.Confirm.Replace"), ARRAYOFCONST((current)));
	const int swapCount = FRepository->ItemCount(L"swap");	// задача 47: обмен импорт коллекции не трогает
	if (swapCount > 0)
		text += nl + Format(Tr(L"Import.Confirm.SwapKept"), ARRAYOFCONST((swapCount)));
	const int photos = FPhotos->PhotoCount();
	if (photos > 0)
		text += nl + Format(Tr(L"Import.Confirm.Photos"), ARRAYOFCONST((photos)));
	const int fromNumista = FRepository->NumistaOriginCount();
	if (fromNumista > 0)
		text += nl + Format(Tr(L"Import.Confirm.FromNumista"), ARRAYOFCONST((fromNumista)));
	text += nl + nl + Tr(L"Import.Confirm.Question");
	if (!Confirm(text, title))
		return;

	// 3. Копия БД перед заменой непустой коллекции, затем замена в одной транзакции.
	Screen->Cursor = crHourGlass;
	int saved = 0;
	TImportKept kept;
	const String stamp = L"before-import-" + FormatDateTime(L"yyyymmdd-hhnnss", Now());
	progress.reset(new TProgress(this, title, 0));
	try
	{
		progress->SetText(Tr(L"Progress.Saving"));
		if (current > 0)
			FDatabase->Backup(stamp);
		saved = FRepository->ReplaceAll(records, &kept);
		progress.reset();
		Screen->Cursor = oldCursor;
	}
	catch (Exception &e)
	{
		progress.reset();
		Screen->Cursor = oldCursor;
		Application->MessageBox((Tr(L"Import.Error.Failed") + nl + nl + e.Message).c_str(), title.c_str(), MB_OK | MB_ICONERROR);
		return;
	}

	// Фото без пары — в Photos\_before-import-<время>\ (восстановить вручную).
	TPhotoRepository::MoveFiles(kept.LostPhotos, L"_" + stamp);

	LoadItems();
	// Монеты коллекции — по всем экземплярам, а не по показанному списку (поиск, узел дерева).
	std::set<int> coins;
	for (size_t i = 0; i < FAll.size(); ++i)
		if (FAll[i].List.IsEmpty())
			coins.insert(FAll[i].CoinId);
	String done = Format(Tr(L"Import.Done"), ARRAYOFCONST((saved, (int)coins.size(), (int)errors.size())));
	// Связи Numista, перенесённые на новые монеты (задача 13b).
	if (kept.Coins + kept.CoinsLost > 0)
		done += nl + nl + Format(Tr(L"Import.Numista.Kept"), ARRAYOFCONST((kept.Coins, kept.Items))) + nl
			+ Format(Tr(L"Import.Numista.Lost"), ARRAYOFCONST((kept.CoinsLost, kept.ItemsLost)));
	// Фото, перенесённые на те же монеты и экземпляры (задача 14).
	if (kept.Photos > 0 || !kept.LostPhotos.empty())
		done += nl + nl + Format(Tr(L"Import.Photos.Kept"), ARRAYOFCONST((kept.Photos))) + nl
			+ Format(Tr(L"Import.Photos.Lost"), ARRAYOFCONST(((int)kept.LostPhotos.size(), L"_" + stamp)));
	Application->MessageBox(done.c_str(), title.c_str(), MB_OK | MB_ICONINFORMATION);
}
//---------------------------------------------------------------------------
// Список обмена uCoin (задача 47): пробный проход показывает, что изменится; экземпляров, которых
// нет в файле, — вопрос «удалить из обмена?». Коллекция не меняется.
void TfmMain::ImportList(const String &AList, const String &AFileName, const std::vector<TCoinRecord> &ARecords,
	const std::vector<TImportError> &AErrors, int ADataRows)
{
	const bool swap = AList == L"swap";
	const String key = swap ? L"Import.Swap." : L"Import.Wish.";	// тексты, где назван список
	const String title = Tr(key + L"Title");
	const String nl = L"\r\n";
	String text = ExtractFileName(AFileName) + nl + nl
		+ Format(Tr(L"Import.Summary.Rows"),   ARRAYOFCONST((ADataRows))) + nl
		+ Format(Tr(L"Import.Summary.Items"),  ARRAYOFCONST(((int)ARecords.size()))) + nl
		+ Format(Tr(L"Import.Summary.Errors"), ARRAYOFCONST(((int)AErrors.size())));
	if (!AErrors.empty())
	{
		text += nl + nl + Tr(L"Import.Summary.FirstErrors");
		for (size_t i = 0; i < AErrors.size() && i < 10; ++i)
			text += nl + Format(Tr(L"Import.ErrorLine"), ARRAYOFCONST((AErrors[i].Row, AErrors[i].Message)));
	}
	if (ARecords.empty())
	{
		Application->MessageBox((text + nl + nl + Tr(L"Import.Nothing")).c_str(), title.c_str(), MB_OK | MB_ICONWARNING);
		return;
	}

	TListSync plan;
	const TCursor oldCursor = Screen->Cursor;
	Screen->Cursor = crHourGlass;
	try
	{
		FRepository->SyncList(ARecords, AList, false, false, plan);
		Screen->Cursor = oldCursor;
	}
	catch (Exception &e)
	{
		Screen->Cursor = oldCursor;
		Application->MessageBox((Tr(L"Import.Error.Failed") + nl + nl + e.Message).c_str(), title.c_str(), MB_OK | MB_ICONERROR);
		return;
	}
	text += nl + nl + Format(Tr(key + L"Plan"), ARRAYOFCONST((plan.Added, plan.Updated, plan.Unchanged))) + nl
		+ Format(Tr(L"Import.Swap.Coins"), ARRAYOFCONST((plan.InCollection, plan.NewCoins)));
	if (plan.NoPeriod > 0)
		text += nl + Format(Tr(L"Import.Swap.NoPeriod"), ARRAYOFCONST((plan.NoPeriod)));
	text += nl + Tr(L"Import.Swap.CollectionKept");

	// Кнопки с действием (задача 47b): «Ні» в вопросе об отсутствующих легко принять за отказ от импорта.
	bool deleteMissing = false;
	std::vector<String> buttons;
	if (plan.Missing > 0)
	{
		text += nl + nl + Format(Tr(key + L"Missing"), ARRAYOFCONST((plan.Missing)));
		for (size_t i = 0; i < plan.MissingText.size(); ++i)
			text += nl + L"  \u2022 " + plan.MissingText[i];
		if (plan.Missing > (int)plan.MissingText.size())
			text += nl + L"  \u2026";
		buttons.push_back(Format(Tr(key + L"ImportRemove"), ARRAYOFCONST((plan.Missing))));
		buttons.push_back(Tr(L"Import.Swap.ImportKeep"));
		const int choice = AskChoice(title, text, buttons, 1);
		if (choice < 0)
			return;
		deleteMissing = choice == 0;
	}
	else
	{
		buttons.push_back(Tr(L"Import.Swap.Import"));
		if (AskChoice(title, text, buttons, 0) < 0)
			return;
	}
	// Удаляемые из обмена, которые выгружены на Numista (задача 47a): удалить и там?
	bool deleteOnNumista = false;
	if (deleteMissing && !plan.MissingNumista.empty())
	{
		std::vector<String> numistaButtons;
		numistaButtons.push_back(Tr(L"Numista.Delete.Also"));
		numistaButtons.push_back(Tr(L"Numista.Delete.Keep"));
		const int choice = AskChoice(title, Format(Tr(L"Import.Swap.DeleteNumista"),
			ARRAYOFCONST(((int)plan.MissingNumista.size()))), numistaButtons, 1);
		if (choice < 0)
			return;
		deleteOnNumista = choice == 0;
	}

	TListSync done;
	Screen->Cursor = crHourGlass;
	try
	{
		if (FRepository->ItemCount() + FRepository->ItemCount(L"swap") + FRepository->ItemCount(L"wish") > 0)
			FDatabase->Backup(L"before-import-" + FormatDateTime(L"yyyymmdd-hhnnss", Now()));
		FRepository->SyncList(ARecords, AList, deleteMissing, true, done);
		Screen->Cursor = oldCursor;
	}
	catch (Exception &e)
	{
		Screen->Cursor = oldCursor;
		Application->MessageBox((Tr(L"Import.Error.Failed") + nl + nl + e.Message).c_str(), title.c_str(), MB_OK | MB_ICONERROR);
		return;
	}

	int deletedOnNumista = 0;
	String numistaError;
	if (deleteOnNumista)
	{
		try
		{
			TNumistaClient client;
			client.Authorize();
			for (size_t i = 0; i < done.MissingNumista.size(); ++i)
			{
				client.DeleteCollectedItem(done.MissingNumista[i]);
				++deletedOnNumista;
			}
		}
		catch (Exception &e)
		{
			numistaError = e.Message;
		}
	}

	LoadItems();
	int withIssue = 0;
	const int fromCache = LinkListFromCache(AList, withIssue);
	if (fromCache > 0)
		LoadItems();
	// Показать импортированный список.
	for (int i = 0; i < tvNav->Items->Count; ++i)
		if (FNav[(NativeInt)tvNav->Items->Item[i]->Data].Kind == (swap ? nkSwap : nkWish))
			tvNav->Selected = tvNav->Items->Item[i];
	String message = Format(Tr(key + L"Done"), ARRAYOFCONST((done.Added, done.Updated, done.Removed,
		swap ? FSwapCount : FWishCount)));
	if (fromCache > 0)
		message += nl + Format(Tr(L"Import.Swap.Linked"), ARRAYOFCONST((fromCache, withIssue)));
	if (deleteOnNumista)
		message += nl + Format(Tr(L"Import.Swap.DeletedNumista"), ARRAYOFCONST((deletedOnNumista)))
			+ (numistaError.IsEmpty() ? String() : nl + numistaError);
	Application->MessageBox(message.c_str(), title.c_str(), MB_OK | MB_ICONINFORMATION);
}
//---------------------------------------------------------------------------
// Без запросов к Numista: тип — от монеты той же страны с тем же номером (несколько типов — по годам
// типа из numista_types; не однозначно — не связывать); выпуск — из numista_issues по году; фото типа
// из Numista — копия с монеты того же типа. Характеристики и цены уже в базе по типу и выпуску.
int TfmMain::LinkListFromCache(const String &AList, int &AWithIssue)
{
	AWithIssue = 0;
	const std::map<String, std::set<int> > numberTypes = NumberTypes();
	std::map<int, int> photoSource;	// тип -> монета с фото типа из Numista (0 — нет)
	std::set<int> seen;
	int linked = 0;
	for (size_t i = 0; i < FAll.size(); ++i)
	{
		const TCoinRecord &r = FAll[i];
		if (r.List != AList || r.NumistaTypeId != 0 || !r.NumistaQuery.IsEmpty() || !seen.insert(r.CoinId).second)
			continue;
		const int yearTo = r.YearTo != 0 ? r.YearTo : r.Year;	// желаемое — диапазон лет (задача 48)
		const std::map<String, std::set<int> >::const_iterator found = numberTypes.find(NumberKey(r));
		if (found == numberTypes.end())
			continue;
		int typeId = 0, fits = 0;
		for (int candidate : found->second)
		{
			TNumistaTypeInfo info;
			const bool known = FRepository->LoadNumistaType(candidate, info) && info.MinYear != 0;
			const int maxYear = known && info.MaxYear != 0 ? info.MaxYear : info.MinYear;
			// Годы типа неизвестны — подходит, только если тип у номера один.
			if (known ? (r.Year == 0 || (info.MinYear <= yearTo && r.Year <= maxYear)) : found->second.size() == 1)
			{
				typeId = candidate;
				++fits;
			}
		}
		if (fits != 1)
			continue;

		const int issueId = r.YearTo == 0 ? FRepository->FindStoredIssue(typeId, r.Year) : 0;
		FRepository->SetCoinNumista(r.CoinId, typeId, issueId, KnownNumistaTitle(typeId));
		++linked;
		if (issueId != 0)
			++AWithIssue;

		// Фото типа из Numista — с монеты того же типа (у которой они есть), если у этой фото типа нет.
		if (!photoSource.count(typeId))
		{
			photoSource[typeId] = 0;
			for (size_t k = 0; k < FAll.size() && photoSource[typeId] == 0; ++k)
				if (FAll[k].NumistaTypeId == typeId && FAll[k].CoinId != r.CoinId
					&& (FPhotos->CoinPhotoSource(FAll[k].CoinId, psObverse) == L"numista"
						|| FPhotos->CoinPhotoSource(FAll[k].CoinId, psReverse) == L"numista"))
					photoSource[typeId] = FAll[k].CoinId;
		}
		const int source = photoSource[typeId];
		for (int s = 0; s < 2 && source != 0; ++s)
		{
			const TPhotoSide side = (TPhotoSide)s;
			if (FPhotos->CoinPhotoSource(source, side) != L"numista" || !FPhotos->CoinPhotoSource(r.CoinId, side).IsEmpty())
				continue;
			try
			{
				TPhotoCredit credit;
				const String file = FPhotos->PhotoFile(0, source, side, nullptr, &credit);
				if (file.IsEmpty())
					continue;
				std::unique_ptr<TPicture> picture(new TPicture());
				picture->LoadFromFile(file);
				FPhotos->SetCoinPhoto(r.CoinId, side, picture->Graphic, L"numista", credit.Author);
			}
			catch (Exception &)
			{
				// фото не скопировалось — связь остаётся, фото загрузится из Numista позже
			}
		}
	}
	return linked;
}
//---------------------------------------------------------------------------
// Кнопки — ссылки-команды с понятным действием вместо «Так / Ні»; последняя — «Скасувати».
int TfmMain::AskChoice(const String &ACaption, const String &AText, const std::vector<String> &AButtons, int ADefault)
{
	std::unique_ptr<TTaskDialog> dialog(new TTaskDialog(nullptr));
	dialog->Caption  = ACaption;
	dialog->MainIcon = tdiNone;
	dialog->Text     = AText;
	dialog->CommonButtons = TTaskDialogCommonButtons();
	dialog->Flags = dialog->Flags << tfAllowDialogCancellation << tfUseCommandLinks;
	for (size_t i = 0; i <= AButtons.size(); ++i)
	{
		TTaskDialogBaseButtonItem *button = dialog->Buttons->Add();
		button->Caption     = i < AButtons.size() ? AButtons[i] : Tr(L"Common.Cancel");
		button->ModalResult = i < AButtons.size() ? 100 + (int)i : mrCancel;
		button->Default     = (int)i == ADefault;
	}
	if (!dialog->Execute(Handle))
		return -1;
	const int result = dialog->ModalResult - 100;
	return result >= 0 && result < (int)AButtons.size() ? result : -1;
}
//---------------------------------------------------------------------------
bool TfmMain::Confirm(const String &AText, const String &ACaption)
{
	return Application->MessageBox(AText.c_str(), ACaption.c_str(),
		MB_YESNO | MB_ICONQUESTION | MB_DEFBUTTON2) == IDYES;
}
//---------------------------------------------------------------------------
// Фото из карточки — после сохранения записи (Id экземпляра и монеты известны).
// Ошибка — сообщение; запись уже сохранена.
void TfmMain::ApplyPhotoEdits(const TPhotoEdits &AEdits, const TCoinRecord &ARecord)
{
	if (AEdits.Empty())
		return;
	try
	{
		AEdits.Apply(*FPhotos, ARecord.Id, ARecord.CoinId);
	}
	catch (Exception &e)
	{
		Application->MessageBox((Tr(L"Main.Error.Photo") + L"\r\n\r\n" + e.Message).c_str(),
			StripHotkey(actEdit->Caption).c_str(), MB_OK | MB_ICONERROR);
	}
}
//---------------------------------------------------------------------------
// Сохранить запись из карточки; ошибка БД — сообщение, false.
bool TfmMain::SaveRecord(TCoinRecord &ARecord)
{
	try
	{
		FRepository->Save(ARecord);
		return true;
	}
	catch (Exception &e)
	{
		Application->MessageBox((Tr(L"Main.Error.Save") + L"\r\n\r\n" + e.Message).c_str(),
			StripHotkey(actEdit->Caption).c_str(), MB_OK | MB_ICONERROR);
		return false;
	}
}
//---------------------------------------------------------------------------
void __fastcall TfmMain::actAddExecute(TObject *Sender)
{
	TCoinRecord record;
	record.List = NewItemList();	// узел «На обмін» — сразу на обмен (задача 47)
	TPhotoEdits photos;
	if (!TfmCoinEdit::Execute(this, *FRepository, *FPhotos, record, photos) || !SaveRecord(record))
		return;
	ApplyPhotoEdits(photos, record);

	LoadItems();
	SelectId(record.Id);
}
//---------------------------------------------------------------------------
// Новая монета по образцу выделенной (задача 29): поля монеты и экземпляра копируются,
// связь с Numista, своя фраза поиска (в ней бывает год), фото, даты uCoin / покупки и
// номер сертификата грейдинга — нет. Тот же год без изменений — ещё один экземпляр той же монеты.
void __fastcall TfmMain::actAddSampleExecute(TObject *Sender)
{
	const int index = CurrentIndex();
	if (index < 0)
		return;
	const TCoinRecord &sample = FItems[index];
	TCoinRecord record;
	record.Country         = sample.Country;
	record.Period          = sample.Period;
	record.Currency        = sample.Currency;
	record.Denomination    = sample.Denomination;
	record.Year            = sample.Year;
	record.YearTo          = sample.YearTo;
	record.Variety         = sample.Variety;
	record.Subject         = sample.Subject;
	record.DiameterMm      = sample.DiameterMm;
	record.CatalogNumber   = sample.CatalogNumber;
	record.Condition       = sample.Condition;
	record.CatalogValueUah = sample.CatalogValueUah;
	record.PurchasePrice   = sample.PurchasePrice;
	record.PurchaseCurrency = sample.PurchaseCurrency;
	record.MintageManual   = sample.MintageManual;
	record.CompositionManual = sample.CompositionManual;
	record.Color           = sample.Color;
	record.Quantity        = sample.Quantity;
	record.NeedToReplace   = sample.NeedToReplace;
	record.SwapInfo        = sample.SwapInfo;
	record.GradingCompany  = sample.GradingCompany;
	record.Grade           = sample.Grade;
	record.LabelText       = sample.LabelText;
	record.Comment         = sample.Comment;
	record.List            = NewItemList(&sample);

	TPhotoEdits photos;
	if (!TfmCoinEdit::Execute(this, *FRepository, *FPhotos, record, photos, true) || !SaveRecord(record))
		return;
	ApplyPhotoEdits(photos, record);
	LoadItems();
	SelectId(record.Id);
}
//---------------------------------------------------------------------------
// Узел «На обмін» — обмен; «Позначені» — как у образца; остальные — коллекция.
String TfmMain::NewItemList(const TCoinRecord *ASample) const
{
	const TNavNode *node = CurrentNode();
	if (node && node->Kind == nkSwap)
		return L"swap";
	if (node && node->Kind == nkWish)
		return L"wish";
	if (node && node->Kind == nkChecked && ASample)
		return ASample->List;
	return String();
}
//---------------------------------------------------------------------------
// В поле поиска Ctrl+Ins — копирование текста, команда выключена.
void __fastcall TfmMain::actAddSampleUpdate(TObject *Sender)
{
	actAddSample->Enabled = CurrentIndex() >= 0 && ActiveControl != edSearch;
}
//---------------------------------------------------------------------------
void __fastcall TfmMain::actEditExecute(TObject *Sender)
{
	const int index = CurrentIndex();
	if (index < 0)
		return;

	TCoinRecord record = FItems[index];
	const String oldList = record.List;
	TPhotoEdits photos;
	if (TfmCoinEdit::Execute(this, *FRepository, *FPhotos, record, photos) && SaveRecord(record))
	{
		ApplyPhotoEdits(photos, record);
		// Выгруженный экземпляр перенесён между коллекцией и обменом — отметка на Numista (задача 47a).
		if (record.NumistaItemId != 0 && record.List != oldList)
		{
			try
			{
				TNumistaClient client;
				client.Authorize();
				client.EditCollectedItemSwap(record.NumistaItemId, record.List == L"swap");
			}
			catch (Exception &e)
			{
				Application->MessageBox((Tr(L"Numista.Swap.EditFailed") + L"\r\n\r\n" + e.Message).c_str(),
					StripHotkey(actEdit->Caption).c_str(), MB_OK | MB_ICONWARNING);
			}
		}
		LoadItems();
		SelectId(record.Id);
	}
}
//---------------------------------------------------------------------------
// Пока фокус в поле поиска, Enter и Del нужны самому полю — действия с этими
// клавишами выключены (выключенное действие не перехватывает свою клавишу).
void __fastcall TfmMain::actEditUpdate(TObject *Sender)
{
	actEdit->Enabled = CurrentIndex() >= 0 && ActiveControl != edSearch;
}
//---------------------------------------------------------------------------
// Удаляется одна текущая запись; курсор остаётся на той же позиции списка.
void __fastcall TfmMain::actDeleteExecute(TObject *Sender)
{
	const int index = CurrentIndex();
	if (index < 0)
		return;

	const TCoinRecord &r = FItems[index];
	String what = r.Denomination;
	if (r.Year != 0)
		what += L", " + YearText(r.Year, r.YearTo);
	if (!r.CatalogNumber.IsEmpty())
		what += L", " + r.CatalogNumber;
	if (!Confirm(Format(Tr(L"Main.Delete.Confirm"), ARRAYOFCONST((what))), StripHotkey(actDelete->Caption)))
		return;

	try
	{
		FRepository->Delete(r.Id);
	}
	catch (Exception &e)
	{
		Application->MessageBox((Tr(L"Main.Error.Delete") + L"\r\n\r\n" + e.Message).c_str(),
			StripHotkey(actDelete->Caption).c_str(), MB_OK | MB_ICONERROR);
	}
	LoadItems();
	SelectIndex(index);
}
//---------------------------------------------------------------------------
void __fastcall TfmMain::actDeleteUpdate(TObject *Sender)
{
	actDelete->Enabled = CurrentIndex() >= 0 && ActiveControl != edSearch;
}
//---------------------------------------------------------------------------
// Удалить отмеченные (задача 47b): подтверждение -> выгруженные на Numista: удалить и там / оставить /
// отмена -> копия базы -> Numista (ошибка — остановка; не удалённые там остаются и в программе) -> база.
void __fastcall TfmMain::actDeleteCheckedExecute(TObject *Sender)
{
	const String caption = StripHotkey(actDeleteChecked->Caption).Trim();
	const String nl = L"\r\n";
	std::vector<TCoinRecord> items;
	int swapItems = 0, uploaded = 0;
	for (size_t i = 0; i < FAll.size(); ++i)
		if (FChecked.count(FAll[i].Id))
		{
			items.push_back(FAll[i]);
			if (FAll[i].List == L"swap")
				++swapItems;
			if (FAll[i].NumistaItemId != 0)
				++uploaded;
		}
	if (items.empty())
		return;
	if (!Confirm(Format(Tr(L"Main.DeleteChecked.Confirm"), ARRAYOFCONST(((int)items.size(), swapItems))), caption))
		return;

	bool onNumista = false;
	if (uploaded > 0)
	{
		std::vector<String> buttons;
		buttons.push_back(Tr(L"Numista.Delete.Also"));
		buttons.push_back(Tr(L"Numista.Delete.Keep"));
		const int choice = AskChoice(caption, Format(Tr(L"Main.DeleteChecked.Numista"), ARRAYOFCONST((uploaded))), buttons, 1);
		if (choice < 0)
			return;
		onNumista = choice == 0;
		const int left = AppConfig().NumistaMonthlyQuota - TNumistaClient::RequestsThisMonth();
		if (onNumista && uploaded + 1 > left)
		{
			Application->MessageBox(Format(Tr(L"Numista.Items.Quota"), ARRAYOFCONST((uploaded + 1, left))).c_str(),
				caption.c_str(), MB_OK | MB_ICONWARNING);
			return;
		}
	}

	try
	{
		FDatabase->Backup(L"before-delete-" + FormatDateTime(L"yyyymmdd-hhnnss", Now()));
	}
	catch (Exception &e)
	{
		Application->MessageBox((Tr(L"Main.Error.Delete") + nl + nl + e.Message).c_str(), caption.c_str(), MB_OK | MB_ICONERROR);
		return;
	}

	// Numista: удалённые там — удаляются и в программе; ошибка — остальные выгруженные остаются.
	std::vector<int> ids;
	int deletedOnNumista = 0;
	String stopReason;
	std::unique_ptr<TNumistaClient> client;
	std::unique_ptr<TProgress> progress;
	if (onNumista)
	{
		client.reset(new TNumistaClient());
		progress.reset(new TProgress(this, caption, uploaded, client.get()));
	}
	int step = 0;
	for (size_t i = 0; i < items.size(); ++i)
	{
		const TCoinRecord &r = items[i];
		if (r.NumistaItemId != 0 && onNumista)
		{
			if (!stopReason.IsEmpty())
				continue;
			if (!progress->Step(step++, CoinText(r)))
			{
				stopReason = Tr(L"Progress.Stopped");
				continue;
			}
			try
			{
				if (deletedOnNumista == 0)
					client->Authorize();
				client->DeleteCollectedItem(r.NumistaItemId);
				++deletedOnNumista;
			}
			catch (Exception &e)
			{
				stopReason = e.Message;
				continue;
			}
		}
		ids.push_back(r.Id);
	}
	progress.reset();

	int coins = 0;
	try
	{
		coins = FRepository->DeleteItems(ids);
	}
	catch (Exception &e)
	{
		Application->MessageBox((Tr(L"Main.Error.Delete") + nl + nl + e.Message).c_str(), caption.c_str(), MB_OK | MB_ICONERROR);
		LoadItems();
		return;
	}
	for (size_t i = 0; i < ids.size(); ++i)
		FChecked.erase(ids[i]);
	LoadItems();

	String report = Format(Tr(L"Main.DeleteChecked.Done"), ARRAYOFCONST(((int)ids.size(), coins)));
	if (onNumista)
		report += nl + Format(Tr(L"Main.DeleteChecked.DoneNumista"), ARRAYOFCONST((deletedOnNumista)));
	if (!stopReason.IsEmpty())
		report += nl + nl + Format(Tr(L"Main.DeleteChecked.Kept"), ARRAYOFCONST(((int)(items.size() - ids.size()))))
			+ nl + stopReason;
	Application->MessageBox(report.c_str(), caption.c_str(), MB_OK | (stopReason.IsEmpty() ? MB_ICONINFORMATION : MB_ICONWARNING));
}
//---------------------------------------------------------------------------
void __fastcall TfmMain::actDeleteCheckedUpdate(TObject *Sender)
{
	actDeleteChecked->Enabled = !FChecked.empty();
}
//---------------------------------------------------------------------------
void __fastcall TfmMain::actNeedToReplaceExecute(TObject *Sender)
{
	ApplyFilter();	// флажок переключён AutoCheck до вызова
}
//---------------------------------------------------------------------------
// Reference -> Countries / Periods / Currencies: одна форма, своя вкладка.
// После изменений перечитать — страна могла переехать в другой узел дерева.
void __fastcall TfmMain::actReferenceExecute(TObject *Sender)
{
	const int tab = Sender == actPeriods ? 1 : (Sender == actCurrencies ? 2 : 0);
	if (TfmReference::Execute(this, FRepository->Lookups(), tab))
		LoadItems();
}
//---------------------------------------------------------------------------
// Страны без континента (задача 54) — обычно созданные импортом из Numista до 0.7.0 («United States»):
// континент и «існує» от страны с тем же кодом эмитента Numista, иначе той же ветки эмитентов (сначала
// существующие государства). Без запросов: issuers.json — из кэша. Страны не сливаются и не переименовываются.
void __fastcall TfmMain::actPlaceCountriesExecute(TObject *Sender)
{
	const String caption = StringReplace(StripHotkey(actPlaceCountries->Caption), L"...", L"", TReplaceFlags());
	TNumistaClient client;
	TNumistaMatcher matcher(client);
	matcher.LoadReferences();
	TLookupRepository &lookups = FRepository->Lookups();
	matcher.EnsureCountryIssuers(lookups);

	std::map<int, String> continentNames;
	const std::vector<TContinent> continents = lookups.Continents();
	for (size_t i = 0; i < continents.size(); ++i)
		continentNames[continents[i].Id] = continents[i].Name;

	const std::vector<TCountry> countries = lookups.Countries();
	std::vector<TCountry> changes;
	std::vector<String> lines;
	for (size_t i = 0; i < countries.size(); ++i)
	{
		const TCountry &country = countries[i];
		// Узел «Без континенту»: существующая страна верхнего уровня без континента.
		if (country.ContinentId != 0 || country.ParentId != 0 || !country.IsExist || country.NumistaIssuer.IsEmpty())
			continue;
		// Тот же эмитент у страны на континенте, иначе встроенная таблица, иначе та же ветка эмитентов.
		const TCountry *source = nullptr;
		for (size_t k = 0; !source && k < countries.size(); ++k)
			if (k != i && countries[k].ContinentId != 0 && SameText(countries[k].NumistaIssuer, country.NumistaIssuer))
				source = &countries[k];
		int continentId = source ? source->ContinentId : 0;
		bool isExist = source ? source->IsExist : true, territory = false;
		if (!source && !matcher.IssuerContinent(country.NumistaIssuer, continentId, isExist, territory))
		{
			for (int pass = 0; !source && pass < 2; ++pass)
				for (size_t k = 0; !source && k < countries.size(); ++k)
					if (k != i && countries[k].ContinentId != 0 && (pass == 1 || countries[k].IsExist)
						&& matcher.SameBranch(countries[k].NumistaIssuer, country.NumistaIssuer))
						source = &countries[k];
			if (!source)
				continue;
			continentId = source->ContinentId;
			isExist     = source->IsExist;
		}
		if (continentNames.find(continentId) == continentNames.end())
			continue;	// континент удалён из справочника
		TCountry changed = country;
		changed.ContinentId = continentId;
		changed.IsExist     = isExist;
		changes.push_back(changed);
		lines.push_back(country.Name + L" \u2192 " + continentNames[changed.ContinentId]
			+ (changed.IsExist ? String() : L" (" + Tr(L"Main.Tree.Extinct") + L")"));
	}
	if (changes.empty())
	{
		Application->MessageBox(Tr(L"PlaceCountries.Nothing").c_str(), caption.c_str(), MB_OK | MB_ICONINFORMATION);
		return;
	}

	const int cShown = 25;
	const String nl = L"\r\n";
	String text = Format(Tr(L"PlaceCountries.Confirm"), ARRAYOFCONST(((int)changes.size()))) + nl;
	for (size_t i = 0; i < lines.size() && i < (size_t)cShown; ++i)
		text += nl + lines[i];
	if (lines.size() > (size_t)cShown)
		text += nl + Format(Tr(L"PlaceCountries.More"), ARRAYOFCONST(((int)lines.size() - cShown)));
	std::vector<String> buttons;
	buttons.push_back(Format(Tr(L"PlaceCountries.Do"), ARRAYOFCONST(((int)changes.size()))));
	if (AskChoice(caption, text, buttons, 0) < 0)
		return;

	TDbTransaction tx(FDatabase->Connection());
	for (size_t i = 0; i < changes.size(); ++i)
		lookups.UpdateCountry(changes[i]);
	tx.Commit();
	LoadItems();
	Application->MessageBox(Format(Tr(L"PlaceCountries.Done"), ARRAYOFCONST(((int)changes.size()))).c_str(),
		caption.c_str(), MB_OK | MB_ICONINFORMATION);
}
//---------------------------------------------------------------------------
void __fastcall TfmMain::actNumistaSettingsExecute(TObject *Sender)
{
	TfmNumistaSettings::Execute(this);
	FPricesBlocked = false;	// валюта могла смениться
	LoadItems();	// цены (валюта, вкл/выкл) и колонка «Оцінка Numista» — задача 34
}
//---------------------------------------------------------------------------
// Оценка Numista для состояния монеты в валюте настроек (задача 34); 0 — нет выпуска / цены / оценки.
double TfmMain::NumistaPrice(const TCoinRecord &ARecord) const
{
	if (ARecord.NumistaIssueId == 0)
		return 0.0;
	std::map<int, TNumistaPrices>::const_iterator it = FPrices.find(ARecord.NumistaIssueId);
	return it == FPrices.end() ? 0.0 : it->second.ForCondition(ARecord.Condition);
}
//---------------------------------------------------------------------------
// «G 50 · F 180 · [VF 220] · XF 380 UAH (02.11.2026)» — состояние монеты в скобках.
String TfmMain::NumistaPricesText(const TCoinRecord &ARecord) const
{
	if (ARecord.NumistaIssueId == 0)
		return Tr(ARecord.NumistaTypeId == 0 ? L"Main.Details.PricesNoLink" : L"Main.Details.PricesNoIssue");
	std::map<int, TNumistaPrices>::const_iterator it = FPrices.find(ARecord.NumistaIssueId);
	if (it == FPrices.end())
		return Tr(L"Main.Details.PricesNotLoaded");
	const TNumistaPrices &p = it->second;
	const String date = FormatDateTime(L"dd.mm.yyyy", p.Updated);
	if (p.Empty())
		return Format(Tr(L"Main.Details.PricesNone"), ARRAYOFCONST((date)));
	const int own = TNumistaPrices::GradeIndex(ARecord.Condition);
	String text;
	for (int i = 0; i < TNumistaPrices::GradeCount; ++i)
	{
		if (p.Price[i] <= 0.0)
			continue;
		String part = TNumistaPrices::GradeCode(i).UpperCase() + L" " + FormatFloat(L"#,##0.##", p.Price[i]);
		if (i == own)
			part = L"[" + part + L"]";
		text += (text.IsEmpty() ? String() : String(L" \u00B7 ")) + part;
	}
	return text + L" " + p.Currency + L" (" + date + L")";
}
//---------------------------------------------------------------------------
// Загрузка цен Numista (getPrices, задача 34) для монет ACoins: 1 запрос на выпуск. Выпуск с ценой
// моложе PriceDays дней (AOne — с сегодняшней) не запрашивается. Монеты без выпуска пропускаются.
void TfmMain::LoadNumistaPrices(const std::vector<TCoinRecord> &ACoins, bool AOne)
{
	const String caption = StripHotkey((AOne ? actNumistaPricesOne : actNumistaPrices)->Caption);
	const String currency = AppConfig().NumistaPriceCurrency;
	const TDateTime freshFrom = Date() - (AOne ? 0 : AppConfig().NumistaPriceDays - 1);

	std::map<int, int> issueTypes;		// выпуск -> тип
	std::map<int, String> issueNames;	// выпуск -> монета для окна хода
	std::set<int> coins, noIssueCoins, freshIssues;
	for (size_t i = 0; i < ACoins.size(); ++i)
	{
		const TCoinRecord &r = ACoins[i];
		coins.insert(r.CoinId);
		if (r.NumistaIssueId == 0)
		{
			noIssueCoins.insert(r.CoinId);
			continue;
		}
		std::map<int, TNumistaPrices>::const_iterator p = FPrices.find(r.NumistaIssueId);
		if (p != FPrices.end() && p->second.Updated >= freshFrom)
		{
			freshIssues.insert(r.NumistaIssueId);
			continue;
		}
		issueTypes[r.NumistaIssueId] = r.NumistaTypeId;
		if (!issueNames.count(r.NumistaIssueId))
			issueNames[r.NumistaIssueId] = CoinText(r);
	}
	const int needed = (int)issueTypes.size();
	if (needed == 0)
	{
		if (!AOne)
			UncheckIssues(freshIssues);
		Application->MessageBox(Format(Tr(L"Numista.Prices.Nothing"), ARRAYOFCONST(((int)freshIssues.size(),
			(int)noIssueCoins.size()))).c_str(), caption.c_str(), MB_OK | MB_ICONINFORMATION);
		return;
	}
	const int left = AppConfig().NumistaMonthlyQuota - TNumistaClient::RequestsThisMonth();
	if (needed > left)
	{
		Application->MessageBox(Format(Tr(L"Numista.Prices.Quota"), ARRAYOFCONST((needed, left))).c_str(),
			caption.c_str(), MB_OK | MB_ICONWARNING);
		return;
	}
	const String nl = L"\r\n";
	if (!AOne && !Confirm(Tr(L"Numista.Prices.Confirm") + nl + nl
		+ Format(Tr(L"Numista.Prices.ConfirmCoins"), ARRAYOFCONST(((int)coins.size(), (int)(issueTypes.size() + freshIssues.size())))) + nl
		+ Format(Tr(L"Numista.Prices.ConfirmRequests"), ARRAYOFCONST((needed, (int)freshIssues.size()))) + nl
		+ Format(Tr(L"Numista.Prices.ConfirmNoIssue"), ARRAYOFCONST(((int)noIssueCoins.size()))) + nl
		+ Format(Tr(L"Numista.Prices.ConfirmCurrency"), ARRAYOFCONST((currency))) + nl + nl
		+ Format(Tr(L"Numista.Prices.ConfirmUsed"), ARRAYOFCONST((TNumistaClient::RequestsThisMonth(),
			AppConfig().NumistaMonthlyQuota))), caption))
		return;

	TNumistaClient client;
	TNumistaMatcher matcher(client);
	int loaded = 0, empty = 0, failed = 0, done = 0;
	std::set<int> doneIssues(freshIssues);	// цены есть — с этих монет отметка снимается
	String stopReason;
	std::unique_ptr<TProgress> progress;
	if (!AOne)
		progress.reset(new TProgress(this, caption, needed, &client));
	const TCursor saved = Screen->Cursor;
	if (AOne)
		Screen->Cursor = crHourGlass;
	for (std::map<int, int>::const_iterator it = issueTypes.begin(); it != issueTypes.end(); ++it, ++done)
	{
		if (progress && !progress->Step(done, issueNames[it->first]))
		{
			stopReason = Tr(L"Progress.Stopped");
			break;
		}
		try
		{
			const TNumistaPrices prices = matcher.LoadPrices(it->second, it->first, currency);
			FRepository->SaveNumistaPrices(prices);
			doneIssues.insert(it->first);
			if (prices.Empty())
				++empty;
			else
				++loaded;
		}
		catch (ENumistaError &e)
		{
			// 404 — выпуск удалён на Numista: дальше; 400 — валюта не принята, 429 и прочее — стоп.
			if (e.StatusCode == 404)
			{
				++failed;
				continue;
			}
			stopReason = e.StatusCode == 400 ? Format(Tr(L"Numista.Prices.BadCurrency"), ARRAYOFCONST((currency))) : e.Message;
			break;
		}
		catch (Exception &e)
		{
			stopReason = e.Message;
			break;
		}
	}
	progress.reset();
	Screen->Cursor = saved;

	// Отмеченные монеты с загруженными (и свежими) ценами — без отметки, как после автосвязи;
	// без выпуска, с ошибкой и не дошедшие из-за остановки — остаются отмеченными.
	if (!AOne)
		UncheckIssues(doneIssues);
	LoadItems();
	String report = Format(Tr(L"Numista.Prices.Done"), ARRAYOFCONST((loaded, empty, (int)freshIssues.size(),
		(int)noIssueCoins.size()))) + L"\r\n" + NumistaRequestsText(client.RequestsMade);
	if (failed > 0)
		report += L"\r\n" + Format(Tr(L"Numista.Prices.Failed"), ARRAYOFCONST((failed)));
	if (!stopReason.IsEmpty())
		report += L"\r\n\r\n" + stopReason;
	Application->MessageBox(report.c_str(), caption.c_str(),
		MB_OK | (stopReason.IsEmpty() ? MB_ICONINFORMATION : MB_ICONWARNING));
}
//---------------------------------------------------------------------------
void TfmMain::UncheckIssues(const std::set<int> &AIssues)
{
	for (size_t i = 0; i < FAll.size(); ++i)
		if (FAll[i].NumistaIssueId != 0 && AIssues.count(FAll[i].NumistaIssueId))
			FChecked.erase(FAll[i].Id);
	dgItems->Invalidate();
	UpdateStatus();
}
//---------------------------------------------------------------------------
// Numista → «Завантажити ціни Numista» (одна монета) / «Ціни Numista…» (отмеченные); задача 34.
void __fastcall TfmMain::actNumistaPricesExecute(TObject *Sender)
{
	if (Sender == actNumistaPricesOne)
	{
		const int index = CurrentIndex();
		if (index >= 0)
			LoadNumistaPrices(std::vector<TCoinRecord>(1, FItems[index]), true);
	}
	else
		LoadNumistaPrices(CheckedRecords(), false);
}
//---------------------------------------------------------------------------
// Numista → «Продажі на аукціонах» (задача 38): окно продаж выбранной монеты (getSalesRecords).
void __fastcall TfmMain::actNumistaSalesExecute(TObject *Sender)
{
	const int index = CurrentIndex();
	if (index < 0 || FItems[index].NumistaTypeId == 0)
		return;
	TNumistaClient client;
	TNumistaMatcher matcher(client);
	TfmNumistaSales::Execute(this, FItems[index], CoinText(FItems[index]), matcher, AppConfig().NumistaPriceCurrency);
	UpdateStatus();
}
//---------------------------------------------------------------------------
void __fastcall TfmMain::DetailPricesClick(TObject *Sender)
{
	if (actNumistaSales->Enabled)
		actNumistaSales->Execute();
}
//---------------------------------------------------------------------------
bool TfmMain::PricesWithDetails()
{
	return AppConfig().NumistaLoadPrices && AppConfig().NumistaPricesWithDetails;
}
//---------------------------------------------------------------------------
// Цена выпуска моложе PriceDays дней (в валюте настроек).
bool TfmMain::PriceFresh(int AIssueId) const
{
	std::map<int, TNumistaPrices>::const_iterator p = FPrices.find(AIssueId);
	return p != FPrices.end() && p->second.Updated >= Date() - (AppConfig().NumistaPriceDays - 1);
}
//---------------------------------------------------------------------------
// AForce — и свежую (Update catalogue data без кэша). 400 — валюта не принята: дальше не запрашивать;
// 404 — выпуска нет; эти ошибки — только без цены. 401, 429, сеть — исключение (операция останавливается).
bool TfmMain::PriceWithDetails(TNumistaMatcher &AMatcher, int ATypeId, int AIssueId, bool AForce)
{
	if (!PricesWithDetails() || FPricesBlocked || ATypeId == 0 || AIssueId == 0 || (!AForce && PriceFresh(AIssueId)))
		return false;
	try
	{
		const TNumistaPrices prices = AMatcher.LoadPrices(ATypeId, AIssueId, AppConfig().NumistaPriceCurrency);
		FRepository->SaveNumistaPrices(prices);
		FPrices[AIssueId] = prices;
		++FPricesLoaded;
		return true;
	}
	catch (ENumistaError &e)
	{
		if (e.StatusCode == 400)
			FPricesBlocked = true;
		else if (e.StatusCode != 404)
			throw;
	}
	return false;
}
//---------------------------------------------------------------------------
String TfmMain::PricesNote() const
{
	if (!PricesWithDetails())
		return String();
	String note = L"\r\n" + Format(Tr(L"Numista.Prices.Loaded"), ARRAYOFCONST((FPricesLoaded)));
	if (FPricesBlocked)
		note += L"\r\n" + Format(Tr(L"Numista.Prices.BadCurrency"), ARRAYOFCONST((AppConfig().NumistaPriceCurrency)));
	return note;
}
//---------------------------------------------------------------------------
// Коды эмитентов Numista по странам (после EnsureCountryIssuers).
std::map<String, String> TfmMain::NumistaIssuers()
{
	std::map<String, String> result;
	const std::vector<TCountry> countries = FRepository->Lookups().Countries();
	for (size_t i = 0; i < countries.size(); ++i)
		result[AnsiUpperCase(countries[i].Name)] = countries[i].NumistaIssuer;
	return result;
}
//---------------------------------------------------------------------------
String TfmMain::TitleExtra(const TCoinRecord &ARecord)
{
	return ARecord.Subject.Trim().IsEmpty() ? NumistaTitleExtra(ARecord.NumistaTitle) : String();
}
//---------------------------------------------------------------------------
String TfmMain::KnownNumistaTitle(int ATypeId) const
{
	for (size_t i = 0; ATypeId != 0 && i < FAll.size(); ++i)
		if (FAll[i].NumistaTypeId == ATypeId && !FAll[i].NumistaTitle.IsEmpty())
			return FAll[i].NumistaTitle;
	return String();
}
//---------------------------------------------------------------------------
String TfmMain::CoinText(const TCoinRecord &ARecord)
{
	String text = ARecord.Country + L", " + ARecord.Denomination;
	const String extra = TitleExtra(ARecord);	// задача 39
	if (!extra.IsEmpty())
		text += L" \u2014 " + extra;
	if (ARecord.Year != 0)
		text += L", " + YearText(ARecord.Year, ARecord.YearTo);
	if (!ARecord.Variety.IsEmpty())
		text += L" " + ARecord.Variety;
	if (!ARecord.CatalogNumber.IsEmpty())
		text += L", " + ARecord.CatalogNumber;
	return text;
}
//---------------------------------------------------------------------------
String TfmMain::NumistaRequestsText(int ASent) const
{
	return Format(Tr(L"Numista.Requests"), ARRAYOFCONST((ASent,
		TNumistaClient::RequestsThisMonth(), AppConfig().NumistaMonthlyQuota)));
}
//---------------------------------------------------------------------------
// Numista → Link manually: тип для текущей монеты (один результат — сразу,
// несколько — выбор), затем выпуск. Документация: searchTypes, getIssues
// (https://en.numista.com/api/doc/index.php).
void __fastcall TfmMain::actNumistaFindExecute(TObject *Sender)
{
	const int index = CurrentIndex();
	if (index < 0)
		return;
	const TCoinRecord coin = FItems[index];
	const String caption = StripHotkey(actNumistaFind->Caption);
	// Уже связана — замена связи только с подтверждением (задача 26).
	if (coin.NumistaTypeId != 0 && !Confirm(Format(Tr(L"Numista.Relink.Confirm"),
		ARRAYOFCONST((CoinText(coin), coin.NumistaTypeId))), caption))
		return;

	TNumistaClient client;
	TNumistaMatcher matcher(client);
	if (!matcher.LoadReferences())
	{
		Application->MessageBox(Tr(L"Numista.Error.NoLists").c_str(), caption.c_str(), MB_OK | MB_ICONWARNING);
		return;
	}

	String message;
	UINT icon = MB_ICONINFORMATION;
	try
	{
		std::vector<TNumistaType> types;
		std::map<int, String> titles;	// N# -> название Numista без пометок окна выбора (задача 39)
		String countryIssuer, periodIssuer;
		const TCursor saved = Screen->Cursor;
		Screen->Cursor = crHourGlass;
		try
		{
			matcher.EnsureCountryIssuers(FRepository->Lookups());
			countryIssuer = NumistaIssuers()[AnsiUpperCase(coin.Country)];
			periodIssuer = FRepository->Lookups().PeriodIssuers()[
				TLookupRepository::PeriodKey(coin.Country, coin.Period)];
			// Не связанная монета, у «соседа» с тем же номером тип подходит по году (задача 28a) —
			// окно выбора сразу с ним, без поиска.
			const int sameTypeId = coin.NumistaTypeId == 0 && coin.NumistaQuery.IsEmpty()
				? TypeBySameNumber(coin, NumberTypes(), matcher) : 0;
			TNumistaTypeInfo info;
			if (sameTypeId != 0 && FRepository->LoadNumistaType(sameTypeId, info))
			{
				TNumistaType same;
				same.Id         = info.Id;
				same.IssuerCode = info.IssuerCode;
				same.IssuerName = info.IssuerName;
				same.MinYear    = info.MinYear;
				same.MaxYear    = info.MaxYear;
				same.ByAutoQuery = true;	// только с подтверждением в окне выбора
				titles[same.Id] = info.Title;
				for (size_t i = 0; i < FAll.size(); ++i)
					if (FAll[i].NumistaTypeId == sameTypeId && NumberKey(FAll[i]) == NumberKey(coin))
					{
						same.Title = info.Title + L"  " + Format(Tr(L"NumistaChoose.SameNumber"),
							ARRAYOFCONST((YearText(FAll[i].Year, FAll[i].YearTo))));
						break;
					}
				types.push_back(same);
			}
			else
				types = matcher.Search(coin, periodIssuer.IsEmpty() ? countryIssuer : periodIssuer, countryIssuer, true);
		}
		__finally
		{
			Screen->Cursor = saved;
		}

		// Ручная связь — всегда через окно выбора (задача 36), и при одном найденном типе: фразу
		// поиска можно исправить и искать снова. Изменённая фраза сохраняется у монеты при Link.
		// Тип не по году монеты — с пометкой в названии (годы — красным в окне).
		for (TNumistaType &t : types)
		{
			if (!titles.count(t.Id))
				titles[t.Id] = t.Title;
			if (t.YearMismatch)
				t.Title += L"  " + Format(Tr(L"NumistaChoose.YearMismatch"), ARRAYOFCONST((coin.Year)));
		}
		const String autoQuery = TNumistaMatcher::AutoQuery(coin);
		const String startQuery = coin.NumistaQuery.IsEmpty() ? autoQuery : coin.NumistaQuery;
		String query = startQuery;
		int typeId = TfmNumistaChoose::Execute(this,
			Format(Tr(L"NumistaChoose.Found"), ARRAYOFCONST(((int)types.size(), CoinText(coin)))), types,
			matcher, query);
		// Выпуск не определился однозначно — выбор вручную (Cancel — только тип).
		int issueId = 0;
		if (typeId != 0)
		{
			issueId = matcher.FindIssue(typeId, coin);
			if (issueId == 0)
			{
				const std::vector<TNumistaIssue> issues = matcher.LoadIssues(typeId);
				if (!issues.empty())
					issueId = std::max(0, TfmNumistaIssue::Execute(this, CoinText(coin), typeId, coin.Year, issues, 0));
			}
		}
		// Перепривязка (задача 26): выгруженные экземпляры и фото старого типа — до сохранения связи;
		// отмена или ошибка запроса — связь не меняется.
		String relinkNote;
		if (typeId != 0 && !PrepareRelink(client, coin, typeId, issueId, caption, relinkNote))
			typeId = 0;
		if (typeId != 0 && query != startQuery)
			FRepository->SetCoinQuery(coin.CoinId, query == autoQuery ? String() : query);
		// Выбран из нового поиска в окне — его результаты (из кэша) для названия и эмитента в итоге.
		if (typeId != 0 && std::none_of(types.begin(), types.end(),
			[typeId](const TNumistaType &t) { return t.Id == typeId; }))
			types = matcher.SearchPhrase(query);

		if (typeId == 0)
			message = Tr(L"Numista.Find.Cancelled");
		else
		{
			TNumistaType chosen;
			for (size_t i = 0; i < types.size(); ++i)
				if (types[i].Id == typeId)
					chosen = types[i];
			FRepository->SetCoinNumista(coin.CoinId, typeId, issueId, titles.count(typeId) ? titles[typeId] : chosen.Title);
			if (issueId != 0)
				StoreIssues(*FRepository, matcher, typeId);
			message = Format(Tr(L"Numista.Find.Linked"), ARRAYOFCONST((typeId, chosen.Title))) + L"\r\n"
				+ (issueId != 0 ? Tr(L"Numista.Find.IssueFound") : Tr(L"Numista.Find.IssueNotFound"));
			if (!relinkNote.IsEmpty())
				message += L"\r\n" + relinkNote;
			// Эмитент вне ветки страны — запомнить для периода: следующие монеты периода
			// найдутся сразу, в том числе автосвязью (задача 15a).
			if (!chosen.IssuerCode.IsEmpty() && !matcher.SameBranch(chosen.IssuerCode, countryIssuer)
				&& !matcher.SameBranch(chosen.IssuerCode, periodIssuer))
			{
				FRepository->Lookups().SetPeriodIssuer(coin.Country, coin.Period, chosen.IssuerCode);
				message += L"\r\n" + Format(Tr(L"Numista.Find.PeriodIssuer"), ARRAYOFCONST((chosen.IssuerName,
					coin.Period.IsEmpty() ? coin.Country : coin.Period)));
			}
			// Характеристики типа сразу (getType, задача 13d): связь уже сохранена,
			// ошибка здесь — только примечание в итоге.
			FPricesLoaded = 0;
			try
			{
				const TNumistaTypeInfo type = matcher.LoadType(typeId);
				FRepository->SaveNumistaType(type);
				message += L"\r\n" + Tr(L"Numista.Find.TypeLoaded");
				// Фото типа из Numista (задача 17b): только для сторон, где фото типа нет.
				int failed = 0;
				const int photos = DownloadTypePhotos(client, type, coin.CoinId, false, failed);
				if (photos > 0)
					message += L"\r\n" + Format(Tr(L"Numista.Photos.Loaded"), ARRAYOFCONST((photos)));
				if (failed > 0)
					message += L"\r\n" + Format(Tr(L"Numista.Photos.Failed"), ARRAYOFCONST((failed)));
				// Цена выпуска (задача 34a), если цены — вместе с характеристиками.
				PriceWithDetails(matcher, typeId, issueId);
			}
			catch (Exception &e)
			{
				message += L"\r\n" + Tr(L"Numista.Find.TypeFailed") + L" " + e.Message;
			}
			// Монеты того же номера других лет — связать тоже (задача 28a).
			try
			{
				OfferSameNumber(client, matcher, coin, typeId, caption, message);
			}
			catch (Exception &e)
			{
				message += L"\r\n\r\n" + Tr(L"Numista.Match.Stopped") + L" " + e.Message;
				icon = MB_ICONWARNING;
			}
			message += PricesNote();
		}
	}
	catch (Exception &e)
	{
		message = e.Message;
		icon = MB_ICONERROR;
	}

	LoadItems();
	Application->MessageBox((message + L"\r\n\r\n" + NumistaRequestsText(client.RequestsMade)).c_str(),
		caption.c_str(), MB_OK | icon);
}
//---------------------------------------------------------------------------
// Choose issue: выпуск для монеты, уже связанной с типом (getIssues; из кэша —
// без запросов). Type only — снять выпуск, оставить тип.
void __fastcall TfmMain::actNumistaIssueExecute(TObject *Sender)
{
	const int index = CurrentIndex();
	if (index < 0 || FItems[index].NumistaTypeId == 0)
		return;
	const TCoinRecord coin = FItems[index];
	const String caption = StripHotkey(actNumistaIssue->Caption);

	TNumistaClient client;
	TNumistaMatcher matcher(client);
	try
	{
		std::vector<TNumistaIssue> issues;
		const TCursor saved = Screen->Cursor;
		Screen->Cursor = crHourGlass;
		try
		{
			issues = matcher.LoadIssues(coin.NumistaTypeId);
		}
		__finally
		{
			Screen->Cursor = saved;
		}
		if (issues.empty())
		{
			Application->MessageBox((Tr(L"Numista.Issue.None") + L"\r\n\r\n" + NumistaRequestsText(client.RequestsMade)).c_str(),
				caption.c_str(), MB_OK | MB_ICONINFORMATION);
			return;
		}
		const int issueId = TfmNumistaIssue::Execute(this, CoinText(coin), coin.NumistaTypeId, coin.Year,
			issues, coin.NumistaIssueId);
		if (issueId < 0)
			return;
		FRepository->SetCoinNumista(coin.CoinId, coin.NumistaTypeId, issueId);
		FRepository->SaveNumistaIssues(coin.NumistaTypeId, issues);
		// Цена выбранного выпуска (задача 34a) — 1 запрос, если цены вместе с характеристиками.
		Screen->Cursor = crHourGlass;	// saved — курсор до загрузки выпусков (выше)
		try
		{
			PriceWithDetails(matcher, coin.NumistaTypeId, issueId);
		}
		__finally
		{
			Screen->Cursor = saved;
		}
	}
	catch (Exception &e)
	{
		Application->MessageBox((e.Message + L"\r\n\r\n" + NumistaRequestsText(client.RequestsMade)).c_str(),
			caption.c_str(), MB_OK | MB_ICONERROR);
		return;
	}
	LoadItems();
}
//---------------------------------------------------------------------------
// Auto-link checked: отмеченные монеты без N# и с номером KM / Y / C; связывается
// только однозначный результат. Больше 10 монет — подтверждение с оценкой запросов;
// остановка на ошибке (429). Со связанных монет флажок снимается.
void __fastcall TfmMain::actNumistaCheckExecute(TObject *Sender)
{
	const String caption = StripHotkey(Tr(L"Main.Numista.CheckTitle"));
	TNumistaClient client;
	TNumistaMatcher matcher(client);
	if (!matcher.LoadReferences())
	{
		Application->MessageBox(Tr(L"Numista.Error.NoLists").c_str(), caption.c_str(), MB_OK | MB_ICONWARNING);
		return;
	}

	// Кандидаты — по одной записи на монету (экземпляры одной монеты — один тип).
	// Уже связанные — пропускаются без запросов. С номером KM / Y / C — поиск по номеру;
	// со своей фразой — по ней; UC# / без номера — по автофразе (задача 25).
	std::vector<TCoinRecord> coins;
	std::set<int> seen, linkedBefore, byPhrase, byAutoQuery;
	for (size_t i = 0; i < FAll.size(); ++i)
	{
		const TCoinRecord &r = FAll[i];
		if (!FChecked.count(r.Id))
			continue;
		if (r.NumistaTypeId != 0)
		{
			linkedBefore.insert(r.CoinId);
			continue;
		}
		if (!seen.insert(r.CoinId).second)
			continue;
		coins.push_back(r);
		int catalogueId = 0;
		String number;
		if (!r.NumistaQuery.IsEmpty())
			byPhrase.insert(r.CoinId);
		else if (!matcher.ParseCatalogNumber(r.CatalogNumber, catalogueId, number))
		{
			byPhrase.insert(r.CoinId);
			byAutoQuery.insert(r.CoinId);
		}
	}
	const String skipped = Format(Tr(L"Numista.Check.AlreadyLinked"), ARRAYOFCONST(((int)linkedBefore.size())));
	if (coins.empty())
	{
		Application->MessageBox((Tr(L"Numista.Check.Nothing") + L"\r\n\r\n" + skipped).c_str(), caption.c_str(),
			MB_OK | MB_ICONINFORMATION);
		return;
	}

	// Связанные монеты по стране и номеру (задача 28): тип для монет того же номера других лет.
	std::map<String, std::set<int> > numberTypes = NumberTypes();
	matcher.EnsureCountryIssuers(FRepository->Lookups());
	std::map<String, String> issuers = NumistaIssuers();
	std::map<String, String> periodIssuers = FRepository->Lookups().PeriodIssuers();

	// Оценка запросов с учётом кэша (задача 28): поиск, выпуски (getIssues) и характеристики
	// (getType) — 0, если ответ уже в кэше, тот же запрос будет у монеты раньше в этом запуске
	// или тип берётся от монеты с тем же номером. Остальное — 2 на монету (+1 характеристики).
	int estimate = 0, estimateDetails = 0;
	{
		std::set<String> plannedKeys, plannedPaths;
		std::set<int> plannedTypes;
		auto typeCost = [&](int ATypeId)
		{
			if (!plannedTypes.insert(ATypeId).second)
				return;
			if (!TNumistaClient::IsCached(TNumistaMatcher::IssuesPath(ATypeId)))
				++estimate;
			if (!TNumistaClient::IsCached(TNumistaMatcher::TypePath(ATypeId)))
				++estimateDetails;
		};
		for (size_t i = 0; i < coins.size(); ++i)
		{
			const TCoinRecord &coin = coins[i];
			const String key = coin.NumistaQuery.IsEmpty() && coin.Year != 0 ? NumberKey(coin) : String();
			if (!key.IsEmpty() && (numberTypes.count(key) || plannedKeys.count(key)))
			{
				if (numberTypes.count(key))
					for (int typeId : numberTypes[key])
						typeCost(typeId);
				continue;
			}
			if (!key.IsEmpty())
				plannedKeys.insert(key);
			const String countryIssuer = issuers[AnsiUpperCase(coin.Country)];
			const String periodIssuer = periodIssuers[TLookupRepository::PeriodKey(coin.Country, coin.Period)];
			const String path = matcher.FirstSearchPath(coin, periodIssuer.IsEmpty() ? countryIssuer : periodIssuer,
				byAutoQuery.count(coin.CoinId) > 0);
			if (!plannedPaths.insert(path).second)
				continue;
			std::vector<TNumistaType> cached;
			if (!matcher.CachedTypes(path, cached))
			{
				estimate += 2;
				++estimateDetails;
			}
			else if (cached.size() == 1)
				typeCost(cached[0].Id);
			else if (cached.empty() && !byPhrase.count(coin.CoinId))
				++estimate;	// повтор поиска с годом (задача 15a)
		}
	}

	// Подтверждение с оценкой запросов и флажком «характеристики и фото сразу» (getType;
	// задача 17c). Флажок запоминается в ini.
	const int count = (int)coins.size();
	bool details = AppConfig().NumistaAutoLinkDetails;
	{
		std::unique_ptr<TTaskDialog> dialog(new TTaskDialog(nullptr));
		dialog->Caption = caption;
		dialog->Title   = caption;
		dialog->MainIcon = tdiInformation;
		dialog->CommonButtons = TTaskDialogCommonButtons() << tcbOk << tcbCancel;
		dialog->DefaultButton = tcbOk;
		dialog->Text = Format(Tr(L"Numista.Check.Confirm"), ARRAYOFCONST((count + (int)linkedBefore.size()))) + L"\r\n"
			+ Format(Tr(L"Numista.Check.ByNumber"), ARRAYOFCONST((count - (int)byPhrase.size()))) + L"\r\n"
			+ Format(Tr(L"Numista.Check.ByPhrase"), ARRAYOFCONST(((int)byPhrase.size()))) + L"\r\n"
			+ Format(Tr(L"Numista.Check.Linked"), ARRAYOFCONST(((int)linkedBefore.size()))) + L"\r\n\r\n"
			+ Format(Tr(L"Numista.Check.Requests"), ARRAYOFCONST((estimate, std::max(0, count * 2 - estimate),
				TNumistaClient::RequestsThisMonth(), AppConfig().NumistaMonthlyQuota)));
		// Что загрузить вместе со связью (задача 34a): лишь связь / + характеристики (и фото) /
		// + цены — те же настройки, что на вкладке «Що завантажувати з Numista»; цены — только
		// если включены там. Цена — до 1 запроса на связанную монету с выпуском.
		const String what = Tr(AppConfig().NumistaLoadTypePhotos ? L"Numista.Check.WhatDetailsPhotos"
			: L"Numista.Check.WhatDetails");
		const bool pricesOn = AppConfig().NumistaLoadPrices;
		dialog->Text = dialog->Text + L"\r\n\r\n" + Tr(L"Numista.Check.LoadTitle");
		TTaskDialogBaseButtonItem *onlyLink = dialog->RadioButtons->Add();
		onlyLink->Caption = Tr(L"Numista.Check.LoadNothing");
		TTaskDialogBaseButtonItem *withDetails = dialog->RadioButtons->Add();
		withDetails->Caption = Format(Tr(L"Numista.Check.LoadDetails"), ARRAYOFCONST((what, estimateDetails)));
		TTaskDialogBaseButtonItem *withPrices = nullptr;
		if (pricesOn)
		{
			withPrices = dialog->RadioButtons->Add();
			withPrices->Caption = Format(Tr(L"Numista.Check.LoadPrices"), ARRAYOFCONST((what, estimateDetails, count)));
		}
		TTaskDialogBaseButtonItem *current = !details ? onlyLink
			: (withPrices && AppConfig().NumistaPricesWithDetails ? withPrices : withDetails);
		current->Default = true;
		if (!dialog->Execute(Handle) || dialog->ModalResult != mrOk)
			return;
		const int chosen = dialog->RadioButton ? dialog->RadioButton->Index : current->Index;
		details = chosen != onlyLink->Index;
		const bool prices = withPrices && chosen == withPrices->Index;
		TAppConfig &config = AppConfig();
		if (details != config.NumistaAutoLinkDetails || (pricesOn && details && prices != config.NumistaPricesWithDetails))
		{
			config.NumistaAutoLinkDetails = details;
			if (pricesOn && details)
				config.NumistaPricesWithDetails = prices;
			config.Save();
		}
	}
	// Не больше 4 запросов на монету: поиск с годом, без года, без issuer (задача 35), выпуски
	// (своя фраза и автофраза — 1 поиск); с характеристиками — ещё getType, с ценами — getPrices.
	client.RequestBudget = count * (details ? (PricesWithDetails() ? 6 : 5) : 4);
	FPricesLoaded = 0;

	int linked = 0, withIssue = 0, ambiguous = 0, notFound = 0, otherIssuer = 0, processed = 0;
	int linkedByPhrase = 0, linkedBySame = 0, phraseCheck = 0, yearMismatch = 0;
	int typesLoaded = 0, typesFailed = 0, photos = 0, photosFailed = 0;
	std::set<int> linkedCoins;
	std::map<int, String> runTitles;	// N# -> название Numista, связанные в этом запуске
	String stopReason;
	std::unique_ptr<TProgress> progress(new TProgress(this, caption, count, &client));
	try
	{
		for (size_t i = 0; i < coins.size() && stopReason.IsEmpty(); ++i)
		{
			const TCoinRecord &coin = coins[i];
			if (!progress->Step((int)i, CoinText(coin)))
			{
				stopReason = Tr(L"Progress.Stopped");
				break;
			}
			try
			{
				const String countryIssuer = issuers[AnsiUpperCase(coin.Country)];
				const String periodIssuer = periodIssuers[TLookupRepository::PeriodKey(coin.Country, coin.Period)];
				const String issuer = periodIssuer.IsEmpty() ? countryIssuer : periodIssuer;
				// Тип от монеты с тем же номером (задача 28) — без поиска; иначе поиск.
				const String key = coin.NumistaQuery.IsEmpty() ? NumberKey(coin) : String();
				const int sameTypeId = key.IsEmpty() ? 0 : TypeBySameNumber(coin, numberTypes, matcher);
				const bool autoQuery = sameTypeId == 0 && byAutoQuery.count(coin.CoinId) > 0;
				int phraseFound = 0;
				std::vector<TNumistaType> types;
				if (sameTypeId != 0)
				{
					types.push_back(TNumistaType());
					types[0].Id = sameTypeId;
				}
				else if (autoQuery)
					types = matcher.SearchAutoQuery(coin, issuer, countryIssuer, phraseFound);
				else
					types = matcher.Search(coin, issuer, countryIssuer);
				if (autoQuery && types.size() != 1)
				{
					if (phraseFound == 0)
						++notFound;
					else
						++phraseCheck;	// нашлось, но не однозначно — только вручную
				}
				else if (types.size() == 1 && types[0].OtherIssuer)
					++otherIssuer;	// другой эмитент — только вручную, с подтверждением
				else if (types.size() == 1 && types[0].YearMismatch)
					++yearMismatch;	// годы типа не те (задача 36) — только вручную
				else if (types.size() == 1)
				{
					int issueId = 0;
					try
					{
						issueId = matcher.FindIssue(types[0].Id, coin);
					}
					catch (ENumistaError &e)
					{
						stopReason = e.Message;	// тип найден — сохраняем без выпуска и останавливаемся
					}
					// Название (задача 39): из ответа поиска; тип соседа с тем же номером — уже известное.
					String title = types[0].Title;
					if (title.IsEmpty())
						title = runTitles.count(types[0].Id) ? runTitles[types[0].Id] : KnownNumistaTitle(types[0].Id);
					runTitles[types[0].Id] = title;
					FRepository->SetCoinNumista(coin.CoinId, types[0].Id, issueId, title);
					if (issueId != 0)
						StoreIssues(*FRepository, matcher, types[0].Id);
					linkedCoins.insert(coin.CoinId);
					if (!key.IsEmpty())
						numberTypes[key].insert(types[0].Id);	// для следующих монет этого номера
					++linked;
					if (sameTypeId != 0)
						++linkedBySame;
					else if (byPhrase.count(coin.CoinId))
						++linkedByPhrase;
					if (issueId != 0)
						++withIssue;
					// Характеристики и фото типа сразу (getType из кэша или 1 запрос; фото квоту
					// не тратят). Ошибка — счётчик в итоге, связь сохранена.
					if (details && stopReason.IsEmpty())
					{
						try
						{
							const TNumistaTypeInfo info = matcher.LoadType(types[0].Id);
							FRepository->SaveNumistaType(info);
							++typesLoaded;
							photos += DownloadTypePhotos(client, info, coin.CoinId, false, photosFailed);
						}
						catch (Exception &)
						{
							++typesFailed;
						}
						PriceWithDetails(matcher, types[0].Id, issueId);	// задача 34a; 429 — стоп ниже

					}
				}
				else if (types.size() > 1)
					++ambiguous;
				else
					++notFound;
				++processed;
			}
			catch (ENumistaError &e)
			{
				stopReason = e.Message;
			}
		}
	}
	catch (Exception &e)
	{
		stopReason = e.Message;
	}
	progress.reset();

	// Со связанных монет флажок снимается (со всех её экземпляров).
	for (size_t i = 0; i < FAll.size(); ++i)
		if (linkedCoins.count(FAll[i].CoinId))
			FChecked.erase(FAll[i].Id);
	LoadItems();	// и строка состояния
	String report = Format(Tr(L"Numista.Match.Linked"), ARRAYOFCONST((linked, withIssue))) + L"\r\n"
		+ Format(Tr(L"Numista.Match.LinkedSplit"), ARRAYOFCONST((linked - linkedByPhrase - linkedBySame, linkedByPhrase,
			linkedBySame))) + L"\r\n"
		+ Format(Tr(L"Numista.Match.Ambiguous"), ARRAYOFCONST((ambiguous))) + L"\r\n"
		+ Format(Tr(L"Numista.Match.PhraseCheck"), ARRAYOFCONST((phraseCheck))) + L"\r\n"
		+ Format(Tr(L"Numista.Match.YearMismatch"), ARRAYOFCONST((yearMismatch))) + L"\r\n"
		+ Format(Tr(L"Numista.Match.NotFound"), ARRAYOFCONST((notFound))) + L"\r\n"
		+ Format(Tr(L"Numista.Match.OtherIssuer"), ARRAYOFCONST((otherIssuer))) + L"\r\n"
		+ Format(Tr(L"Numista.Match.NotProcessed"), ARRAYOFCONST(((int)coins.size() - processed))) + L"\r\n"
		+ skipped;
	if (details)
	{
		report += L"\r\n\r\n" + Format(Tr(L"Numista.Match.Details"), ARRAYOFCONST((typesLoaded)))
			+ L"\r\n" + Format(Tr(L"Numista.Photos.Loaded"), ARRAYOFCONST((photos)));
		if (typesFailed > 0)
			report += L"\r\n" + Format(Tr(L"Numista.Match.DetailsFailed"), ARRAYOFCONST((typesFailed)));
		if (photosFailed > 0)
			report += L"\r\n" + Format(Tr(L"Numista.Photos.Failed"), ARRAYOFCONST((photosFailed)));
		report += PricesNote();
	}
	if (!stopReason.IsEmpty())
		report += L"\r\n\r\n" + Tr(L"Numista.Match.Stopped") + L" " + stopReason;
	Application->MessageBox((report + L"\r\n\r\n" + NumistaRequestsText(client.RequestsMade)).c_str(),
		caption.c_str(), MB_OK | (stopReason.IsEmpty() ? MB_ICONINFORMATION : MB_ICONWARNING));
}
//---------------------------------------------------------------------------
std::map<String, std::set<int> > TfmMain::NumberTypes() const
{
	std::map<String, std::set<int> > result;
	for (size_t i = 0; i < FAll.size(); ++i)
		if (FAll[i].NumistaTypeId != 0 && !NumberKey(FAll[i]).IsEmpty())
			result[NumberKey(FAll[i])].insert(FAll[i].NumistaTypeId);
	return result;
}
//---------------------------------------------------------------------------
void TfmMain::OfferSameNumber(TNumistaClient &AClient, TNumistaMatcher &AMatcher, const TCoinRecord &ACoin,
	int ATypeId, const String &ACaption, String &AMessage)
{
	const String key = NumberKey(ACoin);
	if (key.IsEmpty())
		return;
	// FAll ещё без новой связи монеты ACoin — тип добавляется вручную.
	std::map<String, std::set<int> > numberTypes = NumberTypes();
	numberTypes[key].insert(ATypeId);

	std::vector<TCoinRecord> coins;
	std::set<int> seen;
	for (size_t i = 0; i < FAll.size(); ++i)
	{
		const TCoinRecord &r = FAll[i];
		if (r.CoinId == ACoin.CoinId || r.NumistaTypeId != 0 || !r.NumistaQuery.IsEmpty() || NumberKey(r) != key
			|| !seen.insert(r.CoinId).second)
			continue;
		if (TypeBySameNumber(r, numberTypes, AMatcher) == ATypeId)
			coins.push_back(r);
	}
	if (coins.empty())
		return;

	std::sort(coins.begin(), coins.end(),
		[](const TCoinRecord &A, const TCoinRecord &B) { return A.Year < B.Year; });
	String years;
	for (size_t i = 0; i < coins.size() && i < 10; ++i)
		years += (i == 0 ? String() : String(L", ")) + YearText(coins[i].Year, coins[i].YearTo);
	if (coins.size() > 10)
		years += L", \u2026";
	const TNumistaTypeInfo type = AMatcher.LoadType(ATypeId);	// из кэша: только что загружен
	const String question = Format(Tr(L"Numista.Same.Offer"), ARRAYOFCONST(((int)coins.size(),
		ACoin.CatalogNumber.Trim(), years, YearText(type.MinYear, type.MaxYear == type.MinYear ? 0 : type.MaxYear),
		ATypeId)));
	if (Application->MessageBox(question.c_str(), ACaption.c_str(), MB_YESNO | MB_ICONQUESTION) != IDYES)
		return;

	int linked = 0, withIssue = 0, photosFailed = 0;
	for (size_t i = 0; i < coins.size(); ++i)
	{
		const int issueId = AMatcher.FindIssue(ATypeId, coins[i]);
		FRepository->SetCoinNumista(coins[i].CoinId, ATypeId, issueId, type.Title);
		++linked;
		if (issueId != 0)
			++withIssue;
		DownloadTypePhotos(AClient, type, coins[i].CoinId, false, photosFailed);
		PriceWithDetails(AMatcher, ATypeId, issueId);	// задача 34a
	}
	StoreIssues(*FRepository, AMatcher, ATypeId);
	AMessage += L"\r\n\r\n" + Format(Tr(L"Numista.Same.Linked"), ARRAYOFCONST((linked, withIssue)));
	if (photosFailed > 0)
		AMessage += L"\r\n" + Format(Tr(L"Numista.Photos.Failed"), ARRAYOFCONST((photosFailed)));
}
//---------------------------------------------------------------------------
// Годы типа — из numista_types; не загружены — getType (с кэшем) и сохранить.
int TfmMain::TypeBySameNumber(const TCoinRecord &ACoin, const std::map<String, std::set<int> > &ANumberTypes,
	TNumistaMatcher &AMatcher)
{
	const std::map<String, std::set<int> >::const_iterator found = ANumberTypes.find(NumberKey(ACoin));
	if (found == ANumberTypes.end() || ACoin.Year == 0)
		return 0;
	int result = 0, fits = 0;
	for (int typeId : found->second)
	{
		TNumistaTypeInfo info;
		if (!FRepository->LoadNumistaType(typeId, info) || info.MinYear == 0)
		{
			info = AMatcher.LoadType(typeId);
			FRepository->SaveNumistaType(info);
		}
		const int maxYear = info.MaxYear != 0 ? info.MaxYear : info.MinYear;
		if (info.MinYear != 0 && info.MinYear <= ACoin.Year && ACoin.Year <= maxYear)
		{
			result = typeId;
			++fits;
		}
	}
	return fits == 1 ? result : 0;
}
//---------------------------------------------------------------------------
// Отвязать от Numista (задача 26): эта монета или отмеченные связанные. Снимаются тип и
// выпуск монеты, фото типа из Numista и (флажок) своя фраза поиска; свои фото, индекс
// редкости, кэш и характеристики типа остаются. Выгруженные экземпляры (все экземпляры
// монеты) — по выбору: удалить из коллекции на Numista (deleteCollectedItem) или оставить там.
// Ошибка запроса — монета остаётся связанной, остановка.
void __fastcall TfmMain::actNumistaUnlinkExecute(TObject *Sender)
{
	const bool one = Sender == actNumistaUnlinkOne;
	const String caption = Tr(L"Main.Numista.UnlinkTitle");
	std::set<int> coinIds;
	if (one)
	{
		const int index = CurrentIndex();
		if (index >= 0 && FItems[index].NumistaTypeId != 0)
			coinIds.insert(FItems[index].CoinId);
	}
	else
		for (size_t i = 0; i < FAll.size(); ++i)
			if (FChecked.count(FAll[i].Id) && FAll[i].NumistaTypeId != 0)
				coinIds.insert(FAll[i].CoinId);
	if (coinIds.empty())
		return;

	std::vector<TCoinRecord> coins, uploaded;
	std::set<int> seen;
	for (size_t i = 0; i < FAll.size(); ++i)
	{
		const TCoinRecord &r = FAll[i];
		if (!coinIds.count(r.CoinId))
			continue;
		if (seen.insert(r.CoinId).second)
			coins.push_back(r);
		if (r.NumistaItemId != 0)
			uploaded.push_back(r);
	}

	const String text = (coins.size() == 1
		? Format(Tr(L"Numista.Unlink.ConfirmOne"), ARRAYOFCONST((CoinText(coins[0]), coins[0].NumistaTypeId)))
		: Format(Tr(L"Numista.Unlink.Confirm"), ARRAYOFCONST(((int)coins.size()))))
		+ L"\r\n\r\n" + Tr(L"Numista.Unlink.Note");
	TNumistaItemAction action = niaKeep;
	bool clearQuery = true;
	if (!AskNumistaItems(caption, text, uploaded, false, action, &clearQuery))
		return;

	TNumistaClient client;
	int unlinked = 0, items = 0;
	String stopReason;
	std::unique_ptr<TProgress> progress(new TProgress(this, caption, (int)coins.size(), &client));
	try
	{
		if (action != niaKeep)
			client.Authorize();
		for (size_t i = 0; i < coins.size(); ++i)
		{
			if (!progress->Step((int)i, CoinText(coins[i])))
			{
				stopReason = Tr(L"Progress.Stopped");
				break;
			}
			items += ApplyNumistaItems(client, uploaded, coins[i].CoinId, action, 0, 0);
			RemoveNumistaPhotos(coins[i].CoinId);
			FRepository->SetCoinNumista(coins[i].CoinId, 0, 0);
			if (clearQuery)
				FRepository->SetCoinQuery(coins[i].CoinId, String());
			++unlinked;
		}
	}
	catch (Exception &e)
	{
		stopReason = e.Message;
	}
	progress.reset();
	LoadItems();

	String report = Format(Tr(L"Numista.Unlink.Done"), ARRAYOFCONST((unlinked)));
	if (action == niaDelete)
		report += L"\r\n" + Format(Tr(L"Numista.Items.Deleted"), ARRAYOFCONST((items)));
	if (!stopReason.IsEmpty())
		report += L"\r\n\r\n" + Tr(L"Numista.Match.Stopped") + L" " + stopReason;
	if (client.RequestsMade > 0)
		report += L"\r\n\r\n" + NumistaRequestsText(client.RequestsMade);
	Application->MessageBox(report.c_str(), caption.c_str(),
		MB_OK | (stopReason.IsEmpty() ? MB_ICONINFORMATION : MB_ICONWARNING));
}
//---------------------------------------------------------------------------
bool TfmMain::AskNumistaItems(const String &ACaption, const String &AText, const std::vector<TCoinRecord> &AUploaded,
	bool AAllowFix, TNumistaItemAction &AAction, bool *AClearQuery)
{
	const int count = (int)AUploaded.size();
	std::vector<TNumistaItemAction> actions;
	std::unique_ptr<TTaskDialog> dialog(new TTaskDialog(nullptr));
	dialog->Caption = ACaption;
	dialog->Title   = ACaption;
	dialog->MainIcon = tdiWarning;
	dialog->CommonButtons = TTaskDialogCommonButtons() << tcbOk << tcbCancel;
	dialog->DefaultButton = tcbOk;
	dialog->Text = AText;
	if (count > 0)
	{
		dialog->Text = dialog->Text + L"\r\n\r\n" + Format(Tr(L"Numista.Items.Uploaded"), ARRAYOFCONST((count)));
		auto add = [&](const String &ACaptionText, TNumistaItemAction AItemAction, bool ADefault)
		{
			TTaskDialogBaseButtonItem *button = dialog->RadioButtons->Add();
			button->Caption = ACaptionText;
			button->Default = ADefault;
			actions.push_back(AItemAction);
		};
		if (AAllowFix)
			add(Format(Tr(L"Numista.Items.Fix"), ARRAYOFCONST((count))), niaFix, true);
		add(Format(Tr(L"Numista.Items.Delete"), ARRAYOFCONST((count))), niaDelete, false);
		add(Tr(L"Numista.Items.Keep"), niaKeep, !AAllowFix);
	}
	if (AClearQuery)
	{
		dialog->VerificationText = Tr(L"Numista.Unlink.ClearQuery");
		if (*AClearQuery)
			dialog->Flags = dialog->Flags << tfVerificationFlagChecked;
	}
	if (!dialog->Execute(Handle) || dialog->ModalResult != mrOk)
		return false;
	AAction = niaKeep;
	if (count > 0 && dialog->RadioButton)
		AAction = actions[dialog->RadioButton->Index];
	if (AClearQuery)
		*AClearQuery = dialog->Flags.Contains(tfVerificationFlagChecked);

	if (AAction == niaKeep)
		return true;
	// Экземпляры, импортированные из Numista (задача 20), есть только там.
	const int fromNumista = (int)std::count_if(AUploaded.begin(), AUploaded.end(),
		[](const TCoinRecord &r) { return SameText(r.Origin, L"numista"); });
	if (AAction == niaDelete && fromNumista > 0
		&& Application->MessageBox(Format(Tr(L"Numista.Items.FromNumista"), ARRAYOFCONST((fromNumista))).c_str(),
			ACaption.c_str(), MB_YESNO | MB_ICONWARNING | MB_DEFBUTTON2) != IDYES)
		return false;
	// Квота: запрос на экземпляр и токен.
	const int needed = count + 1;
	const int left = AppConfig().NumistaMonthlyQuota - TNumistaClient::RequestsThisMonth();
	if (needed > left)
	{
		Application->MessageBox(Format(Tr(L"Numista.Items.Quota"), ARRAYOFCONST((needed, left))).c_str(),
			ACaption.c_str(), MB_OK | MB_ICONWARNING);
		return false;
	}
	return true;
}
//---------------------------------------------------------------------------
int TfmMain::ApplyNumistaItems(TNumistaClient &AClient, const std::vector<TCoinRecord> &AUploaded, int ACoinId,
	TNumistaItemAction AAction, int ATypeId, int AIssueId)
{
	int result = 0;
	for (size_t i = 0; i < AUploaded.size() && AAction != niaKeep; ++i)
	{
		const TCoinRecord &r = AUploaded[i];
		if (r.CoinId != ACoinId || r.NumistaItemId == 0)
			continue;
		if (AAction == niaFix)
			AClient.EditCollectedItemType(r.NumistaItemId, ATypeId, AIssueId);
		else
		{
			AClient.DeleteCollectedItem(r.NumistaItemId);
			FRepository->SetItemNumista(r.Id, 0);	// снова «не выгружен»
		}
		++result;
	}
	return result;
}
//---------------------------------------------------------------------------
bool TfmMain::PrepareRelink(TNumistaClient &AClient, const TCoinRecord &ACoin, int ATypeId, int AIssueId,
	const String &ACaption, String &ANote)
{
	if (ACoin.NumistaTypeId == 0 || (ATypeId == ACoin.NumistaTypeId && AIssueId == ACoin.NumistaIssueId))
		return true;
	std::vector<TCoinRecord> uploaded;
	for (size_t i = 0; i < FAll.size(); ++i)
		if (FAll[i].CoinId == ACoin.CoinId && FAll[i].NumistaItemId != 0)
			uploaded.push_back(FAll[i]);
	if (!uploaded.empty())
	{
		TNumistaItemAction action = niaKeep;
		if (!AskNumistaItems(ACaption, Format(Tr(L"Numista.Relink.Change"),
			ARRAYOFCONST((CoinText(ACoin), ACoin.NumistaTypeId, ATypeId))), uploaded, true, action, nullptr))
			return false;
		if (action != niaKeep)
		{
			AClient.Authorize();
			const int done = ApplyNumistaItems(AClient, uploaded, ACoin.CoinId, action, ATypeId, AIssueId);
			ANote = Format(Tr(action == niaFix ? L"Numista.Items.Fixed" : L"Numista.Items.Deleted"), ARRAYOFCONST((done)));
		}
	}
	if (ATypeId != ACoin.NumistaTypeId)
		RemoveNumistaPhotos(ACoin.CoinId);
	return true;
}
//---------------------------------------------------------------------------
// Фото типа, загруженные из Numista (источник numista); свои фото не трогаются.
void TfmMain::RemoveNumistaPhotos(int ACoinId)
{
	for (int s = 0; s < 2; ++s)
		if (SameText(FPhotos->CoinPhotoSource(ACoinId, (TPhotoSide)s), L"numista"))
			FPhotos->RemoveCoinPhoto(ACoinId, (TPhotoSide)s);
}
//---------------------------------------------------------------------------
// Отмеченные экземпляры (в порядке коллекции).
std::vector<TCoinRecord> TfmMain::CheckedRecords() const
{
	std::vector<TCoinRecord> result;
	for (size_t i = 0; i < FAll.size(); ++i)
		if (FChecked.count(FAll[i].Id))
			result.push_back(FAll[i]);
	return result;
}
//---------------------------------------------------------------------------
// Активность команд Numista (задача 13e): часть «эта монета» — по выделенной строке,
// часть «отмеченные» — по отмеченным экземплярам. Один обработчик на все команды.
void __fastcall TfmMain::actNumistaUpdate(TObject *Sender)
{
	const int index = CurrentIndex();
	const TCoinRecord *coin = index >= 0 ? &FItems[index] : nullptr;
	bool coinUploaded = false;	// у монеты выгружен хотя бы один экземпляр
	bool noType = false, toUpload = false, uploaded = false, noCatalog = false, linked = false;
	for (size_t i = 0; i < FAll.size(); ++i)
	{
		const TCoinRecord &r = FAll[i];
		if (coin && r.CoinId == coin->CoinId && r.NumistaItemId != 0)
			coinUploaded = true;
		if (!FChecked.count(r.Id))
			continue;
		noType    = noType    || r.NumistaTypeId == 0;
		linked    = linked    || r.NumistaTypeId != 0;
		toUpload  = toUpload  || (r.NumistaTypeId != 0 && r.NumistaItemId == 0);
		uploaded  = uploaded  || r.NumistaItemId != 0;
		noCatalog = noCatalog || (r.NumistaIssueId != 0 && !r.NumistaIssueLoaded)
			|| (r.NumistaTypeId != 0 && !r.NumistaTypeLoaded) || (r.NumistaTypeId != 0 && r.NumistaPhotoPending);
	}

	actNumistaFind->Enabled       = coin != nullptr;
	actNumistaIssue->Enabled      = coin && coin->NumistaTypeId != 0;
	actNumistaUploadOne->Enabled  = coin && coin->NumistaTypeId != 0 && coin->NumistaItemId == 0 && coin->List != L"wish";
	actNumistaRarityOne->Enabled  = coinUploaded;
	actNumistaRefreshOne->Enabled = coin && coin->NumistaTypeId != 0;
	actNumistaUnlinkOne->Enabled  = coin && coin->NumistaTypeId != 0;
	// Цены Numista (задача 34) — команды видны, только если цены включены в настройках.
	actNumistaPricesOne->Visible  = AppConfig().NumistaLoadPrices;
	actNumistaPrices->Visible     = AppConfig().NumistaLoadPrices;
	actNumistaPricesOne->Enabled  = coin && coin->NumistaIssueId != 0;
	actNumistaSales->Enabled      = coin && coin->NumistaTypeId != 0;	// задача 38
	actNumistaPrices->Enabled     = linked;

	actNumistaCheck->Enabled   = noType;
	actNumistaUpload->Enabled  = toUpload;
	actNumistaRarity->Enabled  = uploaded;
	actNumistaCatalog->Enabled = noCatalog;
	actNumistaUnlink->Enabled  = linked;
}
//---------------------------------------------------------------------------
// Подписи частей меню Numista (контекстного и главного): выделенная монета и
// число отмеченных. Обновляются при открытии меню.
void TfmMain::UpdateNumistaMenuTitles()
{
	const int index = CurrentIndex();
	const String coin = index >= 0 ? CoinText(FItems[index]) : Tr(L"Main.Menu.NoCoin");
	const int outside = CheckedOutside();
	const String checked = outside > 0
		? Format(Tr(L"Main.Menu.CheckedOutside"), ARRAYOFCONST(((int)FChecked.size(), outside)))
		: Format(Tr(L"Main.Menu.Checked"), ARRAYOFCONST(((int)FChecked.size())));
	// "&" в названии монеты — не горячая клавиша.
	const String coinCaption = StringReplace(coin, L"&", L"&&", TReplaceFlags() << rfReplaceAll);
	miNumistaCoinTitle->Caption    = coinCaption;
	miPopCoinTitle->Caption        = coinCaption;
	miNumistaCheckedTitle->Caption = checked;
	miPopCheckedTitle->Caption     = checked;
}
//---------------------------------------------------------------------------
void __fastcall TfmMain::pmItemsPopup(TObject *Sender)
{
	UpdateNumistaMenuTitles();
}
//---------------------------------------------------------------------------
void __fastcall TfmMain::miNumistaClick(TObject *Sender)
{
	UpdateNumistaMenuTitles();
}
//---------------------------------------------------------------------------
// Правый щелчок по заголовку: над колонкой флажков — меню «Отметить все / Снять все»,
// по остальным ячейкам заголовка — без меню; по строкам — основное меню (pmItems).
void __fastcall TfmMain::dgItemsContextPopup(TObject *Sender, const TPoint &MousePos, bool &Handled)
{
	if (MousePos.X < 0 && MousePos.Y < 0)
		return;	// с клавиатуры — основное меню
	int col = -1, row = -1;
	dgItems->MouseToCell(MousePos.X, MousePos.Y, col, row);
	if (row != 0)
		return;
	Handled = true;
	if (Column(col) != icCheck)
	{
		// Остальные колонки — меню «Стовпці» и высота строк (задача 41), выравнивание этой колонки (задача 46).
		const TPoint pt = dgItems->ClientToScreen(MousePos);
		FMenuColumn = Column(col);
		ColumnsMenuPopup(nullptr);
		FColumnsMenu->Popup(pt.X, pt.Y);
		return;
	}
	{
		const TPoint pt = dgItems->ClientToScreen(MousePos);
		pmHeader->Popup(pt.X, pt.Y);
	}
}
//---------------------------------------------------------------------------
void __fastcall TfmMain::actNumistaUploadExecute(TObject *Sender)
{
	UploadItems(CheckedRecords());
}
//---------------------------------------------------------------------------
void __fastcall TfmMain::actNumistaUploadOneExecute(TObject *Sender)
{
	const int index = CurrentIndex();
	if (index >= 0)
		UploadItems(std::vector<TCoinRecord>(1, FItems[index]));
}
//---------------------------------------------------------------------------
// Выгрузка экземпляров ACandidates с N# в свою коллекцию Numista (addCollectedItems),
// по запросу на экземпляр. Перед отправкой — коллекция одним запросом
// (getCollectedItems): выгруженные раньше (internal_id = наш Id) получают
// numista_item_id без отправки; монета того же типа, добавленная на сайте (не программой), —
// связывается с найденным предметом без отправки. Со выгруженных экземпляров флажок снимается.
void TfmMain::UploadItems(const std::vector<TCoinRecord> &ACandidates)
{
	const String caption = Tr(L"Main.Numista.UploadTitle");

	std::vector<TCoinRecord> items;
	int noType = 0, uploadedBefore = 0, wishItems = 0;
	for (size_t i = 0; i < ACandidates.size(); ++i)
	{
		const TCoinRecord &r = ACandidates[i];
		if (r.List == L"wish")
			++wishItems;	// желаемого на Numista нет (задача 48)
		else if (r.NumistaTypeId == 0)
			++noType;
		else if (r.NumistaItemId != 0)
			++uploadedBefore;
		else
			items.push_back(r);
	}
	String skipped = Format(Tr(L"Numista.Upload.NoType"), ARRAYOFCONST((noType))) + L"\r\n"
		+ Format(Tr(L"Numista.Upload.Before"), ARRAYOFCONST((uploadedBefore)));
	if (wishItems > 0)
		skipped += L"\r\n" + Format(Tr(L"Numista.Upload.Wish"), ARRAYOFCONST((wishItems)));
	if (items.empty())
	{
		Application->MessageBox((Tr(L"Numista.Upload.Nothing") + L"\r\n\r\n" + skipped).c_str(), caption.c_str(),
			MB_OK | MB_ICONINFORMATION);
		return;
	}

	// Квота: экземпляр — запрос, плюс токен и коллекция.
	const int count = (int)items.size();
	const int needed = count + 2;
	const int left = AppConfig().NumistaMonthlyQuota - TNumistaClient::RequestsThisMonth();
	if (needed > left)
	{
		Application->MessageBox(Format(Tr(L"Numista.Upload.Quota"), ARRAYOFCONST((count, needed, left))).c_str(),
			caption.c_str(), MB_OK | MB_ICONWARNING);
		return;
	}
	if (count > cConfirmCheckCoins && !Confirm(Format(Tr(L"Numista.Upload.Confirm"), ARRAYOFCONST((count, needed,
		TNumistaClient::RequestsThisMonth(), AppConfig().NumistaMonthlyQuota))), caption))
		return;

	TNumistaClient client;
	TNumistaUploader uploader;
	int uploaded = 0, found = 0, foreign = 0, errors = 0, processed = 0;
	String firstError, stopReason;
	std::unique_ptr<TProgress> progress(new TProgress(this, caption, count, &client));
	try
	{
		progress->SetText(Tr(L"Progress.ReadingCollection"));
		client.Authorize();
		std::unique_ptr<TJSONValue> collection = client.GetCollectedItems();
		uploader.ReadCollection(collection.get(), FAll);

		for (size_t i = 0; i < items.size(); ++i)
		{
			const TCoinRecord &item = items[i];
			if (!progress->Step((int)i, CoinText(item)))
			{
				stopReason = Tr(L"Progress.Stopped");
				break;
			}

			// Добавлена на сайте — связать с найденным предметом (✓), не отправлять повторно.
			int numistaId = uploader.UploadedItem(item.Id);
			if (numistaId != 0)
				++found;
			else if ((numistaId = uploader.TakeForeign(item.NumistaTypeId, item.NumistaIssueId, item.List == L"swap")) != 0)
				++foreign;
			else
			{
				try
				{
					numistaId = client.AddCollectedItem(TNumistaUploader::ItemJson(item));
					++uploaded;
				}
				catch (ENumistaError &e)
				{
					// Ошибка данных одного экземпляра — в итог, дальше; сеть, 401, 429 — стоп.
					if (e.StatusCode != 400 && e.StatusCode != 404 && e.StatusCode != 422)
						throw;
					if (firstError.IsEmpty())
						firstError = CoinText(item) + L": " + e.Message;
					++errors;
					++processed;
					continue;
				}
			}
			FRepository->SetItemNumista(item.Id, numistaId);
			FChecked.erase(item.Id);
			++processed;
		}
	}
	catch (Exception &e)
	{
		stopReason = e.Message;
	}
	progress.reset();

	LoadItems();
	String report = Format(Tr(L"Numista.Upload.Uploaded"), ARRAYOFCONST((uploaded))) + L"\r\n"
		+ Format(Tr(L"Numista.Upload.Found"), ARRAYOFCONST((found))) + L"\r\n"
		+ Format(Tr(L"Numista.Upload.Foreign"), ARRAYOFCONST((foreign))) + L"\r\n"
		+ Format(Tr(L"Numista.Upload.Errors"), ARRAYOFCONST((errors))) + L"\r\n"
		+ Format(Tr(L"Numista.Match.NotProcessed"), ARRAYOFCONST((count - processed))) + L"\r\n"
		+ skipped;
	if (!firstError.IsEmpty())
		report += L"\r\n\r\n" + firstError;
	if (!stopReason.IsEmpty())
		report += L"\r\n\r\n" + Tr(L"Numista.Match.Stopped") + L" " + stopReason;
	Application->MessageBox((report + L"\r\n\r\n" + NumistaRequestsText(client.RequestsMade)).c_str(), caption.c_str(),
		MB_OK | (stopReason.IsEmpty() && errors == 0 ? MB_ICONINFORMATION : MB_ICONWARNING));
}
//---------------------------------------------------------------------------
void __fastcall TfmMain::actNumistaRarityExecute(TObject *Sender)
{
	std::set<int> coins;
	for (size_t i = 0; i < FAll.size(); ++i)
		if (FChecked.count(FAll[i].Id))
			coins.insert(FAll[i].CoinId);
	ReadRarity(coins, StripHotkey(actNumistaRarity->Caption));
}
//---------------------------------------------------------------------------
void __fastcall TfmMain::actNumistaRarityOneExecute(TObject *Sender)
{
	const int index = CurrentIndex();
	if (index >= 0)
		ReadRarity(std::set<int>{ FItems[index].CoinId }, StripHotkey(actNumistaRarityOne->Caption));
}
//---------------------------------------------------------------------------
// Индекс редкости монет ACoinIds: коллекция одним запросом (getCollectedItems), атрибут R
// комментария предмета → индекс редкости монеты (наибольший по её экземплярам).
// Монета найдена в коллекции, но R нет ни у одного экземпляра — индекс очищается.
void TfmMain::ReadRarity(const std::set<int> &ACoinIds, const String &ACaption)
{
	const String caption = ACaption;

	// Экземпляр -> монета: по id предмета Numista и по нашему Id (internal_id) —
	// только того же типа Numista (после импорта Id могут указывать на другую монету).
	std::map<int, int> coinByNumistaItem, coinByItem, typeByItem;
	std::map<int, int> oldRarity;	// монета -> индекс сейчас
	for (size_t i = 0; i < FAll.size(); ++i)
	{
		const TCoinRecord &r = FAll[i];
		if (r.NumistaItemId != 0)
			coinByNumistaItem[r.NumistaItemId] = r.CoinId;
		coinByItem[r.Id] = r.CoinId;
		typeByItem[r.Id] = r.NumistaTypeId;
		oldRarity[r.CoinId] = r.NumistaRarity;
	}

	TNumistaClient client;
	int total = 0, matched = 0, withRarity = 0, changed = 0, cleared = 0;
	String message;
	UINT icon = MB_ICONINFORMATION;
	std::unique_ptr<TProgress> progress(new TProgress(this, caption, 0, &client));
	try
	{
		progress->SetText(Tr(L"Progress.ReadingCollection"));
		client.Authorize();
		std::unique_ptr<TJSONValue> json = client.GetCollectedItems();
		TJSONArray *items = dynamic_cast<TJSONArray *>(json->FindValue(L"items"));

		std::map<int, int> newRarity;	// монета -> наибольший R (-1 — нет)
		for (int i = 0; items && i < items->Count; ++i)
		{
			TJSONValue *item = items->Items[i];
			++total;
			TJSONValue *idValue = item->FindValue(L"id");
			TJSONValue *internalValue = item->FindValue(L"internal_id");
			const int numistaId = idValue ? StrToIntDef(idValue->Value(), 0) : 0;
			const int internalId = internalValue ? StrToIntDef(internalValue->Value().Trim(), 0) : 0;

			int coinId = 0;
			std::map<int, int>::const_iterator it = coinByNumistaItem.find(numistaId);
			if (it != coinByNumistaItem.end())
				coinId = it->second;
			else if ((it = coinByItem.find(internalId)) != coinByItem.end())
			{
				TJSONValue *typeValue = item->FindValue(L"type.id");
				if (typeValue && StrToIntDef(typeValue->Value(), 0) == typeByItem[internalId])
					coinId = it->second;
			}
			if (coinId == 0 || !ACoinIds.count(coinId))
				continue;
			++matched;

			TJSONValue *commentValue = item->FindValue(L"private_comment");
			const int rarity = TNumistaComment::Parse(commentValue ? commentValue->Value() : String()).Rarity;
			std::map<int, int>::iterator n = newRarity.find(coinId);
			if (n == newRarity.end())
				newRarity[coinId] = rarity;
			else if (rarity > n->second)
				n->second = rarity;
		}

		for (std::map<int, int>::const_iterator n = newRarity.begin(); n != newRarity.end(); ++n)
		{
			if (n->second >= 0)
				++withRarity;
			if (n->second == oldRarity[n->first])
				continue;
			FRepository->SetCoinRarity(n->first, n->second);
			if (n->second < 0)
				++cleared;
			else
				++changed;
		}
		message = Format(Tr(L"Numista.Rarity.Total"), ARRAYOFCONST((total))) + L"\r\n"
			+ Format(Tr(L"Numista.Rarity.Matched"), ARRAYOFCONST((matched, (int)newRarity.size()))) + L"\r\n"
			+ Format(Tr(L"Numista.Rarity.With"), ARRAYOFCONST((withRarity))) + L"\r\n"
			+ Format(Tr(L"Numista.Rarity.Changed"), ARRAYOFCONST((changed))) + L"\r\n"
			+ Format(Tr(L"Numista.Rarity.Cleared"), ARRAYOFCONST((cleared)));
	}
	catch (Exception &e)
	{
		message = e.Message;
		icon = MB_ICONERROR;
	}
	progress.reset();

	LoadItems();
	Application->MessageBox((message + L"\r\n\r\n" + NumistaRequestsText(client.RequestsMade)).c_str(), caption.c_str(),
		MB_OK | icon);
}
//---------------------------------------------------------------------------
// Update catalogue data (задачи 13c, 13d, 13e) для отмеченных монет: выпуски типа
// (getIssues), если выбран выпуск, а его нет в numista_issues, и характеристики типа
// (getType), если их нет в numista_types. С кэшем: из кэша — без запросов.
// Документация: https://en.numista.com/api/doc/index.php (Catalogue → getIssues, getType).
void __fastcall TfmMain::actNumistaCatalogExecute(TObject *Sender)
{
	const String caption = StripHotkey(actNumistaCatalog->Caption);

	std::set<int> typeSet, issueTypes, detailTypes;
	std::map<int, std::set<int> > photoCoins;	// тип -> монеты, ждущие фото типа из Numista (задача 17b)
	std::map<int, String> typeNames;			// тип -> монета для окна хода
	std::map<int, std::set<int> > priceIssues;	// тип -> выпуски без свежей цены (задача 34a)
	const std::vector<TCoinRecord> checked = CheckedRecords();
	for (size_t i = 0; i < checked.size(); ++i)
	{
		const TCoinRecord &r = checked[i];
		if (r.NumistaTypeId != 0 && !typeNames.count(r.NumistaTypeId))
			typeNames[r.NumistaTypeId] = CoinText(r) + L" \u2014 N# " + IntToStr(r.NumistaTypeId);
		if (r.NumistaIssueId != 0 && !r.NumistaIssueLoaded)
			issueTypes.insert(r.NumistaTypeId);
		if (r.NumistaTypeId != 0 && !r.NumistaTypeLoaded)
			detailTypes.insert(r.NumistaTypeId);
		if (r.NumistaTypeId != 0 && r.NumistaPhotoPending)
			photoCoins[r.NumistaTypeId].insert(r.CoinId);
		if (PricesWithDetails() && !FPricesBlocked && r.NumistaIssueId != 0 && !PriceFresh(r.NumistaIssueId))
			priceIssues[r.NumistaTypeId].insert(r.NumistaIssueId);
	}
	typeSet.insert(issueTypes.begin(), issueTypes.end());
	typeSet.insert(detailTypes.begin(), detailTypes.end());
	for (std::map<int, std::set<int> >::const_iterator p = photoCoins.begin(); p != photoCoins.end(); ++p)
		typeSet.insert(p->first);
	for (std::map<int, std::set<int> >::const_iterator p = priceIssues.begin(); p != priceIssues.end(); ++p)
		typeSet.insert(p->first);
	if (typeSet.empty())
	{
		Application->MessageBox(Tr(L"Numista.Catalog.Nothing").c_str(), caption.c_str(), MB_OK | MB_ICONINFORMATION);
		return;
	}
	const std::vector<int> types(typeSet.begin(), typeSet.end());

	// Квота: запрос — только то, чего нет в кэше (новый тип — до 2 запросов).
	int needed = 0;
	for (size_t i = 0; i < types.size(); ++i)
	{
		if (issueTypes.count(types[i]) && !TNumistaClient::IsCached(TNumistaMatcher::IssuesPath(types[i])))
			++needed;
		if ((detailTypes.count(types[i]) || photoCoins.count(types[i]))
			&& !TNumistaClient::IsCached(TNumistaMatcher::TypePath(types[i])))
			++needed;
		if (priceIssues.count(types[i]))
			needed += (int)priceIssues[types[i]].size();	// цены — всегда запрос
	}
	const int left = AppConfig().NumistaMonthlyQuota - TNumistaClient::RequestsThisMonth();
	if (needed > left)
	{
		Application->MessageBox(Format(Tr(L"Numista.Catalog.Quota"), ARRAYOFCONST(((int)types.size(), needed, left))).c_str(),
			caption.c_str(), MB_OK | MB_ICONWARNING);
		return;
	}
	if (needed > cConfirmCheckCoins && !Confirm(Format(Tr(L"Numista.Catalog.Confirm"), ARRAYOFCONST(((int)types.size(),
		needed, TNumistaClient::RequestsThisMonth(), AppConfig().NumistaMonthlyQuota))), caption))
		return;

	TNumistaClient client;
	TNumistaMatcher matcher(client);
	int processed = 0, fromCache = 0, issues = 0, details = 0, photos = 0, photosFailed = 0;
	FPricesLoaded = 0;
	String stopReason;
	std::unique_ptr<TProgress> progress(new TProgress(this, caption, (int)types.size(), &client));
	try
	{
		for (size_t i = 0; i < types.size(); ++i)
		{
			const int type = types[i];
			if (!progress->Step((int)i, typeNames[type]))
			{
				stopReason = Tr(L"Progress.Stopped");
				break;
			}
			const bool needIssues = issueTypes.count(type) > 0, needType = detailTypes.count(type) > 0;
			std::map<int, std::set<int> >::const_iterator pending = photoCoins.find(type);
			const bool needPhotos = pending != photoCoins.end();
			if ((!needIssues || TNumistaClient::IsCached(TNumistaMatcher::IssuesPath(type)))
				&& (!(needType || needPhotos) || TNumistaClient::IsCached(TNumistaMatcher::TypePath(type)))
				&& !priceIssues.count(type))
				++fromCache;
			if (needIssues)
				issues += FRepository->SaveNumistaIssues(type, matcher.LoadIssues(type));
			if (needType || needPhotos)
			{
				// Тип до v8 — без ссылок на изображения: перечитать getType (из кэша) и сохранить.
				const TNumistaTypeInfo info = matcher.LoadType(type);
				FRepository->SaveNumistaType(info);
				if (needType)
					++details;
				if (needPhotos)
					for (std::set<int>::const_iterator c = pending->second.begin(); c != pending->second.end(); ++c)
						photos += DownloadTypePhotos(client, info, *c, false, photosFailed);
			}
			std::map<int, std::set<int> >::const_iterator prices = priceIssues.find(type);
			if (prices != priceIssues.end())
				for (std::set<int>::const_iterator issue = prices->second.begin(); issue != prices->second.end(); ++issue)
					PriceWithDetails(matcher, type, *issue);
			++processed;
		}
	}
	catch (Exception &e)
	{
		stopReason = e.Message;
	}
	progress.reset();

	LoadItems();	// и строка состояния
	std::set<int> withMintage, noMintage;	// отмеченные монеты: тираж известен / выпуск загружен, тиража у Numista нет
	std::set<int> linkedCoins, titledCoins;	// отмеченные связанные монеты / из них с названием Numista (задача 39)
	for (size_t i = 0; i < FAll.size(); ++i)
		if (!FChecked.count(FAll[i].Id))
			continue;
		else
		{
			if (FAll[i].NumistaTypeId != 0)
				linkedCoins.insert(FAll[i].CoinId);
			if (FAll[i].NumistaTypeId != 0 && !FAll[i].NumistaTitle.IsEmpty())
				titledCoins.insert(FAll[i].CoinId);
			if (FAll[i].NumistaMintage >= 0)
				withMintage.insert(FAll[i].CoinId);
			else if (FAll[i].NumistaIssueLoaded)
				noMintage.insert(FAll[i].CoinId);
		}
	String report = Format(Tr(L"Numista.Catalog.Types"), ARRAYOFCONST((processed, (int)types.size(), fromCache))) + L"\r\n"
		+ Format(Tr(L"Numista.Catalog.Issues"), ARRAYOFCONST((issues))) + L"\r\n"
		+ Format(Tr(L"Numista.Catalog.Details"), ARRAYOFCONST((details))) + L"\r\n"
		+ Format(Tr(L"Numista.Photos.Loaded"), ARRAYOFCONST((photos))) + L"\r\n"
		+ (photosFailed > 0 ? Format(Tr(L"Numista.Photos.Failed"), ARRAYOFCONST((photosFailed))) + L"\r\n" : String())
		+ Format(Tr(L"Numista.Catalog.Mintage"), ARRAYOFCONST(((int)withMintage.size()))) + L"\r\n"
		+ Format(Tr(L"Numista.Catalog.NoMintage"), ARRAYOFCONST(((int)noMintage.size()))) + L"\r\n"
		+ Format(Tr(L"Numista.Catalog.Titles"), ARRAYOFCONST(((int)titledCoins.size(), (int)linkedCoins.size())))
		+ PricesNote();
	if (!stopReason.IsEmpty())
		report += L"\r\n\r\n" + Tr(L"Numista.Match.Stopped") + L" " + stopReason;
	Application->MessageBox((report + L"\r\n\r\n" + NumistaRequestsText(client.RequestsMade)).c_str(),
		caption.c_str(), MB_OK | (stopReason.IsEmpty() ? MB_ICONINFORMATION : MB_ICONWARNING));
}
//---------------------------------------------------------------------------
// Обновить данные каталога выделенной монеты мимо кэша (задачи 13e, 13d): getIssues и
// getType типа — 2 запроса; ответы перезаписывают кэш, numista_issues и numista_types.
// Для случая, когда данные на Numista изменились (например, добавили тираж).
void __fastcall TfmMain::actNumistaRefreshOneExecute(TObject *Sender)
{
	const int index = CurrentIndex();
	if (index < 0 || FItems[index].NumistaTypeId == 0)
		return;
	const TCoinRecord coin = FItems[index];
	const String caption = StripHotkey(actNumistaRefreshOne->Caption);
	const String nl = L"\r\n";

	TNumistaClient client;
	TNumistaMatcher matcher(client);
	String message;
	UINT icon = MB_ICONINFORMATION;
	const TCursor saved = Screen->Cursor;
	Screen->Cursor = crHourGlass;
	try
	{
		const int issues = FRepository->SaveNumistaIssues(coin.NumistaTypeId, matcher.LoadIssues(coin.NumistaTypeId, true));
		message = Format(Tr(L"Numista.Refresh.Issues"), ARRAYOFCONST((issues)));
		const TNumistaTypeInfo type = matcher.LoadType(coin.NumistaTypeId, true);
		FRepository->SaveNumistaType(type);
		message += L"\r\n" + Tr(L"Numista.Refresh.Type");
		// Фото типа: недостающие и загруженные раньше из Numista — заново; свои — не трогаются.
		int failed = 0;
		const int photos = DownloadTypePhotos(client, type, coin.CoinId, true, failed);
		message += L"\r\n" + Format(Tr(L"Numista.Photos.Loaded"), ARRAYOFCONST((photos)));
		if (failed > 0)
			message += L"\r\n" + Format(Tr(L"Numista.Photos.Failed"), ARRAYOFCONST((failed)));
		// Цена выпуска — заново, как и остальные данные (задача 34a).
		FPricesLoaded = 0;
		PriceWithDetails(matcher, coin.NumistaTypeId, coin.NumistaIssueId, true);
		message += PricesNote();
	}
	catch (Exception &e)
	{
		message = e.Message;
		icon = MB_ICONERROR;
	}
	Screen->Cursor = saved;

	LoadItems();
	if (icon != MB_ICONERROR)
	{
		if (coin.NumistaIssueId == 0)
			message += nl + Tr(L"Numista.Refresh.NoIssue");
		else
		{
			// Тираж до и после — как в колонке («—» — пусто).
			String after;
			for (size_t i = 0; i < FAll.size(); ++i)
				if (FAll[i].Id == coin.Id)
					after = CellText(FAll[i], icMintage);
			const String before = CellText(coin, icMintage);
			message += nl + Format(Tr(L"Numista.Refresh.Mintage"), ARRAYOFCONST((
				before.IsEmpty() ? String(L"\u2014") : before, after.IsEmpty() ? String(L"\u2014") : after)));
		}
	}
	Application->MessageBox((CoinText(coin) + nl + nl + message + nl + nl + NumistaRequestsText(client.RequestsMade)).c_str(),
		caption.c_str(), MB_OK | icon);
}
//---------------------------------------------------------------------------
namespace
{
	// Значение JSON по пути ("issue.year"); "" — нет или null.
	String JsonText(TJSONValue *AJson, const String &APath)
	{
		TJSONValue *value = AJson ? AJson->FindValue(APath) : nullptr;
		return value && !dynamic_cast<TJSONNull *>(value) ? value->Value() : String();
	}
	//-----------------------------------------------------------------------
	int JsonNumber(TJSONValue *AJson, const String &APath)
	{
		return StrToIntDef(JsonText(AJson, APath), 0);
	}
	//-----------------------------------------------------------------------
	// Годы предмета: выпуск (год как на монете / григорианский или min–max недатированного),
	// иначе годы типа.
	void ItemYears(TJSONValue *AItem, const TNumistaTypeInfo &AType, int &AYear, int &AYearTo)
	{
		AYear = JsonNumber(AItem, L"issue.gregorian_year");
		if (AYear == 0)
			AYear = JsonNumber(AItem, L"issue.year");
		AYearTo = 0;
		if (AYear == 0)
		{
			AYear   = JsonNumber(AItem, L"issue.min_year");
			AYearTo = JsonNumber(AItem, L"issue.max_year");
		}
		if (AYear == 0)
		{
			AYear   = AType.MinYear;
			AYearTo = AType.MaxYear;
		}
		if (AYearTo == AYear)
			AYearTo = 0;
	}
}
//---------------------------------------------------------------------------
// Numista → Import from my Numista collection (задача 20): предметы своей коллекции Numista,
// которых нет в программе (не связаны ни с одним экземпляром), — выбор в окне и импорт:
// монета (страна по эмитенту, период — правитель, валюта, номинал, годы, номер каталога),
// экземпляр (состояние, количество, дата, комментарий), связь, характеристики, фото.
// Документация: https://en.numista.com/api/doc/index.php (getCollectedItems, getType, getIssues).
void __fastcall TfmMain::actNumistaImportExecute(TObject *Sender)
{
	const String caption = StripHotkey(actNumistaImport->Caption);
	TNumistaClient client;
	TNumistaMatcher matcher(client);

	// Ветки эмитентов (issuers.json) — для сопоставления стран; нет кэша — только точный код / название.
	matcher.LoadReferences();
	// Коды эмитентов встроенных стран (задача 54): «United States» попадает в USA, а не в новую страну
	// без континента.
	matcher.EnsureCountryIssuers(FRepository->Lookups());

	// 1. Коллекция и типы её новых предметов (getType — из кэша или по запросу на тип).
	std::unique_ptr<TJSONValue> collection;
	std::vector<TJSONValue *> candidates;
	std::map<int, TNumistaTypeInfo> types;
	try
	{
		std::unique_ptr<TProgress> progress(new TProgress(this, caption, 0, &client));
		progress->SetText(Tr(L"Progress.ReadingCollection"));
		client.Authorize();
		collection = client.GetCollectedItems();

		std::set<int> known;			// предметы, уже связанные с экземплярами
		std::map<int, int> typeOf;		// наш Id -> тип (internal_id предметов, выгруженных программой)
		for (size_t i = 0; i < FAll.size(); ++i)
		{
			if (FAll[i].NumistaItemId != 0)
				known.insert(FAll[i].NumistaItemId);
			typeOf[FAll[i].Id] = FAll[i].NumistaTypeId;
		}
		TJSONArray *items = dynamic_cast<TJSONArray *>(collection->FindValue(L"items"));
		for (int i = 0; items && i < items->Count; ++i)
		{
			TJSONValue *item = items->Items[i];
			const int internalId = StrToIntDef(JsonText(item, L"internal_id").Trim(), 0);
			std::map<int, int>::const_iterator our = typeOf.find(internalId);
			if (known.count(JsonNumber(item, L"id"))
				|| (our != typeOf.end() && our->second == JsonNumber(item, L"type.id")))
				continue;
			candidates.push_back(item);
			types[JsonNumber(item, L"type.id")];
		}

		progress.reset(new TProgress(this, caption, (int)types.size(), &client));
		int step = 0;
		for (std::map<int, TNumistaTypeInfo>::iterator t = types.begin(); t != types.end(); ++t, ++step)
		{
			if (!progress->Step(step, L"N# " + IntToStr(t->first)))
				return;
			t->second = matcher.LoadType(t->first);
		}
	}
	catch (Exception &e)
	{
		Application->MessageBox((e.Message + L"\r\n\r\n" + NumistaRequestsText(client.RequestsMade)).c_str(),
			caption.c_str(), MB_OK | MB_ICONERROR);
		return;
	}
	if (candidates.empty())
	{
		Application->MessageBox((Tr(L"NumistaImport.Nothing") + L"\r\n\r\n" + NumistaRequestsText(client.RequestsMade)).c_str(),
			caption.c_str(), MB_OK | MB_ICONINFORMATION);
		return;
	}

	// 2. Выбор.
	std::vector<TNumistaImportRow> rows;
	std::vector<int> existing;	// по кандидату: Id экземпляра программы (0 — новая монета, -1 — неоднозначно)
	for (size_t i = 0; i < candidates.size(); ++i)
	{
		TJSONValue *item = candidates[i];
		const TNumistaTypeInfo &type = types[JsonNumber(item, L"type.id")];
		existing.push_back(FindExistingItem(item, type, matcher));
		int year = 0, yearTo = 0;
		ItemYears(item, type, year, yearTo);
		TNumistaImportRow row;
		row.TypeId = type.Id;
		row.Issuer = type.IssuerName;
		row.Title  = JsonText(item, L"type.title");
		row.Year   = YearText(year, yearTo);
		row.Grade  = JsonText(item, L"grade").UpperCase();
		if (existing.back() < 0)
			row.InProgram = Tr(L"NumistaImport.Ambiguous");
		else if (existing.back() > 0)
			for (size_t k = 0; k < FAll.size(); ++k)
				if (FAll[k].Id == existing.back())
					row.InProgram = Tr(L"NumistaImport.LinkTo") + L" " + CoinText(FAll[k]);
		rows.push_back(row);
	}
	// Монета программы вручную (задача 40): экземпляры без ✓, не связанные с другим типом, страна
	// в ветке эмитента, год в годах типа; не выбранные для других строк. Сначала — тот же номер
	// (без подномера), потом — тот же номинал, внутри — по году.
	std::map<String, String> countryIssuers = NumistaIssuers();
	auto chooseCoin = [&](int ARow, String &AInProgram) -> bool
	{
		TJSONValue *item = candidates[ARow];
		const TNumistaTypeInfo &type = types[JsonNumber(item, L"type.id")];
		auto normalize = [](const String &AText) { return StringReplace(AText, L" ", L"", TReplaceFlags() << rfReplaceAll).UpperCase(); };
		std::set<String> refs;
		for (size_t k = 0; k < type.References.size(); ++k)
			refs.insert(NumberBase(normalize(type.References[k])));
		const String typeNumber = FirstNumber(type.ValueText.IsEmpty() ? type.Title : type.ValueText);
		std::vector<std::pair<std::pair<int, int>, int> > order;	// ((ранг, год), индекс в FAll)
		for (size_t i = 0; i < FAll.size(); ++i)
		{
			const TCoinRecord &r = FAll[i];
			// Тот же список (задача 47a): предмет на обмен — к экземпляру обмена, иначе — к коллекции.
			if (r.NumistaItemId != 0 || (r.NumistaTypeId != 0 && r.NumistaTypeId != type.Id) || r.List != NumistaItemList(item))
				continue;
			const String issuer = countryIssuers[AnsiUpperCase(r.Country)];
			if (!issuer.IsEmpty() && !type.IssuerCode.IsEmpty() && !matcher.SameBranch(issuer, type.IssuerCode))
				continue;
			const int maxYear = type.MaxYear != 0 ? type.MaxYear : type.MinYear;
			if (r.Year != 0 && type.MinYear != 0 && (r.Year < type.MinYear || r.Year > maxYear))
				continue;
			bool taken = false;
			for (size_t j = 0; j < existing.size() && !taken; ++j)
				taken = (int)j != ARow && existing[j] == r.Id;
			if (taken)
				continue;
			const int rank = !r.CatalogNumber.IsEmpty() && refs.count(NumberBase(normalize(r.CatalogNumber))) ? 0
				: (!typeNumber.IsEmpty() && FirstNumber(r.Denomination) == typeNumber ? 1 : 2);
			order.push_back(std::make_pair(std::make_pair(rank, r.Year), (int)i));
		}
		std::sort(order.begin(), order.end());
		std::vector<String> lines(1, Tr(L"NumistaImport.New"));
		std::vector<int> ids(1, 0);
		int current = 0;
		for (size_t k = 0; k < order.size(); ++k)
		{
			const TCoinRecord &r = FAll[order[k].second];
			lines.push_back(CoinText(r) + (r.Condition.IsEmpty() ? String() : L", " + r.Condition)
				+ (r.Quantity > 1 ? L" \u00D7" + IntToStr(r.Quantity) : String()));
			ids.push_back(r.Id);
			if (r.Id == existing[ARow])
				current = (int)k + 1;
		}
		const int chosen = TfmNumistaImport::ChooseLine(this, Format(Tr(L"NumistaImport.ChooseTitle"),
			ARRAYOFCONST((type.IssuerName + L" \u2014 " + JsonText(item, L"type.title")))), lines, current);
		if (chosen < 0)
			return false;
		existing[ARow] = ids[chosen];
		AInProgram = chosen == 0 ? String() : Tr(L"NumistaImport.LinkTo") + L" " + lines[chosen];
		return true;
	};
	std::vector<int> selected;
	if (!TfmNumistaImport::Execute(this, rows, selected, chooseCoin))
		return;

	// 3. Импорт.
	int imported = 0, linked = 0, failed = 0, countries = 0, photos = 0, photosFailed = 0;
	FPricesLoaded = 0;
	String stopReason, firstError;
	std::unique_ptr<TProgress> progress(new TProgress(this, caption, (int)selected.size(), &client));
	for (size_t i = 0; i < selected.size(); ++i)
	{
		TJSONValue *item = candidates[selected[i]];
		if (!progress->Step((int)i, rows[selected[i]].Issuer + L" \u2014 " + rows[selected[i]].Title))
		{
			stopReason = Tr(L"Progress.Stopped");
			break;
		}
		try
		{
			// Такая монета уже есть в программе — связать её экземпляр, а не создавать вторую.
			const int existingItem = existing[selected[i]];
			const TNumistaTypeInfo &type = types[JsonNumber(item, L"type.id")];
			if (existingItem < 0)
				throw Exception(Tr(L"NumistaImport.Ambiguous"));
			if (existingItem > 0)
			{
				LinkExistingItem(client, matcher, item, type, existingItem, photos, photosFailed);
				++linked;
			}
			else
			{
				ImportNumistaItem(client, matcher, item, type, countries, photos, photosFailed);
				++imported;
			}
		}
		catch (ENumistaError &e)
		{
			// Сеть, 401, 429 — дальше бессмысленно.
			if (e.StatusCode != 400 && e.StatusCode != 404 && e.StatusCode != 422)
			{
				stopReason = e.Message;
				break;
			}
			++failed;
			if (firstError.IsEmpty())
				firstError = rows[selected[i]].Title + L": " + e.Message;
		}
		catch (Exception &e)
		{
			++failed;
			if (firstError.IsEmpty())
				firstError = rows[selected[i]].Title + L": " + e.Message;
		}
	}
	progress.reset();

	LoadItems();
	const String nl = L"\r\n";
	String report = Format(Tr(L"NumistaImport.Done"), ARRAYOFCONST((imported, (int)selected.size()))) + nl
		+ Format(Tr(L"NumistaImport.Linked"), ARRAYOFCONST((linked))) + nl
		+ Format(Tr(L"NumistaImport.Countries"), ARRAYOFCONST((countries))) + nl
		+ Format(Tr(L"Numista.Photos.Loaded"), ARRAYOFCONST((photos)));
	if (photosFailed > 0)
		report += nl + Format(Tr(L"Numista.Photos.Failed"), ARRAYOFCONST((photosFailed)));
	report += PricesNote();
	if (failed > 0)
		report += nl + Format(Tr(L"NumistaImport.Failed"), ARRAYOFCONST((failed))) + nl + firstError;
	if (!stopReason.IsEmpty())
		report += nl + nl + Tr(L"Numista.Match.Stopped") + L" " + stopReason;
	Application->MessageBox((report + nl + nl + NumistaRequestsText(client.RequestsMade)).c_str(), caption.c_str(),
		MB_OK | (stopReason.IsEmpty() && failed == 0 ? MB_ICONINFORMATION : MB_ICONWARNING));
}
//---------------------------------------------------------------------------
// Страна для эмитента Numista: с таким кодом эмитента, иначе с таким названием, иначе той же ветки
// эмитентов, иначе новая (название и код эмитента). Континент новой — по встроенной таблице
// (задача 54); заморская территория (Bermuda в ветке United Kingdom) — своя страна, не ветка.
// ACreated — создана ли.
String TfmMain::ImportCountry(const TNumistaTypeInfo &AType, TNumistaMatcher &AMatcher, bool &ACreated)
{
	ACreated = false;
	const std::vector<TCountry> countries = FRepository->Lookups().Countries();
	for (size_t i = 0; i < countries.size(); ++i)
		if (!AType.IssuerCode.IsEmpty() && SameText(countries[i].NumistaIssuer, AType.IssuerCode))
			return countries[i].Name;
	for (size_t i = 0; i < countries.size(); ++i)
		if (AnsiSameText(countries[i].Name, AType.IssuerName))
			return countries[i].Name;
	int continentId = 0;
	bool isExist = true, territory = false;
	const bool known = AMatcher.IssuerContinent(AType.IssuerCode, continentId, isExist, territory);
	// Та же ветка эмитентов Numista (Germany (1871-1948) -> Germany): сначала существующие государства.
	for (int pass = 0; pass < 2 && !territory; ++pass)
		for (size_t i = 0; i < countries.size(); ++i)
			if ((pass == 1 || countries[i].IsExist) && AMatcher.SameBranch(countries[i].NumistaIssuer, AType.IssuerCode))
				return countries[i].Name;
	const int id = FRepository->Lookups().FindOrCreateCountry(AType.IssuerName);
	FRepository->Lookups().SetCountryIssuer(id, AType.IssuerCode);
	if (known)
	{
		TCountry country;
		country.Id          = id;
		country.ContinentId = continentId;
		country.IsExist     = isExist;
		FRepository->Lookups().UpdateCountry(country);
	}
	ACreated = true;
	return AType.IssuerName;
}
//---------------------------------------------------------------------------
String TfmMain::NumistaItemList(TJSONValue *AItem)
{
	return SameText(JsonText(AItem, L"for_swap"), L"true") ? L"swap" : L"";
}
//---------------------------------------------------------------------------
// Экземпляр программы для предмета Numista (задача 20): ещё не выгружен и
//  - его монета связана с тем же типом, или
//  - не связана, но номер каталога совпадает с одной из ссылок типа (KM# 18), страна — в той же
//    ветке эмитентов Numista (если коды известны);
// и год монеты — в годах предмета. 0 — нет, -1 — несколько (неоднозначно).
int TfmMain::FindExistingItem(TJSONValue *AItem, const TNumistaTypeInfo &AType, TNumistaMatcher &AMatcher)
{
	int year = 0, yearTo = 0;
	ItemYears(AItem, AType, year, yearTo);
	auto normalize = [](const String &AText) { return StringReplace(AText, L" ", L"", TReplaceFlags() << rfReplaceAll).UpperCase(); };
	std::map<String, String> issuers = NumistaIssuers();

	int found = 0, count = 0;
	for (size_t i = 0; i < FAll.size(); ++i)
	{
		const TCoinRecord &r = FAll[i];
		if (r.NumistaItemId != 0 || (r.NumistaTypeId != 0 && r.NumistaTypeId != AType.Id) || r.List != NumistaItemList(AItem))
			continue;
		if (year != 0 && r.Year != 0 && (r.Year < year || r.Year > std::max(year, yearTo)))
			continue;
		bool match = r.NumistaTypeId == AType.Id;
		if (!match && !r.CatalogNumber.IsEmpty())
		{
			const String number = normalize(r.CatalogNumber);
			// Номер без подномера тоже совпадает: «C# 118» = «C# 118.3» (задача 40).
			for (size_t k = 0; k < AType.References.size() && !match; ++k)
				match = normalize(AType.References[k]) == number || NumberBase(normalize(AType.References[k])) == number;
			const String issuer = issuers[AnsiUpperCase(r.Country)];
			if (match && !issuer.IsEmpty() && !AType.IssuerCode.IsEmpty() && !AMatcher.SameBranch(issuer, AType.IssuerCode))
				match = false;
		}
		if (match)
		{
			found = r.Id;
			++count;
		}
	}
	return count == 0 ? 0 : (count == 1 ? found : -1);
}
//---------------------------------------------------------------------------
// Связать экземпляр программы AItemId с предметом Numista: тип и выпуск (если монета не
// связана), ✓, характеристики, тираж, индекс R, фото типа; свои фото предмета — если у
// экземпляра своих нет. Поля экземпляра и происхождение не меняются.
void TfmMain::LinkExistingItem(TNumistaClient &AClient, TNumistaMatcher &AMatcher, TJSONValue *AItem,
	const TNumistaTypeInfo &AType, int AItemId, int &APhotos, int &APhotosFailed)
{
	const TCoinRecord *r = nullptr;
	for (size_t i = 0; i < FAll.size(); ++i)
		if (FAll[i].Id == AItemId)
			r = &FAll[i];
	if (!r)
		throw Exception(L"Item not found: id = " + IntToStr(AItemId));
	const TCoinRecord coin = *r;
	const int typeId  = JsonNumber(AItem, L"type.id");
	const int issueId = JsonNumber(AItem, L"issue.id");

	if (coin.NumistaTypeId == 0 || (coin.NumistaIssueId == 0 && issueId != 0))
		FRepository->SetCoinNumista(coin.CoinId, typeId, issueId, AType.Title);
	FRepository->SetItemNumista(coin.Id, JsonNumber(AItem, L"id"));
	FRepository->SaveNumistaType(AType);
	if (issueId != 0)
		FRepository->SaveNumistaIssues(typeId, AMatcher.LoadIssues(typeId));
	const TNumistaComment comment = TNumistaComment::Parse(JsonText(AItem, L"private_comment"));
	if (comment.Rarity >= 0)
		FRepository->SetCoinRarity(coin.CoinId, comment.Rarity);

	APhotos += DownloadTypePhotos(AClient, AType, coin.CoinId, false, APhotosFailed);
	PriceWithDetails(AMatcher, typeId, issueId != 0 ? issueId : coin.NumistaIssueId);	// задача 34a
	TJSONArray *pictures = dynamic_cast<TJSONArray *>(AItem->FindValue(L"pictures"));
	for (int s = 0; pictures && s < 2 && s < pictures->Count; ++s)
	{
		const String url = JsonText(pictures->Items[s], L"url");
		if (url.IsEmpty() || !FPhotos->PhotoFile(coin.Id, 0, (TPhotoSide)s).IsEmpty())
			continue;
		try
		{
			std::unique_ptr<TGraphic> image(AClient.DownloadImage(url));
			FPhotos->SetItemPhoto(coin.Id, (TPhotoSide)s, image.get(), L"numista", String());
			++APhotos;
		}
		catch (Exception &)
		{
			++APhotosFailed;
		}
	}
}
//---------------------------------------------------------------------------
// Один предмет коллекции Numista -> монета и экземпляр программы (origin = numista).
void TfmMain::ImportNumistaItem(TNumistaClient &AClient, TNumistaMatcher &AMatcher, TJSONValue *AItem,
	const TNumistaTypeInfo &AType, int &ACountries, int &APhotos, int &APhotosFailed)
{
	const int typeId  = JsonNumber(AItem, L"type.id");
	const int issueId = JsonNumber(AItem, L"issue.id");

	TCoinRecord r;
	bool created = false;
	r.Country = ImportCountry(AType, AMatcher, created);
	if (created)
		++ACountries;
	r.Period       = AType.Rulers.Pos(L";") > 0 ? AType.Rulers.SubString(1, AType.Rulers.Pos(L";") - 1).Trim() : AType.Rulers;
	r.Currency     = AType.CurrencyName;
	r.Denomination = !AType.ValueText.Trim().IsEmpty() ? AType.ValueText.Trim() : JsonText(AItem, L"type.title");
	ItemYears(AItem, AType, r.Year, r.YearTo);
	r.CatalogNumber = AType.Reference;
	r.DiameterMm    = AType.Size;

	// Экземпляр: состояние (шкала Numista g … unc есть и у нас), количество, дата покупки.
	const String grade = JsonText(AItem, L"grade").UpperCase();
	const std::vector<TCondition> scale = FRepository->Lookups().Conditions();
	for (size_t i = 0; i < scale.size(); ++i)
		if (SameText(scale[i].Code, grade))
			r.Condition = scale[i].Code;
	r.Quantity = std::max(1, JsonNumber(AItem, L"quantity"));
	const String acquired = JsonText(AItem, L"acquisition_date");
	TDateTime date;
	if (acquired.Length() >= 10 && TryEncodeDate(StrToIntDef(acquired.SubString(1, 4), 0),
		StrToIntDef(acquired.SubString(6, 2), 0), StrToIntDef(acquired.SubString(9, 2), 0), date))
		r.PurchaseDate = date;

	// Комментарий: атрибуты S / C / R (задача 13a); обычный текст без атрибутов — целиком.
	const String privateComment = JsonText(AItem, L"private_comment").Trim();
	const TNumistaComment comment = TNumistaComment::Parse(privateComment);
	r.SwapInfo = comment.Swap;
	r.Comment  = comment.Text;
	if (comment.Swap.IsEmpty() && comment.Text.IsEmpty() && comment.Rarity < 0)
		r.Comment = privateComment;
	// Цена покупки в любой валюте (задача 57).
	const String price = JsonText(AItem, L"price.value"), currency = JsonText(AItem, L"price.currency");
	if (!price.IsEmpty())
	{
		r.PurchasePrice    = StrToFloatDef(price, 0.0, TFormatSettings::Invariant());
		r.PurchaseCurrency = r.PurchasePrice > 0.0 ? currency.Trim().UpperCase() : String();
	}
	r.Origin = L"numista";
	// На обмен (задача 47a): в список обмена, заметка для партнёров — в комментарий.
	r.List = NumistaItemList(AItem);
	const String publicComment = JsonText(AItem, L"public_comment").Trim();
	if (!r.List.IsEmpty() && !publicComment.IsEmpty())
		r.Comment = publicComment + (r.Comment.IsEmpty() ? String() : L"; " + r.Comment);

	FRepository->Save(r);
	FRepository->SetCoinNumista(r.CoinId, typeId, issueId, AType.Title);
	FRepository->SetItemNumista(r.Id, JsonNumber(AItem, L"id"));
	FRepository->SaveNumistaType(AType);
	if (comment.Rarity >= 0)
		FRepository->SetCoinRarity(r.CoinId, comment.Rarity);
	if (issueId != 0)
		FRepository->SaveNumistaIssues(typeId, AMatcher.LoadIssues(typeId));

	// Фото: типа (как в задаче 17b) и свои фото предмета на Numista — фото экземпляра
	// (первое — аверс, второе — реверс).
	APhotos += DownloadTypePhotos(AClient, AType, r.CoinId, false, APhotosFailed);
	PriceWithDetails(AMatcher, typeId, issueId);	// задача 34a
	TJSONArray *pictures = dynamic_cast<TJSONArray *>(AItem->FindValue(L"pictures"));
	for (int s = 0; pictures && s < 2 && s < pictures->Count; ++s)
	{
		const String url = JsonText(pictures->Items[s], L"url");
		if (url.IsEmpty())
			continue;
		try
		{
			std::unique_ptr<TGraphic> image(AClient.DownloadImage(url));
			FPhotos->SetItemPhoto(r.Id, (TPhotoSide)s, image.get(), L"numista", String());
			++APhotos;
		}
		catch (Exception &)
		{
			++APhotosFailed;
		}
	}
}
//---------------------------------------------------------------------------
// Help → Contents: оглавление помощи на текущем языке (задача 18).
void __fastcall TfmMain::actHelpContentsExecute(TObject *Sender)
{
	ShowHelp(L"index");
}
//---------------------------------------------------------------------------
void __fastcall TfmMain::NumistaLinkClick(TObject *Sender)
{
	if (FDetailsTypeId != 0)
		ShellExecuteW(Handle, L"open", TNumistaMatcher::TypeUrl(FDetailsTypeId).c_str(), nullptr, nullptr, SW_SHOWNORMAL);
}
//---------------------------------------------------------------------------
void __fastcall TfmMain::actExitExecute(TObject *Sender)
{
	Close();
}
//---------------------------------------------------------------------------
void __fastcall TfmMain::actRefreshExecute(TObject *Sender)
{
	LoadItems();
}
//---------------------------------------------------------------------------
void __fastcall TfmMain::actAboutExecute(TObject *Sender)
{
	// Окно «О программе» (задача 22).
	TfmAbout::Execute(this, AppConfig().DbPath, FDatabase->SchemaVersion());
}
//---------------------------------------------------------------------------
namespace
{
	// Для mailto: (RFC 6068) — UTF-8, всё кроме незарезервированных символов — %XX.
	String MailtoEncode(const String &AText)
	{
		const UTF8String utf8 = UTF8String(AText);
		String result;
		for (int i = 1; i <= utf8.Length(); ++i)
		{
			const unsigned char ch = (unsigned char)utf8[i];
			if ((ch >= 'A' && ch <= 'Z') || (ch >= 'a' && ch <= 'z') || (ch >= '0' && ch <= '9')
				|| ch == '-' || ch == '.' || ch == '_' || ch == '~')
				result += (wchar_t)ch;
			else
				result += L"%" + IntToHex((int)ch, 2);
		}
		return result;
	}
}
//---------------------------------------------------------------------------
// Довідка → «Повідомити про проблему» (задача 37): письмо автору с версией программы,
// Windows, языком и размером коллекции; нет почтовой программы — текст письма в буфер обмена.
void __fastcall TfmMain::actReportProblemExecute(TObject *Sender)
{
	const String nl = L"\r\n";
	const String subject = Format(Tr(L"Report.Subject"), ARRAYOFCONST((AppInfo::Version)));
	const String body = Tr(L"Report.What") + nl + nl + nl
		+ Tr(L"Report.Did") + nl + nl + nl
		+ Tr(L"Report.Expected") + nl + nl + nl
		+ Tr(L"Report.Attach") + nl + nl
		+ L"-----" + nl
		+ L"Coins Collection " + AppInfo::Version + nl
		+ TOSVersion::ToString() + nl
		+ Format(Tr(L"Report.Language"), ARRAYOFCONST((AppConfig().Language))) + nl
		+ Format(Tr(L"Report.Coins"), ARRAYOFCONST(((int)FAll.size())));
	const String url = L"mailto:" + AppInfo::Email + L"?subject=" + MailtoEncode(subject) + L"&body=" + MailtoEncode(body);
	if ((INT_PTR)ShellExecuteW(Handle, L"open", url.c_str(), nullptr, nullptr, SW_SHOWNORMAL) > 32)
		return;
	Clipboard()->AsText = subject + nl + nl + body;
	Application->MessageBox(Format(Tr(L"Report.NoMail"), ARRAYOFCONST((AppInfo::Email))).c_str(),
		StripHotkey(actReportProblem->Caption).c_str(), MB_OK | MB_ICONINFORMATION);
}
//---------------------------------------------------------------------------
// Перечитать коллекцию из БД; текущая запись сохраняется по Id.
void TfmMain::LoadItems()
{
	const int current = CurrentId();

	FConditionOrder.clear();
	const std::vector<TCondition> conditions = FRepository->Lookups().Conditions();
	for (size_t i = 0; i < conditions.size(); ++i)
		FConditionOrder[conditions[i].Code] = conditions[i].SortOrder;

	FAll = FRepository->LoadAll();
	FPrices = FRepository->LoadNumistaPrices(AppConfig().NumistaPriceCurrency);
	FThumbFiles.clear();	// фото могли измениться (карточка, Numista, импорт) — задача 41
	FThumbs.clear();
	// Обмен и коллекция по монетам (задача 47).
	FSwapQty.clear();
	FCollectionQty.clear();
	FSwapPending.clear();
	FCollectionUploaded.clear();
	FCollectionCount = FSwapCount = FWishCount = 0;
	for (size_t i = 0; i < FAll.size(); ++i)
	{
		const TCoinRecord &r = FAll[i];
		if (r.List.IsEmpty())
		{
			FCollectionQty[r.CoinId] += r.Quantity;
			if (r.NumistaItemId != 0)
				FCollectionUploaded.insert(r.CoinId);
			++FCollectionCount;
		}
		else if (r.List == L"swap")
		{
			FSwapQty[r.CoinId] += r.Quantity;
			if (r.NumistaItemId == 0)
				++FSwapPending[r.CoinId];
			++FSwapCount;
		}
		else if (r.List == L"wish")
			++FWishCount;
	}
	// Желаемое, которое уже есть в коллекции (задача 48): тот же тип Numista или страна + номер, год коллекции —
	// в годах желаемого.
	FWishOwned.clear();
	if (FWishCount > 0)
	{
		std::map<String, std::vector<const TCoinRecord *> > byNumber;
		std::map<int, std::vector<const TCoinRecord *> > byType;
		for (size_t i = 0; i < FAll.size(); ++i)
			if (FAll[i].List.IsEmpty())
			{
				if (!NumberKey(FAll[i]).IsEmpty())
					byNumber[NumberKey(FAll[i])].push_back(&FAll[i]);
				if (FAll[i].NumistaTypeId != 0)
					byType[FAll[i].NumistaTypeId].push_back(&FAll[i]);
			}
		for (size_t i = 0; i < FAll.size(); ++i)
		{
			const TCoinRecord &w = FAll[i];
			if (w.List != L"wish" || FWishOwned.count(w.CoinId))
				continue;
			std::set<int> years;
			std::vector<const TCoinRecord *> candidates = byNumber[NumberKey(w)];
			if (w.NumistaTypeId != 0)
				candidates.insert(candidates.end(), byType[w.NumistaTypeId].begin(), byType[w.NumistaTypeId].end());
			const int to = w.YearTo != 0 ? w.YearTo : w.Year;
			for (size_t k = 0; k < candidates.size(); ++k)
				if (w.Year == 0 || (candidates[k]->Year >= w.Year && candidates[k]->Year <= to))
					years.insert(candidates[k]->Year);
			if (years.empty() || (NumberKey(w).IsEmpty() && w.NumistaTypeId == 0))
				continue;
			String text;
			for (std::set<int>::const_iterator y = years.begin(); y != years.end(); ++y)
				text += (text.IsEmpty() ? String() : String(L", ")) + (*y != 0 ? YearText(*y) : String(L"\u2014"));
			FWishOwned[w.CoinId] = text;
		}
	}

	// Отметки — только у существующих экземпляров (удаление, импорт).
	std::set<int> ids;
	for (size_t i = 0; i < FAll.size(); ++i)
		ids.insert(FAll[i].Id);
	for (std::set<int>::iterator it = FChecked.begin(); it != FChecked.end(); )
		it = ids.count(*it) ? std::next(it) : FChecked.erase(it);

	// Текст для поиска: поля через разделитель, в верхнем регистре; надписи связанного типа — задача 60.
	const std::map<int, String> letterings = FRepository->NumistaLetterings();
	const String sep = String(L'\x1F');
	FSearchTexts.clear();
	FSearchTexts.reserve(FAll.size());
	for (size_t i = 0; i < FAll.size(); ++i)
	{
		const TCoinRecord &r = FAll[i];
		const std::map<int, String>::const_iterator letter = r.NumistaTypeId != 0 ? letterings.find(r.NumistaTypeId)
			: letterings.end();
		FSearchTexts.push_back(AnsiUpperCase(r.Country + sep + r.Period + sep + r.Currency + sep
			+ r.Denomination + sep + YearText(r.Year, r.YearTo) + sep + r.Subject + sep
			+ r.Variety + sep + r.CatalogNumber + sep + r.Comment + sep + r.NumistaTitle + sep + r.Composition()
			+ sep + (letter != letterings.end() ? letter->second : String())));
	}

	LoadCountries();
	BuildTree();
	ApplyFilter();
	SelectId(current);
}
//---------------------------------------------------------------------------
void TfmMain::LoadCountries()
{
	FCountryByName.clear();
	FCountryById.clear();
	const std::vector<TCountry> countries = FRepository->Lookups().Countries();
	for (size_t i = 0; i < countries.size(); ++i)
	{
		FCountryByName[AnsiUpperCase(countries[i].Name)] = countries[i];
		FCountryById[countries[i].Id] = countries[i];
	}
}
//---------------------------------------------------------------------------
const TCountry &TfmMain::PlaceOf(const TCountry &ACountry) const
{
	if (ACountry.ParentId == 0)
		return ACountry;
	// Один уровень: родитель, вложенный сам (так быть не должно), не считается.
	std::map<int, TCountry>::const_iterator it = FCountryById.find(ACountry.ParentId);
	return it == FCountryById.end() || it->second.ParentId != 0 ? ACountry : it->second;
}
//---------------------------------------------------------------------------
// Страна -> страна: вложить; -> континент: под континент (и из «Зниклі»);
// -> «Без континенту»: без континента; -> «Зниклі держави»: исчезнувшая. Всё, кроме вложения, — вынуть.
bool TfmMain::DropCountry(const TNavNode &ATarget, TCountry &ACountry) const
{
	const TCountry old = ACountry;
	switch (ATarget.Kind)
	{
		case nkCountry:
			ACountry.ParentId = ATarget.Id;
			break;
		case nkContinent:
			ACountry.ParentId = 0;
			ACountry.ContinentId = ATarget.Id;
			ACountry.IsExist = true;
			break;
		case nkNoContinent:
			ACountry.ParentId = 0;
			ACountry.ContinentId = 0;
			ACountry.IsExist = true;
			break;
		case nkExtinct:
			ACountry.ParentId = 0;
			ACountry.IsExist = false;
			break;
		default:
			return false;
	}
	return ACountry.ParentId != old.ParentId || ACountry.ContinentId != old.ContinentId
		|| ACountry.IsExist != old.IsExist;
}
//---------------------------------------------------------------------------
TTreeNode *TfmMain::AddNavNode(TTreeNode *AParent, int AKind, int AId, const String &AName, int ACount)
{
	TNavNode node;
	node.Kind = AKind;
	node.Id   = AId;
	node.Key  = IntToStr(AKind) + L":" + IntToStr(AId);
	FNav.push_back(node);
	return tvNav->Items->AddChildObject(AParent, AName + L" (" + IntToStr(ACount) + L")",
		reinterpret_cast<void *>((NativeInt)(FNav.size() - 1)));
}
//---------------------------------------------------------------------------
// Дерево: All -> континенты -> страны (-> вложенные страны, задача 50), плюс No continent и Extinct states.
// В скобках — число экземпляров (поиск и Need to replace на счётчики не влияют).
// Выбранный узел и раскрытые узлы сохраняются по ключу.
void TfmMain::BuildTree()
{
	const bool firstBuild = tvNav->Items->Count == 0;
	String selectedKey;
	std::set<String> expanded;
	for (int i = 0; i < tvNav->Items->Count; ++i)
	{
		TTreeNode *n = tvNav->Items->Item[i];
		const String key = FNav[(NativeInt)n->Data].Key;
		if (n->Expanded)
			expanded.insert(key);
		if (n == tvNav->Selected)
			selectedKey = key;
	}

	// Экземпляры по странам.
	std::map<int, int> byCountry;
	int unknown = 0;	// страна записи не найдена в справочнике (не должно быть)
	for (size_t i = 0; i < FAll.size(); ++i)
	{
		if (!FAll[i].List.IsEmpty())
			continue;	// дерево стран — только коллекция (задача 47)
		std::map<String, TCountry>::const_iterator c = FCountryByName.find(AnsiUpperCase(FAll[i].Country));
		if (c == FCountryByName.end())
			++unknown;
		else
			++byCountry[c->second.Id];
	}
	std::vector<TCountry> countries;
	for (std::map<String, TCountry>::const_iterator it = FCountryByName.begin(); it != FCountryByName.end(); ++it)
		countries.push_back(it->second);
	std::sort(countries.begin(), countries.end(),
		[](const TCountry &A, const TCountry &B) { return AnsiCompareText(A.Name, B.Name) < 0; });
	std::vector<TContinent> continents = FRepository->Lookups().Continents();
	std::sort(continents.begin(), continents.end(),
		[](const TContinent &A, const TContinent &B) { return A.Id < B.Id; });
	auto count = [&byCountry](int AId) { std::map<int, int>::const_iterator it = byCountry.find(AId); return it == byCountry.end() ? 0 : it->second; };

	// Вложенные страны (задача 50): родитель -> вложенные (по алфавиту); в узле родителя — и их монеты.
	std::map<int, std::vector<TCountry> > nested;
	std::vector<TCountry> top;
	for (size_t i = 0; i < countries.size(); ++i)
		if (PlaceOf(countries[i]).Id != countries[i].Id)
			nested[countries[i].ParentId].push_back(countries[i]);
		else
			top.push_back(countries[i]);
	auto total = [&](const TCountry &AParent)
	{
		int sum = count(AParent.Id);
		std::map<int, std::vector<TCountry> >::const_iterator it = nested.find(AParent.Id);
		if (it != nested.end())
			for (size_t i = 0; i < it->second.size(); ++i)
				sum += count(it->second[i].Id);
		return sum;
	};
	// Страна с монетами (своими или вложенных) и её вложенные с монетами.
	auto addCountry = [&](TTreeNode *AParent, const TCountry &ACountry)
	{
		const int sum = total(ACountry);
		if (sum == 0)
			return;
		TTreeNode *node = AddNavNode(AParent, nkCountry, ACountry.Id, ACountry.Name, sum);
		std::map<int, std::vector<TCountry> >::const_iterator it = nested.find(ACountry.Id);
		if (it != nested.end())
			for (size_t i = 0; i < it->second.size(); ++i)
				if (count(it->second[i].Id) > 0)
					AddNavNode(node, nkCountry, it->second[i].Id, it->second[i].Name, count(it->second[i].Id));
	};

	FBuildingTree = true;
	tvNav->Items->BeginUpdate();
	try
	{
		tvNav->Items->Clear();
		FNav.clear();
		// Каталог Numista (задача 56) — первым; содержимое — при раскрытии.
		AddCatNode(nullptr, nkCatalog, 0, L"cat-root", Tr(L"Main.Tree.Catalog"), true);

		TTreeNode *root = AddNavNode(nullptr, nkAll, 0, Tr(L"Main.Tree.All"), FCollectionCount);

		// Континенты (всегда, даже с 0) и их существующие страны с монетами.
		for (size_t k = 0; k < continents.size(); ++k)
		{
			int sum = 0;
			for (size_t i = 0; i < top.size(); ++i)
				if (top[i].IsExist && top[i].ContinentId == continents[k].Id)
					sum += total(top[i]);
			TTreeNode *node = AddNavNode(root, nkContinent, continents[k].Id, continents[k].Name, sum);
			for (size_t i = 0; i < top.size(); ++i)
				if (top[i].IsExist && top[i].ContinentId == continents[k].Id)
					addCountry(node, top[i]);
		}

		// Страны без континента — только если у них есть монеты.
		int noContinent = unknown;
		for (size_t i = 0; i < top.size(); ++i)
			if (top[i].IsExist && top[i].ContinentId == 0)
				noContinent += total(top[i]);
		if (noContinent > 0)
		{
			TTreeNode *node = AddNavNode(root, nkNoContinent, 0, Tr(L"Main.Tree.NoContinent"), noContinent);
			for (size_t i = 0; i < top.size(); ++i)
				if (top[i].IsExist && top[i].ContinentId == 0)
					addCountry(node, top[i]);
		}

		// Исчезнувшие государства — только здесь, не под своим континентом.
		int extinct = 0;
		for (size_t i = 0; i < top.size(); ++i)
			if (!top[i].IsExist)
				extinct += total(top[i]);
		TTreeNode *extinctNode = AddNavNode(root, nkExtinct, 0, Tr(L"Main.Tree.Extinct"), extinct);
		for (size_t i = 0; i < top.size(); ++i)
			if (!top[i].IsExist)
				addCountry(extinctNode, top[i]);

		// Список обмена (задача 47) — отдельный узел после All.
		AddNavNode(nullptr, nkSwap, 0, Tr(L"Main.Tree.Swap"), FSwapCount);
		// Список желаемого (задача 48).
		AddNavNode(nullptr, nkWish, 0, Tr(L"Main.Tree.Wish"), FWishCount);
		// Отмеченные из любых стран — отдельный узел после All (задача 13e).
		FCheckedNode = AddNavNode(nullptr, nkChecked, 0, Tr(L"Main.Tree.Checked"), (int)FChecked.size());

		// Восстановить раскрытие и выбор (при первом построении — раскрыт и выбран All).
		TTreeNode *select = root;
		for (int i = 0; i < tvNav->Items->Count; ++i)
		{
			TTreeNode *n = tvNav->Items->Item[i];
			const String key = FNav[(NativeInt)n->Data].Key;
			if (firstBuild ? n == root : expanded.count(key) > 0)
				n->Expand(false);
			if (!selectedKey.IsEmpty() && key == selectedKey)
				select = n;
		}
		tvNav->Selected = select;
	}
	__finally
	{
		tvNav->Items->EndUpdate();
		FBuildingTree = false;
	}
}
//---------------------------------------------------------------------------
const TfmMain::TNavNode *TfmMain::CurrentNode() const
{
	if (!tvNav->Selected)
		return nullptr;
	const NativeInt index = (NativeInt)tvNav->Selected->Data;
	return index >= 0 && index < (NativeInt)FNav.size() ? &FNav[index] : nullptr;
}
//---------------------------------------------------------------------------
bool TfmMain::MatchNode(const TCoinRecord &ARecord, const TNavNode &ANode) const
{
	if (ANode.Kind == nkChecked)
		return FChecked.count(ARecord.Id) > 0;
	if (ANode.Kind == nkSwap)
		return ARecord.List == L"swap";
	if (ANode.Kind == nkWish)
		return ARecord.List == L"wish";
	if (!ARecord.List.IsEmpty())
		return false;	// остальные узлы — только коллекция (задача 47)
	if (ANode.Kind == nkAll)
		return true;
	std::map<String, TCountry>::const_iterator it = FCountryByName.find(AnsiUpperCase(ARecord.Country));
	if (it == FCountryByName.end())
		return ANode.Kind == nkNoContinent;
	// Вложенная страна — в узле родителя и там, где показан родитель (задача 50).
	const TCountry &c = PlaceOf(it->second);
	switch (ANode.Kind)
	{
		case nkCountry:     return it->second.Id == ANode.Id || c.Id == ANode.Id;
		case nkExtinct:     return !c.IsExist;
		case nkNoContinent: return c.IsExist && c.ContinentId == 0;
		case nkContinent:   return c.IsExist && c.ContinentId == ANode.Id;
	}
	return false;
}
//---------------------------------------------------------------------------
// Показанные записи = узел дерева И поиск И Need to replace.
void TfmMain::ApplyFilter()
{
	const int current = CurrentId();
	const TNavNode *node = CurrentNode();
	if (node && IsCatalogKind(node->Kind))
	{
		ShowCatalog();	// задача 56
		return;
	}
	if (FCatPanel && FCatPanel->Visible)
	{
		FCatPanel->Visible = false;
		dgItems->Visible   = true;
	}
	const std::vector<String> search = SearchParts(edSearch->Text);
	const bool onlyReplace = actNeedToReplace->Checked;

	FItems.clear();
	for (size_t i = 0; i < FAll.size(); ++i)
	{
		const TCoinRecord &r = FAll[i];
		if (node && !MatchNode(r, *node))
			continue;
		if (onlyReplace && !r.NeedToReplace)
			continue;
		if (!MatchesSearch(FSearchTexts[i], search))
			continue;
		FItems.push_back(r);
	}

	UpdateColumns();
	SortItems();
	UpdateRowCount();
	SelectId(current);
	dgItems->Invalidate();
	UpdateStatus();
	UpdateDetails();
}
//---------------------------------------------------------------------------
// Колонка Country не нужна, когда выбрана одна страна, — вместо неё Subject (задача 27):
// у памятных монет одной страны строки отличаются только сюжетом. Ширины, заданные
// пользователем мышью, запоминаются по логическим колонкам.
void TfmMain::UpdateColumns()
{
	// «Країна» и «Сюжет» — как отмечено в меню, без скрытия при выбранной стране (задача 46).
	const bool showPrice = AppConfig().NumistaLoadPrices;	// задача 34
	std::vector<int> columns;
	for (size_t i = 0; i < FOrder.size(); ++i)	// в порядке пользователя (задача 42)
		if (const int c = FOrder[i])
			if ((c != icNumistaPrice || showPrice) && FColumnOn[c])
				columns.push_back(c);
	columns.insert(columns.begin(), icCheck);
	if (columns == FColumns && dgItems->ColCount == (int)columns.size())
		return;

	SyncUserWidths();
	// Колонке — её последняя ширина от подгонки (нет — естественная): иначе следующая подгонка
	// приняла бы разницу за ширину, заданную мышью. WM_SIZE во время перестановки (появилась /
	// исчезла прокрутка) не подгоняет — ширины ещё от старого набора колонок.
	FFitting = true;
	FColumns = columns;
	dgItems->ColCount = (int)FColumns.size();
	for (size_t i = 0; i < FColumns.size(); ++i)
	{
		const int c = FColumns[i];
		dgItems->ColWidths[(int)i] = FFitWidth[c] != 0 ? FFitWidth[c] : FColWidths[c];
	}
	FFitting = false;

	// Сортировка по скрытой колонке теряет смысл — вернуть порядок по году.
	if (std::find(FColumns.begin(), FColumns.end(), FSortColumn) == FColumns.end())
	{
		FSortColumn = icYear;
		FSortAscending = true;
	}
	FitColumns();
}
//---------------------------------------------------------------------------
int TfmMain::MinFitWidth(int AColumn)
{
	switch (AColumn)
	{
		case icCountry:      return ScaleValue(80);
		case icPeriod:       return ScaleValue(80);
		case icCurrency:     return ScaleValue(70);
		case icDenomination: return ScaleValue(70);
		case icSubject:      return ScaleValue(60);
		case icComposition:  return ScaleValue(60);
	}
	return 0;
}
//---------------------------------------------------------------------------
// Ширина, отличная от заданной подгонкой, — изменена мышью: дальше она естественная и не подгоняется.
void TfmMain::SyncUserWidths()
{
	for (size_t i = 0; i < FColumns.size() && (int)i < dgItems->ColCount; ++i)
	{
		const int c = FColumns[i];
		const int width = dgItems->ColWidths[(int)i];
		if (FFitWidth[c] != 0 && width != FFitWidth[c])
		{
			FUserWidth[c]  = true;
			FColWidths[c]  = width;
		}
	}
}
//---------------------------------------------------------------------------
// Все колонки — в ширину списка (задача 34a): не помещаются — текстовые колонки (страна, период,
// валюта, номинал, сюжет, металл) сужаются пропорционально до MinFitWidth, текст — с «…»;
// остаётся место — его занимает «Сюжет» (задача 27). Колонки, заданные мышью, не меняются;
// не хватает и наименьших ширин — горизонтальная прокрутка.
void TfmMain::FitColumns(int ARetry)
{
	// Без окна сетки не считать: ClientWidth создал бы окна формы в конструкторе, раньше
	// строк панели подробностей (их OnResize — обращение к ещё не созданным строкам).
	if (!dgItems->HandleAllocated() || dgItems->ColCount != (int)FColumns.size() || FFitting)
		return;
	// Смена ширин может показать / убрать прокрутку — WM_SIZE во время подгонки не повторяет её.
	FFitting = true;
	SyncUserWidths();

	std::vector<int> widths(FColumns.size());
	int need = 0, room = 0;
	int subject = -1;
	for (size_t i = 0; i < FColumns.size(); ++i)
	{
		const int c = FColumns[i];
		widths[i] = FColWidths[c];
		if (c == icSubject && !FUserWidth[c])
		{
			subject = (int)i;
			widths[i] = ScaleValue(cMinSubjectWidth);	// растягивается на свободное место ниже
		}
		need += widths[i] + dgItems->GridLineWidth;
		if (!FUserWidth[c] && MinFitWidth(c) > 0)
			room += std::max(0, widths[i] - MinFitWidth(c));
	}
	const int avail = dgItems->ClientWidth;
	if (need > avail && room > 0)
	{
		const double factor = std::min(1.0, double(need - avail) / room);
		for (size_t i = 0; i < FColumns.size(); ++i)
		{
			const int c = FColumns[i];
			if (!FUserWidth[c] && MinFitWidth(c) > 0 && widths[i] > MinFitWidth(c))
				widths[i] -= (int)ceil((widths[i] - MinFitWidth(c)) * factor);
		}
	}
	else if (need < avail && subject >= 0)
		widths[subject] += avail - need;

	for (size_t i = 0; i < FColumns.size(); ++i)
	{
		FFitWidth[FColumns[i]] = widths[i];
		if (dgItems->ColWidths[(int)i] != widths[i])
			dgItems->ColWidths[(int)i] = widths[i];
	}
	FFitting = false;
	// Ширина изменилась (появилась / исчезла вертикальная прокрутка) — ещё раз, не больше двух.
	if (dgItems->ClientWidth != avail && ARetry < 2)
		FitColumns(ARetry + 1);
}
//---------------------------------------------------------------------------
// [Grid] ini (задача 41): включённые колонки и высота строк; порядок колонок (задача 42).
void TfmMain::LoadGridSettings()
{
	std::unique_ptr<TStringList> hidden(new TStringList());
	hidden->CommaText = AppConfig().GridHidden;
	for (int c = 0; c < icCount; ++c)
		FColumnOn[c] = c == icCheck || c == icDenomination || hidden->IndexOf(cColumnIni[c]) < 0;
	// Колонки фото Numista (задача 51): в настройках 0.5.0 их нет — видны, если видны миниатюры,
	// которые раньше показывали и фото каталога; после этого — по Hidden, как остальные.
	if (!AppConfig().GridTypeThumbs)
	{
		FColumnOn[icTypeObverse] = FColumnOn[icObverse];
		FColumnOn[icTypeReverse] = FColumnOn[icReverse];
		// Hidden пишется при закрытии как прочитан — скрытые новые колонки дописать сразу.
		for (int c = icTypeObverse; c <= icTypeReverse; ++c)
			if (!FColumnOn[c])
				AppConfig().GridHidden += (AppConfig().GridHidden.IsEmpty() ? String() : String(L",")) + cColumnIni[c];
		AppConfig().GridTypeThumbs = true;
	}
	// Колонка «Ціна купівлі» (задача 57): в прежних настройках её нет — скрыта по умолчанию.
	if (!AppConfig().GridPurchasePrice)
	{
		if (FColumnOn[icPurchasePrice])
		{
			FColumnOn[icPurchasePrice] = false;
			AppConfig().GridHidden += (AppConfig().GridHidden.IsEmpty() ? String() : String(L",")) + cColumnIni[icPurchasePrice];
		}
		AppConfig().GridPurchasePrice = true;
	}
	// Выравнивание (задача 46): "ключ:l|c|r"; неизвестное — по умолчанию.
	std::unique_ptr<TStringList> align(new TStringList());
	align->CommaText = AppConfig().GridAlign;
	for (int c = 0; c < icCount; ++c)
		FAlign[c] = DefaultAlign(c);
	for (int i = 0; i < align->Count; ++i)
	{
		const String item = align->Strings[i];
		const int colon = item.Pos(L":");
		if (colon <= 1 || colon + 1 > item.Length())
			continue;
		const wchar_t code = item[colon + 1];
		for (int c = icCountry; c < icCount; ++c)
			if (item.SubString(1, colon - 1) == cColumnIni[c] && (code == L'l' || code == L'c' || code == L'r')
				&& !IsThumbColumn(c))
				FAlign[c] = code;
	}
	// Ширины, заданные мышью (задача 44).
	const std::map<String, int> &widths = AppConfig().GridWidths;
	for (int c = icCountry; c < icCount; ++c)
	{
		std::map<String, int>::const_iterator it = widths.find(cColumnIni[c]);
		if (it != widths.end() && !IsThumbColumn(c))
		{
			FColWidths[c] = std::max(16, it->second);
			FUserWidth[c] = true;
		}
	}

	// Порядок: известные ключи из Order; остальные (пусто, новая колонка) — после соседа слева по умолчанию.
	FOrder.assign(1, icCheck);
	std::unique_ptr<TStringList> order(new TStringList());
	order->CommaText = AppConfig().GridOrder;
	for (int i = 0; i < order->Count; ++i)
		for (int c = icCountry; c < icCount; ++c)
			if (order->Strings[i] == cColumnIni[c] && std::find(FOrder.begin(), FOrder.end(), c) == FOrder.end())
				FOrder.push_back(c);
	for (int c = icCountry; c < icCount; ++c)
		if (std::find(FOrder.begin(), FOrder.end(), c) == FOrder.end())
			FOrder.insert(std::find(FOrder.begin(), FOrder.end(), c - 1) + 1, c);
	SetRowHeight(AppConfig().GridRowHeight);
}
//---------------------------------------------------------------------------
void TfmMain::SaveGridSettings()
{
	String hidden;
	for (int c = 0; c < icCount; ++c)
		if (!FColumnOn[c])
			hidden += (hidden.IsEmpty() ? String() : String(L",")) + cColumnIni[c];
	String order;	// по умолчанию — пусто
	bool custom = false;
	for (size_t i = 1; i < FOrder.size(); ++i)
	{
		order += (order.IsEmpty() ? String() : String(L",")) + cColumnIni[FOrder[i]];
		custom = custom || FOrder[i] != (int)i;
	}
	AppConfig().GridHidden    = hidden;
	AppConfig().GridRowHeight = FRowHeight;
	AppConfig().GridOrder     = custom ? order : String();
	String align;
	for (int c = icCountry; c < icCount; ++c)
		if (FAlign[c] != DefaultAlign(c))
			align += (align.IsEmpty() ? String() : String(L",")) + cColumnIni[c] + L":" + String(FAlign[c]);
	AppConfig().GridAlign     = align;
	StoreColumnWidths();
	AppConfig().Save();
}
//---------------------------------------------------------------------------
// Высота строк данных; заголовок — прежний. Колонки миниатюр — квадрат по высоте строки.
// AHeight — как при масштабе 100% (18 / 40 / 64, так и в ini); в пикселях — по масштабу экрана (задача 55).
void TfmMain::SetRowHeight(int AHeight)
{
	FRowHeight = AHeight;
	dgItems->DefaultRowHeight = ScaleValue(AHeight);
	dgItems->RowHeights[0] = ScaleValue(cRowHeights[0]);
	// Квадрат по высоте строки, но не уже заголовка («Аверс Numista», задача 51).
	dgItems->Canvas->Font = dgItems->Font;
	for (int c = icObverse; c <= icTypeReverse; ++c)
		FColWidths[c] = std::max(dgItems->Canvas->TextWidth(Tr(cColumnKeys[c])) + ScaleValue(12),
			dgItems->DefaultRowHeight + ScaleValue(8));
	for (size_t i = 0; i < FColumns.size() && (int)i < dgItems->ColCount; ++i)
		if (IsThumbColumn(FColumns[i]))
		{
			dgItems->ColWidths[(int)i] = FColWidths[FColumns[i]];
			FFitWidth[FColumns[i]] = FColWidths[FColumns[i]];
		}
	FThumbs.clear();
}
//---------------------------------------------------------------------------
// Меню заголовка (задача 41): колонки с галочками, высота строк, «Типові стовпці».
void __fastcall TfmMain::ColumnsMenuPopup(TObject *Sender)
{
	if (!FColumnsMenu)
		FColumnsMenu = new TPopupMenu(this);
	FColumnsMenu->Items->Clear();
	TMenuItem *title = new TMenuItem(FColumnsMenu);
	title->Caption = Tr(L"Main.Columns.Title");
	title->Enabled = false;
	FColumnsMenu->Items->Add(title);
	for (int c = icCountry; c < icCount; ++c)
	{
		TMenuItem *item = new TMenuItem(FColumnsMenu);
		item->Caption = c == icNumistaPrice ? Format(Tr(cColumnKeys[c]), ARRAYOFCONST((AppConfig().NumistaPriceCurrency)))
			: (c == icUploaded ? Tr(L"Main.Columns.Uploaded") : Tr(cColumnKeys[c]));
		item->Checked = FColumnOn[c];
		item->Enabled = c != icDenomination;	// по номиналу строка узнаётся
		item->Tag     = c;
		item->OnClick = ColumnMenuClick;
		FColumnsMenu->Items->Add(item);
	}
	FColumnsMenu->Items->Add(NewLine());
	TMenuItem *heights = new TMenuItem(FColumnsMenu);
	heights->Caption = Tr(L"Main.Columns.RowHeight");
	const wchar_t *const heightKeys[] = { L"Main.Columns.RowNormal", L"Main.Columns.RowMedium", L"Main.Columns.RowLarge" };
	for (int i = 0; i < 3; ++i)
	{
		TMenuItem *item = new TMenuItem(FColumnsMenu);
		item->Caption    = Tr(heightKeys[i]);
		item->RadioItem  = true;
		item->GroupIndex = 1;
		item->Checked    = FRowHeight == cRowHeights[i];
		item->Tag        = cRowHeights[i];
		item->OnClick    = RowHeightMenuClick;
		heights->Add(item);
	}
	FColumnsMenu->Items->Add(heights);
	TMenuItem *align = new TMenuItem(FColumnsMenu);
	align->Caption = Tr(L"Main.Columns.Align");
	align->Enabled = FMenuColumn > icCheck && FMenuColumn < icCount && !IsThumbColumn(FMenuColumn);
	const wchar_t *const alignKeys[] = { L"Main.Columns.AlignLeft", L"Main.Columns.AlignCenter", L"Main.Columns.AlignRight" };
	const wchar_t alignCodes[] = { L'l', L'c', L'r' };
	for (int i = 0; i < 3 && align->Enabled; ++i)
	{
		TMenuItem *item = new TMenuItem(FColumnsMenu);
		item->Caption    = Tr(alignKeys[i]);
		item->RadioItem  = true;
		item->GroupIndex = 2;
		item->Checked    = FAlign[FMenuColumn] == alignCodes[i];
		item->Tag        = alignCodes[i];
		item->OnClick    = AlignMenuClick;
		align->Add(item);
	}
	FColumnsMenu->Items->Add(align);
	TMenuItem *defaults = new TMenuItem(FColumnsMenu);
	defaults->Caption = Tr(L"Main.Columns.Default");
	defaults->OnClick = DefaultColumnsClick;
	FColumnsMenu->Items->Add(defaults);
}
//---------------------------------------------------------------------------
void __fastcall TfmMain::ColumnMenuClick(TObject *Sender)
{
	const int c = static_cast<TMenuItem *>(Sender)->Tag;
	FColumnOn[c] = !FColumnOn[c];
	// Миниатюры в строке 18 px не видны — средняя высота.
	if (IsThumbColumn(c) && FColumnOn[c] && FRowHeight == cRowHeights[0])
		SetRowHeight(cRowHeights[1]);
	UpdateColumns();
	UpdateRowCount();
	dgItems->Invalidate();
	SaveGridSettings();
}
//---------------------------------------------------------------------------
// Выравнивание (задача 46): числа — справа, ✓ и миниатюры — по центру, текст — слева.
wchar_t TfmMain::DefaultAlign(int AColumn)
{
	switch (AColumn)
	{
		case icYear: case icValue: case icPurchasePrice: case icNumista: case icRarity: case icMintage: case icNumistaPrice:
			return L'r';
		case icUploaded: case icSwap: case icObverse: case icReverse: case icTypeObverse: case icTypeReverse:
			return L'c';
	}
	return L'l';
}
//---------------------------------------------------------------------------
void __fastcall TfmMain::AlignMenuClick(TObject *Sender)
{
	if (FMenuColumn <= icCheck || FMenuColumn >= icCount)
		return;
	FAlign[FMenuColumn] = (wchar_t)static_cast<TMenuItem *>(Sender)->Tag;
	dgItems->Invalidate();
	SaveGridSettings();
}
//---------------------------------------------------------------------------
void __fastcall TfmMain::RowHeightMenuClick(TObject *Sender)
{
	SetRowHeight(static_cast<TMenuItem *>(Sender)->Tag);
	FitColumns();
	dgItems->Invalidate();
	SaveGridSettings();
}
//---------------------------------------------------------------------------
void __fastcall TfmMain::DefaultColumnsClick(TObject *Sender)
{
	for (int c = 0; c < icCount; ++c)
		FColumnOn[c] = !IsThumbColumn(c);
	FOrder.clear();
	for (int c = 0; c < icCount; ++c)
	{
		FOrder.push_back(c);
		FColWidths[c] = ScaleValue(cDefaultWidths[c]);	// и ширины по умолчанию (задача 44)
		FUserWidth[c] = false;
		FAlign[c]     = DefaultAlign(c);	// и выравнивание (задача 46)
	}
	SetRowHeight(cRowHeights[0]);
	UpdateColumns();
	FitColumns();
	UpdateRowCount();
	dgItems->Invalidate();
	SaveGridSettings();
}
//---------------------------------------------------------------------------
// Файл фото для колонки миниатюр (задача 51): своё фото экземпляра или фото типа (Numista) — без подмены
// одного другим; "" — нет. Кэш до LoadItems.
String TfmMain::ThumbFile(const TCoinRecord &ARecord, int AColumn)
{
	const __int64 key = (__int64)ARecord.Id * 4 + (AColumn - icObverse);
	std::map<__int64, String>::const_iterator it = FThumbFiles.find(key);
	if (it != FThumbFiles.end())
		return it->second;
	String file;
	if (FPhotos)
	{
		const TPhotoSide side = (TPhotoSide)ThumbSide(AColumn);
		if (!IsTypeThumb(AColumn))
			file = ARecord.Id != 0 ? FPhotos->PhotoFile(ARecord.Id, 0, side) : String();
		else if (ARecord.CoinId != 0)
			file = FPhotos->PhotoFile(0, ARecord.CoinId, side);
	}
	FThumbFiles[key] = file;
	return file;
}
//---------------------------------------------------------------------------
// Миниатюра файла: вписана в квадрат ASize, сглаживание; ошибка чтения — nullptr (запоминается).
Graphics::TBitmap *TfmMain::Thumbnail(const String &AFile, int ASize)
{
	if (ASize < 8)
		return nullptr;
	const String key = AFile + L"|" + IntToStr(ASize);
	std::map<String, std::shared_ptr<Graphics::TBitmap> >::const_iterator it = FThumbs.find(key);
	if (it != FThumbs.end())
		return it->second.get();
	std::shared_ptr<Graphics::TBitmap> thumb;
	try
	{
		std::unique_ptr<TPicture> picture(new TPicture());
		picture->LoadFromFile(AFile);
		const int w = picture->Width, h = picture->Height;
		if (w > 0 && h > 0)
		{
			const double scale = std::min((double)ASize / w, (double)ASize / h);
			thumb.reset(new Graphics::TBitmap());
			thumb->PixelFormat = pf24bit;
			thumb->SetSize(std::max(1, (int)(w * scale)), std::max(1, (int)(h * scale)));
			thumb->Canvas->Brush->Color = dgItems->Color;
			thumb->Canvas->FillRect(TRect(0, 0, thumb->Width, thumb->Height));
			SmoothStretchDraw(thumb->Canvas, TRect(0, 0, thumb->Width, thumb->Height), picture->Graphic);
		}
	}
	catch (Exception &)
	{
		thumb.reset();
	}
	FThumbs[key] = thumb;
	return thumb.get();
}
//---------------------------------------------------------------------------
// Размер окна или сплиттер дерева / панели подробностей.
void __fastcall TfmMain::pnlRightResize(TObject *Sender)
{
	FitColumns();
}
//---------------------------------------------------------------------------
void __fastcall TfmMain::GridWndProc(TMessage &AMessage)
{
	FGridWndProc(AMessage);
	if (AMessage.Msg == WM_SIZE)
		FitColumns();
}
//---------------------------------------------------------------------------
int TfmMain::Column(int AGridCol) const
{
	return AGridCol >= 0 && AGridCol < (int)FColumns.size() ? FColumns[AGridCol] : -1;
}
//---------------------------------------------------------------------------
void __fastcall TfmMain::tvNavChange(TObject *Sender, TTreeNode *Node)
{
	if (!FBuildingTree)
		ApplyFilter();
}
//---------------------------------------------------------------------------
// Перетаскивание страны в дереве (задача 50). Перетаскиваемый узел выбран (TTreeView
// выбирает его при начале перетаскивания); цель — узел под курсором.
void __fastcall TfmMain::tvNavDragOver(TObject *Sender, TObject *Source, int X, int Y,
	TDragState State, bool &Accept)
{
	Accept = false;
	const TNavNode *source = CurrentNode();
	TTreeNode *target = tvNav->GetNodeAt(X, Y);
	if (Source != tvNav || !source || source->Kind != nkCountry || !target)
		return;
	std::map<int, TCountry>::const_iterator it = FCountryById.find(source->Id);
	if (it == FCountryById.end())
		return;
	TCountry country = it->second;
	Accept = DropCountry(FNav[(NativeInt)target->Data], country);
}
//---------------------------------------------------------------------------
void __fastcall TfmMain::tvNavDragDrop(TObject *Sender, TObject *Source, int X, int Y)
{
	const TNavNode *source = CurrentNode();
	TTreeNode *target = tvNav->GetNodeAt(X, Y);
	if (Source != tvNav || !source || source->Kind != nkCountry || !target)
		return;
	std::map<int, TCountry>::const_iterator it = FCountryById.find(source->Id);
	if (it == FCountryById.end())
		return;
	TCountry country = it->second;
	const TNavNode targetNode = FNav[(NativeInt)target->Data];
	if (!DropCountry(targetNode, country))
		return;

	if (country.ParentId != 0)
	{
		std::vector<TCountry> countries;
		for (std::map<int, TCountry>::const_iterator c = FCountryById.begin(); c != FCountryById.end(); ++c)
			countries.push_back(c->second);
		const TCountry &parent = FCountryById[country.ParentId];
		String error;
		switch (TLookupRepository::CheckNest(countries, country.Id, country.ParentId))
		{
			case TLookupRepository::ncOk:
				break;
			case TLookupRepository::ncIntoNested:
				error = Format(Tr(L"Ref.Nest.IntoNested"), ARRAYOFCONST((parent.Name, FCountryById[parent.ParentId].Name)));
				break;
			case TLookupRepository::ncHasChildren:
				error = Format(Tr(L"Ref.Nest.HasChildren"), ARRAYOFCONST((country.Name)));
				break;
			default:
				return;
		}
		if (!error.IsEmpty())
		{
			Application->MessageBox(error.c_str(), Application->Title.c_str(), MB_OK | MB_ICONWARNING);
			return;
		}
	}

	FRepository->Lookups().UpdateCountry(country);
	LoadCountries();
	// Выбор (перетащенная страна) восстанавливается по ключу; её узел показывается раскрытым родителем.
	BuildTree();
	ApplyFilter();
	if (tvNav->Selected)
		tvNav->Selected->MakeVisible();
}
//---------------------------------------------------------------------------
void __fastcall TfmMain::edSearchChange(TObject *Sender)
{
	ApplyFilter();
}
//---------------------------------------------------------------------------
// Esc — очистить поиск; Enter / стрелка вниз — к списку.
void __fastcall TfmMain::edSearchKeyDown(TObject *Sender, WORD &Key, TShiftState Shift)
{
	if (Key == VK_ESCAPE)
	{
		edSearch->Text = L"";
		Key = 0;
	}
	else if (Key == VK_RETURN || Key == VK_DOWN)
	{
		FocusList();
		Key = 0;
	}
}
//---------------------------------------------------------------------------
void __fastcall TfmMain::tbClearSearchClick(TObject *Sender)
{
	edSearch->Text = L"";
	FocusList();
}
//---------------------------------------------------------------------------
// Фокус — показанному списку: таблице каталога (задача 56) или списку монет.
void TfmMain::FocusList()
{
	TWinControl *list = FCatPanel && FCatPanel->Visible ? static_cast<TWinControl *>(FCatGrid) : dgItems;
	if (list->CanFocus())
		list->SetFocus();
}
//---------------------------------------------------------------------------
// Сравнение по колонке; пустые значения — в начале (при сортировке по возрастанию).
int TfmMain::CompareItems(const TCoinRecord &A, const TCoinRecord &B, int AColumn) const
{
	switch (AColumn)
	{
		case icNumista:      return CompareValues(A.NumistaTypeId, B.NumistaTypeId);
		case icUploaded:     return CompareValues(UploadedMark(A), UploadedMark(B));
		case icSwap:         return CompareValues(SwapKey(A), SwapKey(B));
		case icRarity:       return CompareValues(A.NumistaRarity, B.NumistaRarity);
		case icMintage:      return CompareValues(MintageKey(A), MintageKey(B));
		case icComposition:  return CompareStrings(A.Composition(), B.Composition());
		case icCountry:      return CompareStrings(A.Country, B.Country);
		case icPeriod:       return CompareStrings(A.Period, B.Period);
		case icCurrency:     return CompareStrings(A.Currency, B.Currency);
		case icDenomination: return CompareStrings(A.Denomination, B.Denomination);
		case icSubject:      return CompareStrings(A.Subject, B.Subject);
		case icYear:         return A.Year != B.Year ? CompareValues(A.Year, B.Year) : CompareValues(A.YearTo, B.YearTo);
		case icValue:        return CompareValues(A.CatalogValueUah, B.CatalogValueUah);
		case icPurchasePrice:	// без цены — первыми, затем по валюте, внутри валюты — по сумме
			if ((A.PurchasePrice == 0.0) != (B.PurchasePrice == 0.0))
				return A.PurchasePrice == 0.0 ? -1 : 1;
			if (A.PurchaseCurrencyCode() != B.PurchaseCurrencyCode())
				return CompareStrings(A.PurchaseCurrencyCode(), B.PurchaseCurrencyCode());
			return CompareValues(A.PurchasePrice, B.PurchasePrice);
		case icNumistaPrice: return CompareValues(NumistaPrice(A), NumistaPrice(B));
		case icCondition:
		{
			std::map<String, int>::const_iterator a = FConditionOrder.find(A.Condition);
			std::map<String, int>::const_iterator b = FConditionOrder.find(B.Condition);
			return CompareValues(a == FConditionOrder.end() ? 0 : a->second,
			                     b == FConditionOrder.end() ? 0 : b->second);
		}
	}
	return 0;
}
//---------------------------------------------------------------------------
int TfmMain::SwapKey(const TCoinRecord &ARecord) const
{
	if (ARecord.List == L"swap")
		return ARecord.Quantity;
	if (!ARecord.List.IsEmpty())
		return 0;
	std::map<int, int>::const_iterator it = FSwapQty.find(ARecord.CoinId);
	return it == FSwapQty.end() ? 0 : it->second;
}
//---------------------------------------------------------------------------
bool TfmMain::UploadedMark(const TCoinRecord &ARecord) const
{
	if (ARecord.List.IsEmpty())
		return ARecord.NumistaItemId != 0;
	if (ARecord.List != L"swap")
		return false;	// желаемое на Numista не выгружается (задача 48)
	// Экземпляр обмена: его выгрузка — в колонке «Обмін» («1 ✓»), здесь — монета в коллекции.
	return FCollectionUploaded.count(ARecord.CoinId) > 0;
}
//---------------------------------------------------------------------------
String TfmMain::SwapText(const TCoinRecord &ARecord) const
{
	const int qty = SwapKey(ARecord);
	if (qty <= 0)
		return String();
	const bool uploaded = ARecord.List == L"swap" ? ARecord.NumistaItemId != 0
		: FSwapPending.find(ARecord.CoinId) == FSwapPending.end();
	return IntToStr(qty) + (uploaded ? String(L" \u2713") : String());
}
//---------------------------------------------------------------------------
void TfmMain::SortItems()
{
	const int column = FSortColumn;
	const bool ascending = FSortAscending;
	std::stable_sort(FItems.begin(), FItems.end(),
		[this, column, ascending](const TCoinRecord &A, const TCoinRecord &B)
		{
			int r = CompareItems(A, B, column);
			if (!ascending)
				r = -r;
			// Равные — всегда в порядке год, номинал, Id.
			if (r == 0) r = CompareItems(A, B, icYear);
			if (r == 0) r = CompareItems(A, B, icDenomination);
			if (r == 0) r = CompareValues(A.Id, B.Id);
			return r < 0;
		});
}
//---------------------------------------------------------------------------
String TfmMain::CellText(const TCoinRecord &R, int AColumn) const
{
	switch (AColumn)
	{
		case icNumista:      return R.NumistaTypeId == 0 ? String() : IntToStr(R.NumistaTypeId);
		case icUploaded:     return UploadedMark(R) ? String(L"\u2713") : String();
		case icSwap:         return SwapText(R);
		case icRarity:       return R.NumistaRarity < 0 ? String() : IntToStr(R.NumistaRarity);
		case icMintage:      return MintageCell(R);
		case icComposition:  return R.Composition();
		case icCountry:      return R.Country;
		case icPeriod:       return R.Period;
		case icCurrency:     return R.Currency;
		case icDenomination: return R.Denomination;
		case icSubject:      return R.Subject;
		case icYear:         return YearText(R.Year, R.YearTo);
		case icCondition:    return R.Condition;
		case icValue:        return R.CatalogValueUah == 0.0 ? String() : FormatFloat(L"#,##0.00", R.CatalogValueUah);
		case icPurchasePrice: return PurchaseText(R);
		case icNumistaPrice:
		{
			const double price = NumistaPrice(R);
			return price == 0.0 ? String() : FormatFloat(L"#,##0.00", price);
		}
	}
	return String();
}
//---------------------------------------------------------------------------
// Строка 0 — заголовок (FixedRows = 1), строка N — FItems[N - 1].
// У сетки всегда есть хотя бы одна строка данных; при пустом списке она пустая.
void TfmMain::UpdateRowCount()
{
	dgItems->RowCount = std::max<int>(1, (int)FItems.size()) + 1;
	FitColumns();	// вертикальная прокрутка могла появиться / исчезнуть
}
//---------------------------------------------------------------------------
int TfmMain::CurrentIndex() const
{
	const int index = dgItems->Row - 1;
	return index >= 0 && index < (int)FItems.size() ? index : -1;
}
//---------------------------------------------------------------------------
int TfmMain::CurrentId() const
{
	const int index = CurrentIndex();
	return index >= 0 ? FItems[index].Id : 0;
}
//---------------------------------------------------------------------------
// Сделать текущей запись AId; если её нет — оставить строку на месте.
void TfmMain::SelectId(int AId)
{
	for (size_t i = 0; i < FItems.size(); ++i)
		if (FItems[i].Id == AId)
		{
			SelectIndex((int)i);
			return;
		}
	SelectIndex(dgItems->Row - 1);
}
//---------------------------------------------------------------------------
// Сделать текущей строку FItems[AIndex] (с поправкой на границы списка).
void TfmMain::SelectIndex(int AIndex)
{
	const int last = std::max<int>(0, (int)FItems.size() - 1);
	dgItems->Row = std::min(std::max(AIndex, 0), last) + 1;
	UpdateDetails();	// Row мог не измениться — тогда OnSelectCell не вызывается
}
//---------------------------------------------------------------------------
// Ячейку рисуем сами: фон и выделение строки сетка уже нарисовала
// (DefaultDrawing), здесь — только текст и стрелка сортировки в заголовке.
void __fastcall TfmMain::dgItemsDrawCell(TObject *Sender, int ACol, int ARow,
	TRect &Rect, TGridDrawState State)
{
	const int column = Column(ACol);
	if (column < 0)
		return;

	if (column == icCheck)
	{
		if (ARow == 0)
			DrawCheckBox(Rect, CheckedState());
		else if (ARow - 1 < (int)FItems.size())
			DrawCheckBox(Rect, FChecked.count(FItems[ARow - 1].Id) ? 2 : 0);
		return;
	}

	// Миниатюры фото (задача 41): свои фото или фото Numista (задача 51); по центру ячейки.
	if (IsThumbColumn(column) && ARow > 0)
	{
		if (ARow - 1 < (int)FItems.size())
		{
			const String file = ThumbFile(FItems[ARow - 1], column);
			Graphics::TBitmap *thumb = file.IsEmpty() ? nullptr : Thumbnail(file, Rect.Height() - 2);
			if (thumb)
				dgItems->Canvas->Draw((Rect.Left + Rect.Right - thumb->Width) / 2, (Rect.Top + Rect.Bottom - thumb->Height) / 2,
					thumb);
		}
		return;
	}

	String text;
	if (ARow == 0)
		text = column == icNumistaPrice ? Format(Tr(cColumnKeys[column]), ARRAYOFCONST((AppConfig().NumistaPriceCurrency)))
			: Tr(cColumnKeys[column]);
	else if (ARow - 1 < (int)FItems.size())
		text = CellText(FItems[ARow - 1], column);

	TCanvas *canvas = dgItems->Canvas;
	const int pad = ScaleValue(4);
	RECT r = { Rect.Left + pad, Rect.Top, Rect.Right - pad, Rect.Bottom };

	// Стрелка сортировки справа в заголовке текущей колонки.
	if (ARow == 0 && column == FSortColumn && r.right - r.left > ScaleValue(16))
	{
		const int cx = r.right - ScaleValue(5), cy = (Rect.Top + Rect.Bottom) / 2;
		const int w = ScaleValue(4), h = ScaleValue(2);
		TPoint arrow[3];
		if (FSortAscending)
		{
			arrow[0] = TPoint(cx - w, cy + h); arrow[1] = TPoint(cx + w, cy + h); arrow[2] = TPoint(cx, cy - h);
		}
		else
		{
			arrow[0] = TPoint(cx - w, cy - h); arrow[1] = TPoint(cx + w, cy - h); arrow[2] = TPoint(cx, cy + h);
		}
		canvas->Pen->Color   = clGrayText;
		canvas->Brush->Style = bsSolid;
		canvas->Brush->Color = clGrayText;
		canvas->Polygon(arrow, 2);
		r.right -= ScaleValue(14);
	}

	// Выравнивание колонки (задача 46) — и у заголовка.
	UINT flags = DT_SINGLELINE | DT_VCENTER | DT_END_ELLIPSIS | DT_NOPREFIX;
	if (FAlign[column] == L'r')
		flags |= DT_RIGHT;
	else if (FAlign[column] == L'c')
		flags |= DT_CENTER;
	if (column == icUploaded)
		flags &= ~DT_END_ELLIPSIS;
	// Тип связан, выпуск не определён — N# серым.
	if (ARow > 0 && column == icNumista && ARow - 1 < (int)FItems.size()
		&& FItems[ARow - 1].NumistaIssueId == 0 && !State.Contains(gdSelected))
		canvas->Font->Color = clGrayText;
	canvas->Brush->Style = bsClear;
	// Желаемое, которое уже есть в коллекции (задача 48), — жирным зелёным: пора убрать из желаемого.
	if (ARow > 0 && ARow - 1 < (int)FItems.size() && FItems[ARow - 1].List == L"wish"
		&& FWishOwned.count(FItems[ARow - 1].CoinId))
	{
		canvas->Font->Style = canvas->Font->Style << fsBold;
		if (!State.Contains(gdSelected))
			canvas->Font->Color = clGreen;
	}
	// Номинал + добавка названия Numista серым (задача 39); не помещается — «…».
	const String extra = ARow > 0 && column == icDenomination && ARow - 1 < (int)FItems.size()
		? TitleExtra(FItems[ARow - 1]) : String();
	if (!extra.IsEmpty())
	{
		// По центру / справа — номинал и добавка одной строкой (задача 46); не помещаются — от левого края.
		const UINT leftFlags = flags & ~(DT_CENTER | DT_RIGHT);
		RECT measure = r, measureExtra = r;
		DrawTextW(canvas->Handle, text.c_str(), -1, &measure, (leftFlags & ~DT_END_ELLIPSIS) | DT_CALCRECT);
		DrawTextW(canvas->Handle, extra.c_str(), -1, &measureExtra, (leftFlags & ~DT_END_ELLIPSIS) | DT_CALCRECT);
		const int gap = ScaleValue(6);
		const int total = (measure.right - measure.left) + gap + (measureExtra.right - measureExtra.left);
		if (FAlign[column] != L'l' && total < r.right - r.left)
			r.left += FAlign[column] == L'r' ? (r.right - r.left) - total : ((r.right - r.left) - total) / 2;
		measure.right = r.left + (measure.right - measure.left);
		flags = leftFlags;
		DrawTextW(canvas->Handle, text.c_str(), -1, &r, flags);
		RECT rest = r;
		rest.left = measure.right + gap;
		if (rest.left < rest.right)
		{
			if (!State.Contains(gdSelected))
				canvas->Font->Color = clGrayText;
			DrawTextW(canvas->Handle, extra.c_str(), -1, &rest, flags);
		}
		return;
	}
	DrawTextW(canvas->Handle, text.c_str(), -1, &r, flags);
}
//---------------------------------------------------------------------------
// Клик по заголовку: та же колонка — обратный порядок, другая — по возрастанию.
void __fastcall TfmMain::dgItemsFixedCellClick(TObject *Sender, int ACol, int ARow)
{
	const int column = Column(ACol);
	if (ARow != 0 || column < 0)
		return;
	if (column == icCheck)
	{
		SetAllChecked(CheckedState() != 2);
		return;
	}
	if (column == FSortColumn)
		FSortAscending = !FSortAscending;
	else
	{
		FSortColumn = column;
		FSortAscending = true;
	}

	const int current = CurrentId();
	SortItems();
	SelectId(current);
	dgItems->Invalidate();
}
//---------------------------------------------------------------------------
void __fastcall TfmMain::dgItemsMouseDown(TObject *Sender, TMouseButton Button,
	TShiftState Shift, int X, int Y)
{
	int col = -1;
	dgItems->MouseToCell(X, Y, col, FMouseDownRow);
	FHeaderDownCol = -1;
	if (Button == mbLeft && !Shift.Contains(ssDouble) && FMouseDownRow == 0 && col >= 0)
	{
		FHeaderDownCol = col;
		FHeaderDownPos = TPoint(X, Y);
		FColumnMoved   = false;
	}
	const int index = FMouseDownRow - 1;
	if (index < 0 || index >= (int)FItems.size())
		return;
	if (Button == mbLeft && Column(col) == icCheck)
		ToggleChecked(index);
	else if (Button == mbRight)
		SelectIndex(index);	// контекстное меню — для строки под курсором
}
//---------------------------------------------------------------------------
// Клик по заголовку без перетаскивания (задача 42) — как OnFixedCellClick: сортировка, флажки.
void __fastcall TfmMain::dgItemsMouseUp(TObject *Sender, TMouseButton Button,
	TShiftState Shift, int X, int Y)
{
	const int down = FHeaderDownCol;
	FHeaderDownCol = -1;
	if (Button != mbLeft || down < 0 || FColumnMoved)
		return;
	int col = -1, row = -1;
	dgItems->MouseToCell(X, Y, col, row);
	if (row == 0 && col == down && abs(X - FHeaderDownPos.X) <= GetSystemMetrics(SM_CXDRAG)
		&& abs(Y - FHeaderDownPos.Y) <= GetSystemMetrics(SM_CYDRAG))
		dgItemsFixedCellClick(dgItems, col, 0);
}
//---------------------------------------------------------------------------
// Колонка перетащена мышью (задача 42). Сетка уже переставила ширины; переставить колонку
// по своим правилам: флажки остаются первыми и на их место не встать. В FOrder колонка
// встаёт после левого соседа — скрытые колонки сохраняют свои места.
void __fastcall TfmMain::dgItemsColumnMoved(TObject *Sender, int FromIndex, int ToIndex)
{
	FColumnMoved = true;
	const int n = (int)FColumns.size();
	if (FromIndex < 0 || FromIndex >= n || ToIndex < 0 || ToIndex >= n)
		return;
	// Ширины — как до перестановки сетки.
	std::vector<int> widths(n);
	for (int i = 0; i < n; ++i)
		widths[i] = dgItems->ColWidths[i];
	int width = widths[ToIndex];
	widths.erase(widths.begin() + ToIndex);
	widths.insert(widths.begin() + FromIndex, width);

	const int column = FColumns[FromIndex];
	const int to = std::max(1, ToIndex);
	if (column != icCheck && to != FromIndex)
	{
		FColumns.erase(FColumns.begin() + FromIndex);
		FColumns.insert(FColumns.begin() + to, column);
		width = widths[FromIndex];
		widths.erase(widths.begin() + FromIndex);
		widths.insert(widths.begin() + to, width);
		FOrder.erase(std::find(FOrder.begin(), FOrder.end(), column));
		FOrder.insert(std::find(FOrder.begin(), FOrder.end(), FColumns[to - 1]) + 1, column);
	}
	FFitting = true;
	for (int i = 0; i < n; ++i)
		if (dgItems->ColWidths[i] != widths[i])
			dgItems->ColWidths[i] = widths[i];
	FFitting = false;
	// После ширин (задача 44): иначе переставленные сеткой ширины сочлись бы заданными мышью.
	if (column != icCheck && to != FromIndex)
		SaveGridSettings();
	dgItems->Invalidate();
}
//---------------------------------------------------------------------------
void __fastcall TfmMain::dgItemsDblClick(TObject *Sender)
{
	// Двойной клик по заголовку (например, по границе колонки) — не правка.
	const TPoint pt = dgItems->ScreenToClient(Mouse->CursorPos);
	int col = -1, row = -1;
	dgItems->MouseToCell(pt.X, pt.Y, col, row);
	// По миниатюре — просмотр фото (задача 41).
	if (FMouseDownRow > 0 && IsThumbColumn(Column(col)) && CurrentIndex() >= 0
		&& !ThumbFile(FItems[CurrentIndex()], Column(col)).IsEmpty())
	{
		OpenPhotoView(CurrentIndex(), ThumbSide(Column(col)), IsTypeThumb(Column(col)));
		return;
	}
	if (FMouseDownRow > 0 && Column(col) != icCheck && actEdit->Enabled)
		actEdit->Execute();
}
//---------------------------------------------------------------------------
void __fastcall TfmMain::dgItemsKeyDown(TObject *Sender, WORD &Key, TShiftState Shift)
{
	if (Key == VK_RETURN && Shift.Empty())
	{
		if (actEdit->Enabled)
			actEdit->Execute();
		Key = 0;
	}
	else if (Key == VK_SPACE && Shift.Empty())
	{
		if (CurrentIndex() >= 0)
			ToggleChecked(CurrentIndex());
		Key = 0;
	}
}
//---------------------------------------------------------------------------
// Итоги по показанным записям: число, сумма Quantity, сумма Value × Quantity.
void TfmMain::UpdateStatus()
{
	if (StatusBar->Panels->Count < 3)
		return;
	if (FCatPanel && FCatPanel->Visible)
	{
		UpdateCatalogStatus();
		return;
	}
	int quantity = 0;
	double value = 0.0;
	std::map<String, double> spent;	// цена покупки × количество по валютам (задача 57)
	for (size_t i = 0; i < FItems.size(); ++i)
	{
		quantity += FItems[i].Quantity;
		value    += FItems[i].CatalogValueUah * FItems[i].Quantity;
		if (FItems[i].PurchasePrice > 0.0)
			spent[FItems[i].PurchaseCurrencyCode()] += FItems[i].PurchasePrice * FItems[i].Quantity;
	}
	// Всего — в том же списке, что и узел: обмен, отмеченные (любые) или коллекция (задача 47).
	const TNavNode *node = CurrentNode();
	const int total = node && node->Kind == nkSwap ? FSwapCount : node && node->Kind == nkWish ? FWishCount
		: node && node->Kind == nkChecked ? (int)FAll.size() : FCollectionCount;
	StatusBar->Panels->Items[0]->Text = Format(Tr(L"Main.Status.Items"), ARRAYOFCONST(((int)FItems.size(), total)));
	StatusBar->Panels->Items[1]->Text = Format(Tr(L"Main.Status.Quantity"), ARRAYOFCONST((quantity)));
	StatusBar->Panels->Items[2]->Text = Format(Tr(L"Main.Status.Value"), ARRAYOFCONST((FormatFloat(L"#,##0.00", value))));
	if (StatusBar->Panels->Count > 3)
	{
		const int outside = CheckedOutside();
		StatusBar->Panels->Items[3]->Text = outside > 0
			? Format(Tr(L"Main.Status.CheckedOutside"), ARRAYOFCONST(((int)FChecked.size(), outside)))
			: Format(Tr(L"Main.Status.Checked"), ARRAYOFCONST(((int)FChecked.size())));
	}
	// Оценка Numista показанных монет (задача 34a): цена × количество; без оценки — не считаются.
	if (StatusBar->Panels->Count > 4)
	{
		String text;
		if (AppConfig().NumistaLoadPrices)
		{
			double estimate = 0.0;
			int without = 0;
			for (size_t i = 0; i < FItems.size(); ++i)
			{
				const double price = NumistaPrice(FItems[i]);
				if (price > 0.0)
					estimate += price * FItems[i].Quantity;
				else
					++without;
			}
			text = Format(Tr(L"Main.Status.NumistaPrice"), ARRAYOFCONST((FormatFloat(L"#,##0.00", estimate),
				AppConfig().NumistaPriceCurrency)));
			if (without > 0)
				text += L" " + Format(Tr(L"Main.Status.NumistaPriceWithout"), ARRAYOFCONST((without)));
		}
		StatusBar->Panels->Items[4]->Text = text;
	}
	// Потрачено (задача 57): только если у показанных монет есть цена покупки; гривна — первой.
	if (StatusBar->Panels->Count > 5)
	{
		String sums;
		std::map<String, double>::const_iterator uah = spent.find(L"UAH");
		if (uah != spent.end())
			sums = FormatFloat(L"#,##0.00", uah->second) + L" UAH";
		for (std::map<String, double>::const_iterator s = spent.begin(); s != spent.end(); ++s)
			if (s != uah)
				sums += (sums.IsEmpty() ? String() : String(L" + ")) + FormatFloat(L"#,##0.00", s->second) + L" " + s->first;
		StatusBar->Panels->Items[5]->Text = sums.IsEmpty() ? String() : Format(Tr(L"Main.Status.Spent"), ARRAYOFCONST((sums)));
	}
	UpdateCheckedNode();
}
//---------------------------------------------------------------------------
// Отметки строк (флажки)
//---------------------------------------------------------------------------
void TfmMain::ToggleChecked(int AIndex)
{
	const int id = FItems[AIndex].Id;
	if (!FChecked.erase(id))
		FChecked.insert(id);
	dgItems->Invalidate();	// и флажок в заголовке
	UpdateStatus();
}
//---------------------------------------------------------------------------
void TfmMain::SetAllChecked(bool AChecked)
{
	for (size_t i = 0; i < FItems.size(); ++i)
		if (AChecked)
			FChecked.insert(FItems[i].Id);
		else
			FChecked.erase(FItems[i].Id);
	dgItems->Invalidate();
	UpdateStatus();
}
//---------------------------------------------------------------------------
// Отмеченные экземпляры, которых нет в текущем списке (другие страны, поиск).
int TfmMain::CheckedOutside() const
{
	size_t shown = 0;
	for (size_t i = 0; i < FItems.size(); ++i)
		shown += FChecked.count(FItems[i].Id);
	return (int)(FChecked.size() - shown);
}
//---------------------------------------------------------------------------
void TfmMain::UpdateCheckedNode()
{
	if (!FCheckedNode)
		return;
	const String text = Tr(L"Main.Tree.Checked") + L" (" + IntToStr((int)FChecked.size()) + L")";
	if (FCheckedNode->Text != text)
		FCheckedNode->Text = text;
}
//---------------------------------------------------------------------------
int TfmMain::CheckedState() const
{
	size_t checked = 0;
	for (size_t i = 0; i < FItems.size(); ++i)
		checked += FChecked.count(FItems[i].Id);
	return checked == 0 ? 0 : (checked == FItems.size() ? 2 : 1);
}
//---------------------------------------------------------------------------
// Флажок по центру ячейки в стиле системы; AState: 0 — снят, 1 — частично, 2 — отмечен.
void TfmMain::DrawCheckBox(const TRect &ARect, int AState, TCanvas *ACanvas)
{
	TCanvas *canvas = ACanvas ? ACanvas : dgItems->Canvas;
	const int size = ScaleValue(13);
	TRect box(0, 0, size, size);
	OffsetRect(&box, ARect.Left + (ARect.Width() - size) / 2, ARect.Top + (ARect.Height() - size) / 2);
	if (StyleServices()->Enabled)
	{
		const TThemedButton part = AState == 2 ? tbCheckBoxCheckedNormal
			: (AState == 1 ? tbCheckBoxMixedNormal : tbCheckBoxUncheckedNormal);
		StyleServices()->DrawElement(canvas->Handle, StyleServices()->GetElementDetails(part), box);
	}
	else
	{
		RECT r = box;
		DrawFrameControl(canvas->Handle, &r, DFC_BUTTON,
			DFCS_BUTTONCHECK | DFCS_FLAT | (AState == 2 ? DFCS_CHECKED : 0) | (AState == 1 ? DFCS_INACTIVE | DFCS_CHECKED : 0));
	}
}
//---------------------------------------------------------------------------
void __fastcall TfmMain::actCheckAllExecute(TObject *Sender)
{
	SetAllChecked(Sender == actCheckAll);
}
//---------------------------------------------------------------------------
void __fastcall TfmMain::actCheckAllUpdate(TObject *Sender)
{
	actCheckAll->Enabled   = !FItems.empty();
	actUncheckAll->Enabled = !FItems.empty();
	actUncheckEverywhere->Enabled = !FChecked.empty();
	actShowChecked->Enabled       = !FChecked.empty();
	// Число отмеченных — в подписи (во всей коллекции).
	const String clear = Format(Tr(L"Main.Check.Everywhere"), ARRAYOFCONST(((int)FChecked.size())));
	if (actUncheckEverywhere->Caption != clear)
		actUncheckEverywhere->Caption = clear;
	const String show = Format(Tr(L"Main.Check.Show"), ARRAYOFCONST(((int)FChecked.size())));
	if (actShowChecked->Caption != show)
		actShowChecked->Caption = show;
}
//---------------------------------------------------------------------------
// Снять отметки во всей коллекции, а не только в текущем списке.
void __fastcall TfmMain::actUncheckEverywhereExecute(TObject *Sender)
{
	FChecked.clear();
	const TNavNode *node = CurrentNode();
	if (node && node->Kind == nkChecked)
		ApplyFilter();	// узел «Отмеченные» становится пустым
	dgItems->Invalidate();
	UpdateStatus();
}
//---------------------------------------------------------------------------
// Показать отмеченные из любых стран — узел «Отмеченные» в дереве.
void __fastcall TfmMain::actShowCheckedExecute(TObject *Sender)
{
	if (!FCheckedNode)
		return;
	if (tvNav->Selected == FCheckedNode)
		ApplyFilter();	// список отмеченных мог измениться
	else
		tvNav->Selected = FCheckedNode;
}
//---------------------------------------------------------------------------
//---------------------------------------------------------------------------
// Панель подробностей
//---------------------------------------------------------------------------
// Строки «подпись — значение» в sbInfo; новая строка — новый ключ в cDetailKeys
// и элемент TDetailRowIndex.
void TfmMain::CreateDetailRows()
{
	for (int i = 0; i < drCount; ++i)
	{
		TDetailRow row;
		row.Key = cDetailKeys[i];
		row.Caption = new TLabel(this);
		row.Caption->Parent        = sbInfo;
		row.Caption->ShowAccelChar = false;
		row.Caption->Font->Color   = clGrayText;
		row.Value = new TLabel(this);
		row.Value->Parent        = sbInfo;
		row.Value->ShowAccelChar = false;	// "&" в данных — обычный символ
		row.Value->AutoSize      = false;
		row.Value->WordWrap      = true;
		FDetailRows.push_back(row);
	}
	// N# — ссылка на страницу типа на Numista.
	FDetailRows[drNumista].Value->OnClick = NumistaLinkClick;
	// Цены Numista — клик открывает продажи на аукционах (задача 38).
	FDetailRows[drPrices].Value->OnClick = DetailPricesClick;
	FDetailRows[drPrices].Value->Cursor  = crHandPoint;
	FDetailRows[drPrices].Value->ShowHint = true;
	// F1 — помощь о главном окне (задача 18).
	InstallHelpKey(this, L"main-window");
	// Двойной клик по фото — окно просмотра (задача 16).
	imgObverse->Tag = psObverse;
	imgReverse->Tag = psReverse;
	imgObverse->OnDblClick = DetailPhotoDblClick;
	imgReverse->OnDblClick = DetailPhotoDblClick;
	// Переключатель «моє фото / каталог» (задача 30) — поверх фото, в левом верхнем углу аверса.
	FPhotoSwitch = new TSpeedButton(this);
	FPhotoSwitch->Parent     = pnlObverse;
	FPhotoSwitch->SetBounds(ScaleValue(2), ScaleValue(2), ScaleValue(30), ScaleValue(26));
	FPhotoSwitch->Flat       = true;
	FPhotoSwitch->Font->Name = L"Segoe UI Symbol";
	FPhotoSwitch->Font->Size = 14;
	FPhotoSwitch->Caption    = L"\u21C4";
	FPhotoSwitch->ShowHint   = true;
	FPhotoSwitch->Visible    = false;
	FPhotoSwitch->OnClick    = PhotoSwitchClick;
	// Автор фото Numista (задача 53) — строка под рамкой фото (над подписью стороны); место под неё —
	// за счёт высоты рамки, только когда подпись есть (ShowDetailPhotos).
	for (int s = 0; s < 2; ++s)
	{
		TLabel *credit = new TLabel(this);
		credit->Parent           = pnlPhotos;
		credit->AutoSize         = false;
		credit->Alignment        = taCenter;
		credit->Layout           = tlCenter;
		credit->EllipsisPosition = epEndEllipsis;
		credit->ShowAccelChar    = false;
		credit->Transparent      = true;
		credit->Font->Size       = 7;
		credit->Font->Color      = clGrayText;
		credit->ShowHint         = true;
		credit->Visible          = false;
		credit->Tag              = s;
		credit->OnClick          = DetailCreditClick;
		FDetailCredit[s] = credit;
	}
	// Подсказка с автором над мини-фото Numista в таблице (задача 53).
	dgItems->ShowHint    = true;
	dgItems->OnMouseMove = dgItemsMouseMove;
}
//---------------------------------------------------------------------------
void __fastcall TfmMain::dgItemsSelectCell(TObject *Sender, int ACol, int ARow, bool &CanSelect)
{
	ShowDetails(ARow - 1);
}
//---------------------------------------------------------------------------
void TfmMain::UpdateDetails()
{
	if (FCatPanel && FCatPanel->Visible)
		ShowCatalogDetails(FCatGrid->Row - 1);
	else
		ShowDetails(CurrentIndex());
}
//---------------------------------------------------------------------------
// Пустые значения — «—»; нет записи — панель пустая.
void TfmMain::ShowDetails(int AIndex)
{
	ShowRecordDetails(AIndex >= 0 && AIndex < (int)FItems.size() ? &FItems[AIndex] : nullptr);
}
//---------------------------------------------------------------------------
// Запись — экземпляр из FItems или тип каталога Numista (задача 56).
void TfmMain::ShowRecordDetails(const TCoinRecord *ARecord)
{
	const bool has = ARecord != nullptr;
	auto value = [](const String &AText) { return AText.Trim().IsEmpty() ? String(L"\u2014") : AText; };

	if (has)
	{
		const TCoinRecord &r = *ARecord;
		String title = r.Denomination;
		const String extra = TitleExtra(r);	// задача 39
		if (!extra.IsEmpty())
			title += L" \u2014 " + extra;
		if (r.Year != 0)
			title += L", " + YearText(r.Year, r.YearTo);
		lblDetailsTitle->Caption = title + L" \u2014 " + r.Country;
		FDetailRows[drPeriod].Value->Caption   = value(r.Period);
		FDetailRows[drCurrency].Value->Caption = value(r.Currency);
		FDetailRows[drSubject].Value->Caption  = value(r.Subject);
		FDetailRows[drNumber].Value->Caption   = value(r.CatalogNumber);
		FDetailRows[drNumista].Value->Caption  = r.NumistaTypeId == 0 ? String(L"\u2014")
			: L"N# " + IntToStr(r.NumistaTypeId) + (r.NumistaTitle.IsEmpty() ? String() : L" \u2014 " + r.NumistaTitle);
		FDetailsTypeId = r.NumistaTypeId;
		FDetailRows[drNumistaItem].Value->Caption = r.NumistaItemId == 0 ? String(L"\u2014")
			: L"#" + IntToStr(r.NumistaItemId);
		// Обмен (задача 47a): сколько на обмен, «✓» — выгружено на Numista.
		const int swapQty = SwapKey(r);
		const String swapText = SwapText(r);
		FDetailRows[drSwap].Value->Caption = swapQty <= 0 ? String()
			: Format(Tr(L"Main.Details.Pieces"), ARRAYOFCONST((swapQty)))
				+ (swapText.Pos(L"\u2713") > 0 ? String(L" \u2713") : String());
		// Желаемое, которое уже есть в коллекции (задача 48).
		std::map<int, String>::const_iterator owned = r.List == L"wish" ? FWishOwned.find(r.CoinId) : FWishOwned.end();
		FDetailRows[drOwned].Value->Caption = owned != FWishOwned.end() ? owned->second : String();
		FDetailRows[drIssueComment].Value->Caption = value(r.NumistaIssueComment);
		FDetailRows[drPrices].Value->Caption = NumistaPricesText(r);
		FDetailRows[drPrices].Value->Hint    = Tr(L"Main.Details.PricesHint");
		// Металл и тираж (задача 57): свои — с пометкой «(вручну)».
		const String manual = L" " + Tr(L"Main.Details.Manual");
		FDetailRows[drComposition].Value->Caption = r.CompositionManual.IsEmpty() ? r.NumistaComposition
			: r.CompositionManual + manual;
		FDetailRows[drMintage].Value->Caption = MintageCell(r) + (r.MintageManual >= 0 ? manual : String());
		ShowTypeDetails(r.NumistaTypeLoaded ? r.NumistaTypeId : 0);
	}
	else
	{
		lblDetailsTitle->Caption = L"";
		FDetailsTypeId = 0;
	}
	ShowDetailPhotos(ARecord);

	TLabel *link = FDetailRows[drNumista].Value;
	link->Cursor      = FDetailsTypeId != 0 ? crHandPoint : crDefault;
	link->Font->Color = FDetailsTypeId != 0 ? clHotLight : clWindowText;
	link->Font->Style = FDetailsTypeId != 0 ? TFontStyles() << fsUnderline : TFontStyles();

	for (size_t i = 0; i < FDetailRows.size(); ++i)
	{
		// Характеристики типа — только непустые.
		const bool visible = has && (((int)i < drComposition && (int)i != drSwap && (int)i != drOwned)
				|| !FDetailRows[i].Value->Caption.IsEmpty())
			&& ((int)i != drPrices || AppConfig().NumistaLoadPrices);
		FDetailRows[i].Caption->Visible = visible;
		FDetailRows[i].Value->Visible   = visible;
	}
	LayoutDetails();
}
//---------------------------------------------------------------------------
// Фото записи в рамках панели (задача 16): экземпляра, иначе типа — с пометкой в подписи.
// Есть и свои фото, и фото типа — переключатель «⇄» (задача 30): FDetailShowType — фото типа.
// Тот же файл повторно не читается; ошибка чтения — «Нет фото», без сообщений.
void TfmMain::ShowDetailPhotos(const TCoinRecord *ARecord, const String *ATypeFiles, const TPhotoCredit *ATypeCredits)
{
	FDetailPhotoTitle = ARecord ? CoinText(*ARecord) : String();
	String own[2], type[2];
	TPhotoCredit typeCredit[2];
	for (int s = 0; s < 2 && ARecord && FPhotos; ++s)
	{
		if (ARecord->Id != 0)
			own[s] = FPhotos->PhotoFile(ARecord->Id, 0, (TPhotoSide)s);
		if (ARecord->CoinId != 0)
			type[s] = FPhotos->PhotoFile(0, ARecord->CoinId, (TPhotoSide)s, nullptr, &typeCredit[s]);
		if (ATypeFiles)
		{
			type[s]       = ATypeFiles[s];
			typeCredit[s] = ATypeCredits ? ATypeCredits[s] : TPhotoCredit();
		}
	}
	const bool hasOwn  = !own[0].IsEmpty() || !own[1].IsEmpty();
	const bool hasType = !type[0].IsEmpty() || !type[1].IsEmpty();
	FDetailIsType = !hasOwn || (hasType && FDetailShowType);
	FPhotoSwitch->Visible = hasOwn && hasType;
	FPhotoSwitch->Hint    = Tr(FDetailIsType ? L"Main.Details.ShowOwn" : L"Main.Details.ShowType");
	// Строка автора под рамкой (задача 53): есть хоть у одной стороны — обе рамки ниже на её высоту
	// (одинаковые рамки), фото вписываются заново.
	bool credits = false;
	for (int s = 0; s < 2; ++s)
	{
		FDetailCredits[s] = FDetailIsType ? typeCredit[s] : TPhotoCredit();
		credits = credits || (!(FDetailIsType ? type[s] : own[s]).IsEmpty() && FDetailCredits[s].Numista);
	}
	const int creditHeight = ScaleValue(14);
	const int frameHeight = lblObverse->Top - ScaleValue(4) - pnlObverse->Top - (credits ? creditHeight + ScaleValue(1) : 0);
	if (pnlObverse->Height != frameHeight)
	{
		pnlObverse->Height = frameHeight;
		pnlReverse->Height = frameHeight;
		FDetailPhotos[0] = FDetailPhotos[1] = L"#";
	}
	for (int s = 0; s < 2; ++s)
	{
		TPanel *frame = s == psObverse ? pnlObverse : pnlReverse;
		FDetailCredit[s]->SetBounds(frame->Left, frame->Top + frame->Height + ScaleValue(1), frame->Width, creditHeight);
	}
	for (int s = 0; s < 2; ++s)
	{
		const TPhotoSide side = (TPhotoSide)s;
		TImage *image = side == psObverse ? imgObverse : imgReverse;
		TLabel *none  = side == psObverse ? lblObverseNone : lblReverseNone;
		TLabel *label = side == psObverse ? lblObverse : lblReverse;

		const bool isType = FDetailIsType;
		const String file = isType ? type[s] : own[s];
		TLabel *credit = FDetailCredit[s];
		credit->Caption = FDetailCredits[s].ShortText();
		credit->Hint    = FDetailCredits[s].Hint();
		credit->Cursor  = FDetailCredits[s].AuthorUrl.IsEmpty() ? crDefault : crHandPoint;
		credit->Visible = !file.IsEmpty() && FDetailCredits[s].Numista;
		if (file != FDetailPhotos[s])
		{
			FDetailPhotos[s] = file;
			try
			{
				// Со сглаживанием под размер рамки (задача 42).
				std::unique_ptr<TPicture> picture(new TPicture());
				if (!file.IsEmpty())
					picture->LoadFromFile(file);
				ShowFittedPhoto(image, file.IsEmpty() ? nullptr : picture->Graphic);
			}
			catch (Exception &)
			{
				image->Picture->Assign(nullptr);
				FDetailPhotos[s] = L"";
			}
		}
		const bool shown = !FDetailPhotos[s].IsEmpty();
		none->Visible  = !shown;
		image->Cursor  = shown ? crHandPoint : crDefault;
		label->Caption = Tr(side == psObverse ? L"Main.Details.Obverse" : L"Main.Details.Reverse")
			+ (shown ? L" (" + Tr(isType ? L"Main.Details.TypePhoto" : L"Main.Details.OwnPhoto") + L")" : String());
	}
}
//---------------------------------------------------------------------------
// Фото типа из Numista (задача 17b): изображения сторон из getType — фото типа монеты
// ACoinId (source = numista, автор — picture_copyright). Своё фото типа не заменяется;
// AReplaceNumista — заменить и загруженное раньше из Numista. Ошибка стороны — AFailed,
// остальное продолжается. Возвращает число загруженных фото.
int TfmMain::DownloadTypePhotos(TNumistaClient &AClient, const TNumistaTypeInfo &AType, int ACoinId,
	bool AReplaceNumista, int &AFailed)
{
	int result = 0;
	if (!AppConfig().NumistaLoadTypePhotos)	// выключено в настройках Numista (задача 33)
		return result;
	for (int s = 0; s < 2; ++s)
	{
		const TPhotoSide side = (TPhotoSide)s;
		if (AType.Picture[s].IsEmpty())
			continue;
		const String source = FPhotos->CoinPhotoSource(ACoinId, side);
		if (!source.IsEmpty() && !(AReplaceNumista && SameText(source, L"numista")))
			continue;
		try
		{
			std::unique_ptr<TGraphic> image(AClient.DownloadImage(AType.Picture[s]));
			FPhotos->SetCoinPhoto(ACoinId, side, image.get(), L"numista", AType.PictureCopyright[s]);
			++result;
		}
		catch (Exception &)
		{
			++AFailed;
		}
	}
	return result;
}
//---------------------------------------------------------------------------
// Сайт автора фото и лицензия у типов, сохранённых до v15 (задача 53), и надписи у типов, сохранённых
// до v17 (задача 60): из кэша ответов getType, без запросов к Numista; типа нет в кэше — останется до
// загрузки характеристик. Заполненные получают credits_known / lettering_known = 1 и больше не просматриваются.
void TfmMain::BackfillFromTypeCache()
{
	const std::vector<int> noCredits = FRepository->NumistaTypesWithoutCredits();
	const std::vector<int> noLettering = FRepository->NumistaTypesWithoutLettering();
	std::set<int> types(noCredits.begin(), noCredits.end());
	types.insert(noLettering.begin(), noLettering.end());
	if (types.empty())
		return;
	const std::set<int> credits(noCredits.begin(), noCredits.end());
	const std::set<int> lettering(noLettering.begin(), noLettering.end());
	const TCursor saved = Screen->Cursor;
	Screen->Cursor = crHourGlass;
	try
	{
		TNumistaClient client;
		TNumistaMatcher matcher(client);
		TDbTransaction tx(FDatabase->Connection());
		for (std::set<int>::const_iterator id = types.begin(); id != types.end(); ++id)
		{
			if (!TNumistaClient::IsCached(TNumistaMatcher::TypePath(*id)))
				continue;
			try
			{
				const TNumistaTypeInfo info = matcher.LoadType(*id);
				if (credits.count(*id))
					FRepository->SaveNumistaTypeCredits(info);
				if (lettering.count(*id))
					FRepository->SaveNumistaTypeLettering(info);
			}
			catch (Exception &)
			{
				// повреждённый ответ в кэше — тип останется до обновления данных каталога
			}
		}
		tx.Commit();
	}
	catch (Exception &)
	{
		// подписи без сайта и лицензии, надписи — не повод мешать запуску
	}
	Screen->Cursor = saved;
}
//---------------------------------------------------------------------------
// Просмотр (задача 30): свои фото экземпляра и фото типа — два комплекта с переключателем,
// если есть оба; открывается на комплекте, показанном в панели.
void __fastcall TfmMain::DetailPhotoDblClick(TObject *Sender)
{
	const TPhotoSide side = (TPhotoSide)static_cast<TComponent *>(Sender)->Tag;
	if (FCatPanel && FCatPanel->Visible)
	{
		OpenCatalogPhoto(side);	// тип каталога (задача 58)
		return;
	}
	const int index = CurrentIndex();
	if (FDetailPhotos[side].IsEmpty() || index < 0)
		return;
	// Просмотр открывается на комплекте, показанном в панели (переключатель «⇄»).
	OpenPhotoView(index, side, FDetailIsType);
}
//---------------------------------------------------------------------------
// Просмотр фото записи AIndex (свои / типа); AStartWithType — начать с фото типа, если есть оба.
void TfmMain::OpenPhotoView(int AIndex, int ASide, bool AStartWithType)
{
	const TPhotoSide side = (TPhotoSide)ASide;
	const TCoinRecord &r = FItems[AIndex];
	TPhotoViewSet own, type;
	own.Caption  = Tr(L"PhotoView.OwnPhoto");
	type.Caption = Tr(L"PhotoView.TypePhoto");
	for (int s = 0; s < 2; ++s)
	{
		own.Files[s]  = r.Id != 0 ? FPhotos->PhotoFile(r.Id, 0, (TPhotoSide)s, nullptr, &own.Credits[s]) : String();
		type.Files[s] = r.CoinId != 0 ? FPhotos->PhotoFile(0, r.CoinId, (TPhotoSide)s, nullptr, &type.Credits[s])
			: String();
		if (SameText(FPhotos->CoinPhotoSource(r.CoinId, (TPhotoSide)s), L"numista"))
			type.Caption = Tr(L"PhotoView.Catalog");
	}
	std::vector<TPhotoViewSet> sets;
	if (!own.Empty())
		sets.push_back(own);
	if (!type.Empty())
		sets.push_back(type);
	const int start = sets.size() < 2 ? 0 : (AStartWithType ? 1 : 0);
	TfmPhotoView::Execute(this, CoinText(r), sets, start, side);
}
//---------------------------------------------------------------------------
void __fastcall TfmMain::PhotoSwitchClick(TObject *Sender)
{
	FDetailShowType = !FDetailIsType;
	UpdateDetails();
}
//---------------------------------------------------------------------------
// Окно перенесено на монитор с другим масштабом или масштаб Windows изменён (задача 55): элементы
// .dfm VCL пересчитал сам; ширины колонок, высота строк и раскладка панели — здесь.
void __fastcall TfmMain::FormAfterMonitorDpiChanged(TObject *Sender, int OldDPI, int NewDPI)
{
	if (OldDPI <= 0 || OldDPI == NewDPI)
		return;
	for (int c = 0; c < icCount; ++c)
		FColWidths[c] = MulDiv(FColWidths[c], NewDPI, OldDPI);
	SetRowHeight(FRowHeight);
	for (size_t i = 0; i < FColumns.size() && (int)i < dgItems->ColCount; ++i)
	{
		dgItems->ColWidths[(int)i] = FColWidths[FColumns[i]];
		FFitWidth[FColumns[i]]     = FColWidths[FColumns[i]];
	}
	FitColumns();
	LayoutDetails();
	FDetailPhotos[0] = FDetailPhotos[1] = L"#";	// рамки фото стали другого размера — вписать заново
	UpdateDetails();
	dgItems->Invalidate();
}
//---------------------------------------------------------------------------
//---------------------------------------------------------------------------
// Фоновая загрузка мини-фото каталога (задача 58): очередь адресов, последний добавленный — первым
// (видимые сейчас строки); файл — как есть (TNumistaClient::DownloadFile), без графики VCL в потоке.
// Адрес загружается один раз за сеанс (и при ошибке — без повторов). В очереди — не больше
// cMaxQueue последних: при быстрой прокрутке пролистанные строки выпадают (вернётесь — встанут снова).
class TThumbLoader : public TThread
{
public:
	__fastcall TThumbLoader() : TThread(true), FDone(0)
	{
		FLock = new TCriticalSection();
		FWake = new TEvent(nullptr, false, false, L"", false);
		FreeOnTerminate = false;
	}
	__fastcall ~TThumbLoader()
	{
		delete FWake;
		delete FLock;
	}
	void Add(const String &AUrl)
	{
		FLock->Enter();
		try
		{
			if (FSeen.insert(AUrl).second)
			{
				FQueue.push_back(AUrl);
				while (FQueue.size() > cMaxQueue)
				{
					FSeen.erase(FQueue.front());
					FQueue.pop_front();
				}
			}
		}
		__finally
		{
			FLock->Leave();
		}
		FWake->SetEvent();
	}
	void Stop()
	{
		Terminate();
		FWake->SetEvent();
		WaitFor();
	}
	LONG Done() const { return FDone; }
protected:
	void __fastcall Execute()
	{
		while (!Terminated)
		{
			String url;
			FLock->Enter();
			try
			{
				if (!FQueue.empty())
				{
					url = FQueue.back();
					FQueue.pop_back();
				}
			}
			__finally
			{
				FLock->Leave();
			}
			if (url.IsEmpty())
			{
				FWake->WaitFor(500);
				continue;
			}
			const String file = TNumistaClient::ThumbFile(url);
			if (!FileExists(file))
				TNumistaClient::DownloadFile(url, file);
			InterlockedIncrement(&FDone);
		}
	}
private:
	static const size_t   cMaxQueue = 60;	// примерно несколько экранов таблицы
	TCriticalSection     *FLock;
	TEvent               *FWake;
	std::deque<String>    FQueue;
	std::set<String>      FSeen;
	volatile LONG         FDone;
};
//---------------------------------------------------------------------------
// Каталог Numista (задача 56)
//---------------------------------------------------------------------------
// Таблица каталога — на месте списка монет (тот же pnlRight), видна, когда выбран узел каталога.
void TfmMain::CreateCatalogView()
{
	tvNav->OnExpanding = tvNavExpanding;	// дети узлов каталога — при раскрытии

	FCatPanel = new TPanel(this);
	FCatPanel->Parent     = pnlRight;
	FCatPanel->Align      = alClient;
	FCatPanel->BevelOuter = bvNone;
	FCatPanel->Visible    = false;
	FCatPanel->OnResize   = CatPanelResize;

	TPanel *top = new TPanel(this);
	top->Parent     = FCatPanel;
	top->Align      = alTop;
	top->Height     = ScaleValue(34);
	top->BevelOuter = bvNone;

	FCatInfo = new TLabel(this);
	FCatInfo->Parent        = top;
	FCatInfo->ShowAccelChar = false;
	FCatInfo->Layout        = tlCenter;	// положение и ширина — UpdateCatalogTop
	FCatInfo->SetBounds(ScaleValue(8), ScaleValue(10), ScaleValue(300), ScaleValue(15));

	FCatLoad = new TButton(this);
	FCatLoad->Parent  = top;
	FCatLoad->SetBounds(ScaleValue(320), ScaleValue(5), ScaleValue(190), ScaleValue(25));
	FCatLoad->OnClick = CatLoadClick;
	// Характеристики (надписи, металл, вес) для всех типов узла (задача 60).
	FCatDetails = new TButton(this);
	FCatDetails->Parent   = top;
	FCatDetails->SetBounds(ScaleValue(520), ScaleValue(5), ScaleValue(120), ScaleValue(25));
	FCatDetails->ShowHint = true;
	FCatDetails->OnClick  = CatLoadDetailsClick;

	auto check = [this, top]() {
		TCheckBox *box = new TCheckBox(this);
		box->Parent           = top;
		box->Align            = alRight;
		box->AlignWithMargins = true;
		box->Margins->Right   = ScaleValue(8);
		box->Width            = ScaleValue(150);
		box->OnClick          = CatFilterClick;
		return box;
	};
	FCatMissing = check();
	FCatCentury = check();
	// Мини-фото (задача 58): флажок запоминается; категория — список по загруженным типам.
	FCatThumbs = new TCheckBox(this);
	FCatThumbs->Parent           = top;
	FCatThumbs->Align            = alRight;
	FCatThumbs->AlignWithMargins = true;
	FCatThumbs->Margins->Right   = ScaleValue(8);
	FCatThumbs->Width            = ScaleValue(110);
	FCatThumbs->Checked          = AppConfig().CatalogThumbs;
	FCatThumbs->OnClick          = CatThumbsClick;
	FCatCategory = new TComboBox(this);
	FCatCategory->Parent           = top;
	FCatCategory->Style            = csDropDownList;
	FCatCategory->Align            = alRight;
	FCatCategory->AlignWithMargins = true;
	FCatCategory->Margins->Top     = ScaleValue(6);
	FCatCategory->Margins->Right   = ScaleValue(12);
	FCatCategory->Width            = ScaleValue(220);
	FCatCategory->DropDownCount    = 12;
	FCatCategory->OnChange         = CatCategoryChange;
	FCatCategoryId = 0;

	FCatTimer = new TTimer(this);
	FCatTimer->Interval = 300;
	FCatTimer->OnTimer  = CatTimer;
	FThumbLoader = new TThumbLoader();
	FThumbLoader->Start();
	FThumbSeen = 0;

	FCatGrid = new TDrawGrid(this);
	FCatGrid->Parent           = FCatPanel;
	FCatGrid->Align            = alClient;
	FCatGrid->ColCount         = 4;
	FCatGrid->RowCount         = 2;
	FCatGrid->FixedCols        = 0;
	FCatGrid->FixedRows        = 1;
	FCatGrid->DefaultRowHeight = ScaleValue(cRowHeights[0]);
	FCatGrid->DefaultDrawing   = false;
	FCatGrid->Options          = TGridOptions() << goFixedVertLine << goFixedHorzLine << goVertLine << goHorzLine
		<< goRowSelect << goThumbTracking << goFixedColClick;
	FCatGrid->OnDrawCell       = CatGridDrawCell;
	FCatGrid->OnSelectCell     = CatGridSelectCell;
	FCatGrid->OnDblClick       = CatGridDblClick;
	FCatGrid->OnFixedCellClick = CatGridFixedCellClick;
	FCatGrid->OnMouseDown      = CatGridMouseDown;
	FCatGrid->OnKeyDown        = CatGridKeyDown;

	// Меню строки: характеристики типа по N# (getType, без поиска), страница на Numista.
	FCatMenu = new TPopupMenu(this);
	FCatMenu->OnPopup = CatMenuPopup;
	TMenuItem *loadType = new TMenuItem(FCatMenu);
	loadType->OnClick = CatMenuLoadTypeClick;
	FCatMenu->Items->Add(loadType);
	TMenuItem *open = new TMenuItem(FCatMenu);
	open->OnClick = CatMenuOpenClick;
	FCatMenu->Items->Add(open);
	// Отметки (задача 60) — как в коллекции; Tag: 1 — все в списке, 2 — снять в списке, 3 — снять все, 4 — только отмеченные.
	auto item = [this](TNotifyEvent AClick, int ATag) {
		TMenuItem *mi = new TMenuItem(FCatMenu);
		if (AClick)
			mi->OnClick = AClick;
		else
			mi->Caption = L"-";
		mi->Tag = ATag;
		FCatMenu->Items->Add(mi);
		return mi;
	};
	item(nullptr, 0);
	FCatMiCheckAll    = item(CatMenuCheckClick, 1);
	FCatMiUncheckList = item(CatMenuCheckClick, 2);
	FCatMiUncheckAll  = item(CatMenuCheckClick, 3);
	FCatMiShowChecked = item(CatMenuCheckClick, 4);
	item(nullptr, 0);
	FCatMiLoadAll     = item(CatLoadDetailsClick, 0);
	FCatOnlyChecked   = false;
	FCatGrid->PopupMenu = FCatMenu;

	FCatRefs  = false;
	FCatRuler = 0;
	FCatTotal = -1;
	FCatPages = FCatPagesCached = 0;
	FCatDate  = 0;
	FCatSort  = 6;	// по годам (логическая колонка ccYears)
	FCatAsc   = true;
}
//---------------------------------------------------------------------------
// Иерархия эмитентов — один раз, при первом раскрытии каталога (issuers.json, ~3 МБ).
// Списков ещё нет (новая установка, ключ не введён) — читаются снова при следующем обращении:
// после «Numista → Підключення» каталог работает без перезапуска.
bool TfmMain::EnsureCatalogRefs()
{
	if (!FCatMatcher)
	{
		FCatClient.reset(new TNumistaClient());
		FCatMatcher.reset(new TNumistaMatcher(*FCatClient));
		FCatRefs = false;
	}
	if (!FCatRefs)
	{
		try
		{
			FCatRefs = FCatMatcher->LoadReferences();
		}
		catch (Exception &)
		{
			FCatRefs = false;
		}
	}
	return FCatRefs;
}
//---------------------------------------------------------------------------
// Узел каталога: ключ — постоянный (код эмитента, ID правителя), для выбора и раскрытия при перестройке
// дерева; AChildren — заглушка, дети появятся при раскрытии.
TTreeNode *TfmMain::AddCatNode(TTreeNode *AParent, int AKind, int AId, const String &AKey, const String &AName,
	bool AChildren)
{
	TNavNode node;
	node.Kind = AKind;
	node.Id   = AId;
	node.Key  = AKey;
	FNav.push_back(node);
	TTreeNode *result = tvNav->Items->AddChildObject(AParent, AName, reinterpret_cast<void *>((NativeInt)(FNav.size() - 1)));
	if (AChildren)
	{
		TNavNode dummy;
		dummy.Kind = nkCatDummy;
		dummy.Id   = 0;
		dummy.Key  = L"cat-dummy:" + AKey;
		FNav.push_back(dummy);
		tvNav->Items->AddChildObject(result, L"\u2026", reinterpret_cast<void *>((NativeInt)(FNav.size() - 1)));
	}
	return result;
}
//---------------------------------------------------------------------------
// Раздел с единственным одноимённым подразделом (Afghanistan → Afghanistan) — одним узлом.
void TfmMain::AddCatIssuer(TTreeNode *AParent, const String &AIssuer)
{
	String code = AIssuer;
	for (int guard = 0; guard < 5; ++guard)
	{
		const std::vector<String> children = FCatMatcher->IssuerChildren(code);
		if (children.size() != 1 || !AnsiSameText(FCatMatcher->IssuerName(children[0]), FCatMatcher->IssuerName(code)))
			break;
		code = children[0];
	}
	bool rulers = false;
	for (int i = 0; i < SeedRulerCount && !rulers; ++i)
		rulers = SameText(SeedRulers[i].Issuer, code);
	std::map<String, int>::const_iterator it = FCatCodeIndex.find(code);
	int index = 0;
	if (it != FCatCodeIndex.end())
		index = it->second;
	else
	{
		index = (int)FCatCodes.size();
		FCatCodes.push_back(code);
		FCatCodeIndex[code] = index;
	}
	AddCatNode(AParent, nkCatIssuer, index, L"cat-issuer:" + code, FCatMatcher->IssuerName(code),
		rulers || !FCatMatcher->IssuerChildren(code).empty());
}
//---------------------------------------------------------------------------
void __fastcall TfmMain::tvNavExpanding(TObject *Sender, TTreeNode *Node, bool &AllowExpansion)
{
	TTreeNode *first = Node->getFirstChild();
	if (!first || FNav[(NativeInt)first->Data].Kind != nkCatDummy)
		return;
	// Списков Numista нет — заглушка остаётся (раскрыть можно будет после подключения), подсказка.
	if (!EnsureCatalogRefs())
	{
		AllowExpansion = false;
		Application->MessageBox(Tr(L"Catalog.NoLists").c_str(), Tr(L"Main.Tree.Catalog").c_str(), MB_OK | MB_ICONINFORMATION);
		return;
	}
	tvNav->Items->BeginUpdate();
	try
	{
		first->Delete();
		PopulateCatalogNode(Node);
	}
	__finally
	{
		tvNav->Items->EndUpdate();
	}
}
//---------------------------------------------------------------------------
// Каталог → континенты и «Зниклі держави» → разделы Numista (таблица задачи 54, без «Інше») →
// эмитенты по иерархии issuers.json; Roman Empire → династии → императоры (SeedRulers).
void TfmMain::PopulateCatalogNode(TTreeNode *ANode)
{
	const TNavNode node = FNav[(NativeInt)ANode->Data];
	if (!EnsureCatalogRefs())
		return;
	switch (node.Kind)
	{
		case nkCatalog:
		{
			std::vector<TContinent> continents = FRepository->Lookups().Continents();
			std::sort(continents.begin(), continents.end(),
				[](const TContinent &A, const TContinent &B) { return A.Id < B.Id; });
			for (size_t i = 0; i < continents.size(); ++i)
				AddCatNode(ANode, nkCatContinent, continents[i].Id, L"cat-continent:" + IntToStr(continents[i].Id),
					continents[i].Name, true);
			AddCatNode(ANode, nkCatExtinct, 0, L"cat-extinct", Tr(L"Main.Tree.Extinct"), true);
			break;
		}
		case nkCatContinent:
		case nkCatExtinct:
		{
			std::vector<String> sections;
			for (int i = 0; i < SeedIssuerContinentCount; ++i)
			{
				const TSeedIssuerContinentRow &row = SeedIssuerContinents[i];
				if (row.Territory || !FCatMatcher->HasIssuer(row.Issuer))
					continue;
				if (node.Kind == nkCatExtinct ? !row.IsExist : row.IsExist && row.ContinentId == node.Id)
					sections.push_back(row.Issuer);
			}
			std::sort(sections.begin(), sections.end(), [this](const String &A, const String &B)
				{ return AnsiCompareText(FCatMatcher->IssuerName(A), FCatMatcher->IssuerName(B)) < 0; });
			for (size_t i = 0; i < sections.size(); ++i)
				AddCatIssuer(ANode, sections[i]);
			break;
		}
		case nkCatIssuer:
		{
			const String code = FCatCodes[node.Id];
			std::vector<String> groups;
			for (int i = 0; i < SeedRulerCount; ++i)
				if (SameText(SeedRulers[i].Issuer, code)
					&& std::find(groups.begin(), groups.end(), String(SeedRulers[i].Group)) == groups.end())
					groups.push_back(SeedRulers[i].Group);
			for (size_t i = 0; i < groups.size(); ++i)
			{
				std::vector<String>::const_iterator it = std::find(FCatGroups.begin(), FCatGroups.end(), groups[i]);
				const int index = it != FCatGroups.end() ? (int)(it - FCatGroups.begin()) : (int)FCatGroups.size();
				if (it == FCatGroups.end())
					FCatGroups.push_back(groups[i]);
				AddCatNode(ANode, nkCatGroup, index, L"cat-group:" + groups[i], groups[i], true);
			}
			const std::vector<String> children = FCatMatcher->IssuerChildren(code);
			for (size_t i = 0; i < children.size(); ++i)
				AddCatIssuer(ANode, children[i]);
			break;
		}
		case nkCatGroup:
			for (int i = 0; i < SeedRulerCount; ++i)
				if (FCatGroups[node.Id] == SeedRulers[i].Group)
					AddCatNode(ANode, nkCatRuler, SeedRulers[i].RulerId, L"cat-ruler:" + IntToStr(SeedRulers[i].RulerId),
						SeedRulers[i].Name, false);
			break;
	}
}
//---------------------------------------------------------------------------
// Выбран узел каталога: эмитент или правитель — его типы из кэша; иначе — подсказка. Кэш читается
// при смене узла (поиск и фильтры — только по уже прочитанным типам).
void TfmMain::ShowCatalog(bool AReload)
{
	const TNavNode *node = CurrentNode();
	String issuer;
	int ruler = 0;
	if (node && node->Kind == nkCatIssuer && EnsureCatalogRefs())
		issuer = FCatCodes[node->Id];
	else if (node && node->Kind == nkCatRuler && EnsureCatalogRefs())
		for (int i = 0; i < SeedRulerCount; ++i)
			if (SeedRulers[i].RulerId == node->Id)
			{
				issuer = SeedRulers[i].Issuer;
				ruler  = node->Id;
				break;
			}
	if (AReload || !FCatPanel->Visible || issuer != FCatIssuer || ruler != FCatRuler)
	{
		if (issuer != FCatIssuer || ruler != FCatRuler)
		{
			FCatChecked.clear();	// отметки — только в своём узле
			FCatOnlyChecked = false;
		}
		FCatIssuer = issuer;
		FCatRuler  = ruler;
		ReadCatalogCache();
	}
	RebuildCategoryCombo();

	// Статусы — по связанным с Numista экземплярам: коллекция, обмен, желаемое.
	FCatStatus.clear();
	for (size_t i = 0; i < FAll.size(); ++i)
		if (FAll[i].NumistaTypeId != 0)
			FCatStatus[FAll[i].NumistaTypeId] |= FAll[i].List == L"swap" ? 2 : (FAll[i].List == L"wish" ? 4 : 1);

	FItems.clear();
	dgItems->Visible  = false;
	FCatPanel->Visible = true;
	RebuildCatalogRows();
	UpdateCatalogTop();
	UpdateCatalogStatus();
	UpdateDetails();
}
//---------------------------------------------------------------------------
// Типы узла — только из кэша (без запросов); страницы, которых нет в кэше, — «недозагружено».
void TfmMain::ReadCatalogCache()
{
	FCatTypes.clear();
	FCatTotal = -1;
	FCatPages = FCatPagesCached = 0;
	FCatDate  = 0;
	if (FCatIssuer.IsEmpty() || !TNumistaClient::IsCached(TNumistaMatcher::CatalogPath(FCatIssuer, FCatRuler, 1)))
		return;
	try
	{
		for (int page = 1; page == 1 || page <= FCatPages; ++page)
		{
			if (!TNumistaClient::IsCached(TNumistaMatcher::CatalogPath(FCatIssuer, FCatRuler, page)))
				continue;
			int count = 0;
			const std::vector<TNumistaType> types = FCatMatcher->CatalogPage(FCatIssuer, FCatRuler, page, false, count);
			if (page == 1)
			{
				FCatTotal = count;
				FCatPages = std::max(1, (count + 99) / 100);
				FCatDate  = TNumistaClient::CachedAt(TNumistaMatcher::CatalogPath(FCatIssuer, FCatRuler, 1));
			}
			++FCatPagesCached;
			for (size_t i = 0; i < types.size(); ++i)
			{
				TCatType t;
				t.Id      = types[i].Id;
				t.Title   = types[i].Title;
				t.MinYear = types[i].MinYear;
				t.MaxYear = types[i].MaxYear;
				t.Category     = types[i].ObjectTypeId;
				t.CategoryName = types[i].ObjectTypeName;
				t.Thumb[0]     = types[i].Thumbnail[0];
				t.Thumb[1]     = types[i].Thumbnail[1];
				t.Details      = false;
				FCatTypes.push_back(t);
			}
		}
	}
	catch (Exception &)
	{
		// повреждённый ответ в кэше — «Оновити з Numista» перезапишет
	}
	// Характеристики и надписи типов (задача 60) — из базы на узел, не по строке.
	if (FCatTypes.empty())
		return;
	const std::set<int> details = FRepository->NumistaTypeIds();
	const std::map<int, String> letterings = FRepository->NumistaLetterings();
	for (size_t i = 0; i < FCatTypes.size(); ++i)
	{
		TCatType &t = FCatTypes[i];
		t.Details = details.count(t.Id) > 0;
		const std::map<int, String>::const_iterator l = letterings.find(t.Id);
		t.Lettering = l != letterings.end() ? AnsiUpperCase(l->second) : String();
	}
}
//---------------------------------------------------------------------------
// Век года: 1 — I век н. э., -1 — I век до н. э., 0 — год неизвестен.
namespace
{
	int CenturyOf(int AYear)
	{
		return AYear > 0 ? (AYear - 1) / 100 + 1 : (AYear < 0 ? -((-AYear - 1) / 100 + 1) : 0);
	}
	String Roman(int AValue)
	{
		const int values[] = { 10, 9, 5, 4, 1 };
		const wchar_t *const letters[] = { L"X", L"IX", L"V", L"IV", L"I" };
		String result;
		for (int i = 0; i < 5; ++i)
			for (; AValue >= values[i]; AValue -= values[i])
				result += letters[i];
		return result;
	}
}
//---------------------------------------------------------------------------
String TfmMain::CenturyText(int ACentury)
{
	if (ACentury == 0)
		return Tr(L"Catalog.NoYear");
	return Format(Tr(ACentury > 0 ? L"Catalog.Century" : L"Catalog.CenturyBC"), ARRAYOFCONST((Roman(std::abs(ACentury)))));
}
//---------------------------------------------------------------------------
// Строки: поиск по названию (части через «+») или N#, «Лише відсутні»; по векам — заголовки веков, внутри — по годам.
void TfmMain::RebuildCatalogRows()
{
	const std::vector<String> search = SearchParts(edSearch->Text);
	std::vector<TCatRow> rows;
	for (size_t i = 0; i < FCatTypes.size(); ++i)
	{
		const TCatType &t = FCatTypes[i];
		std::map<int, int>::const_iterator s = FCatStatus.find(t.Id);
		TCatRow row;
		row.Type    = (int)i;
		row.Status  = s == FCatStatus.end() ? 0 : s->second;
		row.Century = CenturyOf(t.MinYear);
		if (FCatMissing->Checked && row.Status != 0)
			continue;
		if (FCatOnlyChecked && !FCatChecked.count(t.Id))
			continue;
		if (CatalogCategory() != 0 && t.Category != CatalogCategory())
			continue;
		if (!MatchesSearch(AnsiUpperCase(t.Title) + L"\x1F" + t.Lettering, search)
			&& !(search.size() == 1 && IntToStr(t.Id) == search[0]))
			continue;
		rows.push_back(row);
	}
	const bool century = FCatCentury->Checked;
	const int sort = century ? 6 : FCatSort;
	const bool asc = century || FCatAsc;
	std::stable_sort(rows.begin(), rows.end(), [this, sort, asc](const TCatRow &A, const TCatRow &B)
	{
		const TCatType &a = FCatTypes[A.Type], &b = FCatTypes[B.Type];
		int cmp = 0;
		switch (sort)
		{
			case 0:  cmp = A.Status - B.Status; break;
			case 3:  cmp = a.Id - b.Id; break;
			case 4:  cmp = AnsiCompareText(a.Title, b.Title); break;
			case 5:  cmp = AnsiCompareText(CategoryText(a.Category, a.CategoryName), CategoryText(b.Category, b.CategoryName)); break;
			default:	// годы; неизвестный год — в конце
				cmp = (a.MinYear == 0) != (b.MinYear == 0) ? (a.MinYear == 0 ? 1 : -1) : a.MinYear - b.MinYear;
				if (cmp == 0)
					cmp = a.MaxYear - b.MaxYear;
		}
		return asc ? cmp < 0 : cmp > 0;
	});
	FCatRows.clear();
	for (size_t i = 0; i < rows.size(); ++i)
	{
		if (century && (i == 0 || rows[i].Century != rows[i - 1].Century))
		{
			TCatRow header;
			header.Type    = -1;
			header.Status  = 0;
			header.Century = rows[i].Century;
			FCatRows.push_back(header);
		}
		FCatRows.push_back(rows[i]);
	}
	FCatGrid->RowCount = std::max(2, (int)FCatRows.size() + 1);
	FCatGrid->Row = FCatRows.size() > 1 && FCatRows[0].Type < 0 ? 2 : 1;	// первая монета, не заголовок века
	LayoutCatalogGrid();
	FCatGrid->Invalidate();
}
//---------------------------------------------------------------------------
// Колонки (логические): 0 — у мене, 1 / 2 — мини-фото аверса / реверса (флажок «Мініатюри»),
// 3 — N#, 4 — название, 5 — категория, 6 — годы. С мини-фото — большая высота строк.
void TfmMain::LayoutCatalogGrid()
{
	const bool thumbs = FCatThumbs->Checked;
	FCatCols.clear();
	FCatCols.push_back(7);	// флажок (задача 60)
	FCatCols.push_back(0);
	if (thumbs)
	{
		FCatCols.push_back(1);
		FCatCols.push_back(2);
	}
	for (int c = 3; c <= 6; ++c)
		FCatCols.push_back(c);
	FCatGrid->ColCount = (int)FCatCols.size();
	FCatGrid->DefaultRowHeight = ScaleValue(thumbs ? cRowHeights[2] : cRowHeights[0]);
	FCatGrid->RowHeights[0] = ScaleValue(cRowHeights[0]);
	int fixed = 0, title = 0;
	for (size_t i = 0; i < FCatCols.size(); ++i)
	{
		int width = 0;
		switch (FCatCols[i])
		{
			case 7: width = ScaleValue(28); break;
			case 0: width = ScaleValue(44); break;
			case 1: case 2: width = FCatGrid->DefaultRowHeight + ScaleValue(8); break;
			case 3: width = ScaleValue(70); break;
			case 4: title = (int)i; continue;
			case 5: width = ScaleValue(150); break;
			case 6: width = ScaleValue(110); break;
		}
		FCatGrid->ColWidths[(int)i] = width;
		fixed += width;
	}
	FCatGrid->ColWidths[title] = std::max(ScaleValue(150),
		FCatGrid->ClientWidth - fixed - (int)FCatCols.size() * FCatGrid->GridLineWidth);
}
//---------------------------------------------------------------------------
void __fastcall TfmMain::CatPanelResize(TObject *Sender)
{
	LayoutCatalogGrid();
	if (FCatPanel->Visible)
		UpdateCatalogTop();	// ширина подписи
}
//---------------------------------------------------------------------------
// Подпись и кнопка над таблицей: что загружено и что можно сделать.
void TfmMain::UpdateCatalogTop()
{
	String info;
	bool button = true;
	if (!EnsureCatalogRefs())
	{
		info = Tr(L"Catalog.NoLists");
		button = false;
	}
	else if (FCatIssuer.IsEmpty())
	{
		info = Tr(L"Catalog.ChooseIssuer");
		button = false;
	}
	else if (FCatPagesCached == 0)
	{
		info = Tr(L"Catalog.NotLoaded");
		FCatLoad->Caption = Tr(L"Catalog.Load");
	}
	else if (FCatPagesCached < FCatPages)
	{
		info = Format(Tr(L"Catalog.Partial"), ARRAYOFCONST(((int)FCatTypes.size(), FCatTotal)));
		FCatLoad->Caption = Tr(L"Catalog.Continue");
	}
	else
	{
		info = FCatTotal == 0 ? Tr(L"Catalog.Empty")
			: Format(Tr(L"Catalog.Loaded"), ARRAYOFCONST((FormatDateTime(L"dd.mm.yyyy", FCatDate))));
		if ((double)FCatDate != 0.0 && (double)Now() - (double)FCatDate > 7.0)
			info += L" " + Tr(L"Catalog.Old");
		FCatLoad->Caption = Tr(L"Catalog.Refresh");
	}
	// Кнопка — слева (всегда видна целиком), подпись — справа от неё до флажков, с переносом.
	FCatMissing->Caption = Tr(L"Catalog.Missing");
	FCatCentury->Caption = Tr(L"Catalog.ByCentury");
	FCatLoad->Visible = button;
	FCatLoad->Left    = ScaleValue(8);
	FCatLoad->Width   = std::max(ScaleValue(150), Canvas->TextWidth(FCatLoad->Caption) + ScaleValue(24));
	// Характеристики (задача 60): кнопка — когда список загружен; доступна, пока есть типы без характеристик.
	// Загружаются только отмеченные типы без характеристик — случайно всю квоту не израсходовать.
	int details = 0, checkedMissing = 0;
	for (size_t i = 0; i < FCatTypes.size(); ++i)
		if (FCatTypes[i].Details)
			++details;
		else if (FCatChecked.count(FCatTypes[i].Id))
			++checkedMissing;
	FCatDetails->Caption = Tr(L"Catalog.Details");
	FCatDetails->Hint    = Tr(L"Catalog.DetailsHint");
	FCatDetails->Visible = button && !FCatTypes.empty();
	FCatDetails->Enabled = checkedMissing > 0;
	FCatDetails->Left    = FCatLoad->Left + FCatLoad->Width + ScaleValue(6);
	FCatDetails->Width   = Canvas->TextWidth(FCatDetails->Caption) + ScaleValue(24);
	if (FCatDetails->Visible && details < (int)FCatTypes.size())
		info += L" " + Format(Tr(L"Catalog.DetailsCount"), ARRAYOFCONST((details, (int)FCatTypes.size())));
	const int left = FCatDetails->Visible ? FCatDetails->Left + FCatDetails->Width + ScaleValue(12)
		: (button ? FCatLoad->Left + FCatLoad->Width + ScaleValue(12) : ScaleValue(8));
	FCatThumbs->Caption = Tr(L"Catalog.Thumbs");
	const int right = std::min(std::min(FCatMissing->Left, FCatCentury->Left), std::min(FCatThumbs->Left, FCatCategory->Left))
		- ScaleValue(8);
	FCatInfo->AutoSize = false;
	FCatInfo->WordWrap = true;
	FCatInfo->Caption  = info;
	FCatInfo->SetBounds(left, ScaleValue(1), std::max(ScaleValue(100), right - left), FCatInfo->Parent->Height - ScaleValue(2));
	FCatMissing->Enabled = !FCatTypes.empty();
	FCatCentury->Enabled = !FCatTypes.empty();
}
//---------------------------------------------------------------------------
// Итог по всем загруженным типам узла (без учёта фильтров).
void TfmMain::UpdateCatalogStatus()
{
	if (StatusBar->Panels->Count < 3)
		return;
	int have = 0, swap = 0, wish = 0, missing = 0, types = 0;
	for (size_t i = 0; i < FCatTypes.size(); ++i)
	{
		if (CatalogCategory() != 0 && FCatTypes[i].Category != CatalogCategory())
			continue;
		++types;
		std::map<int, int>::const_iterator s = FCatStatus.find(FCatTypes[i].Id);
		const int status = s == FCatStatus.end() ? 0 : s->second;
		have    += (status & 1) ? 1 : 0;
		swap    += (status & 2) ? 1 : 0;
		wish    += (status & 4) ? 1 : 0;
		missing += status == 0 ? 1 : 0;
	}
	const wchar_t *const keys[] = { L"Catalog.Status.Types", L"Catalog.Status.Have", L"Catalog.Status.Swap",
		L"Catalog.Status.Wish", L"Catalog.Status.Missing" };
	const int values[] = { types, have, swap, wish, missing };
	for (int i = 0; i < StatusBar->Panels->Count; ++i)
		StatusBar->Panels->Items[i]->Text = i < 5 && !FCatTypes.empty()
			? Format(Tr(keys[i]), ARRAYOFCONST((values[i]))) : String();
	if (StatusBar->Panels->Count > 5 && !FCatChecked.empty())
		StatusBar->Panels->Items[5]->Text = Format(Tr(L"Catalog.Status.Checked"), ARRAYOFCONST(((int)FCatChecked.size())));
}
//---------------------------------------------------------------------------
// Загрузка: первая страница (100 типов, 1 запрос) даёт число типов; остальные страницы, которых нет в кэше
// (или все — «Оновити»), — только после вопроса с числом запросов. Не хватает квоты месяца — отказ.
// Отказ от остальных: первая страница остаётся, надпись предлагает «Завантажити решту».
void __fastcall TfmMain::CatLoadClick(TObject *Sender)
{
	if (FCatIssuer.IsEmpty() || !EnsureCatalogRefs())
		return;
	const String caption = StringReplace(FCatLoad->Caption, L"...", L"", TReplaceFlags());
	const bool refresh = FCatPagesCached > 0 && FCatPagesCached >= FCatPages;
	const String name = FCatRuler != 0 ? FCatMatcher->IssuerName(FCatIssuer) + L" \u2014 " + tvNav->Selected->Text
		: FCatMatcher->IssuerName(FCatIssuer);
	int left = AppConfig().NumistaMonthlyQuota - TNumistaClient::RequestsThisMonth();
	try
	{
		int count = FCatTotal;
		if (refresh || FCatPagesCached == 0)
		{
			if (left < 1)
			{
				Application->MessageBox(Format(Tr(L"Catalog.Quota"), ARRAYOFCONST((1, left))).c_str(), caption.c_str(),
					MB_OK | MB_ICONWARNING);
				return;
			}
			Screen->Cursor = crHourGlass;
			try
			{
				FCatMatcher->CatalogPage(FCatIssuer, FCatRuler, 1, refresh, count);
			}
			__finally
			{
				Screen->Cursor = crDefault;
			}
			--left;
		}
		const int pages = std::max(1, (count + 99) / 100);
		std::vector<int> need;
		for (int page = 2; page <= pages; ++page)
			if (refresh || !TNumistaClient::IsCached(TNumistaMatcher::CatalogPath(FCatIssuer, FCatRuler, page)))
				need.push_back(page);
		if ((int)need.size() > left)
		{
			Application->MessageBox(Format(Tr(L"Catalog.Quota"), ARRAYOFCONST(((int)need.size(), left))).c_str(),
				caption.c_str(), MB_OK | MB_ICONWARNING);
			ShowCatalog(true);
			return;
		}
		if (!need.empty())
		{
			const int loaded = std::min(count, (pages - (int)need.size()) * 100);
			std::vector<String> buttons;
			buttons.push_back(Format(Tr(L"Catalog.LoadRest"), ARRAYOFCONST(((int)need.size()))));
			if (AskChoice(caption, Format(Tr(L"Catalog.Confirm"), ARRAYOFCONST((name, count, loaded, (int)need.size())))
				+ L"\r\n\r\n" + Format(Tr(L"Numista.Prices.ConfirmUsed"), ARRAYOFCONST((TNumistaClient::RequestsThisMonth(),
					AppConfig().NumistaMonthlyQuota))), buttons, 0) < 0)
			{
				ShowCatalog(true);
				return;
			}
		}
		if (!need.empty())
		{
			std::unique_ptr<TProgress> progress(new TProgress(this, caption, (int)need.size(), FCatClient.get()));
			for (size_t i = 0; i < need.size(); ++i)
			{
				if (!progress->Step((int)i, name))
					break;
				int c = 0;
				FCatMatcher->CatalogPage(FCatIssuer, FCatRuler, need[i], refresh, c);
			}
		}
	}
	catch (Exception &e)
	{
		Application->MessageBox(e.Message.c_str(), caption.c_str(), MB_OK | MB_ICONERROR);
	}
	ShowCatalog(true);
}
//---------------------------------------------------------------------------
// Характеристики отмеченных типов узла без них (задача 60): getType по одному (из кэша — без запроса) →
// numista_types; вопрос с числом запросов; не хватает квоты — сколько позволяет. Остановленное и
// не загруженное догружается следующим нажатием: уже загруженные пропускаются. Только отмеченные —
// чтобы одним нажатием не израсходовать квоту на всю страну.
void __fastcall TfmMain::CatLoadDetailsClick(TObject *Sender)
{
	if (FCatTypes.empty() || !EnsureCatalogRefs())
		return;
	const String caption = Tr(L"Catalog.DetailsTitle");
	std::vector<int> missing;	// индексы в FCatTypes
	int requests = 0;
	for (size_t i = 0; i < FCatTypes.size(); ++i)
		if (!FCatTypes[i].Details && FCatChecked.count(FCatTypes[i].Id))
		{
			missing.push_back((int)i);
			if (!TNumistaClient::IsCached(TNumistaMatcher::TypePath(FCatTypes[i].Id)))
				++requests;
		}
	if (missing.empty())
	{
		Application->MessageBox(Tr(FCatChecked.empty() ? L"Catalog.DetailsNone" : L"Catalog.DetailsAll").c_str(),
			caption.c_str(), MB_OK | MB_ICONINFORMATION);
		return;
	}
	const int used = TNumistaClient::RequestsThisMonth(), quota = AppConfig().NumistaMonthlyQuota;
	const int left = quota - used;
	size_t count = missing.size();
	if (requests > left)
	{
		if (left < 1)
		{
			Application->MessageBox(Format(Tr(L"Catalog.Quota"), ARRAYOFCONST((requests, std::max(left, 0)))).c_str(),
				caption.c_str(), MB_OK | MB_ICONWARNING);
			return;
		}
		// Сколько типов подряд помещается в остаток квоты (типы из кэша — без запроса).
		int r = 0;
		for (count = 0; count < missing.size(); ++count)
			if (!TNumistaClient::IsCached(TNumistaMatcher::TypePath(FCatTypes[missing[count]].Id)) && r++ == left)
				break;
		std::vector<String> buttons;
		buttons.push_back(Format(Tr(L"Catalog.DetailsLoadPart"), ARRAYOFCONST(((int)count))));
		if (AskChoice(caption, Format(Tr(L"Catalog.DetailsQuota"), ARRAYOFCONST(((int)missing.size(), requests, left))),
			buttons, 0) < 0)
			return;
	}
	else if (requests > 0)
	{
		std::vector<String> buttons;
		buttons.push_back(Format(Tr(L"Catalog.DetailsLoad"), ARRAYOFCONST(((int)missing.size()))));
		if (AskChoice(caption, Format(Tr(L"Catalog.DetailsConfirm"), ARRAYOFCONST(((int)missing.size(), requests)))
			+ L"\r\n\r\n" + Format(Tr(L"Numista.Prices.ConfirmUsed"), ARRAYOFCONST((used, quota))), buttons, 0) < 0)
			return;
	}
	String error;
	{
		std::unique_ptr<TProgress> progress(new TProgress(this, caption, (int)count, FCatClient.get()));
		try
		{
			for (size_t i = 0; i < count; ++i)
			{
				const TCatType &t = FCatTypes[missing[i]];
				if (!progress->Step((int)i, t.Title))
					break;
				FRepository->SaveNumistaType(FCatMatcher->LoadType(t.Id));
			}
		}
		catch (Exception &e)
		{
			error = e.Message;
		}
	}
	ShowCatalog(true);	// надписи и счётчик характеристик — заново из базы
	if (!error.IsEmpty())
		Application->MessageBox(error.c_str(), caption.c_str(), MB_OK | MB_ICONERROR);
}
//---------------------------------------------------------------------------
void __fastcall TfmMain::CatFilterClick(TObject *Sender)
{
	RebuildCatalogRows();
	UpdateDetails();
}
//---------------------------------------------------------------------------
void __fastcall TfmMain::CatGridDrawCell(TObject *Sender, int ACol, int ARow, const TRect &Rect, TGridDrawState State)
{
	TCanvas *canvas = FCatGrid->Canvas;
	const bool header = ARow > 0 && ARow - 1 < (int)FCatRows.size() && FCatRows[ARow - 1].Type < 0;
	const bool data = ARow > 0 && ARow - 1 < (int)FCatRows.size() && !header;
	canvas->Font = FCatGrid->Font;
	if (ARow == 0 || header)
		canvas->Brush->Color = clBtnFace;
	else if (data && State.Contains(gdSelected))
	{
		canvas->Brush->Color = clHighlight;
		canvas->Font->Color  = clHighlightText;
	}
	else
		canvas->Brush->Color = clWindow;
	canvas->FillRect(Rect);

	const int column = ACol >= 0 && ACol < (int)FCatCols.size() ? FCatCols[ACol] : -1;
	if (column == 7)
	{
		if (ARow == 0)
			DrawCheckBox(Rect, CatalogCheckedState(), canvas);
		else if (data)
			DrawCheckBox(Rect, FCatChecked.count(FCatTypes[FCatRows[ARow - 1].Type].Id) ? 2 : 0, canvas);
		return;
	}
	String text;
	UINT flags = DT_SINGLELINE | DT_VCENTER | DT_END_ELLIPSIS | DT_NOPREFIX;
	if (ARow == 0)
	{
		const wchar_t *const keys[] = { L"Catalog.Col.Status", L"Catalog.Col.Obverse", L"Catalog.Col.Reverse",
			L"Catalog.Col.Number", L"Catalog.Col.Title", L"Catalog.Col.Category", L"Catalog.Col.Years" };
		text = column >= 0 ? Tr(keys[column]) : String();
		if (column == FCatSort && !FCatCentury->Checked)
			text += FCatAsc ? L" \u25B2" : L" \u25BC";
	}
	else if (header)
	{
		if (column == 4)
		{
			canvas->Font->Style = TFontStyles() << fsBold;
			text = CenturyText(FCatRows[ARow - 1].Century);
		}
	}
	else if (ARow - 1 < (int)FCatRows.size())
	{
		const TCatRow &row = FCatRows[ARow - 1];
		const TCatType &t = FCatTypes[row.Type];
		// Мини-фото: из кэша, нет — в очередь фоновой загрузки (строка перерисуется по таймеру).
		if (column == 1 || column == 2)
		{
			const String url = t.Thumb[column - 1];
			if (!url.IsEmpty())
			{
				const String file = TNumistaClient::ThumbFile(url);
				if (!FileExists(file))
					FThumbLoader->Add(url);
				else if (Graphics::TBitmap *thumb = Thumbnail(file, Rect.Height() - 2))
					canvas->Draw((Rect.Left + Rect.Right - thumb->Width) / 2, (Rect.Top + Rect.Bottom - thumb->Height) / 2, thumb);
			}
			return;
		}
		switch (column)
		{
			case 0:
				text = String((row.Status & 1) ? L"\u2713" : L"") + ((row.Status & 2) ? L"\u21C4" : L"")
					+ ((row.Status & 4) ? L"\u2605" : L"");
				flags |= DT_CENTER;
				break;
			case 3:
				text = IntToStr(t.Id);
				flags |= DT_RIGHT;
				break;
			case 4:
				text = t.Title;
				break;
			case 5:
				text = CategoryText(t.Category, t.CategoryName);
				break;
			case 6:
				text = t.MinYear == 0 ? String() : YearText(t.MinYear, t.MaxYear != t.MinYear ? t.MaxYear : 0);
				flags |= DT_RIGHT;
				break;
		}
	}
	const int pad = ScaleValue(4);
	RECT r = { Rect.Left + pad, Rect.Top, Rect.Right - pad, Rect.Bottom };
	canvas->Brush->Style = bsClear;
	DrawTextW(canvas->Handle, text.c_str(), -1, &r, flags);
	canvas->Brush->Style = bsSolid;
}
//---------------------------------------------------------------------------
void __fastcall TfmMain::CatGridSelectCell(TObject *Sender, int ACol, int ARow, bool &CanSelect)
{
	ShowCatalogDetails(ARow - 1);
}
//---------------------------------------------------------------------------
void __fastcall TfmMain::CatGridDblClick(TObject *Sender)
{
	const TPoint pt = FCatGrid->ScreenToClient(Mouse->CursorPos);
	int col = -1, row = -1;
	FCatGrid->MouseToCell(pt.X, pt.Y, col, row);
	const int column = col >= 0 && col < (int)FCatCols.size() ? FCatCols[col] : -1;
	if (column == 7)
		return;	// двойной клик по флажку — две отметки, не переход на Numista
	if (row > 0 && (column == 1 || column == 2))
		OpenCatalogPhoto(column - 1);
	else
		CatMenuOpenClick(Sender);
}
//---------------------------------------------------------------------------
// Автор фото типа (задача 53): тип загружен getType — автор и лицензия, иначе «© Numista».
void TfmMain::CatalogCredits(int ATypeId, TPhotoCredit (&ACredits)[2])
{
	TNumistaTypeInfo info;
	const bool loaded = FRepository->LoadNumistaType(ATypeId, info);
	for (int s = 0; s < 2; ++s)
	{
		ACredits[s] = TPhotoCredit();
		ACredits[s].Numista = true;
		if (!loaded)
			continue;
		ACredits[s].Author     = info.PictureCopyright[s];
		ACredits[s].AuthorUrl  = info.PictureCopyrightUrl[s];
		ACredits[s].License    = info.PictureLicense[s];
		ACredits[s].LicenseUrl = info.PictureLicenseUrl[s];
		if (!StartsText(L"http://", ACredits[s].AuthorUrl) && !StartsText(L"https://", ACredits[s].AuthorUrl))
			ACredits[s].AuthorUrl = L"";
	}
}
//---------------------------------------------------------------------------
// Фото типа каталога: полные (obverse / reverse.picture из getType — после «Завантажити характеристики»),
// иначе мини-фото 180 px. Файла ещё нет — фоновая загрузка (квоту не тратит), пока — то, что есть.
void TfmMain::CatalogPictureFiles(const TCatType &AType, String (&AFiles)[2], String *AWaiting)
{
	TNumistaTypeInfo info;
	const bool loaded = FRepository->LoadNumistaType(AType.Id, info);
	for (int s = 0; s < 2; ++s)
	{
		AFiles[s] = L"";
		if (AWaiting)
			AWaiting[s] = L"";
		const String full = loaded ? info.Picture[s] : String();
		if (!full.IsEmpty())
		{
			const String file = TNumistaClient::ThumbFile(full);
			if (FileExists(file))
			{
				AFiles[s] = file;
				continue;
			}
			FThumbLoader->Add(full);
			if (AWaiting)
				AWaiting[s] = file;
		}
		if (AType.Thumb[s].IsEmpty())
			continue;
		const String thumb = TNumistaClient::ThumbFile(AType.Thumb[s]);
		if (FileExists(thumb))
			AFiles[s] = thumb;
		else
		{
			FThumbLoader->Add(AType.Thumb[s]);
			if (AWaiting && AWaiting[s].IsEmpty())
				AWaiting[s] = thumb;
		}
	}
}
//---------------------------------------------------------------------------
// Фото типа в окне просмотра: полные, если тип загружен getType, иначе мини-фото.
void TfmMain::OpenCatalogPhoto(int ASide)
{
	const int index = FCatGrid->Row - 1;
	if (index < 0 || index >= (int)FCatRows.size() || FCatRows[index].Type < 0)
		return;
	const TCatType &t = FCatTypes[FCatRows[index].Type];
	TPhotoViewSet set;
	set.Caption = Tr(L"PhotoView.Catalog");
	CatalogPictureFiles(t, set.Files);
	if (set.Empty())
		return;
	CatalogCredits(t.Id, set.Credits);
	std::vector<TPhotoViewSet> sets;
	sets.push_back(set);
	TfmPhotoView::Execute(this, t.Title, sets, 0, (TPhotoSide)ASide);
}
//---------------------------------------------------------------------------
// Категории загруженных типов — с числом типов; выбранная остаётся при переходе к другому эмитенту,
// если она у него есть.
void TfmMain::RebuildCategoryCombo()
{
	std::map<int, std::pair<String, int> > categories;
	for (size_t i = 0; i < FCatTypes.size(); ++i)
	{
		std::pair<String, int> &c = categories[FCatTypes[i].Category];
		c.first = FCatTypes[i].CategoryName;
		++c.second;
	}
	FCatCategory->OnChange = nullptr;
	FCatCategory->Items->BeginUpdate();
	try
	{
		FCatCategory->Items->Clear();
		FCatCategory->Items->AddObject(Format(Tr(L"Catalog.AllCategories"), ARRAYOFCONST(((int)FCatTypes.size()))),
			reinterpret_cast<TObject *>((NativeInt)0));
		int select = 0;
		for (std::map<int, std::pair<String, int> >::const_iterator it = categories.begin(); it != categories.end(); ++it)
		{
			FCatCategory->Items->AddObject(CategoryText(it->first, it->second.first) + L" (" + IntToStr(it->second.second) + L")",
				reinterpret_cast<TObject *>((NativeInt)it->first));
			if (it->first == FCatCategoryId)
				select = FCatCategory->Items->Count - 1;
		}
		FCatCategory->ItemIndex = select;
	}
	__finally
	{
		FCatCategory->Items->EndUpdate();
		FCatCategory->OnChange = CatCategoryChange;
	}
	FCatCategory->Enabled = !FCatTypes.empty();
}
//---------------------------------------------------------------------------
int TfmMain::CatalogCategory() const
{
	const int index = FCatCategory->ItemIndex;
	return index > 0 ? (int)reinterpret_cast<NativeInt>(FCatCategory->Items->Objects[index]) : 0;
}
//---------------------------------------------------------------------------
// Свои короткие названия известных категорий Numista; другие — как у Numista.
String TfmMain::CategoryText(int AId, const String &AName)
{
	switch (AId)
	{
		case 1: return Tr(L"Catalog.Cat.Circulation");
		case 2: return Tr(L"Catalog.Cat.Commemorative");
		case 3: return Tr(L"Catalog.Cat.NonCirculating");
		case 6: return Tr(L"Catalog.Cat.Pattern");
	}
	return AName.IsEmpty() ? String(L"\u2014") : AName;
}
//---------------------------------------------------------------------------
void __fastcall TfmMain::CatCategoryChange(TObject *Sender)
{
	FCatCategoryId = CatalogCategory();
	RebuildCatalogRows();
	UpdateCatalogStatus();
	UpdateDetails();
}
//---------------------------------------------------------------------------
void __fastcall TfmMain::CatThumbsClick(TObject *Sender)
{
	AppConfig().CatalogThumbs = FCatThumbs->Checked;
	try { AppConfig().Save(); } catch (Exception &) {}
	LayoutCatalogGrid();
	FCatGrid->Invalidate();
}
//---------------------------------------------------------------------------
void TfmMain::StopThumbLoader()
{
	if (!FThumbLoader)
		return;
	FCatTimer->Enabled = false;
	FThumbLoader->Stop();
	delete FThumbLoader;
	FThumbLoader = nullptr;
}
//---------------------------------------------------------------------------
// Загружены новые мини-фото — перерисовать таблицу (без базы); подробности — только когда пришло
// фото выбранного типа (подробности читают базу).
void __fastcall TfmMain::CatTimer(TObject *Sender)
{
	if (!FThumbLoader || FThumbLoader->Done() == FThumbSeen)
		return;
	FThumbSeen = FThumbLoader->Done();
	if (!FCatPanel->Visible)
		return;
	FCatGrid->Invalidate();
	if ((!FCatDetailWait[0].IsEmpty() && FileExists(FCatDetailWait[0]))
		|| (!FCatDetailWait[1].IsEmpty() && FileExists(FCatDetailWait[1])))
		UpdateDetails();
}
//---------------------------------------------------------------------------
int TfmMain::CatalogTypeId() const
{
	const int index = FCatGrid->Row - 1;
	return index >= 0 && index < (int)FCatRows.size() && FCatRows[index].Type >= 0 ? FCatTypes[FCatRows[index].Type].Id : 0;
}
//---------------------------------------------------------------------------
// Правый клик — сначала выделить строку под курсором (меню — для неё).
void __fastcall TfmMain::CatGridMouseDown(TObject *Sender, TMouseButton Button, TShiftState Shift, int X, int Y)
{
	int col = -1, row = -1;
	FCatGrid->MouseToCell(X, Y, col, row);
	if (Button == mbRight && row > 0 && row < FCatGrid->RowCount)
		FCatGrid->Row = row;
	if (Button == mbLeft && row > 0 && col >= 0 && col < (int)FCatCols.size() && FCatCols[col] == 7)
		ToggleCatalogChecked(row - 1);
}
//---------------------------------------------------------------------------
// Пробел — отметить / снять отметку текущей строки (как флажок).
void __fastcall TfmMain::CatGridKeyDown(TObject *Sender, WORD &Key, TShiftState Shift)
{
	if (Key == VK_SPACE)
	{
		ToggleCatalogChecked(FCatGrid->Row - 1);
		Key = 0;
	}
}
//---------------------------------------------------------------------------
void TfmMain::ToggleCatalogChecked(int AIndex)
{
	if (AIndex < 0 || AIndex >= (int)FCatRows.size() || FCatRows[AIndex].Type < 0)
		return;
	const int id = FCatTypes[FCatRows[AIndex].Type].Id;
	if (!FCatChecked.erase(id))
		FCatChecked.insert(id);
	if (FCatOnlyChecked)
	{
		FCatOnlyChecked = !FCatChecked.empty();
		RebuildCatalogRows();	// снятая отметка — строка уходит из списка «только отмеченные»
	}
	FCatGrid->Invalidate();	// и флажок в заголовке
	UpdateCatalogTop();
	UpdateCatalogStatus();
}
//---------------------------------------------------------------------------
// Заголовок флажков: отметить все показанные строки (поиск, категория, «Лише відсутні») или снять.
void TfmMain::SetAllCatalogChecked(bool AChecked)
{
	for (size_t i = 0; i < FCatRows.size(); ++i)
		if (FCatRows[i].Type >= 0)
		{
			if (AChecked)
				FCatChecked.insert(FCatTypes[FCatRows[i].Type].Id);
			else
				FCatChecked.erase(FCatTypes[FCatRows[i].Type].Id);
		}
	if (FCatOnlyChecked)
	{
		FCatOnlyChecked = !FCatChecked.empty();
		RebuildCatalogRows();
	}
	FCatGrid->Invalidate();
	UpdateCatalogTop();
	UpdateCatalogStatus();
}
//---------------------------------------------------------------------------
int TfmMain::CatalogCheckedState() const
{
	size_t rows = 0, checked = 0;
	for (size_t i = 0; i < FCatRows.size(); ++i)
		if (FCatRows[i].Type >= 0)
		{
			++rows;
			checked += FCatChecked.count(FCatTypes[FCatRows[i].Type].Id);
		}
	return checked == 0 ? 0 : (checked == rows ? 2 : 1);
}
//---------------------------------------------------------------------------
void __fastcall TfmMain::CatMenuCheckClick(TObject *Sender)
{
	switch (static_cast<TComponent *>(Sender)->Tag)
	{
		case 1: SetAllCatalogChecked(true);  return;
		case 2: SetAllCatalogChecked(false); return;
		case 3: FCatChecked.clear(); FCatOnlyChecked = false; break;
		case 4: FCatOnlyChecked = !FCatOnlyChecked; break;
	}
	RebuildCatalogRows();
	UpdateCatalogTop();
	UpdateCatalogStatus();
	UpdateDetails();
}
//---------------------------------------------------------------------------
void __fastcall TfmMain::CatMenuPopup(TObject *Sender)
{
	const int id = CatalogTypeId();
	TNumistaTypeInfo info;
	const bool loaded = id != 0 && FRepository->LoadNumistaType(id, info) && info.MinYear != 0;
	const bool cached = id != 0 && TNumistaClient::IsCached(TNumistaMatcher::TypePath(id));
	FCatMenu->Items->Items[0]->Caption = Tr(loaded ? L"Catalog.Menu.Reload" : (cached ? L"Catalog.Menu.LoadCached"
		: L"Catalog.Menu.LoadType"));
	FCatMenu->Items->Items[0]->Enabled = id != 0;
	FCatMenu->Items->Items[1]->Caption = Tr(L"Catalog.Menu.Open");
	FCatMenu->Items->Items[1]->Enabled = id != 0;
	FCatMiCheckAll->Caption    = Tr(L"Catalog.Menu.CheckAll");
	FCatMiCheckAll->Enabled    = CatalogCheckedState() != 2;
	FCatMiUncheckList->Caption = Tr(L"Catalog.Menu.UncheckList");
	FCatMiUncheckList->Enabled = CatalogCheckedState() != 0;
	FCatMiUncheckAll->Caption  = Format(Tr(L"Main.Check.Everywhere"), ARRAYOFCONST(((int)FCatChecked.size())));
	FCatMiUncheckAll->Enabled  = !FCatChecked.empty();
	FCatMiShowChecked->Caption = Format(Tr(L"Main.Check.Show"), ARRAYOFCONST(((int)FCatChecked.size())));
	FCatMiShowChecked->Enabled = !FCatChecked.empty() || FCatOnlyChecked;
	FCatMiShowChecked->Checked = FCatOnlyChecked;
	FCatMiLoadAll->Caption     = Tr(L"Catalog.Menu.LoadAll");
	FCatMiLoadAll->Enabled     = FCatDetails->Enabled;
}
//---------------------------------------------------------------------------
// Характеристики типа по N#: getType (из кэша — без запроса; уже в базе — заново, мимо кэша) →
// numista_types; панель подробностей показывает их сразу.
void __fastcall TfmMain::CatMenuLoadTypeClick(TObject *Sender)
{
	const int id = CatalogTypeId();
	if (id == 0 || !EnsureCatalogRefs())
		return;
	const String caption = StripHotkey(FCatMenu->Items->Items[0]->Caption);
	TNumistaTypeInfo stored;
	const bool refresh = FRepository->LoadNumistaType(id, stored) && stored.MinYear != 0;
	if ((refresh || !TNumistaClient::IsCached(TNumistaMatcher::TypePath(id)))
		&& AppConfig().NumistaMonthlyQuota - TNumistaClient::RequestsThisMonth() < 1)
	{
		Application->MessageBox(Format(Tr(L"Catalog.Quota"), ARRAYOFCONST((1, 0))).c_str(), caption.c_str(),
			MB_OK | MB_ICONWARNING);
		return;
	}
	Screen->Cursor = crHourGlass;
	try
	{
		try
		{
			FRepository->SaveNumistaType(FCatMatcher->LoadType(id, refresh));
		}
		__finally
		{
			Screen->Cursor = crDefault;
		}
	}
	catch (Exception &e)
	{
		Application->MessageBox(e.Message.c_str(), caption.c_str(), MB_OK | MB_ICONERROR);
		return;
	}
	ShowCatalogDetails(FCatGrid->Row - 1);
}
//---------------------------------------------------------------------------
void __fastcall TfmMain::CatMenuOpenClick(TObject *Sender)
{
	if (const int id = CatalogTypeId())
		ShellExecuteW(Handle, L"open", TNumistaMatcher::TypeUrl(id).c_str(), nullptr, nullptr, SW_SHOWNORMAL);
}
//---------------------------------------------------------------------------
void __fastcall TfmMain::CatGridFixedCellClick(TObject *Sender, int ACol, int ARow)
{
	const int column = ACol >= 0 && ACol < (int)FCatCols.size() ? FCatCols[ACol] : -1;
	if (ARow == 0 && column == 7)
	{
		SetAllCatalogChecked(CatalogCheckedState() != 2);
		return;
	}
	if (ARow != 0 || FCatCentury->Checked || column < 0 || column == 1 || column == 2)
		return;
	FCatAsc  = column == FCatSort ? !FCatAsc : true;
	FCatSort = column;
	RebuildCatalogRows();
	UpdateDetails();
}
//---------------------------------------------------------------------------
// Панель подробностей для типа каталога: название, годы, N# (ссылка), характеристики и фото типа —
// если тип уже есть в базе (связанные монеты).
void TfmMain::ShowCatalogDetails(int AIndex)
{
	FCatDetailWait[0] = FCatDetailWait[1] = L"";
	if (AIndex < 0 || AIndex >= (int)FCatRows.size() || FCatRows[AIndex].Type < 0)
	{
		ShowRecordDetails(nullptr);
		return;
	}
	const TCatType &t = FCatTypes[FCatRows[AIndex].Type];
	TCoinRecord r;
	r.Denomination  = t.Title;
	r.Country       = FCatMatcher ? FCatMatcher->IssuerName(FCatIssuer) : FCatIssuer;
	r.Year          = t.MinYear;
	r.YearTo        = t.MaxYear != t.MinYear ? t.MaxYear : 0;
	r.NumistaTypeId = t.Id;
	TNumistaTypeInfo info;
	r.NumistaTypeLoaded = FRepository->LoadNumistaType(t.Id, info);
	for (size_t i = 0; i < FAll.size(); ++i)
		if (FAll[i].NumistaTypeId == t.Id && FAll[i].CoinId != 0)
		{
			r.CoinId = FAll[i].CoinId;	// фото типа — как у связанной монеты
			break;
		}
	ShowRecordDetails(&r);
	// Тип без связанной монеты — фото каталога (задача 58): полные после getType, иначе мини-фото.
	if (r.CoinId == 0)
	{
		String files[2];
		TPhotoCredit credits[2];
		CatalogPictureFiles(t, files, FCatDetailWait);
		CatalogCredits(t.Id, credits);
		ShowDetailPhotos(&r, files, credits);
	}
	// Строки экземпляра (период, валюта, сюжет, цены…) у типа каталога пусты — не показываются.
	for (size_t i = 0; i < FDetailRows.size(); ++i)
		if ((int)i != drNumista && ((int)i == drPrices || (int)i == drNumistaItem || (int)i == drIssueComment
			|| FDetailRows[i].Value->Caption == L"\u2014"))
		{
			FDetailRows[i].Caption->Visible = false;
			FDetailRows[i].Value->Visible   = false;
		}
	LayoutDetails();
}
//---------------------------------------------------------------------------
void __fastcall TfmMain::DetailCreditClick(TObject *Sender)
{
	const String url = FDetailCredits[static_cast<TComponent *>(Sender)->Tag].AuthorUrl;
	if (!url.IsEmpty())
		ShellExecuteW(Handle, L"open", url.c_str(), nullptr, nullptr, SW_SHOWNORMAL);
}
//---------------------------------------------------------------------------
// Подсказка над мини-фото Numista (задача 53): «Photo: автор / Numista» и лицензия. Запрос к базе —
// только при переходе на другую мини-фото.
void __fastcall TfmMain::dgItemsMouseMove(TObject *Sender, TShiftState Shift, int X, int Y)
{
	int col = -1, row = -1;
	dgItems->MouseToCell(X, Y, col, row);
	const int index = row - 1, column = Column(col);
	__int64 key = -1;
	if (FPhotos && index >= 0 && index < (int)FItems.size() && IsTypeThumb(column) && FItems[index].CoinId != 0)
		key = (__int64)FItems[index].Id * 4 + (column - icObverse);
	if (key == FThumbHintKey)
		return;
	FThumbHintKey = key;
	String hint;
	if (key >= 0 && !ThumbFile(FItems[index], column).IsEmpty())
	{
		TPhotoCredit credit;
		FPhotos->PhotoFile(0, FItems[index].CoinId, (TPhotoSide)ThumbSide(column), nullptr, &credit);
		hint = credit.Hint(false);
	}
	dgItems->Hint = hint;
	Application->CancelHint();
}
//---------------------------------------------------------------------------
// Строки характеристик типа (задача 13d); ATypeId = 0 или тип не загружен — все пустые.
void TfmMain::ShowTypeDetails(int ATypeId)
{
	TNumistaTypeInfo t;
	if (ATypeId == 0 || !FRepository->LoadNumistaType(ATypeId, t))
		t = TNumistaTypeInfo();

	String size;
	if (t.Size != 0.0)
		size = NumberText(t.Size) + (t.Size2 != 0.0 ? L" \u00D7 " + NumberText(t.Size2) : String());
	if (t.Thickness != 0.0)
		size += (size.IsEmpty() ? String() : String(L"; ")) + Format(Tr(L"Main.Details.ThicknessValue"),
			ARRAYOFCONST((NumberText(t.Thickness))));
	String years;
	if (t.MinYear != 0)
		years = YearText(t.MinYear, t.MaxYear);
	String demonetized;
	if (t.Demonetized == 0)
		demonetized = Tr(L"Main.Details.DemonetizedNo");
	else if (t.Demonetized == 1)
		demonetized = t.DemonetizationDate.IsEmpty() ? Tr(L"Main.Details.DemonetizedYes")
			: Format(Tr(L"Main.Details.DemonetizedSince"), ARRAYOFCONST((t.DemonetizationDate)));

	FDetailRows[drObverseLettering].Value->Caption = t.Lettering[0];
	FDetailRows[drReverseLettering].Value->Caption = t.Lettering[1];
	FDetailRows[drEdgeLettering].Value->Caption    = t.Lettering[2];
	FDetailRows[drWeight].Value->Caption       = t.Weight != 0.0 ? NumberText(t.Weight) + L" " + Tr(L"Main.Details.Grams") : String();
	FDetailRows[drSize].Value->Caption         = size.IsEmpty() ? String() : size + L" " + Tr(L"Main.Details.Mm");
	FDetailRows[drShape].Value->Caption        = t.Shape;
	FDetailRows[drTechnique].Value->Caption    = t.Technique;
	FDetailRows[drRuler].Value->Caption        = t.Rulers.IsEmpty() ? String(L"\u2014") : t.Rulers;
	FDetailRows[drSeries].Value->Caption       = t.Series;
	FDetailRows[drCommemorated].Value->Caption = t.CommemoratedTopic;
	FDetailRows[drTypeYears].Value->Caption    = years;
	FDetailRows[drMints].Value->Caption        = t.Mints;
	FDetailRows[drCategory].Value->Caption     = t.ObjectType;
	FDetailRows[drDemonetized].Value->Caption  = demonetized;
}
//---------------------------------------------------------------------------
// Высота текста метки при переносе по ширине AWidth.
int TfmMain::TextHeight(TLabel *ALabel, int AWidth)
{
	Canvas->Font->Assign(ALabel->Font);
	RECT rc = { 0, 0, AWidth, 0 };
	DrawTextW(Canvas->Handle, ALabel->Caption.c_str(), -1, &rc, DT_CALCRECT | DT_WORDBREAK | DT_NOPREFIX);
	return std::max<int>(rc.bottom, Canvas->TextHeight(L"Wg"));
}
//---------------------------------------------------------------------------
// Раскладка sbInfo: заголовок, затем строки в две колонки (вторая — с drComposition);
// узкая панель — одна колонка. Длинный текст переносится, не помещается по высоте — прокрутка.
void TfmMain::LayoutDetails()
{
	if (!HandleAllocated())
		return;
	// Отступы — при масштабе 100%, в пикселях — по масштабу экрана (задача 55).
	const int left = ScaleValue(8), captionWidth = ScaleValue(110), gap = ScaleValue(6), right = ScaleValue(8),
		columnGap = ScaleValue(16), minValueWidth = ScaleValue(120), rowGap = ScaleValue(4);
	const int width = std::max(ScaleValue(80), sbInfo->ClientWidth - left - right);
	const bool twoColumns = width >= 2 * (captionWidth + gap + minValueWidth) + columnGap;
	const int columnWidth = twoColumns ? (width - columnGap) / 2 : width;
	const int valueWidth = std::max(ScaleValue(60), columnWidth - captionWidth - gap);
	int y = ScaleValue(8) - sbInfo->VertScrollBar->Position;

	const int titleHeight = TextHeight(lblDetailsTitle, width);
	lblDetailsTitle->SetBounds(left, y, width, titleHeight);
	y += titleHeight + ScaleValue(8);
	int y1 = y, y2 = y;	// низ первой и второй колонки
	for (size_t i = 0; i < FDetailRows.size(); ++i)
	{
		if (!FDetailRows[i].Value->Visible)
			continue;
		const bool second = twoColumns && (int)i >= drComposition;
		const int x = left + (second ? columnWidth + columnGap : 0);
		int &top = second ? y2 : y1;
		const int h = TextHeight(FDetailRows[i].Value, valueWidth);
		FDetailRows[i].Caption->SetBounds(x, top, captionWidth, TextHeight(FDetailRows[i].Caption, captionWidth));
		FDetailRows[i].Value->SetBounds(x + captionWidth + gap, top, valueWidth, h);
		top += h + rowGap;
	}
	sbInfo->VertScrollBar->Range = std::max(y1, y2) + sbInfo->VertScrollBar->Position + rowGap;
}
//---------------------------------------------------------------------------
void __fastcall TfmMain::sbInfoResize(TObject *Sender)
{
	LayoutDetails();
}
//---------------------------------------------------------------------------
