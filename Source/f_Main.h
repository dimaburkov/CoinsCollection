//---------------------------------------------------------------------------
// Главное окно приложения: меню и панель действий, список экземпляров
// коллекции с сортировкой, строка состояния.
//---------------------------------------------------------------------------
#ifndef f_MainH
#define f_MainH
//---------------------------------------------------------------------------
#include <System.Classes.hpp>
#include <System.Actions.hpp>
#include <Vcl.Controls.hpp>
#include <Vcl.StdCtrls.hpp>
#include <Vcl.Forms.hpp>
#include <Vcl.Menus.hpp>
#include <Vcl.ActnList.hpp>
#include <Vcl.ComCtrls.hpp>
#include <Vcl.ToolWin.hpp>
#include <Vcl.Grids.hpp>
#include <Vcl.ExtCtrls.hpp>
#include <Vcl.Buttons.hpp>
#include <System.JSON.hpp>
#include <map>
#include <memory>
#include <set>
#include <vector>
#include "u_Database.h"
#include "u_CoinRepository.h"
#include "u_PhotoRepository.h"
struct TPhotoEdits;
class TNumistaClient;
class TNumistaMatcher;
class TThumbLoader;
//---------------------------------------------------------------------------
struct TImportError;
//---------------------------------------------------------------------------
class TfmMain : public TForm
{
__published:	// IDE-managed Components
	TActionList *ActionList;
	TAction *actImport;
	TAction *actImportSwap;
	TAction *actImportWish;
	TAction *actBackup;
	TAction *actRestore;
	TMenuItem *miRestore;
	TAction *actExit;
	TAction *actAdd;
	TAction *actAddSample;
	TAction *actEdit;
	TAction *actDelete;
	TAction *actDeleteChecked;
	TAction *actNeedToReplace;
	TAction *actRefresh;
	TAction *actCountries;
	TAction *actPeriods;
	TAction *actCurrencies;
	TAction *actPlaceCountries;
	TAction *actNumistaSettings;
	TAction *actNumistaFind;
	TAction *actNumistaIssue;
	TAction *actNumistaCheck;
	TAction *actCheckAll;
	TAction *actUncheckAll;
	TAction *actUncheckEverywhere;
	TAction *actShowChecked;
	TAction *actNumistaUpload;
	TAction *actNumistaRarity;
	TAction *actNumistaCatalog;
	TAction *actHelpContents;
	TAction *actNumistaImport;
	TMenuItem *miNumistaImport;
	TMenuItem *miHelpContents;
	TMenuItem *miHelpSep1;
	TAction *actNumistaUploadOne;
	TAction *actNumistaRarityOne;
	TAction *actNumistaRefreshOne;
	TAction *actNumistaUnlinkOne;
	TAction *actNumistaUnlink;
	TAction *actReportProblem;
	TAction *actNumistaSales;
	TMenuItem *miNumistaSales;
	TMenuItem *miPopNumistaSales;
	TMenuItem *miReportProblem;
	TAction *actNumistaPricesOne;
	TAction *actNumistaPrices;
	TMenuItem *miNumistaPricesOne;
	TMenuItem *miNumistaPrices;
	TMenuItem *miPopNumistaPricesOne;
	TMenuItem *miPopNumistaPrices;
	TAction *actSettings;
	TAction *actAbout;
	TMainMenu *MainMenu;
	TMenuItem *miFile;
	TMenuItem *miImport;
	TMenuItem *miImportSwap;
	TMenuItem *miImportWish;
	TMenuItem *miBackup;
	TMenuItem *miFileSep1;
	TMenuItem *miExit;
	TMenuItem *miCollection;
	TMenuItem *miAdd;
	TMenuItem *miAddSample;
	TMenuItem *miPopAddSample;
	TMenuItem *miPopSep0;
	TMenuItem *miEdit;
	TMenuItem *miDelete;
	TMenuItem *miDeleteChecked;
	TMenuItem *miPopDeleteChecked;
	TMenuItem *miCollectionSep1;
	TMenuItem *miNeedToReplace;
	TMenuItem *miCollectionSep2;
	TMenuItem *miRefresh;
	TMenuItem *miReference;
	TMenuItem *miCountries;
	TMenuItem *miPeriods;
	TMenuItem *miCurrencies;
	TMenuItem *miPlaceCountriesSep;
	TMenuItem *miPlaceCountries;
	TMenuItem *miNumista;
	TMenuItem *miNumistaSettings;
	TMenuItem *miNumistaSep1;
	TMenuItem *miNumistaFind;
	TMenuItem *miNumistaIssue;
	TMenuItem *miNumistaCheck;
	TMenuItem *miNumistaSep2;
	TMenuItem *miNumistaUpload;
	TMenuItem *miNumistaRarity;
	TMenuItem *miNumistaCatalog;
	TMenuItem *miNumistaCoinTitle;
	TMenuItem *miNumistaUploadOne;
	TMenuItem *miNumistaRarityOne;
	TMenuItem *miNumistaRefreshOne;
	TMenuItem *miNumistaUnlinkOne;
	TMenuItem *miNumistaUnlink;
	TMenuItem *miNumistaCheckedTitle;
	TMenuItem *miSettings;
	TMenuItem *miLanguage;
	TMenuItem *miSettingsDialog;
	TMenuItem *miHelp;
	TMenuItem *miAbout;
	TToolBar *ToolBar;
	TToolButton *tbAdd;
	TToolButton *tbAddSample;
	TToolButton *tbEdit;
	TToolButton *tbDelete;
	TToolButton *tbSep1;
	TToolButton *tbImport;
	TToolButton *tbSep2;
	TEdit *edSearch;
	TToolButton *tbClearSearch;
	TTreeView *tvNav;
	TSplitter *Splitter;
	TPanel *pnlRight;
	TDrawGrid *dgItems;
	TSplitter *splDetails;
	TPanel *pnlDetails;
	TPanel *pnlPhotos;
	TPanel *pnlObverse;
	TImage *imgObverse;
	TLabel *lblObverseNone;
	TLabel *lblObverse;
	TPanel *pnlReverse;
	TImage *imgReverse;
	TLabel *lblReverseNone;
	TLabel *lblReverse;
	TScrollBox *sbInfo;
	TLabel *lblDetailsTitle;
	TStatusBar *StatusBar;
	TPopupMenu *pmItems;
	TMenuItem *miPopNumistaCheck;
	TMenuItem *miPopNumistaFind;
	TMenuItem *miPopNumistaIssue;
	TMenuItem *miPopNumistaUpload;
	TMenuItem *miPopNumistaRarity;
	TMenuItem *miPopNumistaCatalog;
	TMenuItem *miPopCoinTitle;
	TMenuItem *miPopNumistaUploadOne;
	TMenuItem *miPopNumistaRarityOne;
	TMenuItem *miPopNumistaRefreshOne;
	TMenuItem *miPopNumistaUnlinkOne;
	TMenuItem *miPopNumistaUnlink;
	TMenuItem *miPopCheckedTitle;
	TPopupMenu *pmHeader;
	TMenuItem *miHdrCheckAll;
	TMenuItem *miHdrUncheckAll;
	TMenuItem *miHdrUncheckEverywhere;
	TMenuItem *miHdrSep1;
	TMenuItem *miHdrShowChecked;
	TMenuItem *miPopSep1;
	void __fastcall FormCreate(TObject *Sender);
	void __fastcall FormDestroy(TObject *Sender);
	void __fastcall FormCloseQuery(TObject *Sender, bool &CanClose);
	void __fastcall FormClose(TObject *Sender, TCloseAction &Action);
	void __fastcall actBackupExecute(TObject *Sender);
	void __fastcall actRestoreExecute(TObject *Sender);
	void __fastcall actImportExecute(TObject *Sender);
	void __fastcall actAddExecute(TObject *Sender);
	void __fastcall actAddSampleExecute(TObject *Sender);
	void __fastcall actAddSampleUpdate(TObject *Sender);
	void __fastcall actEditExecute(TObject *Sender);
	void __fastcall actEditUpdate(TObject *Sender);
	void __fastcall actDeleteExecute(TObject *Sender);
	void __fastcall actDeleteUpdate(TObject *Sender);
	void __fastcall actDeleteCheckedExecute(TObject *Sender);
	void __fastcall actDeleteCheckedUpdate(TObject *Sender);
	void __fastcall actExitExecute(TObject *Sender);
	void __fastcall actRefreshExecute(TObject *Sender);
	void __fastcall actAboutExecute(TObject *Sender);
	void __fastcall dgItemsDrawCell(TObject *Sender, int ACol, int ARow, TRect &Rect, TGridDrawState State);
	void __fastcall dgItemsFixedCellClick(TObject *Sender, int ACol, int ARow);
	void __fastcall dgItemsDblClick(TObject *Sender);
	void __fastcall dgItemsMouseDown(TObject *Sender, TMouseButton Button, TShiftState Shift, int X, int Y);
	void __fastcall dgItemsMouseUp(TObject *Sender, TMouseButton Button, TShiftState Shift, int X, int Y);
	void __fastcall dgItemsColumnMoved(TObject *Sender, int FromIndex, int ToIndex);
	void __fastcall dgItemsKeyDown(TObject *Sender, WORD &Key, TShiftState Shift);
	void __fastcall dgItemsSelectCell(TObject *Sender, int ACol, int ARow, bool &CanSelect);
	void __fastcall sbInfoResize(TObject *Sender);
	void __fastcall tvNavChange(TObject *Sender, TTreeNode *Node);
	void __fastcall tvNavDragOver(TObject *Sender, TObject *Source, int X, int Y, TDragState State, bool &Accept);
	void __fastcall tvNavDragDrop(TObject *Sender, TObject *Source, int X, int Y);
	void __fastcall edSearchChange(TObject *Sender);
	void __fastcall edSearchKeyDown(TObject *Sender, WORD &Key, TShiftState Shift);
	void __fastcall tbClearSearchClick(TObject *Sender);
	void __fastcall actNeedToReplaceExecute(TObject *Sender);
	void __fastcall actReferenceExecute(TObject *Sender);
	void __fastcall actPlaceCountriesExecute(TObject *Sender);
	void __fastcall actNumistaSettingsExecute(TObject *Sender);
	void __fastcall actNumistaFindExecute(TObject *Sender);
	void __fastcall actNumistaIssueExecute(TObject *Sender);
	void __fastcall actNumistaCheckExecute(TObject *Sender);
	void __fastcall actNumistaUploadExecute(TObject *Sender);
	void __fastcall actNumistaUploadOneExecute(TObject *Sender);
	void __fastcall actNumistaRarityOneExecute(TObject *Sender);
	void __fastcall actNumistaRefreshOneExecute(TObject *Sender);
	void __fastcall actNumistaUnlinkExecute(TObject *Sender);
	void __fastcall actNumistaUpdate(TObject *Sender);
	void __fastcall pmItemsPopup(TObject *Sender);
	void __fastcall miNumistaClick(TObject *Sender);
	void __fastcall dgItemsContextPopup(TObject *Sender, const TPoint &MousePos, bool &Handled);
	void __fastcall actNumistaRarityExecute(TObject *Sender);
	void __fastcall actNumistaCatalogExecute(TObject *Sender);
	void __fastcall actNumistaPricesExecute(TObject *Sender);
	void __fastcall actReportProblemExecute(TObject *Sender);
	void __fastcall actNumistaSalesExecute(TObject *Sender);
	void __fastcall DetailPricesClick(TObject *Sender);	// назначается в CreateDetailRows
	void __fastcall actHelpContentsExecute(TObject *Sender);
	void __fastcall actNumistaImportExecute(TObject *Sender);
	void __fastcall actCheckAllExecute(TObject *Sender);
	void __fastcall actCheckAllUpdate(TObject *Sender);
	void __fastcall actUncheckEverywhereExecute(TObject *Sender);
	void __fastcall actShowCheckedExecute(TObject *Sender);
private:	// User declarations
	// Колонки списка (логические; видимые и их порядок — FColumns).
	// icCheck — флажок отметки, icNumista — N# (задача 12a), icUploaded — выгружен в коллекцию Numista (задача 13),
	// icRarity — индекс редкости (задача 13a), icMintage — тираж выпуска (задача 13c),
	// icComposition — металл типа (задача 13d), icNumistaPrice — оценка Numista для состояния (задача 34);
	// тираж и металл — свои, иначе Numista (задача 57). icValue — цена за каталогом (uCoin),
	// icPurchasePrice — цена покупки с валютой (задача 57).
	enum TItemColumn { icCheck, icCountry, icPeriod, icCurrency, icDenomination, icSubject, icNumista, icUploaded, icSwap, icRarity,
		icMintage,
		icComposition, icYear, icCondition, icValue, icPurchasePrice, icNumistaPrice, icObverse, icReverse,
		icTypeObverse, icTypeReverse, icCount };	// миниатюры: свои фото / фото Numista (задача 51) — подряд

	// Строка панели подробностей: подпись и значение (создаются в коде, см. CreateDetailRows).
	struct TDetailRow
	{
		const wchar_t *Key;     // ключ подписи для Tr()
		TLabel        *Caption;
		TLabel        *Value;
	};
	// Две колонки: drPeriod … drIssueComment — всегда («—», если пусто); со drComposition — металл и тираж
	// (задача 57) и характеристики типа Numista (задача 13d), пустые не показываются.
	// drPrices — цены Numista (задача 34), только если цены включены. Надписи сторон — задача 60.
	enum TDetailRowIndex { drPeriod, drCurrency, drRuler, drSubject, drNumber, drNumista, drNumistaItem, drSwap, drOwned,
		drIssueComment,
		drPrices, drComposition, drMintage, drObverseLettering, drReverseLettering, drEdgeLettering, drWeight, drSize, drShape, drTechnique, drSeries, drCommemorated, drTypeYears, drMints, drCategory,
		drDemonetized, drCount };

	// Узел дерева навигации: что он отбирает.
	// nkChecked — отмеченные экземпляры из любых стран (задача 13e).
	// nkSwap — список обмена (задача 47); остальные узлы, кроме nkChecked, — только коллекция.
	// nkCat... — узлы каталога Numista (задача 56): только для чтения, дети добавляются при раскрытии
	// (nkCatDummy — заглушка «есть дети»); nkCatIssuer — Id = индекс кода в FCatCodes.
	enum TNavKind { nkAll, nkContinent, nkNoContinent, nkExtinct, nkCountry, nkChecked, nkSwap, nkWish,
		nkCatalog, nkCatContinent, nkCatExtinct, nkCatIssuer, nkCatGroup, nkCatRuler, nkCatDummy };
	struct TNavNode
	{
		int    Kind;   // TNavKind
		int    Id;     // id континента / страны
		String Key;    // для сохранения выбора и раскрытия при перестройке
	};

	std::unique_ptr<TDatabase>       FDatabase;
	std::unique_ptr<TCoinRepository> FRepository;
	std::unique_ptr<TPhotoRepository> FPhotos;
	std::vector<TCoinRecord>         FAll;             // вся коллекция из БД
	std::map<int, TNumistaPrices>    FPrices;          // цены Numista в валюте настроек: выпуск -> оценки (задача 34)
	int                              FPricesLoaded;    // цен загружено вместе с характеристиками за операцию (задача 34a)
	bool                             FPricesBlocked;   // Numista не приняла валюту — до смены настроек цены не запрашивать
	std::vector<String>              FSearchTexts;     // текст для поиска по FAll[i] (в верхнем регистре)
	std::vector<TCoinRecord>         FItems;           // показанные (после фильтров), в порядке показа (строка сетки = индекс + 1)
	std::map<String, TCountry>       FCountryByName;   // имя страны (AnsiUpperCase) -> страна
	std::map<int, TCountry>          FCountryById;     // id -> страна (вложенные страны, задача 50)
	std::vector<TNavNode>            FNav;             // узлы дерева; TTreeNode::Data = индекс
	bool                             FBuildingTree;    // перестройка дерева — не фильтровать на каждом OnChange
	TTreeNode                       *FCheckedNode;     // узел «Отмеченные» (счётчик меняется без перестройки дерева)
	// Обмен (задача 47): монета -> количество на обмен / в коллекции; экземпляров в коллекции и в обмене.
	std::map<int, int>               FSwapQty;
	std::map<int, int>               FCollectionQty;
	std::map<int, int>               FSwapPending;     // монета -> экземпляров обмена, не выгруженных на Numista (задача 47a)
	std::set<int>                    FCollectionUploaded; // монеты, у которых экземпляр коллекции выгружен на Numista
	int                              FCollectionCount;
	int                              FSwapCount;
	int                              FWishCount;
	// Желаемое (задача 48): монета желаемого -> годы той же монеты в коллекции («1912, 1914»); нет — не в карте.
	std::map<int, String>            FWishOwned;
	std::vector<int>                 FColumns;         // видимые колонки сетки (TItemColumn)
	// Ширины колонок (задачи 27, 34a): FColWidths — естественная (по умолчанию или заданная мышью),
	// FUserWidth — задана мышью (программа её не меняет), FFitWidth — последняя, заданная подгонкой (0 — нет).
	int                              FColWidths[icCount];
	// Выбор колонок и миниатюры (задача 41): колонка включена пользователем; меню заголовка;
	// кэш миниатюр (файл + высота -> картинка) и файлов фото строк (экземпляр * 2 + сторона -> файл).
	bool                             FColumnOn[icCount];
	TPopupMenu                      *FColumnsMenu;
	std::map<String, std::shared_ptr<Graphics::TBitmap> > FThumbs;
	std::map<__int64, String>        FThumbFiles;
	// Порядок колонок (задача 42): все TItemColumn в порядке пользователя, флажки — первые.
	// Нажатие на заголовок — колонка сетки и точка: при goColMoving сетка не вызывает
	// OnFixedCellClick, клик без перетаскивания (сортировка) ловит OnMouseUp.
	std::vector<int>                 FOrder;
	// Выравнивание колонок (задача 46): 'l' / 'c' / 'r'; колонка меню заголовка (правый клик).
	wchar_t                          FAlign[icCount];
	int                              FMenuColumn;
	int                              FHeaderDownCol;
	TPoint                           FHeaderDownPos;
	bool                             FColumnMoved;
	bool                             FUserWidth[icCount];
	int                              FFitWidth[icCount];
	std::vector<TDetailRow>          FDetailRows;      // порядок = TDetailRowIndex
	std::map<String, int>            FConditionOrder;  // код состояния -> sort_order
	int                              FSortColumn;
	bool                             FSortAscending;
	int                              FLanguageToken;
	int                              FMouseDownRow;    // строка сетки последнего нажатия мыши (для двойного клика)
	int                              FDetailsTypeId;   // N# монеты в панели подробностей (0 — нет)
	String                           FDetailPhotos[2]; // фото в панели (полный путь; "" — нет), индекс — TPhotoSide
	// Автор фото Numista под фото в панели (задача 53): подпись в рамке снизу, клик — сайт автора.
	TPhotoCredit                     FDetailCredits[2];
	TLabel                          *FDetailCredit[2];
	// Каталог Numista (задача 56).
	// Category — object_type Numista (задача 58), Thumb — ссылки на мини-фото сторон.
	// Details — характеристики загружены (numista_types), Lettering — надписи в верхнем регистре (задача 60).
	struct TCatType { int Id; String Title; int MinYear, MaxYear; int Category; String CategoryName; String Thumb[2];
		bool Details; String Lettering; };
	struct TCatRow  { int Type; int Status; int Century; };	// Type — индекс в FCatTypes, -1 — заголовок века
	std::vector<String>              FCatCodes;        // коды эмитентов узлов nkCatIssuer
	std::map<String, int>            FCatCodeIndex;
	std::vector<String>              FCatGroups;       // группы правителей (узлы nkCatGroup)
	std::unique_ptr<TNumistaClient>  FCatClient;
	std::unique_ptr<TNumistaMatcher> FCatMatcher;      // иерархия эмитентов из issuers.json — при первом раскрытии
	bool                             FCatRefs;         // issuers.json прочитан
	TPanel                          *FCatPanel;
	TLabel                          *FCatInfo;
	TButton                         *FCatLoad;
	TButton                         *FCatDetails;      // характеристики для всех типов узла (задача 60)
	TCheckBox                       *FCatMissing;
	TCheckBox                       *FCatCentury;
	TDrawGrid                       *FCatGrid;
	TPopupMenu                      *FCatMenu;
	TComboBox                       *FCatCategory;     // категория (задача 58)
	TCheckBox                       *FCatThumbs;
	TTimer                          *FCatTimer;        // перерисовка по мере загрузки мини-фото
	TThumbLoader                    *FThumbLoader;     // фоновая загрузка мини-фото каталога
	LONG                             FThumbSeen;
	int                              FCatCategoryId;   // выбранная категория (0 — все), на сеанс
	std::vector<int>                 FCatCols;         // колонки таблицы каталога (логические)
	std::vector<TCatType>            FCatTypes;        // загруженные типы узла
	std::vector<TCatRow>             FCatRows;         // показанные строки
	std::map<int, int>               FCatStatus;       // N# -> 1 коллекция | 2 обмен | 4 желаемое
	std::set<int>                    FCatChecked;      // отмеченные типы узла (N#) — «Характеристики...» (задача 60)
	bool                             FCatOnlyChecked;  // показать только отмеченные
	// Пункты меню каталога: отметки (как у коллекции) и характеристики отмеченных.
	TMenuItem                       *FCatMiCheckAll, *FCatMiUncheckList, *FCatMiUncheckAll, *FCatMiShowChecked, *FCatMiLoadAll;
	String                           FCatIssuer;       // эмитент узла ("" — узел без типов)
	int                              FCatRuler;
	int                              FCatTotal;        // типов у Numista; -1 — не загружено
	int                              FCatPages, FCatPagesCached;
	TDateTime                        FCatDate;
	int                              FCatSort;         // колонка сортировки
	bool                             FCatAsc;
	__int64                          FThumbHintKey;    // мини-фото под курсором с подсказкой автора (-1 — нет)
	int                              FRowHeight;       // высота строк при масштабе 100% (18 / 40 / 64; задача 55)
	String                           FDetailPhotoTitle; // заголовок окна просмотра
	// Переключатель «моє фото / каталог» в рамке аверса (задача 30): виден, если у монеты есть
	// и свои фото, и фото типа; выбор действует для всех монет до конца сеанса.
	TSpeedButton                    *FPhotoSwitch;
	bool                             FDetailShowType;  // показывать фото типа вместо своих
	bool                             FDetailIsType;    // в панели сейчас фото типа
	std::set<int>                    FChecked;         // отмеченные экземпляры (coin_items.id), только в памяти

	void BuildLanguageMenu();
	void __fastcall LanguageClick(TObject *Sender);
	void ApplyTexts();

	void LoadItems();
	// Импорт списка обмена uCoin (задача 47): итог пробного прохода -> вопрос -> копия БД -> синхронизация.
	// AList — "swap" или "wish" (задача 48).
	void ImportList(const String &AList, const String &AFileName, const std::vector<TCoinRecord> &ARecords,
		const std::vector<TImportError> &AErrors, int ADataRows);
	// Связь монет обмена с Numista из того, что уже в базе (задача 47): возвращает число связанных.
	int  LinkListFromCache(const String &AList, int &AWithIssue);
	// Список предмета коллекции Numista (задача 47a): for_swap — "swap", иначе "".
	static String NumistaItemList(TJSONValue *AItem);
	// Список нового экземпляра по узлу дерева (задача 47): «На обмін» — обмен.
	String NewItemList(const TCoinRecord *ASample = nullptr) const;
	void LoadCountries();
	// Где страна показывается в дереве (задача 50): вложенная — по месту родителя.
	const TCountry &PlaceOf(const TCountry &ACountry) const;
	// Перетаскивание страны на узел дерева: false — ничего не меняется; ACountry — что сохранить.
	bool DropCountry(const TNavNode &ATarget, TCountry &ACountry) const;
	void BuildTree();
	TTreeNode *AddNavNode(TTreeNode *AParent, int AKind, int AId, const String &AName, int ACount);
	const TNavNode *CurrentNode() const;
	static bool IsCatalogKind(int AKind) { return AKind >= nkCatalog; }
	TTreeNode *AddCatNode(TTreeNode *AParent, int AKind, int AId, const String &AKey, const String &AName, bool AChildren);
	void AddCatIssuer(TTreeNode *AParent, const String &AIssuer);
	void PopulateCatalogNode(TTreeNode *ANode);
	bool EnsureCatalogRefs();
	void ShowCatalog(bool AReload = false);	// AReload — перечитать кэш и для того же узла
	void ReadCatalogCache();
	void RebuildCatalogRows();
	void UpdateCatalogTop();
	void UpdateCatalogStatus();
	void ShowCatalogDetails(int AIndex);
	// Отметки типов каталога (задача 60): строка списка (индекс в FCatRows), все показанные; состояние заголовка.
	void ToggleCatalogChecked(int AIndex);
	void SetAllCatalogChecked(bool AChecked);
	int  CatalogCheckedState() const;
	void LayoutCatalogGrid();
	static String CenturyText(int ACentury);
	void CreateCatalogView();
	bool MatchNode(const TCoinRecord &ARecord, const TNavNode &ANode) const;
	void ApplyFilter();
	void UpdateColumns();
	void SyncUserWidths();
	// Задача 41: колонки по [Grid] ini и обратно, меню колонок, высота строк, миниатюры.
	// Колонка «Обмін» (задача 47a): сколько на обмен — у экземпляра обмена его количество, у монеты коллекции —
	// сумма по экземплярам обмена той же монеты; «✓» — выгружено на Numista (у коллекции — все экземпляры обмена).
	int    SwapKey(const TCoinRecord &ARecord) const;
	String SwapText(const TCoinRecord &ARecord) const;
	// Колонка ✓ (задача 47a): у коллекции — экземпляр выгружен; у обмена — выгружен экземпляр коллекции этой монеты.
	bool   UploadedMark(const TCoinRecord &ARecord) const;
	void LoadGridSettings();
	void SaveGridSettings();
	// Задача 44: окно, панели и ширины колонок, заданные мышью, — из [Window] / [Grid] Widths и обратно.
	void RestoreLayout();
	void SaveLayout();
	// Развёрнутое при старте окно: VCL создаёт его с обычным размером из .dfm (ClientWidth /
	// ClientHeight) — сохранённый обычный размер ставится в CreateWnd (пустой — не нужно).
	TRect FNormalBounds;
protected:
	virtual void __fastcall CreateWnd();
private:
	void StoreColumnWidths();
	void SetRowHeight(int AHeight);
	void __fastcall ColumnsMenuPopup(TObject *Sender);
	void __fastcall ColumnMenuClick(TObject *Sender);
	void __fastcall RowHeightMenuClick(TObject *Sender);
	void __fastcall DefaultColumnsClick(TObject *Sender);
	void __fastcall AlignMenuClick(TObject *Sender);
	static wchar_t DefaultAlign(int AColumn);
	// Колонки миниатюр (задача 51): icObverse, icReverse — свои фото, icTypeObverse, icTypeReverse — фото Numista.
	static bool IsThumbColumn(int AColumn) { return AColumn >= icObverse && AColumn <= icTypeReverse; }
	static bool IsTypeThumb(int AColumn) { return AColumn == icTypeObverse || AColumn == icTypeReverse; }
	static int  ThumbSide(int AColumn) { return (AColumn - icObverse) % 2 == 0 ? psObverse : psReverse; }
	String ThumbFile(const TCoinRecord &ARecord, int AColumn);
	Graphics::TBitmap *Thumbnail(const String &AFile, int ASize);
	void OpenPhotoView(int AIndex, int ASide, bool AStartWithType);
	void FitColumns(int ARetry = 0);	// ARetry — повтор после появления / исчезновения прокрутки
	// Наименьшая ширина текстовой колонки при подгонке под окно (задача 34a); 0 — колонка не сужается.
	int MinFitWidth(int AColumn);	// в пикселях экрана (задача 55)
	void __fastcall pnlRightResize(TObject *Sender);	// назначается в конструкторе
	// Размер самой сетки (WM_SIZE) — подгонка колонок (задача 34a): OnResize панели приходит
	// раньше, чем сетка получает свой размер (при старте последняя колонка оставалась обрезанной).
	TWndMethod FGridWndProc;
	bool       FFitting;
	void __fastcall GridWndProc(TMessage &AMessage);
	int  Column(int AGridCol) const;	// колонка сетки -> TItemColumn, -1 — нет
	bool Confirm(const String &AText, const String &ACaption);
	// Вопрос с кнопками-действиями (задача 47b): индекс выбранной кнопки; «Скасувати» / Esc — -1.
	int  AskChoice(const String &ACaption, const String &AText, const std::vector<String> &AButtons, int ADefault);
	void ApplyPhotoEdits(const TPhotoEdits &AEdits, const TCoinRecord &ARecord);
	// Резервная копия (задача 21): true — сделана.
	bool MakeBackup();
	bool SaveRecord(TCoinRecord &ARecord);
	void SortItems();
	int  CompareItems(const TCoinRecord &A, const TCoinRecord &B, int AColumn) const;
	String CellText(const TCoinRecord &ARecord, int AColumn) const;
	void UpdateStatus();

	// Отметки (флажки) строк
	void ToggleChecked(int AIndex);	// AIndex в FItems
	void SetAllChecked(bool AChecked);	// для строк текущего списка
	int  CheckedOutside() const;		// отмеченные вне текущего списка
	void UpdateCheckedNode();			// счётчик узла «Отмеченные»
	int  CheckedState() const;	// строки текущего списка: 0 — ни одной, 1 — часть, 2 — все
	void DrawCheckBox(const TRect &ARect, int AState, TCanvas *ACanvas = nullptr);	// ACanvas: nullptr — dgItems

	void CreateDetailRows();
	void ShowDetails(int AIndex);	// AIndex в FItems, -1 — пусто
	void ShowRecordDetails(const TCoinRecord *ARecord);	// nullptr — пусто
	void UpdateDetails();
	void LayoutDetails();
	int  TextHeight(TLabel *ALabel, int AWidth);
	void __fastcall NumistaLinkClick(TObject *Sender);
	void UpdateRowCount();
	int  CurrentIndex() const;	// индекс в FItems текущей строки сетки, -1 — нет
	int  CurrentId() const;	// Id текущей записи, 0 — нет
	void SelectId(int AId);
	void SelectIndex(int AIndex);

	// Numista (задача 12)
	std::map<String, String> NumistaIssuers();	// страна (AnsiUpperCase) -> код эмитента
	static String CoinText(const TCoinRecord &ARecord);
	// Добавка названия Numista к номиналу (задача 39); "" — нет или у монеты сюжет uCoin.
	static String TitleExtra(const TCoinRecord &ARecord);
	// Известное название типа Numista (у связанных монет); "" — нет.
	String KnownNumistaTitle(int ATypeId) const;
	// Меню Numista (задача 13e): одна монета / отмеченные.
	std::vector<TCoinRecord> CheckedRecords() const;
	void UpdateNumistaMenuTitles();
	void ShowTypeDetails(int ATypeId);
	// ATypeFiles / ATypeCredits — фото типа не из базы (мини-фото каталога, задача 58).
	void ShowDetailPhotos(const TCoinRecord *ARecord, const String *ATypeFiles = nullptr,
		const TPhotoCredit *ATypeCredits = nullptr);
	int  DownloadTypePhotos(TNumistaClient &AClient, const TNumistaTypeInfo &AType, int ACoinId,
		bool AReplaceNumista, int &AFailed);
	void BackfillFromTypeCache();
	// Цены Numista (задача 34): оценка для состояния монеты (0 — нет), строка всех состояний.
	double NumistaPrice(const TCoinRecord &ARecord) const;
	String NumistaPricesText(const TCoinRecord &ARecord) const;
	void   LoadNumistaPrices(const std::vector<TCoinRecord> &ACoins, bool AOne);
	// Снять отметку с экземпляров, у которых выпуск из AIssues (цены загружены или свежие).
	void   UncheckIssues(const std::set<int> &AIssues);
	// Цены вместе с характеристиками (задача 34a): включено ли, свежа ли цена выпуска,
	// загрузить (true — запрос был; ошибки, кроме 401 / 429 и сети, не прерывают операцию),
	// примечание для итога операции («цін завантажено: N»; "" — цены не вместе с характеристиками).
	static bool PricesWithDetails();
	bool   PriceFresh(int AIssueId) const;
	bool   PriceWithDetails(TNumistaMatcher &AMatcher, int ATypeId, int AIssueId, bool AForce = false);
	String PricesNote() const;
	// Импорт из своей коллекции Numista (задача 20).
	String ImportCountry(const TNumistaTypeInfo &AType, TNumistaMatcher &AMatcher, bool &ACreated);
	int  FindExistingItem(TJSONValue *AItem, const TNumistaTypeInfo &AType, TNumistaMatcher &AMatcher);
	void LinkExistingItem(TNumistaClient &AClient, TNumistaMatcher &AMatcher, TJSONValue *AItem,
		const TNumistaTypeInfo &AType, int AItemId, int &APhotos, int &APhotosFailed);
	void ImportNumistaItem(TNumistaClient &AClient, TNumistaMatcher &AMatcher, TJSONValue *AItem,
		const TNumistaTypeInfo &AType, int &ACountries, int &APhotos, int &APhotosFailed);
	void __fastcall DetailPhotoDblClick(TObject *Sender);
	void __fastcall PhotoSwitchClick(TObject *Sender);
	void __fastcall DetailCreditClick(TObject *Sender);
	void __fastcall FormAfterMonitorDpiChanged(TObject *Sender, int OldDPI, int NewDPI);
	void __fastcall dgItemsMouseMove(TObject *Sender, TShiftState Shift, int X, int Y);
	void __fastcall tvNavExpanding(TObject *Sender, TTreeNode *Node, bool &AllowExpansion);
	void __fastcall CatLoadClick(TObject *Sender);
	void __fastcall CatLoadDetailsClick(TObject *Sender);
	void __fastcall CatFilterClick(TObject *Sender);
	void __fastcall CatPanelResize(TObject *Sender);
	void __fastcall CatGridDrawCell(TObject *Sender, int ACol, int ARow, const TRect &Rect, TGridDrawState State);
	void __fastcall CatGridSelectCell(TObject *Sender, int ACol, int ARow, bool &CanSelect);
	void __fastcall CatGridDblClick(TObject *Sender);
	void __fastcall CatGridFixedCellClick(TObject *Sender, int ACol, int ARow);
	void __fastcall CatGridMouseDown(TObject *Sender, TMouseButton Button, TShiftState Shift, int X, int Y);
	void __fastcall CatGridKeyDown(TObject *Sender, WORD &Key, TShiftState Shift);
	void __fastcall CatMenuCheckClick(TObject *Sender);
	void __fastcall CatMenuPopup(TObject *Sender);
	void __fastcall CatMenuLoadTypeClick(TObject *Sender);
	void __fastcall CatMenuOpenClick(TObject *Sender);
	int  CatalogTypeId() const;	// N# строки каталога под курсором; 0 — нет
	void RebuildCategoryCombo();
	int  CatalogCategory() const;	// выбранная категория; 0 — все
	static String CategoryText(int AId, const String &AName);
	void CatalogCredits(int ATypeId, TPhotoCredit (&ACredits)[2]);
	void StopThumbLoader();
	void FocusList();
	void OpenCatalogPhoto(int ASide);
	// AWaiting — лучший файл стороны, которого ещё нет (загружается в фоне); "" — ждать нечего.
	void CatalogPictureFiles(const TCatType &AType, String (&AFiles)[2], String *AWaiting = nullptr);
	String                           FCatDetailWait[2];	// фото выбранного типа, которые ещё загружаются
	void __fastcall CatCategoryChange(TObject *Sender);
	void __fastcall CatThumbsClick(TObject *Sender);
	void __fastcall CatTimer(TObject *Sender);
	void UploadItems(const std::vector<TCoinRecord> &ACandidates);
	// Автосвязь (задача 28): тип от связанной монеты той же страны с тем же номером
	// (ANumberTypes: ключ NumberKey → типы), если год монеты — в годах ровно одного из них. 0 — нет.
	int  TypeBySameNumber(const TCoinRecord &ACoin, const std::map<String, std::set<int> > &ANumberTypes,
		TNumistaMatcher &AMatcher);
	// Связанные монеты: ключ NumberKey → их типы (задача 28).
	std::map<String, std::set<int> > NumberTypes() const;
	// После ручной связи монеты ACoin с ATypeId (задача 28a): несвязанные монеты той же страны
	// с тем же номером, год которых — в годах типа, — с вопросом связать их тоже. Итог — в AMessage.
	void OfferSameNumber(TNumistaClient &AClient, TNumistaMatcher &AMatcher, const TCoinRecord &ACoin, int ATypeId,
		const String &ACaption, String &AMessage);
	// Отвязка / перепривязка (задача 26). Что сделать на Numista с выгруженными экземплярами.
	enum TNumistaItemAction { niaKeep, niaFix, niaDelete };
	// Подтверждение с выбором для выгруженных экземпляров AUploaded (пусто — без выбора):
	// AAllowFix — вариант «исправить тип и выпуск» (по умолчанию), иначе по умолчанию «оставить».
	// AClearQuery — флажок «очистить фразу поиска» (nullptr — без флажка). false — отмена.
	bool AskNumistaItems(const String &ACaption, const String &AText, const std::vector<TCoinRecord> &AUploaded,
		bool AAllowFix, TNumistaItemAction &AAction, bool *AClearQuery);
	// Действие AAction с выгруженными экземплярами монеты ACoinId из AUploaded; ошибка — ENumistaError.
	// Возвращает число обработанных экземпляров.
	int  ApplyNumistaItems(TNumistaClient &AClient, const std::vector<TCoinRecord> &AUploaded, int ACoinId,
		TNumistaItemAction AAction, int ATypeId, int AIssueId);
	// Перед сменой типа / выпуска связанной монеты: выгруженные экземпляры (с вопросом), фото
	// типа из Numista. false — пользователь отменил; ANote — строка для итога.
	bool PrepareRelink(TNumistaClient &AClient, const TCoinRecord &ACoin, int ATypeId, int AIssueId,
		const String &ACaption, String &ANote);
	void RemoveNumistaPhotos(int ACoinId);
	void ReadRarity(const std::set<int> &ACoinIds, const String &ACaption);
	String NumistaRequestsText(int ASent) const;
public:		// User declarations
	__fastcall TfmMain(TComponent* Owner);
	__fastcall ~TfmMain();
};
//---------------------------------------------------------------------------
extern PACKAGE TfmMain *fmMain;
//---------------------------------------------------------------------------
#endif
