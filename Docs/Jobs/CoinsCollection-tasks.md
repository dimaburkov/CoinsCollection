# CoinsCollection — Задачи

Проект: локальный учёт коллекции монет в SQLite с импортом из файла .xlsx (экспорт uCoin.net) и последующей выгрузкой на Numista через API.
Среда разработки: RAD Studio 10.4 (позже 13), C++Builder / VCL.

Порядок работ: каркас → БД (инфраструктура, затем репозитории) → локализация → главное окно → импорт из .xlsx → интерфейс (карточка, дерево и фильтры, справочники) → панель подробностей → Numista API → фото монет.
Каждая задача рассчитана на 1–2 часа. На задачу заводится отдельная ветка от master, по завершении — merge в master.

Тексты интерфейса (с задачи 4): любой новый текст — английский в .dfm и `Source/Lang/en.ini`, плюс ключи в `ru.ini` и `uk.ini`; строки из кода — через `Tr(L"Модуль.Назначение")`. Литералы на русском / украинском в коде запрещены.

---

## Задача 1. Пустой проект и папки

Статус: выполнено (ветка 1-folders, коммит «1 - Создан пустой проект и 3 папки»).

Создан пустой проект C++Builder VCL и папки Docs, Exe, Source.

---

## Задача 2. Каркас файлов приложения

### Цель

Создать структуру модулей приложения (пустые классы, заглушки методов, связи между модулями), чтобы проект собирался и запускался. Без бизнес-логики.

### Ветка

2-skeleton от master; по завершении — merge в master. Коммит: «2 - Каркас файлов».

### Объём работ

**Немедийные модули — Source/ (плоская раскладка)**

Для каждого модуля: header guard, объявление класса, заглушки методов (тело `// TODO`, возвращают пустые значения).

| Файлы | Содержимое |
|---|---|
| u_CoinTypes.h | Структура TCoinRecord со всеми полями модели (таблица ниже) |
| u_CoinCollection.h/.cpp | TCoinCollection: контейнер std::vector<TCoinRecord> + методы Add / Update / Remove / Find / Count / Clear |
| dm_Data.h/.cpp/.dfm | DataModule TdmData: на форме TFDConnection, TFDTransaction, TFDQuery (без настройки параметров подключения) |
| u_Database.h/.cpp | TDatabase: Open() / Close() / EnsureSchema() / SchemaVersion() |
| u_CoinRepository.h/.cpp | TCoinRepository: LoadAll() / Save(TCoinRecord&) / Delete(int Id) |
| u_ImportSource.h/.cpp | TXlsxSource: Open(String) / RowCount() / Row(int) -> TArray<String> |
| u_CoinImporter.h/.cpp | TCoinImporter: Parse(TXlsxSource&) -> TArray<TCoinRecord> + список ошибок |
| u_NumistaClient.h/.cpp | TNumistaClient: пустой класс, `// TODO шаг 4` |
| u_AppConfig.h/.cpp | TAppConfig: Load() / Save(), поле DbPath |
| versionConfig.h | Константы APP_NAME, APP_VERSION |

**Формы — Source/**

| Файлы | Содержимое |
|---|---|
| f_Main.* | Переименовать TForm1 / Form1 -> TfmMain / fmMain; форма остаётся пустой |
| f_CoinEdit.h/.cpp/.dfm | Форма TfmCoinEdit, пустая |
| f_Import.h/.cpp/.dfm | Форма TfmImport, пустая |

**Проект**

- Добавить все новые модули в Source/_CoinsCollection.cbproj.
- В _CoinsCollection.cpp создавать TdmData до создания главной формы.
- Собрать конфигурацию Win32 / Debug, убедиться, что приложение запускается и показывает пустое главное окно.

**Изоляция проекта от библиотек PawnShop**

Цель — CoinsCollection не должен зависеть от ARLib, EhLib, TsiLang, Overbyte ICS, AlphaControls/AlphaDB. Эти библиотеки остаются установленными в IDE для PawnShop; в IDE и в проекте PawnShop ничего не меняем и ничего не деинсталлируем.

Способ сборки (решено): Clang-компилятор (BCC_UseClassicCompiler = false) + runtime-пакеты. FireDAC на Win32 с Clang нельзя слинковать статически (в lib\win32c нет ни vcl.lib, ни FireDAC*.lib), поэтому UsePackages остаётся true. Классический bcc32 умеет статику, но удаляется в RAD 13 — не берём. Изоляция достигается чисткой списка пакетов.

В Source/_CoinsCollection.cbproj:

- UsePackages = true, DynamicRTL = true (Clang VCL-приложение линкует RTL/VCL/FireDAC как runtime-пакеты; это норма).
- Из PackageImports (Win32 и Win64) убрать записи библиотек PawnShop: ARLibControls, EhLib210, acntCX10Sydney, acntCX10Sydney_R, alphaDBCX10Sydney, IcsCommonCBNewRun, IcsVclCBNewRun. Остальной стоковый список (VCL, FireDAC*, REST, DataSnap и т.д.) оставить как есть.
- Убрать запись Excluded_Packages для ARLibControls104.
- Пути IncludePath / ILINK_LibraryPath оставить только со своим Source: не добавлять C:\Users\user\PawnShop\..., $(CMPN_*), D:\Components\...
- Свой .groupproj; в PawnAps.groupproj проект не включать.

Разрешено использовать только сток RAD Studio 10.4: VCL, FireDAC + FireDACSqliteDriver (SQLite вшит в драйвер, без внешней DLL), REST Library / System.Net.HttpClient / REST.Authenticator.OAuth (для шага 4), System.Zip (для .xlsx). Готовый exe требует стоковые RAD-пакеты (*270.bpl) рядом или в PATH — на дев-машине они уже есть.

### Модель TCoinRecord

| Поле | Тип | Колонка файла |
|---|---|---|
| Id | int (PK) | внутренний |
| Country | String | Country |
| Period | String | Period |
| Currency | String | Currency |
| Denomination | String | Denomination |
| Year | int (0 = нет) | Year |
| Variety | String | Var. |
| Subject | String | Subject |
| DiameterMm | double (0 = нет) | Diameter, mm |
| Condition | String | Condition |
| CatalogValueUah | double | Value, UAH [uCoin] |
| CatalogNumber | String | Number (KM# ...) |
| Color | String | Color |
| Quantity | int | Quantity |
| NeedToReplace | bool | Need to replace |
| PublishedDate | TDateTime (0 = нет) | Published |
| SwapInfo | String | Swap |
| PurchaseDate | TDateTime (0 = нет) | Purchase (00/01/1900 -> нет) |
| MyValueUah | double | Value, UAH [My] |
| GradingCompany | String | Grading company |
| GradingNumber | String | Grading number |
| Grade | String | Grade |
| LabelText | String | Label |
| Comment | String | Comment |

### Не входит в задачу

- Схема БД и реальное подключение к SQLite
- Парсинг .xlsx
- Любая работа с Numista API
- Вёрстка форм, гриды, меню, иконки
- Любые изменения в IDE и в проекте PawnShop

### Критерий приёмки

- Проект компилируется и линкуется в RAD Studio 10.4 без ошибок.
- Приложение запускается и показывает пустую форму TfmMain.
- Все перечисленные классы объявлены, файлы добавлены в _CoinsCollection.cbproj.
- В PackageImports (Win32 и Win64) нет ARLibControls, EhLib210, acntCX10Sydney*, alphaDBCX10Sydney, Ics*CBNewRun; сток (FireDAC*, REST, VCL) на месте.
- В путях проекта нет ссылок на PawnShop, $(CMPN_*), D:\Components.
- Ветка 2-skeleton смержена в master.

---

## Задача 3. База данных SQLite: инфраструктура и схема

### Цель

Подключение к SQLite через FireDAC, файл БД в `Exe\Db\`, нормализованная (3НФ) схема v1 с версионированием и заполненными справочниками. CRUD монет — в задаче 3a.

### Ветка

3-database от master; по завершении — merge в master. Коммит: «3 - База данных SQLite».

### Среда

RAD Studio 13 (BDS 37.0), Win32, Clang + runtime-пакеты. Готовый exe требует стоковые пакеты *370.bpl. RAD 13 используется и для PawnShop, поэтому все настройки — только в Source/_CoinsCollection.cbproj; настройки IDE, глобальные пути и установленные пакеты не менять.

### Объём работ

**Размещение exe и БД (как в PawnShop)**

- В Source/_CoinsCollection.cbproj для Win32 (Debug и Release) FinalOutputDir = `..\Exe\` — exe собирается в `D:\My_project\Coins\Exe\`. IntermediateOutputDir (.obj, .pch) остаётся `Source\Win32\<Config>`.
- БД по умолчанию: `<каталог exe>\Db\coins.db`. Каталог `Db` создаётся при первом запуске (ForceDirectories).
- .gitignore: добавить `Exe/Db/`, `Exe/*.ini`, `Exe/*.xlsx` (локальные данные, настройки и экспорт коллекции не коммитятся).

**dm_Data — подключение к SQLite**

- Добавить на модуль данных TFDPhysSQLiteDriverLink (EngineLinkage = slStatic) и TFDGUIxWaitCursor (Provider = Forms).
- FDConnection: DriverID = SQLite, LoginPrompt = False, ForeignKeys = On, LockingMode = Normal (чтобы БД можно было открыть в DB Browser for SQLite при запущенной программе). Параметр Database задаётся в коде (TDatabase::Open), не в .dfm.
- Подключить FireDAC.Phys.SQLiteWrapper.Stat — SQLite-движок вшит в драйвер (пакет FireDACSqliteDriver370.bpl), внешний sqlite3.dll не нужен.
- FDQuery.Connection = FDConnection; FDTransaction.Connection = FDConnection.
- В Source/_CoinsCollection.cbproj, в ItemGroup с PackageImport для Win32, добавить `FireDACSqliteDriver.bpi` и `vclFireDAC.bpi`. Без них ilink32 ищет отсутствующие в RAD 13 .obj. Свойство LinkPackageImports не использовать — IDE его перекрывает.

**u_AppConfig — путь к файлу БД**

- Load() / Save() через TIniFile, файл `<каталог exe>\CoinsCollection.ini`, секция [Database], ключ Path.
- Нет ключа → DbPath = `<каталог exe>\Db\coins.db`. Относительный путь в ini считается от каталога exe.

**u_Database — TDatabase**

- Конструктор: `TDatabase(TFDConnection *AConnection)` (хранит указатель, не владеет).
- Open(const String &AFileName): создать каталог файла, Database = AFileName, Connected = true (файл создаётся при отсутствии).
- Close() / IsOpen() / Connection().
- SchemaVersion(): `PRAGMA user_version`.
- EnsureSchema(): лестница миграций в одной транзакции. v0 → v1: создать все таблицы и индексы (схема ниже), заполнить справочники continents, countries и conditions, выставить `PRAGMA user_version = 1`. Место под v1 → v2 и далее. Версия БД новее программы → исключение.
- Автокопия перед миграцией: если в БД уже есть схема (user_version > 0) и она старше CurrentSchemaVersion — закрыть соединение, скопировать файл в `<имя>.v<версия>.bak` рядом с БД (например `coins.v1.bak`, существующая копия перезаписывается), открыть соединение снова и только потом мигрировать. Не удалось скопировать — исключение, миграция не выполняется. Для новой пустой БД (user_version = 0) копия не нужна.

**u_SeedData.h/.cpp — начальные данные справочников (новый модуль, добавить в .cbproj и _CoinsCollection.cpp)**

- Массивы SeedContinents (id, name) и SeedCountries (name, id континента, is_exist). Вставка в миграции v1 параметризованными INSERT.

**u_CoinRepository**

- Реализацию CRUD по плоской таблице убрать; методы снова заглушки `// TODO задача 3a`.

**Запуск и проверка**

- fmMain.FormCreate: config.Load(); открыть TDatabase(dmData->FDConnection) на config.DbPath; EnsureSchema().
- fmMain.FormDestroy: освободить TDatabase, закрыть соединение.
- Временная кнопка «DB self-test»: показать путь к БД, SchemaVersion, `PRAGMA foreign_keys`, список таблиц с числом строк. Кнопку убрать в задаче с реальным UI.

### Схема БД v1

Все ссылки — `id_<таблица>`, `REFERENCES <таблица>(id)`. Даты — TEXT 'yyyy-mm-dd' или NULL.

**continents** — континент (заполняется в миграции)

| Колонка | Тип |
|---|---|
| id | INTEGER PRIMARY KEY |
| name | TEXT NOT NULL UNIQUE |

Данные: Europe, Asia, Africa, North America, South America, Australia and Oceania. Antarctica не нужна: суверенных государств там нет, монеты антарктических территорий относятся к их метрополиям. «Extinct states» — не континент: исчезнувшая страна хранит свой реальный континент (СССР — Europe) и is_exist = 0, а узел «Extinct states» в дереве строится по is_exist (задача 8).

**countries** — страна

| Колонка | Тип |
|---|---|
| id | INTEGER PRIMARY KEY |
| name | TEXT NOT NULL UNIQUE COLLATE NOCASE |
| id_continent | INTEGER REFERENCES continents(id) (NULL — не указан) |
| is_exist | INTEGER NOT NULL DEFAULT 1 (0 — страна больше не существует) |

Данные: страны из первого столбца (Country) экспорта `Exe\Collection_uCoin.net.xlsx` без повторов — 187 названий, написание один в один как у uCoin (иначе импорт создаст дубль без континента). Каждой стране назначен континент; 18 исчезнувших государств (USSR, Russian Empire, Czechoslovakia, Yugoslavia, Germany - GDR, Germany - Third Reich, Prussia, Ottoman Empire, Rhodesia, Zaire и др.) — с реальным континентом и is_exist = 0. Страны, которых нет в справочнике, импорт создаёт с id_continent = NULL (узел «No continent», правка — задача 9).

**periods** — период страны (например, «Ukraine (1991 – Today)»)

| Колонка | Тип |
|---|---|
| id | INTEGER PRIMARY KEY |
| id_country | INTEGER NOT NULL REFERENCES countries(id) |
| name | TEXT NOT NULL (пустая строка — период не указан) |
| | UNIQUE (id_country, name) |

**currencies** — валюта

| Колонка | Тип |
|---|---|
| id | INTEGER PRIMARY KEY |
| name | TEXT NOT NULL UNIQUE COLLATE NOCASE |

**conditions** — шкала сохранности (заполняется в миграции, совпадает с enum TCoinCondition)

| Колонка | Тип |
|---|---|
| id | INTEGER PRIMARY KEY |
| code | TEXT NOT NULL UNIQUE |
| name | TEXT NOT NULL |
| sort_order | INTEGER NOT NULL |

Данные (code / name / sort_order): P / Poor / 1, FR / Fair / 2, G / Good / 3, VG / Very Good / 4, F / Fine / 5, VF / Very Fine / 6, XF / Extremely Fine / 7, AU / About Uncirculated / 8, UNC / Uncirculated / 9, PRF / Proof / 10.

**coins** — монета-тип (общее для всех экземпляров; страна — через период)

| Колонка | Тип | Поле TCoinRecord |
|---|---|---|
| id | INTEGER PRIMARY KEY | CoinId (задача 3a) |
| id_period | INTEGER NOT NULL REFERENCES periods(id) | Country + Period |
| id_currency | INTEGER REFERENCES currencies(id) | Currency |
| denomination | TEXT NOT NULL | Denomination |
| year | INTEGER (NULL — не указан) | Year |
| variety | TEXT | Variety |
| subject | TEXT | Subject |
| diameter_mm | REAL | DiameterMm |
| catalog_number | TEXT | CatalogNumber |

Индекс: coins(id_period).

**coin_items** — мой экземпляр монеты

| Колонка | Тип | Поле TCoinRecord |
|---|---|---|
| id | INTEGER PRIMARY KEY | Id |
| id_coin | INTEGER NOT NULL REFERENCES coins(id) ON DELETE CASCADE | — |
| id_condition | INTEGER REFERENCES conditions(id) | Condition (code) |
| quantity | INTEGER NOT NULL DEFAULT 1 | Quantity |
| need_to_replace | INTEGER NOT NULL DEFAULT 0 | NeedToReplace |
| catalog_value_uah | REAL | CatalogValueUah |
| my_value_uah | REAL | MyValueUah |
| purchase_date | TEXT | PurchaseDate |
| published_date | TEXT | PublishedDate |
| swap_info | TEXT | SwapInfo |
| color | TEXT | Color |
| grading_company | TEXT | GradingCompany |
| grading_number | TEXT | GradingNumber |
| grade | TEXT | Grade |
| label_text | TEXT | LabelText |
| comment | TEXT | Comment |

Индекс: coin_items(id_coin).

Year, номинал, диаметр, номер по каталогу — атрибуты монеты, отдельных таблиц не требуют. Grading company пока текстом.

### Не входит в задачу

- CRUD монет и справочников (задача 3a)
- Импорт из .xlsx
- Любая работа с Numista API
- Реальный UI (только временная кнопка проверки)
- Полноценный экран настроек
- Любые изменения в IDE и в проекте PawnShop

### Критерий приёмки

- Проект собирается в RAD Studio 13 (Win32, Debug и Release) без ошибок — и из IDE, и через msbuild; exe появляется в `Exe\`.
- Exe зависит только от стоковых *370.bpl; настройки IDE и проект PawnShop не изменены.
- Первый запуск создаёт `Exe\Db\coins.db`; SchemaVersion() == 1; есть все 7 таблиц с колонками и ограничениями по схеме; continents — 6 строк, countries — 187 (из них 18 с is_exist = 0), conditions — 10.
- Каждое название из столбца Country файла `Exe\Collection_uCoin.net.xlsx` находится в countries один в один; у каждой страны заполнен id_continent.
- `PRAGMA foreign_keys` = 1: вставка coin с несуществующим id_period отклоняется.
- Повторный запуск не пересоздаёт схему и не дублирует справочники.
- Автокопия: при обновлении схемы существующей БД рядом появляется `coins.v<старая версия>.bak` с данными до миграции; при создании новой БД копия не делается; если копию сделать не удалось — миграция не выполняется.
- БД открывается в DB Browser for SQLite при запущенной программе.
- Внешний sqlite3.dll не требуется; `Exe/Db/`, `Exe/*.ini` и `Exe/*.xlsx` не попадают в git.
- Ветка 3-database смержена в master.

---

## Задача 3a. Репозитории: справочники и монеты

### Цель

CRUD коллекции поверх нормализованной схемы: плоская запись TCoinRecord (как строка uCoin) раскладывается по справочникам, coins и coin_items и собирается обратно.

### Ветка

3a-repositories от master (после merge задачи 3); по завершении — merge в master. Коммит: «3a - Репозитории».

### Объём работ

**u_CoinTypes.h**

- TCoinRecord: `Id` — это coin_items.id; добавить `CoinId` (coins.id, 0 = ещё не сохранена).
- Структуры для справочников: TContinent {Id, Name}, TCountry {Id, Name, ContinentId, IsExist}, TPeriod {Id, CountryId, Name}, TCurrency {Id, Name}, TCondition {Id, Code, Name, SortOrder}.

**u_LookupRepository.h/.cpp — TLookupRepository (новый модуль, добавить в .cbproj)**

- Конструктор принимает TDatabase*.
- Списки: Continents(), Countries(), Periods(int ACountryId), Currencies(), Conditions() → std::vector<...>, по алфавиту (Conditions — по sort_order).
- FindOrCreateCountry(const String &AName) → id. Новая страна: id_continent = NULL, is_exist = 1.
- FindOrCreatePeriod(int ACountryId, const String &AName) → id (пустое имя — допустимо).
- FindOrCreateCurrency(const String &AName) → id; пустое имя → 0 (NULL в coins).
- FindCondition(const String &ACode) → id; пустой код → 0; неизвестный код → исключение (шкала фиксированная, нормализация кодов — в задаче импорта).
- UpdateCountry(const TCountry &) — континент и is_exist.
- Имена сравниваются после Trim; без учёта регистра — COLLATE NOCASE (работает для латиницы; данные uCoin на английском).

**u_Database — TDbTransaction**

- Транзакция на время жизни объекта: без Commit() — откат в деструкторе. Если транзакция уже открыта снаружи (будущий пакетный импорт), своя не начинается.

**u_CoinRepository — TCoinRepository**

- Конструктор принимает TDatabase* (и использует TLookupRepository).
- LoadAll(): coin_items JOIN coins, periods, countries, LEFT JOIN currencies, conditions → std::vector<TCoinRecord>, ORDER BY countries.name, coins.denomination, coins.year.
- Save(TCoinRecord &ARecord) — одна транзакция:
  1. страна → период → валюта (FindOrCreate), состояние (FindCondition);
  2. CoinId == 0 — найти запись coins с тем же (id_period, id_currency, denomination, year, variety, subject, catalog_number; сравнение NULL-безопасное, `IS`): найдена — её поля не перезаписываются (пустой diameter_mm дополняется), не найдена — создать; CoinId != 0 — UPDATE coins (меняет тип для всех его экземпляров); записать CoinId;
  3. Id == 0 — INSERT coin_items, иначе UPDATE; записать Id. Вернуть Id.
- Delete(int AId): удалить запись coin_items; если у монеты не осталось экземпляров — удалить и запись coins. Справочники не трогаются. Вернуть true, если экземпляр существовал.
- Все запросы параметризованные. Маппинг: TDateTime ↔ 'yyyy-mm-dd' (0 ↔ NULL); Year / DiameterMm / CatalogValueUah / MyValueUah: 0 ↔ NULL; пустые строки (после Trim) ↔ NULL.

**Запуск и проверка**

- fmMain: создать TCoinRepository после EnsureSchema, освободить в FormDestroy.
- «DB self-test» дополнить: сохранить 2 экземпляра одной монеты (разные Condition) и 1 другой монеты той же страны → coins: +2, coin_items: +3, countries: +0 (страна из справочника), periods: +1; LoadAll возвращает 3 записи с правильными полями (включая даты и NULL-поля); удалить все 3 → coins и coin_items вернулись к исходному числу, countries и periods остались. Показать счётчики до/после.

### Не входит в задачу

- Импорт из .xlsx и нормализация кодов состояния uCoin
- UI списка, карточки монеты и справочников
- Удаление неиспользуемых записей справочников
- Любая работа с Numista API
- Любые изменения в IDE и в проекте PawnShop

### Критерий приёмки

- Проект собирается в RAD Studio 13 (Win32, Debug и Release) без ошибок и предупреждений.
- DB self-test проходит: два экземпляра одной монеты дают одну строку coins; повторное сохранение той же страны/периода/валюты не создаёт дублей в справочниках.
- Save с неизвестным кодом состояния откатывает транзакцию целиком (в БД ничего не добавляется).
- Delete последнего экземпляра удаляет и запись coins.
- Запросы параметризованные.
- Ветка 3a-repositories смержена в master.

---

## Задача 4. Локализация интерфейса (EN / RU / UK)

### Цель

Интерфейс на трёх языках — английский (основной), русский, украинский — с переключением без перезапуска. Свой лёгкий механизм на текстовых файлах, только стоковый RTL/VCL (без ITE, TsiLang, gettext).

### Ветка

4-localization от master (после merge задачи 3a); по завершении — merge в master. Коммит: «4 - Локализация интерфейса».

### Принципы

- Английский — базовый язык: тексты в .dfm и en.ini пишутся по-английски; en.ini — эталонный список ключей.
- Коды языков — ISO 639-1: `en`, `ru`, `uk` (не `ua`).
- Данные коллекции (страны, номиналы и т.д. из uCoin) не переводятся — только интерфейс.
- Цепочка подстановки: текущий язык → en.ini → исходный текст (для форм — значение из .dfm, для строк кода — сам ключ). Программа никогда не показывает пустую строку.

### Объём работ

**Файлы переводов**

- Исходники: `Source/Lang/en.ini`, `ru.ini`, `uk.ini`, кодировка UTF-8.
- Чтение через TMemIniFile с TEncoding::UTF8 (TIniFile использует WinAPI и UTF-8 не понимает).
- Post-build event в Source/_CoinsCollection.cbproj копирует `Lang\*.ini` в `<каталог exe>\Lang\` (xcopy, только внутри проекта).
- Формат:

```ini
[Language]
Code=en
Name=English

[Strings]
Main.SelfTest.Result=Rows before: %d, after: %d

[fmMain]
Caption=Coins Collection
btnSelfTest.Caption=DB self-test
miLanguage.Caption=Language
```

- Секция `[Strings]` — строки из кода, ключи вида `Модуль.Назначение`.
- Секция на каждую форму (по Name формы): `Caption` самой формы и `<Компонент>.<Свойство>`.
- `[Language] Name` пишется на самом языке (English / Русский / Українська).

**u_Translator.h/.cpp — TTranslator**

- Один экземпляр на приложение, доступ через `Translator()`.
- `void Load(const String &ALangDir)` — найти `*.ini` в каталоге, прочитать список доступных языков (Code, Name); всегда загрузить en.ini как запасной.
- `bool SetLanguage(const String &ACode)` — загрузить язык; неизвестный код → `en`.
- `String Language()`; `void Languages(...)` — список (Code, Name) для меню.
- `String Tr(const String &AKey)` — строка из `[Strings]` по цепочке подстановки. Параметры подставлять на месте вызова через `Format(Tr("..."), ARRAYOFCONST((...)))`.
- `void TranslateForm(TCustomForm *AForm)` — Caption формы и Caption / Hint её компонентов (обход `AForm->Components[]`, запись через System.TypInfo: IsPublishedProp / SetStrProp). При первом вызове для формы запомнить исходные тексты из .dfm, чтобы возврат на язык без ключа восстанавливал оригинал.
- `TranslateAll()` — TranslateForm для всех `Screen->Forms[]` + вызов подписчиков.
- Событие смены языка (список `std::function<void()>` или TNotifyEvent) — для строк, выставленных из кода.
- В Debug при загрузке ru/uk писать в OutputDebugString ключи, которые есть в en.ini, но отсутствуют в переводе.

**u_AppConfig**

- Секция `[UI]`, ключ `Language`. Нет ключа → `en`.

**Подключение к приложению**

- _CoinsCollection.cpp: после config.Load() — Translator().Load(`<каталог exe>\Lang`) и SetLanguage(config.Language). Если конфиг к этому моменту грузится в fmMain — перенести загрузку конфига в _CoinsCollection.cpp.
- Каждая форма в конструкторе (или FormCreate) вызывает `Translator().TranslateForm(this)`.
- fmMain: главное меню с пунктом Language; подпункты строятся из Translator().Languages(), текущий отмечен (RadioItem / Checked). Выбор → SetLanguage, TranslateAll, сохранение в config.
- Существующие строки интерфейса перевести на ключи: Caption форм fmMain / fmCoinEdit / fmImport, кнопка и сообщение «DB self-test» из задачи 3.
- Английские тексты в .dfm всех трёх форм.

**Правило на будущее (дописать в шапку этого файла)**

- Любой новый текст интерфейса: английский в .dfm / en.ini + ключи в ru.ini и uk.ini; литералы на русском/украинском в коде запрещены.

### Не входит в задачу

- Перевод данных коллекции и шаблонов импорта
- Списки строк (TComboBox.Items, TRadioGroup.Items), заголовки колонок гридов — появятся вместе с реальным UI и будут добавлены отдельно
- Множественные формы (1 монета / 2 монеты / 5 монет)
- Форматы дат и чисел — берутся из настроек Windows
- Автоопределение языка по Windows (первый запуск всегда на английском)
- Любые изменения в IDE и в проекте PawnShop

### Критерий приёмки

- Проект собирается в RAD Studio 13 (Win32, Debug и Release); новых зависимостей, кроме стоковых *370.bpl, нет.
- Первый запуск без ключа в ini — интерфейс на английском.
- Меню Language показывает English / Русский / Українська; переключение сразу меняет тексты всех открытых форм и сообщения из кода, без перезапуска.
- Выбранный язык сохраняется в CoinsCollection.ini и применяется при следующем запуске.
- Удалённый из ru.ini ключ показывается по-английски (и попадает в отладочный лог в Debug); повреждённый/отсутствующий язык в конфиге → английский.
- Каталог `Lang\` с тремя .ini появляется рядом с exe после сборки.
- Ветка 4-localization смержена в master.

---

## Общие правила для задач интерфейса (5, 7–9)

- Только стоковый VCL: TMainMenu, TActionList, TToolBar, TDrawGrid (с задачи 7a; в задаче 5 был TListView), TTreeView, TSplitter, TStatusBar, TComboBox, TDateTimePicker, TUpDown. Без EhLib, AlphaControls и прочих библиотек PawnShop.
- Команды меню и кнопок — через TActionList (одно действие на пункт меню и кнопку). Ещё не реализованные команды: `Enabled = false`.
- Все тексты — по правилам задачи 4: английский в .dfm / en.ini, ключи в ru.ini и uk.ini.
- Иконки не рисуем: кнопки панели с текстом (ShowCaptions). Иконки — отдельной задачей при необходимости.
- Данные — через TCoinRepository / TLookupRepository (задача 3a); SQL в формах не пишется.

---

## Задача 5 (UI-1). Главное окно: меню, панель, список

### Цель

Рабочее главное окно: меню и панель кнопок по согласованному составу, список экземпляров с сортировкой, строка состояния. Временная кнопка «DB self-test» убирается.

### Ветка

5-ui-main от master (после merge задачи 4); по завершении — merge в master. Коммит: «5 - Главное окно».

### Объём работ

**Действия (TActionList на fmMain)**

| Меню | Действие | Горячая клавиша | В этой задаче |
|---|---|---|---|
| File | Import from uCoin (.xlsx)… | — | disabled (задача 6) |
| File | Backup database… | — | disabled |
| File | Exit | Alt+F4 | работает |
| Collection | Add | Ins | disabled (задача 7) |
| Collection | Edit | Enter | disabled (задача 7) |
| Collection | Delete | Del | disabled (задача 7) |
| Collection | Need to replace (флажок) | — | disabled (задача 8) |
| Collection | Refresh | F5 | работает: перечитать LoadAll |
| Reference | Countries… / Periods… / Currencies… | — | disabled (задача 9) |
| Numista | Connect / Settings… ; Upload selected ; Upload all | — | disabled (задача Numista) |
| Settings | Language ▸ | — | работает (из задачи 4) |
| Settings | Settings… | — | disabled |
| Help | About | F1 | работает: имя и версия из versionConfig.h (окно с заголовком на текущем языке) |

**Панель кнопок (TToolBar):** Add, Edit, Delete | Import. Место под поле поиска справа — в задаче 8.

**Список экземпляров (TListView)**

- ViewStyle = vsReport, OwnerData = true (виртуальный режим, данные из std::vector<TCoinRecord>), RowSelect, MultiSelect, ReadOnly, HideSelection = false.
- Колонки: Period, Currency, Denomination, Year, Condition, Number (CatalogNumber), Value (CatalogValueUah, формат `#,##0.00`). Year = 0 и пустые значения — пустая ячейка.
- Клик по заголовку — сортировка по колонке, повторный клик — обратный порядок; стрелка в заголовке (HDF_SORTUP / HDF_SORTDOWN). Condition сортируется по sort_order шкалы, Year и Value — как числа, остальное — как строки без учёта регистра в «натуральном» порядке, как в Проводнике (StrCmpLogicalW: "2 hryvni" < "10 hryven", "KM# 9" < "KM# 10"). Сортировка по умолчанию — Denomination, Year.
- Двойной клик / Enter — действие Edit.
- Выделение сохраняется после Refresh (по Id).

**Строка состояния (TStatusBar):** `Items: <число записей>`. Суммы — в задаче 8.

**Прочее**

- Удалить кнопку «DB self-test» и её обработчик.
- Позиция и размер окна, ширины колонок в этой задаче не сохраняются.

### Не входит в задачу

- Карточка монеты, добавление / изменение / удаление (задача 7)
- Дерево стран, поиск, фильтры, суммы (задача 8)
- Справочники (задача 9), импорт (задача 6), Numista, резервная копия, окно настроек
- Иконки

### Критерий приёмки

- Проект собирается в RAD Studio 13 (Win32, Debug и Release) без ошибок и предупреждений.
- Меню и панель соответствуют таблице; нереализованные пункты неактивны.
- Список показывает записи из БД (проверка на данных из self-test задачи 3a или вставленных вручную); сортировка работает по всем колонкам в обе стороны.
- F5 перечитывает список, выделение сохраняется.
- About показывает имя и версию; все тексты переключаются языком из задачи 4.
- Ветка 5-ui-main смержена в master.

---

## Задача 6. Импорт коллекции из экспорта uCoin (.xlsx)

### Цель

Загрузить коллекцию из файла экспорта uCoin.net в БД, чтобы дальше работать с реальными данными. Импорт заменяет текущую коллекцию целиком (перед этим — автокопия БД); справочники не очищаются.

### Ветка

6-import от master (после merge задачи 5); по завершении — merge в master. Коммит: «6 - Импорт из uCoin».

### Формат файла (по `Exe\Collection_uCoin.net.xlsx`)

Один лист, первая строка — заголовки, далее по строке на экземпляр. Колонки ищутся по тексту заголовка, а не по букве. Нет колонки Country или Denomination — файл отклоняется.

| Заголовок | Поле TCoinRecord | Преобразование |
|---|---|---|
| Country | Country | текст |
| Period | Period | текст |
| Currency | Currency | текст |
| Denomination | Denomination | текст, обязательно |
| Year | Year | целое; пусто → 0 |
| Var. | Variety | текст (в файле бывает и числом) |
| Subject | Subject | текст |
| Diameter, mm | DiameterMm | число с точкой; пусто → 0 |
| Condition | Condition | код шкалы (VF, XF, UNC …), без учёта регистра; пусто → нет; неизвестный код — ошибка строки |
| Value, UAH [uCoin] | CatalogValueUah | число с точкой |
| Number | CatalogNumber | текст |
| Color | Color | текст |
| Quantity | Quantity | целое; пусто → 1 |
| Need to replace | NeedToReplace | непустая ячейка → true |
| Published | PublishedDate | число Excel (дни от 30.12.1899) → дата; 0 / пусто → нет |
| Swap | SwapInfo | текст |
| Purchase | PurchaseDate | как Published |
| Value, UAH [My] | MyValueUah | число с точкой |
| Grading company / Grading number / Grade | GradingCompany / GradingNumber / Grade | текст |
| Label | LabelText | текст (бывает числом) |
| Comment | Comment | текст |

### Объём работ

**u_ImportSource — TXlsxSource (чтение .xlsx только стоковыми средствами)**

- Open(const String &AFileName): .xlsx — это zip; TZipFile (System.Zip) читает `xl/workbook.xml` + `xl/_rels/workbook.xml.rels` (путь первого листа), `xl/sharedStrings.xml` (может отсутствовать) и лист. XML разбирается TXMLDocument (Xml.XMLDoc, MSXML); в .cbproj добавить `PackageImport xmlrtl.bpi`.
- Ячейки: `t="s"` — индекс в sharedStrings (текст из всех `<t>` элемента `<si>`), `t="inlineStr"`, `t="str"` / число / логическое — значение `<v>` как текст. Колонка определяется по ссылке ячейки (`r="F12"`), пустые ячейки в XML пропущены.
- Header() → TArray<String>; RowCount(); Row(int) → TArray<String> (по числу колонок заголовка). Не .xlsx / нет листа — исключение с понятным текстом.

**u_CoinImporter — TCoinImporter**

- Конструктор получает список допустимых кодов состояния (из TLookupRepository::Conditions()).
- Parse(TXlsxSource &) → std::vector<TCoinRecord> + ошибки {номер строки в файле, текст}. Строка с ошибкой (нет Country / Denomination, неверное число или дата, неизвестный код состояния) пропускается целиком, остальные импортируются. Полностью пустые строки игнорируются.
- Числа разбираются с точкой как разделителем независимо от настроек Windows.

**Запись в БД**

- TCoinRepository::ReplaceAll(const std::vector<TCoinRecord> &) → число сохранённых: одна транзакция (TDbTransaction) — DELETE coin_items, DELETE coins, затем Save по каждой записи. Ошибка — откат, прежняя коллекция не тронута. Справочники (countries, periods, currencies) не очищаются; новые страны создаются без континента.
- Перед заменой непустой коллекции — копия файла БД: `<имя>.before-import-<yyyymmdd-hhnnss>.bak` рядом с БД (механизм копирования из задачи 3 сделать публичным методом TDatabase::Backup(const String &ASuffix)).

**UI (fmMain)**

- Действие Import from uCoin (.xlsx)… и кнопка Import становятся активными.
- TOpenDialog: фильтр `uCoin export (*.xlsx)`, начальная папка — каталог exe.
- Разбор файла с песочными часами → подтверждение: «Файл: N строк; к импорту M экземпляров; с ошибками K строк. Текущая коллекция (X экземпляров) будет заменена, перед этим создаётся резервная копия. Продолжить?». Если ошибок > 0 — в том же окне первые 10 ошибок («Row 17: unknown condition 'ZZ'»).
- После импорта — Refresh списка и сообщение «Импортировано M экземпляров (C монет), пропущено K строк».
- Все тексты — через ключи (en / ru / uk).

### Не входит в задачу

- Форма предпросмотра fmImport (остаётся заготовкой) и выбор колонок вручную
- Дозапись / обновление без замены коллекции, сопоставление с уже внесёнными вручную монетами
- Другие форматы (CSV, старый .xls)
- Назначение континентов новым странам (задача 9)

### Критерий приёмки

- Проект собирается в RAD Studio 13 (Win32, Debug и Release) без ошибок и предупреждений; новые зависимости — только стоковый xmlrtl370.bpl.
- Импорт `Exe\Collection_uCoin.net.xlsx`: 2305 экземпляров, 2305 монет (монета определяется и по номеру по каталогу: строки с одинаковыми номиналом и годом, но разными KM# — разные монеты), 0 ошибок; новых стран не появляется (все 187 есть в справочнике); у 17 экземпляров состояние пустое; даты Published / Purchase и суммы совпадают с файлом (выборочная проверка нескольких строк).
- Повторный импорт того же файла даёт те же числа (коллекция заменена, не удвоена), рядом с БД появляется копия `*.before-import-*.bak`.
- Неверный файл (не .xlsx, битый zip, лист без колонки Country) — понятное сообщение, БД не изменена.
- Импорт занимает не более нескольких секунд.
- Ветка 6-import смержена в master.

---

## Задача 7 (UI-2). Карточка монеты: добавление, изменение, удаление

### Цель

Форма fmCoinEdit для ввода и правки экземпляра и действия Add / Edit / Delete в главном окне.

### Ветка

7-ui-coin-edit от master (после merge задачи 6); по завершении — merge в master. Коммит: «7 - Карточка монеты».

### Объём работ

**fmCoinEdit — модальная форма, два блока (TGroupBox)**

Блок «Coin» (общее для всех экземпляров монеты):

| Поле | Контрол | Правило |
|---|---|---|
| Country | TComboBox csDropDown (выбор из списка или ввод новой) | обязательно |
| Period | TComboBox csDropDown, список периодов выбранной страны | можно пусто |
| Currency | TComboBox csDropDown | можно пусто |
| Denomination | TEdit | обязательно |
| Year | TEdit, только цифры | пусто или 1..(текущий год + 1) |
| Variety, Subject, Catalog number | TEdit | — |
| Diameter, mm | TEdit | пусто или число > 0 |

Блок «My item» (этот экземпляр):

| Поле | Контрол | Правило |
|---|---|---|
| Condition | TComboBox csDropDownList: пусто + шкала (code — name) | — |
| Quantity | TEdit + TUpDown | 1..999 |
| Need to replace | TCheckBox | — |
| Purchase date, Published date | TDateTimePicker, ShowCheckbox (снят = нет даты) | — |
| Catalog value, UAH / My value, UAH | TEdit | пусто или число ≥ 0 |
| Grading company, Grading number, Grade, Label, Swap, Color | TEdit | — |
| Comment | TMemo | — |

- Числа вводятся с разделителем из настроек Windows; точка тоже принимается.
- OK: проверка полей → при ошибке сообщение и фокус на поле; иначе запись в TCoinRecord, ModalResult = mrOk. Cancel / Esc — без изменений.
- Если у монеты больше одного экземпляра — над блоком «Coin» надпись «Changes in this block apply to all N items of this coin» (TCoinRepository::ItemCount(CoinId) — добавить метод).

**fmMain — действия**

- Add (Ins): пустая карточка; OK → Save → Refresh, выделить новую запись.
- Edit (Enter / двойной клик): карточка текущей записи; OK → Save → Refresh.
- Delete (Del): подтверждение «Delete N item(s)?» → Delete для каждой выделенной записи → Refresh. (С задачи 7a — только одна текущая запись.)
- Enabled: Edit — ровно одна выделенная запись; Delete — хотя бы одна.

### Не входит в задачу

- Копирование экземпляра («ещё один такой же»)
- Фото монет
- Редактирование справочников (задача 9), кроме ввода новой страны / периода / валюты в карточке

### Критерий приёмки

- Добавление, изменение и удаление работают; новые страна / период / валюта из карточки попадают в справочники без дублей.
- Незаполненные Country / Denomination и некорректные числа не дают сохранить.
- Даты и пустые поля сохраняются и читаются без искажений (NULL ↔ пусто).
- Надпись про общие поля монеты показывается только при нескольких экземплярах.
- Ветка 7-ui-coin-edit смержена в master.

---

## Задача 7a. Список коллекции на TDrawGrid

### Цель

Заменить TListView в главном окне на TDrawGrid — так же, как сделаны списки в проекте Склад (форма Ov): данные в std::vector, ячейки рисуются в OnDrawCell. Удаление — по одной записи.

### Ветка

7a-drawgrid от master (после merge задачи 7); по завершении — merge в master. Коммит: «7a - Список на TDrawGrid».

### Объём работ

- `lvItems: TListView` → `dgItems: TDrawGrid`: FixedRows = 1 (строка 0 — заголовок), FixedCols = 0, ColCount = 7, строка N = FItems[N - 1]; при пустом списке одна пустая строка данных.
- Options: линии, goRowSelect, goDrawFocusSelected, goColSizing (ширина колонок мышью), goThumbTracking, goFixedRowClick + goFixedHotTrack (клик и подсветка заголовка).
- OnDrawCell: фон и выделение рисует сетка (DefaultDrawing), в обработчике — текст ячейки (CellText) с многоточием при нехватке места; Year и Value — по правому краю; заголовок — Tr(ключ колонки) и стрелка сортировки (треугольник на Canvas) у текущей колонки.
- OnFixedCellClick по строке 0 — сортировка (та же колонка — обратный порядок); текущая запись сохраняется.
- Текущая запись — dgItems->Row: CurrentIndex() / CurrentId() / SelectId() / SelectIndex(); F5, Add, Edit сохраняют / выделяют запись по Id.
- Enter и двойной клик по строке данных — Edit; двойной клик по заголовку — ничего (строка нажатия запоминается в OnMouseDown).
- Delete — только текущая запись; подтверждение с её описанием («Delete the item '¼ dollar, 1976, KM# 204'?»); после удаления курсор на следующей записи. Edit / Delete доступны, если список не пуст.
- Убрать код TListView (сообщения LVM_*, CommCtrl.h, множественный выбор).
- Post-build копирование Lang: путь вывода через `System.IO.Path::Combine`, чтобы работал и абсолютный FinalOutputDir.

### Не входит в задачу

- Множественный выбор и удаление нескольких записей
- Сохранение ширины колонок между запусками

### Критерий приёмки

- Проект собирается в RAD Studio 13 (Win32, Debug и Release) без ошибок и предупреждений.
- Список показывает коллекцию, сортировка кликом по заголовку работает по всем колонкам в обе стороны, стрелка у текущей колонки.
- Навигация клавишами, Enter / двойной клик — карточка текущей записи; F5 сохраняет текущую запись.
- Delete удаляет одну текущую запись после подтверждения; курсор остаётся на соседней записи.
- Тексты заголовков переключаются языком.
- Ветка 7a-drawgrid смержена в master.

---

## Задача 8 (UI-3). Дерево континентов и стран, поиск, фильтры

### Цель

Навигация по коллекции: дерево слева, поиск, фильтр «Need to replace», итоги в строке состояния.

### Ветка

8-ui-filters от master (после merge задачи 7a); по завершении — merge в master. Коммит: «8 - Дерево и фильтры».

### Объём работ

**Дерево (TTreeView слева + TSplitter)**

```
All (1234)
├─ Europe (800)
│   ├─ Germany (120)
│   └─ Ukraine (300)
├─ Asia …
├─ Africa …
├─ North America …
├─ South America …
├─ Australia and Oceania …
├─ No continent (15)        ← страны без id_continent (после импорта — все новые)
└─ Extinct states (60)      ← страны с is_exist = 0
    ├─ USSR (40)
    └─ Yugoslavia (20)
```

- В скобках — число экземпляров (записей списка). Континенты без монет показываются с (0); страны без монет не показываются.
- Исчезнувшие страны (is_exist = 0) показываются только в узле «Extinct states», не под своим континентом.
- Узел «No continent» показывается, только если такие страны есть.
- Выбор узла фильтрует список. Выбранный узел и раскрытие сохраняются при Refresh.
- Дерево строится в памяти: Countries() из TLookupRepository + записи LoadAll (связь по имени страны).
- Названия континентов — данные справочника (на английском), не переводятся; подписи All / No continent / Extinct states — через Tr().

**Список**

- Колонка Country (первой) показывается (видимые колонки — список FColumns, ColCount меняется; ширины, заданные мышью, запоминаются по колонкам), когда выбран не узел одной страны (All, континент, Extinct states, No continent); при выборе страны скрывается.

**Поиск и фильтры**

- Поле Search на панели (TEdit + кнопка очистки): подстрока без учёта регистра по Country, Period, Currency, Denomination, Year, Subject, Variety, Number, Comment; применяется при вводе.
- Collection → Need to replace — флажок (AutoCheck): только записи с NeedToReplace.
- Фильтры складываются: узел дерева И поиск И Need to replace. Счётчики в дереве не зависят от поиска.
- Пока фокус в поле поиска, действия Edit / Delete выключены — иначе Enter и Del уходили бы в действия, а не в поле (выключенное действие не перехватывает свою клавишу). В поле поиска: Esc — очистить, Enter / стрелка вниз — к списку. При запуске фокус в списке (ActiveControl = dgItems).

**Строка состояния**

- `Items: <показано> / <всего>`, `Quantity: <сумма Quantity>`, `Value: <сумма Value × Quantity>` UAH — по показанным записям.

### Не входит в задачу

- Сохранение выбранного узла и фильтров между запусками
- Расширенный фильтр (по годам, состоянию и т.д.)
- Правка континента / is_exist страны (задача 9)

### Критерий приёмки

- Дерево соответствует схеме выше; исчезнувшие страны только в «Extinct states»; счётчики верные.
- Фильтры по дереву, поиску и Need to replace работают вместе; итоги в строке состояния считаются по видимым записям.
- Колонка Country появляется / скрывается по правилу.
- После Add / Edit / Delete дерево и итоги обновляются.
- Ветка 8-ui-filters смержена в master.

---

## Задача 9 (UI-4). Справочники: страны, периоды, валюты

### Цель

Правка справочников: главное — назначить стране континент и признак «существует», чтобы после импорта разложить страны по дереву.

### Ветка

9-ui-reference от master (после merge задачи 8); по завершении — merge в master. Коммит: «9 - Справочники».

### Объём работ

**fmReference — одна форма с TPageControl, вкладки Countries / Periods / Currencies**

- Меню Reference → Countries… / Periods… / Currencies… открывают форму на нужной вкладке.
- Списки — TDrawGrid (как в главном окне), под списком — панель правки текущей записи и кнопки Add new / Save / Delete.
- Countries: список (Name, Continent, Exists, Items); правка выбранной страны — Name, Continent (TComboBox csDropDownList, первый пункт «—» = нет), Exists (TCheckBox). Фильтр «Only without continent» для быстрого разбора после импорта. Массового назначения континента нет (решение при старте задачи: все 187 стран экспорта уже с континентами, новые появляются по одной). При изменении названия — предупреждение: импорт из uCoin сопоставляет страны по имени.
- Periods: выбор страны → список её периодов (Name, Items); переименование.
- Currencies: список (Name, Items); переименование.
- На каждой вкладке: Add, Delete. Удаление — только неиспользуемых записей (Items = 0), иначе сообщение.
- Переименование в уже существующее имя запрещено (сообщение).
- После закрытия формы главное окно делает Refresh (дерево и список).

**TLookupRepository — дополнить**

- AddCountry / AddPeriod / AddCurrency, Rename…, Delete… (только без ссылок), UpdateCountry (уже есть), счётчики использования (число экземпляров для страны / периода / валюты).

### Не входит в задачу

- Правка шкалы состояний и списка континентов (фиксированы в миграции)
- Объединение дублей (слияние двух стран в одну)
- Массовое назначение континента нескольким странам

### Попутно исправлено (импорт, задача 6)

- Файл .xlsx открывается только на чтение без запрета совместного доступа (fmShareDenyNone) — импорт работает, даже если книга открыта в Excel; если файл открыть нельзя, показывается настоящая причина (Import.Error.Open), а не «это не .xlsx».

### Критерий приёмки

- Страна получает континент и признак Exists; в главном дереве она сразу переезжает в нужный узел.
- Используемую запись удалить нельзя, неиспользуемую — можно; дубли имён не создаются.
- Ветка 9-ui-reference смержена в master.

---

## Задача 10. Панель «Подробности о монете»

### Цель

Под списком монет в главном окне — панель с подробностями текущей записи: место под фото (аверс и реверс), сюжет (Subject), номер uCoin. Колонку Number из списка убрать — номер теперь в панели. Панель задумана расширяемой: позже в ней появятся фото (задачи фото), номер Numista и другие сведения.

### Ветка

10-details-panel от master (после merge задачи 9); по завершении — merge в master. Коммит: «10 - Панель подробностей».

### Где размещать (расчёт)

| | Справа от списка | Под списком (выбрано) |
|---|---|---|
| Ширина списка при окне 1100 px | ≈ 530 px — колонкам нужно ≈ 740 px, горизонтальная прокрутка | ≈ 856 px — все колонки помещаются |
| Высота списка | вся (≈ 25 строк) | ≈ 290 px (≈ 15 строк); в развёрнутом окне на 1080p ≈ 40 строк |
| Фото | только друг под другом, мало места под текст | рядом (аверс | реверс), справа широкое место под длинный Subject |

### Объём работ

**Раскладка главного окна**

- Дерево tvNav — слева на всю высоту (как сейчас).
- Справа — контейнер pnlRight (alClient): список dgItems (alClient), под ним разделитель splDetails (alBottom) и панель pnlDetails (alBottom, высота ≈ 190, меняется мышью; разделитель не даёт сжать панель и список меньше 120 px).

**pnlDetails**

- Слева две рамки фото ≈ 170 × 170 с подписями Obverse / Reverse. До задач фото — серая рамка с текстом «No photo»; рамки — TPanel с TImage внутри, чтобы в задачах фото просто подставить картинку.
- Справа — сведения о текущей записи:
  - заголовок (жирным): «Номинал, год — Страна» (например, «¼ dollar, 1976 — USA»);
  - Period, Currency;
  - Subject — несколько строк с переносом (TLabel WordWrap или ReadOnly TMemo без рамки — по месту);
  - uCoin Number.
- Пары «подпись — значение» оформить так, чтобы новую строку (Numista Number и др.) добавлять одной строкой кода.
- Пустые значения — «—». Нет текущей записи (пустой список) — панель пустая.
- Обновление при смене текущей строки (клавиши, мышь, сортировка, фильтры, F5, Add / Edit / Delete).

**Список**

- Убрать колонку Number (icNumber): из сетки, сортировки и ширин колонок. Поиск по номеру остаётся.

**Тексты**

- Подписи панели — через Tr() / [fmMain] (en / ru / uk).

### Не входит в задачу

- Хранение и показ фото (задачи фото после этой)
- Номер Numista и другие новые поля
- Сохранение высоты панели между запусками
- Скрытие / показ панели из меню

### Критерий приёмки

- Проект собирается в RAD Studio 13 (Win32, Debug и Release) без ошибок и предупреждений.
- Под списком — панель подробностей; высота меняется разделителем; дерево по-прежнему на всю высоту слева.
- Панель показывает данные текущей записи и обновляется при любой смене текущей строки; при пустом списке — пустая.
- Длинный Subject переносится по строкам и не обрезается молча.
- Колонки Number в списке нет; поиск по номеру работает.
- Подписи переключаются языком.
- Ветка 10-details-panel смержена в master.


---

## Общие решения по Numista (задачи 11–13)

- API v3: `https://api.numista.com/v3`. Ключ — в заголовке `Numista-API-Key`.

**Документация Numista API**

| Что | Ссылка |
|---|---|
| Документация (страница для чтения в браузере) | https://en.numista.com/api/doc/index.php |
| Спецификация OpenAPI 3 (все методы, параметры, схемы ответов; на 25.10.2026 — версия 3.36.4) | https://en.numista.com/api/doc/swagger.yaml |
| Пример клиента на Python от Numista | https://en.numista.com/api/doc/numista_api_example.py |

В задачах ниже методы указаны как «раздел документации → метод (operationId в спецификации)»: по operationId метод однозначно находится в swagger.yaml поиском, в документации — в указанном разделе.
- Доступ к своей коллекции — OAuth «client credentials» без браузера: `GET /oauth_token?grant_type=client_credentials&scope=view_collection,edit_collection` → `access_token` (живёт долго, в примере 90 дней), `expires_in`, `user_id`. Дальше — заголовок `Authorization: Bearer <token>`.
- Квота бесплатного ключа — 2000 запросов в месяц; 429 — лимит исчерпан. Программа считает свои запросы за месяц, кэширует то, что можно, и останавливает пакетные операции на 429.
- HTTP и JSON — стоковые `System.Net.HttpClient` (THTTPClient) и `System.JSON`. Таймаут, понятные сообщения об ошибках сети / 401 / 404 / 429.
- Ключ и токен хранятся в CoinsCollection.ini (секция `[Numista]`, ini не попадает в git); в логи и сообщения ключ не выводится.

---

## Задача 11 (Numista-1). Подключение: настройки, токен, справочники Numista

### Цель

Настроить доступ к Numista API и проверить его, расходуя минимум запросов: ключ, токен своей коллекции, кэш списков эмитентов и каталогов.

### Документация

- Authentication — ключ API и OAuth (раздел в начале документации): https://en.numista.com/api/doc/index.php
- OAuth → Get the OAuth access token (`getOAuthToken`, `GET /oauth_token`)
- Catalogue → Get the list of issuers (`getIssuers`, `GET /issuers`)
- Catalogue → Get the list of reference catalogues (`getCatalogues`, `GET /catalogues`)
- Спецификация: https://en.numista.com/api/doc/swagger.yaml

### Ветка

11-numista-connect от master (после merge задачи 10); по завершении — merge в master. Коммит: «11 - Подключение к Numista».

### Объём работ

**u_NumistaClient — TNumistaClient (заготовка из задачи 2)**

- GET / POST с заголовками `Numista-API-Key`, при необходимости `Authorization: Bearer`; разбор JSON; ошибки → исключение с кодом HTTP и текстом из ответа (`error_message`).
- Счётчик запросов за текущий месяц (`[Numista] RequestsMonth`, `RequestsCount` в ini) — растёт на каждом реальном запросе.
- `Authorize()` — client credentials, scope `view_collection,edit_collection`; токен, срок действия и user_id — в ini; повторно запрашивается только по истечении или при 401.
- `Issuers()` — `/issuers` (1 запрос), `Catalogues()` — `/catalogues` (1 запрос); ответы кэшируются в `<каталог exe>\Numista\issuers.json`, `catalogues.json` и повторно не запрашиваются (кнопка «Обновить» — по требованию).

**Окно Numista → Connect / Settings… (fmNumistaSettings)**

- Поле «API key» (маска), кнопка «Check connection» → Authorize → «Connected as user N, token valid until …».
- Счётчик: «Requests this month: N of 2000».
- Кнопка «Refresh Numista lists» (эмитенты, каталоги) и число загруженных записей.
- Меню Numista → Connect / Settings… становится активным.

### Не входит в задачу

- Поиск и сопоставление монет (задача 12), выгрузка (задача 13)
- OAuth «authorization code» (вход другим пользователем через браузер)

### Критерий приёмки

- С правильным ключом «Check connection» показывает user_id и срок токена; с неправильным — понятное сообщение (401).
- Повторная проверка в пределах срока токена не тратит запрос на /oauth_token.
- Списки эмитентов и каталогов загружаются один раз (2 запроса) и берутся из кэша при следующих запусках.
- Счётчик запросов растёт ровно на число сделанных запросов.
- Ветка 11-numista-connect смержена в master.

---

## Задача 12 (Numista-2). Сопоставление монет с типами Numista

### Цель

Связать монеты коллекции с типами (N#) и выпусками Numista, расходуя минимум запросов: точно — по стране и номеру каталога (KM#, Y#, C#), для UC# — по стране, номиналу и году с выбором из вариантов.

### Документация

- Catalogue → Search the catalogue (`searchTypes`, `GET /types`; параметры `issuer`, `catalogue`, `number`, `q`, `year`, `lang`, `count`)
- Catalogue → Get the issues of a type (`getIssues`, `GET /types/{type_id}/issues`; поля выпуска `year`, `gregorian_year`, `mint_letter`)
- Catalogue → Get the list of issuers (`getIssuers`) и reference catalogues (`getCatalogues`) — коды эмитентов и id каталогов (из кэша задачи 11)
- Документация: https://en.numista.com/api/doc/index.php · спецификация: https://en.numista.com/api/doc/swagger.yaml

### Ветка

12-numista-match от master (после merge задачи 11); по завершении — merge в master. Коммит: «12 - Сопоставление с Numista».

### Решения (приняты перед задачей)

- Поиск — через параметры API, а не текстом: `GET /types?issuer=<код страны>&catalogue=<id каталога>&number=<номер>` (например, United States KM# 308 → `issuer=united-states&catalogue=3&number=308`).
- Анализ коллекции без запросов: номера KM# — 1894 монеты, Y# — 287, C# — 13 (все три каталога есть в Numista: KM = 3, Y = 9, C = 8); UC# — 111 (нумерация uCoin, в Numista нет). Страны: 169 из 187 совпадают с эмитентами Numista по названию, остальные — по таблице соответствий в коде или вручную в справочнике стран.
- Выпуск (год) определяется сразу при сопоставлении (+1 запрос, кэшируется).
- Экономия квоты: тест — на нескольких монетах; пакетный режим — с лимитом по умолчанию 10 запросов; каждый ответ кэшируется.

### Объём работ

**Миграция схемы v1 → v2** (автокопия `coins.v1.bak`)

- `countries.numista_issuer` TEXT — код эмитента Numista.
- `coins.numista_type_id` INTEGER, `coins.numista_issue_id` INTEGER.
- `coin_items.numista_item_id` INTEGER — для задачи 13 (чтобы не делать отдельную миграцию).

**Коды стран (без запросов)**

- Для стран без `numista_issuer`: таблица соответствий в коде, иначе точное совпадение названия с эмитентом из кэша `issuers.json` (из одноимённых — дочерний: Austria → `autriche`, а не группа `austria`). Фильтр `issuer` в Numista включает дочерних эмитентов (Germany → `germany` вернул все германские государства), поэтому у стран — конкретный эмитент. Таблица: Germany → `allemagne` (ФРГ), Russia → `russie`, USSR → `ancienne_urss`, Prussia → `prussia_kingdom`, Western Africa (BCEAO) → `bceao`, USA → `united-states`, Congo - DRC → `drc`, Germany - GDR → `ddr`, Eswatini (Swaziland) → `swaziland`, Gambia → `gambie`, Bahamas → `bahamas`, East Timor → `timor_oriental`, Eastern Caribbean → `oeco`, Rhodesia → `rhodesie`, Russian Empire → `russia-empire`, Ceylon → `ceylon_period`, Zaire → `zaire_period`, Lombardy-Venetia → `lombardy_venetia`, Germany - Third Reich → `allemagne-pre1945`, British East Africa → `afrique_de_l_est`).
- Справочник стран: поле «Numista issuer» для ручной правки.

**Кэш запросов**

- Ответы `searchTypes` и `getIssues` — в `Exe\Numista\cache\<md5 адреса>.json`; повторный запрос того же адреса берётся из кэша и не тратит квоту.

**Поиск для текущей монеты (Numista → Find in Numista…)**

1. Номер вида `KM# 308` / `Y# 141` / `C# 12`: каталог по коду из кэша каталогов → `GET /types?issuer=<код>&catalogue=<id>&number=308`. Ничего не найдено (эмитенты Numista иерархичны, монета может быть у «дочернего» эмитента) — повтор без `issuer`.
2. Иначе (UC#, нет номера) — `GET /types?issuer=<код>&q=<номинал>&year=<год>`.
3. Отбор по году монеты по годам типа (`min_year`–`max_year`) из полученного ответа — без запросов; если под год не подошёл ни один тип, остаются все. Ровно один результат — связать сразу; несколько — окно выбора (N#, название, эмитент, годы; «Open in Numista»).
4. `GET /types/{id}/issues` → выпуск: год совпадает и (если в монете указана разновидность) `mint_letter` совпадает с Variety; ровно один подходящий (из нескольких — единственный без `comment`, т. е. обычный тираж, а не «BU set» / «Proof») — сохранить `numista_issue_id`, иначе оставить пустым.
5. Итог: что связано и сколько запросов потрачено («запросов: 2, за месяц 105 из 2000»).

**Пакетное сопоставление (Numista → Match by catalogue number…)**

- Монеты текущего узла дерева / поиска без N# и с номером KM / Y / C.
- Перед запуском — лимит запросов (по умолчанию 10) и подтверждение; кэшированные ответы лимит не расходуют.
- Связывается только однозначный результат (тип + выпуск); остановка на исчерпании лимита и на 429.
- Итог: связано / неоднозначно / не найдено / не хватило лимита; запросов потрачено.

**Отображение**

- Панель подробностей: строка «Numista: N# 12345» — ссылка на страницу типа на Numista.

### Не входит в задачу

- Выгрузка в коллекцию Numista (задача 13)
- Фото из Numista (задачи фото)
- Повторное сопоставление уже связанных монет (только через ручной поиск)

### Критерий приёмки

- Проект собирается в RAD Studio 13 (Win32, Debug и Release) без ошибок и предупреждений.
- Миграция v1 → v2 с автокопией; данные коллекции не меняются.
- Монета с номером KM# / Y# / C# связывается 1–2 запросами (+1 на выпуск); UC# — через выбор из результатов.
- Повторный поиск той же монеты не тратит запросов (кэш).
- Пакетный режим соблюдает лимит и останавливается на 429.
- N# виден в панели подробностей и открывает страницу Numista.
- Проверка — на нескольких монетах (USA KM#, Ukraine KM#, USSR Y#, монета Германии, монета с UC#, монета с C#), без пакетного прогона по всей коллекции.
- Ветка 12-numista-match смержена в master.

---

## Задача 12a. Колонка N# и отметка монет для проверки в Numista

### Цель

В списке монет сразу видно, какие монеты уже связаны с Numista, а для пакетной проверки пользователь сам отмечает нужные монеты флажками — и понимает, какие именно будут проверены.

### Документация

- Используются те же методы, что в задаче 12: Catalogue → Search the catalogue (`searchTypes`, `GET /types`), Get the issues of a type (`getIssues`, `GET /types/{type_id}/issues`)
- Документация: https://en.numista.com/api/doc/index.php · спецификация: https://en.numista.com/api/doc/swagger.yaml

### Ветка

12a-numista-checks от master (после merge задачи 12); по завершении — merge в master. Коммит: «12a - Колонка N# и отметка монет для Numista».

### Объём работ

**Колонка флажка (первая)**

- Узкая колонка с флажком в каждой строке; в заголовке — флажок «отметить все / снять все» (для строк текущего списка, с учётом дерева и поиска).
- Переключение — клик по флажку или клавиша Space на текущей строке; клик по остальной части строки флажок не меняет.
- Отметки хранятся в памяти по id экземпляра (в БД не пишутся, сбрасываются при закрытии программы); сохраняются при сортировке, смене узла дерева, поиске и F5. Удалённый экземпляр из отметок убирается.
- Строка состояния: «Checked: N» (всего отмеченных, включая не видимые в текущем фильтре).

**Колонка N# (вторая, перед Period)**

- Номер типа Numista; пусто — монета не связана. Если тип связан, а выпуск не определён — номер серым.
- Сортировка по колонке: несвязанные — в начале (по возрастанию).

**Контекстное меню списка (правая кнопка)**

- «Auto-link checked (N)…» (Связать отмеченные автоматически) — пакетная проверка отмеченных монет (бывшая команда Match by catalogue number): без вопроса о лимите (монеты выбраны флажками); больше 10 монет — подтверждение с оценкой запросов (≈ 2 на монету) и счётчиком за месяц; не больше 3 запросов на монету; связывается только однозначный результат, остановка на лимите и на 429; итог как раньше. Недоступна, если ничего не отмечено.
- «Link manually…» (Связать вручную; бывшая Link manually) — поиск для текущей монеты с выбором из вариантов (как в задаче 12).
- «Check all» / «Uncheck all» — для строк текущего списка.
- В меню Numista пункт Match by catalogue number заменяется на тот же «Auto-link checked (N)…».

**Что делает проверка отмеченных**

- Экземпляры одной монеты проверяются один раз.
- Пропускаются (без запросов) и отдельно указываются в итоге: уже связанные с Numista; без номера KM# / Y# / C# (UC# и пустой — через Link manually).
- После проверки с монет, которые удалось связать, флажок снимается; неоднозначные, не найденные и не обработанные (лимит) остаются отмеченными — видно, что с ними ещё работать.

**Выбор выпуска вручную (дополнение)**

- Причина: у типа бывает несколько выпусков одного года, различимых только комментарием Numista (например, Romania 2 lei 1924 KM# 47, N# 5973: «Brussels Mint» и «Poissy Mint (thunderbolt mark)»), — программа их не различает, N# остаётся серым.
- Окно выбора выпуска: колонки год, знак двора, тираж, комментарий; по умолчанию — выпуски года монеты, флажок «Show all years» — все; текущий выпуск выделен. Кнопки: «Link» — связать выбранный выпуск; «Open in Numista» — страница типа; «Type only» — оставить связь только с типом; «Cancel».
- Команда «Choose issue…» (контекстное меню и меню Numista) — для монеты, уже связанной с типом; выпуски — из кэша (`getIssues`, `GET /types/{type_id}/issues`), без кэша — 1 запрос.
- «Link manually…»: если после выбора типа выпуск не определён однозначно — сразу окно выбора выпуска (Cancel — связь только с типом).
- «Auto-link checked» окон не открывает (как раньше).
- Поле Var. карточки не меняется; выпуск хранится в `coins.numista_issue_id`.

### Не входит в задачу

- Сохранение отметок между запусками
- Повторное сопоставление уже связанных монет (только через Link manually)
- Выгрузка в коллекцию Numista (задача 13)

### Критерий приёмки

- Проект собирается в RAD Studio 13 (Win32, Debug и Release) без ошибок и предупреждений.
- Флажки ставятся мышью и клавишей Space, флажок в заголовке отмечает / снимает все строки текущего списка; отметки не теряются при сортировке, фильтре и F5.
- Колонка N# показывает номер связанных монет, сортируется.
- «Auto-link checked» проверяет только отмеченные монеты, до 10 монет — без вопросов, больше — с подтверждением; связанные монеты получают N# в списке и теряют флажок.
- Проверка без расхода квоты (кэш / без ключа) + 2–3 монеты пользователем на настоящем API.
- «Choose issue…» для Romania 2 lei 1924 (N# 5973) показывает 2 выпуска; после выбора N# в списке чёрный.
- Ветка 12a-numista-checks смержена в master.

---

## Задача 13 (Numista-3). Выгрузка экземпляров в коллекцию Numista

### Цель

Добавить отмеченные экземпляры, связанные с типами Numista, в свою коллекцию на Numista без дублей; в списке видно, что уже выгружено.

### Документация

- User → Add an item in the user collection (`addCollectedItems`, `POST /users/{user_id}/collected_items`; тело — JSON: `type` (обязательно), `issue`, `quantity`, `grade` (g, vg, f, vf, xf, au, unc), `price` {`value`, `currency` — ISO 4217}, `acquisition_date` (YYYY-MM-DD), `private_comment`, `internal_id`; ответ 201 — добавленный предмет с `id`). Требует OAuth, scope `edit_collection`.
- User → Get the items owned by a user (`getCollectedItems`, `GET /users/{user_id}/collected_items`; вся коллекция одним ответом: `item_count`, `items[]` с `id`, `type`, `issue`, `internal_id`) — проверка дублей. Scope `view_collection`.
- Для справки (не в этой задаче): `getCollectedItem`, `editCollectedItem`, `deleteCollectedItem` (`/users/{user_id}/collected_items/{item_id}`)
- Документация: https://en.numista.com/api/doc/index.php · спецификация: https://en.numista.com/api/doc/swagger.yaml

### Ветка

13-numista-upload от коммита задачи 12a; по завершении — merge в master. Коммит: «13 - Выгрузка в Numista».

### Решения и ограничения

- Один экземпляр — один запрос (API не принимает пачку). В коллекции 2302 экземпляра при квоте 2000 в месяц — выгрузка частями, по отмеченным (как в 12a).
- Экземпляры одной монеты выгружаются отдельными предметами Numista (у них может быть разное состояние / цена), `quantity` = Quantity экземпляра.
- Токен коллекции — `Authorize()` из задачи 11 (действующий токен не запрашивается заново).

### Объём работ

**Схема** — `coin_items.numista_item_id` (есть с задачи 12, схема v2); новых миграций нет.

**Колонка «в коллекции Numista»** — узкая колонка после N#: ✓ — экземпляр выгружен (есть `numista_item_id`); сортируется. В панели подробностей — строка «In Numista collection: #id предмета».

**Команда «Upload checked (N)…»** (контекстное меню и меню Numista; заменяет Upload selected / Upload all)

1. Отмеченные экземпляры делятся на: к выгрузке (есть N#, нет `numista_item_id`); без N# — пропуск; уже выгружены — пропуск.
2. Больше 10 к выгрузке — подтверждение с числом запросов и счётчиком за месяц (как в 12a); больше, чем осталось квоты за месяц, — отказ с сообщением.
3. Токен (`Authorize`, 0–1 запрос) → `GET /users/{id}/collected_items` (1 запрос, без файлового кэша — коллекция меняется): экземпляр, чей Id уже есть в `internal_id`, получает `numista_item_id` без повторной отправки (защита от дублей после сбоя). Монета уже есть в коллекции Numista, добавленная не программой (предмет без нашего `internal_id`) того же типа — экземпляр не отправляется (решение пользователя); если у обоих известен выпуск и выпуски разные — это не дубль.
4. Для остальных — `POST /users/{id}/collected_items`:
   - `type` = N#, `issue` = выпуск (если определён; серый N# — только тип);
   - `quantity` = Quantity;
   - `grade`: G / VG / F / VF / XF / AU / UNC → g / vg / f / vf / xf / au / unc; P, FR, PRF и пусто — без оценки;
   - `price` = My value в UAH (если > 0; Catalog value не отправляется — это оценка uCoin, а не цена покупки);
   - `acquisition_date` = Purchase (если указана);
   - `private_comment` = Comment; Swap (если есть) — дописывается строкой «Swap: …»;
   - `internal_id` = Id экземпляра в программе.
5. Ответ 201 → `numista_item_id`, флажок с экземпляра снимается. Остановка на 429 и на ошибке сети; ошибка 400 по одному экземпляру — в итог, продолжаем.
6. Итог: выгружено / найдено в коллекции по `internal_id` / уже есть в коллекции (добавлены вручную, флажок остаётся) / без N# / уже были выгружены / ошибки (с текстом первой) / не обработано; запросов потрачено.

**Тело запроса POST** — JSON (`application/json`), `TNumistaClient::Post` (новый метод: заголовки ключа и токена, учёт в счётчике запросов, разбор ошибок как у Get).

### Не входит в задачу

- Изменение и удаление предметов на Numista, обратная синхронизация (из Numista в программу); удаление экземпляра в программе не удаляет его на Numista
- Фото экземпляров (задачи фото)
- Коллекции Numista (`collection`), место хранения, для обмена (`for_swap`)

### Критерий приёмки

- Проект собирается в RAD Studio 13 (Win32, Debug и Release) без ошибок и предупреждений.
- Тест пользователем на 2–3 экземплярах: появляются в коллекции на Numista с правильными типом, выпуском, состоянием, количеством, ценой, датой и комментарием; в списке — ✓, флажки сняты.
- Повторная выгрузка тех же экземпляров не отправляет запросов POST; после ручного сброса `numista_item_id` проверка дублей находит их по `internal_id`.
- Остановка на 429 и проверка квоты перед запуском.
- Ветка 13-numista-upload смержена в master.
---

## Общие решения по фото (задачи 14–16)

- Фото хранятся файлами в `<каталог exe>\Photos\`, в БД — только имя файла (таблица `coin_photos`). BLOB в БД не используем.
- Два вида фото: **фото экземпляра** (ваш снимок своей монеты) и **фото типа** монеты (общее для всех экземпляров; позже — загрузка из Numista). Показывается фото экземпляра, а если его нет — фото типа.
- На каждую сторону (аверс / реверс) — не больше одного фото экземпляра и одного фото типа.
- При добавлении фото уменьшается до 1200 px по длинной стороне и сохраняется в JPEG (≈ 150–300 КБ) стоковым TWICImage. Принимаются JPEG, PNG, BMP, GIF, TIFF (WebP — если в Windows есть кодек).

---

## Задача 13a. Индекс редкости из комментария коллекции Numista

### Цель

Индекс редкости Numista (0–100) в API не отдаётся — пользователь вручную пишет его в Private comment предмета своей коллекции на Numista в формате атрибутов `R:9;`. Программа одним запросом читает коллекцию, извлекает индекс и показывает его в списке монет.

### Документация

- User → Get the items owned by a user (`getCollectedItems`, `GET /users/{user_id}/collected_items`; вся коллекция одним ответом, у предмета — `id`, `type`, `issue`, `private_comment`, `internal_id`). OAuth, scope `view_collection`.
- Индекса редкости нет ни в `getType`, ни в `getIssues` (проверено по спецификации).
- Документация: https://en.numista.com/api/doc/index.php · спецификация: https://en.numista.com/api/doc/swagger.yaml

### Ветка

13a-numista-rarity от коммита задачи 13; по завершении — merge в master. Коммит: «13a - Индекс редкости из Numista».

### Формат комментария (атрибуты)

- Комментарий — пары `Код:значение`, разделённые `;`. Пример: `R:9;S:Am___cos /uid124372;C:Куплена на ярмарке`.
- Код — латинские буквы, регистр не важен; пробелы вокруг `:` и `;` игнорируются; значение — до первого `;` (отделяется от кода первым `:`).
- Коды:
  - `R` — индекс редкости Numista, целое 0–100 (вводит пользователь на сайте);
  - `S` — обмен (от кого получена; бывшее поле Swap uCoin);
  - `C` — свободный комментарий; пишется последним и забирает всё до конца строки, включая `;` и `:`.
- Неизвестные коды и куски без `:` — пропускаются (не ошибка); можно добавлять свои коды.
- Уже выгруженные в задаче 13 предметы с комментарием `Swap: …` читаются без ошибок (код `Swap` — неизвестный, пропускается); индекс в них — после добавления `R:9;` на сайте.

### Объём работ

**Выгрузка (задача 13) — новый формат комментария**

- `private_comment` = `S:<Swap>;C:<Comment>` (пустые части не пишутся), вместо `<Comment>` + строка `Swap: …`.

**Миграция схемы v2 → v3** (автокопия `coins.v2.bak`)

- `coins.numista_rarity` INTEGER — индекс редкости (NULL — не известен). Хранится у монеты (редкость — свойство типа).
- Задачи фото (14–16): их миграция становится v5 → v6 (v4, v5 — задачи 13c, 13d).

**Команда «Numista → Read rarity index from Numista»** (также в контекстном меню списка)

1. Токен (`Authorize`, 0–1 запрос) → `GET /users/{id}/collected_items` (1 запрос, без файлового кэша).
2. Предмет Numista сопоставляется с экземпляром программы по `numista_item_id` (выгружен программой), иначе по `internal_id` = Id экземпляра.
3. Для каждой монеты, у которой хотя бы один экземпляр найден в коллекции: индекс = наибольший из `R` её экземпляров; если ни у одного нет `R` — индекс очищается (пользователь убрал его на сайте). Монеты, не найденные в коллекции, не меняются.
4. Итог: предметов в коллекции Numista / сопоставлено с экземплярами / монет с индексом / индекс изменён / очищен; запросов потрачено.

**Отображение**

- Колонка «R» в списке (после ✓): индекс; сортируется (без индекса — в начале по возрастанию).
- Панель подробностей: индекс не показывается (убран в задаче 13c — достаточно колонки).

### Не входит в задачу

- Запись индекса в комментарий на Numista из программы (`editCollectedItem`) — пользователь пишет его на сайте
- Ручной ввод индекса в карточке монеты
- Редкость для монет, не выгруженных в коллекцию Numista

### Критерий приёмки

- Проект собирается в RAD Studio 13 (Win32, Debug и Release) без ошибок и предупреждений.
- Миграция v2 → v3 с автокопией; данные коллекции не меняются.
- Разбор комментария (самопроверка в Debug-сборке на наборе строк): `R:9;S:Am___cos` → R 9, S «Am___cos»; ` r : 12 ; c: a;b:c` → R 12, C «a;b:c»; `Swap: Am___cos`, `7;S:x`, `R:abc`, `R:150`, пустой → нет индекса; `S:x;C:y` строится обратно в тот же текст.
- Тест пользователем: у 1 lek Albania 1996 (comment `R:9;Swap: …`) после команды — 9 в колонке R и в панели; запросов — 1–2. Новая выгрузка пишет комментарий в формате `S:…;C:…`.
- Ветка 13a-numista-rarity смержена в master.

---

## Задача 13b. Импорт из uCoin сохраняет связи с Numista

### Цель

Повторный импорт из uCoin (File → Import, полная замена коллекции) не теряет то, что сделано через Numista: N#, выпуск, индекс редкости монеты и отметку «выгружено» у экземпляров.

### Причина

`TCoinRepository::ReplaceAll` удаляет все `coins` и `coin_items` и создаёт их заново — поля Numista (задачи 12, 13, 13a) пропадают. Случай 26.10.2026: после импорта из 25 связанных монет и 4 выгруженных экземпляров не осталось ничего (восстановлено разово из автокопии `before-import`).

### Документация

- Новых запросов к Numista нет. Для справки: `internal_id` предмета коллекции — `addCollectedItems` / `getCollectedItems` (https://en.numista.com/api/doc/index.php · https://en.numista.com/api/doc/swagger.yaml)

### Ветка

13b-import-keeps-numista от коммита задачи 13a; по завершении — merge в master. Коммит: «13b - Импорт сохраняет связи с Numista».

### Объём работ

**ReplaceAll: перенос полей Numista**

- До удаления — прочитать монеты с `numista_type_id` / `numista_issue_id` / `numista_rarity` по ключу монеты импорта (период, валюта, номинал, год, разновидность, сюжет, номер — тот же ключ, что в ReplaceAll / FindCoin; id справочников импорт не меняет).
- Новая монета с тем же ключом получает эти поля.
- Экземпляры с `numista_item_id` старой монеты переносятся на экземпляры новой монеты с тем же ключом, сопоставление по полям экземпляра: состояние, количество, My value, дата покупки, комментарий, Swap; если у старой монеты один выгруженный экземпляр, а у новой — один экземпляр, переносится и без совпадения полей.
- Всё в той же транзакции; ошибка — откат всего импорта (как сейчас).
- Итог импорта дополняется: «Numista links kept: монет N, выгруженных экземпляров M; lost: K» (lost — монеты / экземпляры, которых в новом файле нет или сопоставление неоднозначно).

**Выгрузка: предметы с устаревшим internal_id**

- После импорта Id экземпляров меняются, `internal_id` предметов на Numista указывает на старые Id. Чтобы такие предметы не считались «добавленными вручную» (и не блокировали выгрузку других экземпляров того же типа), при проверке дублей предмет считается своим и по `id` предмета = `numista_item_id` любого экземпляра программы.
- Старый `internal_id` может совпасть с Id другого экземпляра после импорта. Поэтому сопоставление по `internal_id` (выгрузка и «Read rarity index from Numista») засчитывается, только если тип Numista предмета совпадает с N# монеты экземпляра; предмет, уже связанный по `numista_item_id`, по `internal_id` не сопоставляется.

### Не входит в задачу

- Сохранение Id экземпляров при импорте (обновление `internal_id` на Numista — `editCollectedItem`)
- Частичный импорт (добавление без замены)

### Критерий приёмки

- Проект собирается в RAD Studio 13 (Win32, Debug и Release) без ошибок и предупреждений.
- Повторный импорт того же файла: все N#, выпуски, индексы R и отметки ✓ на месте; итог импорта показывает число сохранённых связей.
- Импорт файла без монеты: её связь не переносится и учтена в «lost».
- Выгрузка экземпляра того же типа, что и предмет с устаревшим internal_id, — не блокируется как «добавлен вручную».
- Ветка 13b-import-keeps-numista смержена в master.

---

## Задача 13c. Тираж выпуска из Numista

### Цель

Тираж (mintage) выпуска монеты из каталога Numista — в колонке списка (сортировка: малотиражные можно поднять наверх) и в панели подробностей. Данные выпусков хранятся в БД и повторно не запрашиваются.

### Документация

- Catalogue → Get the issues of a type (`getIssues`, `GET /types/{type_id}/issues`): у выпуска `id`, `year`, `gregorian_year`, `min_year`/`max_year` (недатированный), `mint_letter`, `marks`, `mintage`, `comment`. Авторизация — API key (без OAuth). Один запрос на тип — сразу все его выпуски.
- Документация: https://en.numista.com/api/doc/index.php · спецификация: https://en.numista.com/api/doc/swagger.yaml

### Ветка

13c-numista-mintage от коммита задачи 13b; по завершении — merge в master. Коммит: «13c - Тираж из Numista».

### Анализ

- Ответы `getIssues` уже кэшируются в `Exe\Numista\cache` (задачи 12, 12a): сейчас там выпуски 31 типа — для связанных монет тираж в основном читается без запросов.
- Тираж есть не у всех выпусков (пример: 5 bani 1958 — только `comment: "Considered Trial Strike"`).

### Объём работ

**Миграция схемы v3 → v4** (автокопия `coins.v3.bak`)

```
numista_issues (
  id          INTEGER PRIMARY KEY,  -- id выпуска Numista
  type_id     INTEGER NOT NULL,     -- id типа Numista
  year        TEXT,                 -- год как на монете; недатированный — "min–max"
  mint_letter TEXT,
  mintage     INTEGER,              -- NULL — неизвестен
  comment     TEXT,
  updated_at  TEXT NOT NULL         -- дата получения, yyyy-mm-dd
)
INDEX ix_numista_issues_type ON numista_issues (type_id)
```

- Монета ссылается на выпуск существующим `coins.numista_issue_id` (без внешнего ключа: выпуск может быть ещё не загружен).
- Задачи фото (14–16): их миграция становится v5 → v6.

**Сохранение выпусков**

- Любой полученный ответ `getIssues` (автосвязь — задача 12, выбор выпуска — задача 12a, новая команда) сохраняется в `numista_issues`: все выпуски типа, вставка или обновление по `id`.

**Команда «Numista → Update catalogue data»** (также в контекстном меню списка)

1. Типы для обработки — различные `numista_type_id` монет, у которых выбран выпуск, а его нет в `numista_issues`.
2. Для каждого типа — `getIssues` через кэш (ответ из кэша квоту не тратит).
3. Квота: до начала — число типов без кэша; не хватает — сообщение (как в выгрузке, задача 13); больше 10 запросов — подтверждение.
4. Прогресс в строке состояния; сеть / 401 / 429 — остановка, уже полученное сохранено.
5. Итог: типов обработано (из них из кэша), выпусков сохранено, монет с тиражом, монет без тиража у Numista; запросов потрачено.
- Повторный запуск обрабатывает только новые связи.

**Отображение**

- Колонка «Тираж» / «Mintage» после «Rarity»: число с разделителями тысяч (`39 800 000`); «н/д» / «n/a» — выпуск загружен, но у Numista тиража нет; пусто — выпуск не загружен. Сортировка: пусто < н/д < тираж.
- Панель подробностей: «Примечание выпуска» (`comment`); тираж и индекс редкости в панели не показываются — они есть в таблице.

### Не входит в задачу

- Характеристики типа (`getType`) — задача 13d
- Тираж монет без выбранного выпуска (связан только тип) — колонка пуста
- Цены (`getPrices`)
- Принудительное обновление уже загруженных данных

### Критерий приёмки

- Проект собирается в RAD Studio 13 (Win32, Debug и Release) без ошибок и предупреждений.
- Миграция v3 → v4 с автокопией; данные коллекции не меняются.
- Команда на текущей базе: тираж появляется у монет с выпуском; запросы тратятся только на типы без кэша; повторный запуск — 0 запросов.
- 5 bani 1956 (Румыния, KM# 83.2) — тираж 39 800 000.
- Сортировка по колонке «Тираж» в обе стороны.
- Ветка 13c-numista-mintage смержена в master.

---

## Задача 13e. Меню Numista: одна монета / отмеченные

### Цель

В контекстном меню списка сейчас перемешаны команды для выделенной монеты, для отмеченных флажками и для всей коллекции: часть пунктов активна, хотя к выделенной монете отношения не имеет, и кажется, что «не работает». Меню делится на две части — «эта монета» и «отмеченные»; пункт активен, только если применим. «Отметить все / Снять все» переезжают в отдельное меню на ячейке флажка в заголовке. Для одной монеты добавляется обновление данных каталога мимо кэша.

### Документация

- Catalogue → Get the issues of a type (`getIssues`, `GET /types/{type_id}/issues`) — обновление без кэша (задача 13c).
- User → Get the items owned by a user (`getCollectedItems`, `GET /users/{user_id}/collected_items`) — индекс редкости (задача 13a); OAuth, scope `view_collection`.
- User → Add an item to the collection (`addCollectedItems`, `POST /users/{user_id}/collected_items`) — выгрузка (задача 13).
- Catalogue → Search the catalogue (`searchTypes`, `GET /types`) — связывание (задача 12).
- Документация: https://en.numista.com/api/doc/index.php · спецификация: https://en.numista.com/api/doc/swagger.yaml

### Ветка

13e-numista-menus от коммита задачи 13c; по завершении — merge в master. Выполняется перед 13d. Коммит: «13e - Меню Numista: одна монета / отмеченные».

### Объём работ

**Меню заголовка (правый щелчок по ячейке флажка в заголовке)**

- Отдельное меню: «Отметить все в списке», «Снять отметки в списке», «Снять все отметки (N)» (во всей коллекции), разделитель, «Показать отмеченные (N)».
- Правый щелчок по другим ячейкам заголовка — меню нет; по строке монеты — основное меню.
- Из основного меню эти пункты убираются.

**Основное контекстное меню и главное меню Numista — одинаковая структура**

```
1 lek, 1996 — Albania                    (подпись, неактивна)
  Связать вручную...                     есть выделенная монета
  Выбрать выпуск...                      у монеты есть N#
  Выгрузить в Numista                    есть N# и нет ✓
  Прочитать индекс редкости              есть ✓
  Обновить данные каталога (без кэша)    есть N#
──────────
Отмеченные: 12                           (подпись, неактивна)
  Автосвязь                              среди отмеченных есть без N# (номер KM / Y / C проверяет сама команда)
  Выгрузить                              есть отмеченные с N# без ✓
  Прочитать индекс редкости              есть отмеченные с ✓
  Обновить данные каталога               есть отмеченные с выпуском без данных каталога
```

- В главном меню Numista сверху остаётся «Подключение / настройки».
- Подписи частей обновляются при открытии меню (название монеты, число отмеченных); ничего не отмечено — вторая часть неактивна.
- Команды для одной монеты и для отмеченных — разные TAction (у каждой своё условие активности).

**Команды для одной монеты (новые)**

- «Выгрузить в Numista» — та же выгрузка (задача 13), но для экземпляра выделенной строки; проверка дублей — как в 13 / 13b.
- «Прочитать индекс редкости» — `getCollectedItems` (1 запрос + токен), индекс применяется только к выделенной монете.
- «Обновить данные каталога (без кэша)» — `getIssues` типа монеты мимо кэша (1 запрос); ответ перезаписывает кэш и `numista_issues`. Для случая, когда на Numista данные изменились (например, добавили тираж). Итог: тираж до / после.

**Массовые команды — по отмеченным (изменение поведения)**

- «Прочитать индекс редкости» и «Обновить данные каталога» работают по отмеченным монетам, а не по всей коллекции. Вся коллекция — «Отметить все» в меню заголовка, затем команда.
- Индекс по-прежнему читается одним запросом на всю коллекцию Numista, применяется к отмеченным; выгрузка и автосвязь — без изменений.

**Отметки вне текущего списка** (отметки хранятся по всей коллекции, а видна и снимается только текущая страна)

- Узел дерева «Отмеченные (N)» — после «Все»: отмеченные экземпляры из любых стран; счётчик обновляется при каждой отметке. Снятая в этом узле отметка не убирает строку до повторного выбора узла.
- «Снять все отметки (N)» — со всей коллекции; «Показать отмеченные (N)» — переход на узел «Отмеченные».
- Строка состояния и подпись части «Отмеченные» в меню Numista: «Отмечено: 14 (вне списка: 3)», если часть отметок не видна в текущем списке.

### Не входит в задачу

- Массовое обновление данных каталога без кэша
- Новые данные из Numista (характеристики типа — задача 13d)
- Изменение панели инструментов

### Критерий приёмки

- Проект собирается в RAD Studio 13 (Win32, Debug и Release) без ошибок и предупреждений.
- Правый щелчок по ячейке флажка в заголовке — меню «Отметить / снять в списке, снять все, показать отмеченные»; по строке — основное меню без этих пунктов.
- Отмечены 3 монеты Беларуси и 11 Хорватии, показана Хорватия: в строке состояния «Отмечено: 14 (вне списка: 3)»; «Снять все отметки (14)» снимает все; «Отмеченные» в дереве показывает все 14.
- Монета без N#: в части «эта монета» активна только «Связать вручную...».
- 1 lek 1996 (N# 6530, ✓): активны все пункты части «эта монета»; «Обновить данные каталога (без кэша)» тратит 1 запрос, тираж — как на Numista.
- Ничего не отмечено — часть «Отмеченные» неактивна; отмечены только монеты Румынии — индекс и данные каталога меняются только у них.
- Главное меню Numista устроено так же, как контекстное.
- Ветка 13e-numista-menus смержена в master.

---

## Задача 13d. Характеристики типа из Numista

### Цель

Характеристики типа монеты из каталога Numista (металл, вес, размеры, правитель, демонетизация и т. д.) — в панели подробностей; металл — ещё и колонкой списка. Данные хранятся в БД.

### Документация

- Catalogue → Get details about a type (`getType`, `GET /types/{type_id}`). Авторизация — API key. Параметр `lang`: только `en`, `es`, `fr` — значения будут на английском.
- Документация: https://en.numista.com/api/doc/index.php · спецификация: https://en.numista.com/api/doc/swagger.yaml

### Ветка

13d-numista-type-details от коммита задачи 13e; по завершении — merge в master. Коммит: «13d - Характеристики типа из Numista».

### Какие поля берём (анализ ответа getType)

| Поле Numista | Зачем |
|---|---|
| `composition.text` | металл и проба (серебро .925, биметалл) — главное после тиража |
| `weight`, `size`, `size2`, `thickness`, `shape` | физические параметры; из uCoin есть только диаметр |
| `demonetization.is_demonetized`, `demonetization_date` | в обращении монета или нет, с какой даты |
| `ruler[].name` | правитель / период |
| `series`, `commemorated_topic` | серия и памятное событие |
| `min_year`, `max_year` | годы чеканки типа |
| `mints[].name` | монетные дворы |
| `object_type.name` | категория (обиходная, памятная, …) |
| `technique.text` | техника чеканки |

Не берём: `obverse` / `reverse` / `edge` (описания, гравёры, изображения — к задачам фото), `references` (номера по каталогам — есть свои), `tags`, `related_types`, `comments` (HTML), `orientation`.

### Объём работ

**Миграция схемы v4 → v5** (автокопия `coins.v4.bak`)

```
numista_types (
  id                  INTEGER PRIMARY KEY,  -- id типа Numista
  title               TEXT,
  object_type         TEXT,
  min_year            INTEGER,
  max_year            INTEGER,
  composition         TEXT,
  technique           TEXT,
  weight              REAL,
  size                REAL,
  size2               REAL,
  thickness           REAL,
  shape               TEXT,
  is_demonetized      INTEGER,              -- NULL — неизвестно, 0 / 1
  demonetization_date TEXT,
  rulers              TEXT,                 -- имена через "; " (только для показа)
  series              TEXT,
  commemorated_topic  TEXT,
  mints               TEXT,                 -- имена через "; " (только для показа)
  updated_at          TEXT NOT NULL
)
```

- Монета ссылается на тип существующим `coins.numista_type_id`.
- Задачи фото (14–16): их миграция становится v5 → v6.

**Команды «Обновить данные каталога» (задачи 13c, 13e)**

- Для отмеченных: дополнительно типы монет с N#, которых нет в `numista_types`, — `getType` через кэш. Новый тип стоит до 2 запросов (`getType` + `getIssues`); учёт квоты и подтверждение — как в 13c. Итог дополняется: типов с характеристиками сохранено.
- Для одной монеты (без кэша): `getIssues` и `getType` мимо кэша — 2 запроса.
- «Связать вручную» сразу загружает и характеристики типа (`getType`, +1 запрос); ошибка — примечание в итоге, связь сохраняется. Автосвязь отмеченных `getType` не делает (характеристики — массовой командой).

**Отображение**

- Колонка «Металл» / «Composition» после «Тираж» (120 px, форма шире на столько же); сортировка по тексту.
- Панель подробностей — две колонки. Первая (всегда, «—» если пусто): Период, Валюта, Правитель, Сюжет, Номер uCoin, Numista, В коллекции Numista, Примечание выпуска. Вторая (пустые не показываются): Вес (г), Размер × толщина (мм), Форма, Техника, Серия, Памятная тема, Годы чеканки типа, Монетные дворы, Категория, «Демонетизирована: да, с 2002-01-01» / «нет». Металл в панели не показывается — он в таблице. Узкая панель — одна колонка.

**Исправление выгрузки (задача 13)**

- Экземпляр, который уже есть в коллекции Numista, добавленный на сайте вручную (тот же тип и выпуск), не отправляется, а связывается с найденным предметом: `numista_item_id` = его id, в списке появляется ✓. Один предмет сайта связывается не больше чем с одним экземпляром; сначала — с тем же выпуском.

### Не входит в задачу

- Перевод значений на русский / украинский (Numista отдаёт только en / es / fr)
- Изображения и описания сторон — задачи фото
- Цены (`getPrices`)
- Сверка диаметра uCoin с размером Numista

### Критерий приёмки

- Проект собирается в RAD Studio 13 (Win32, Debug и Release) без ошибок и предупреждений.
- Миграция v4 → v5 с автокопией; данные коллекции не меняются.
- Команда на текущей базе: характеристики у всех связанных типов; запросов — не больше 2 на новый тип; повторный запуск — 0 запросов.
- 1 lek Albania 1996: металл, вес, размер, форма и правитель (если есть на Numista) в панели; металл — в колонке.
- Ветка 13d-numista-type-details смержена в master.

---

## Задача 14 (Фото-1). Хранение фото: схема v6, папка Photos, репозиторий

### Цель

Инфраструктура фото без интерфейса: таблица в БД (миграция схемы v5 → v6; v3–v5 — задачи 13a, 13c, 13d), папка с файлами, репозиторий для добавления, получения и удаления фото.

### Ветка

14-photos-storage от коммита задачи 13d; по завершении — merge в master. Коммит: «14 - Хранение фото».

### Объём работ

**Миграция v5 → v6 (u_Database, CurrentSchemaVersion = 6)**

```
coin_photos (
  id         INTEGER PRIMARY KEY,
  id_coin    INTEGER REFERENCES coins(id) ON DELETE CASCADE,       -- фото типа
  id_item    INTEGER REFERENCES coin_items(id) ON DELETE CASCADE,  -- фото экземпляра
  side       TEXT NOT NULL CHECK (side IN ('obverse', 'reverse')),
  file_name  TEXT NOT NULL,                                        -- имя файла в папке Photos
  source     TEXT NOT NULL DEFAULT 'file',                         -- file / numista
  added_at   TEXT NOT NULL,                                        -- 'yyyy-mm-dd hh:nn:ss'
  CHECK ((id_coin IS NULL) <> (id_item IS NULL))                   -- ровно один владелец
)
UNIQUE INDEX ux_coin_photos_item ON coin_photos (id_item, side) WHERE id_item IS NOT NULL
UNIQUE INDEX ux_coin_photos_coin ON coin_photos (id_coin, side) WHERE id_coin IS NOT NULL
```

- Ровно одна ссылка (на экземпляр или на тип) — без дублирования id_coin у фото экземпляра (3НФ).
- Перед миграцией существующей БД — автокопия `coins.v5.bak` (механизм задачи 3).

**Папка фото (u_AppConfig)**

- `[Photos] Path` в CoinsCollection.ini, по умолчанию `<каталог exe>\Photos\`; создаётся при первом добавлении фото.
- Имена файлов: `item_<id>_obverse_<yyyymmddhhnnsszzz>.jpg`, `coin_<id>_reverse_<…>.jpg` — с уникальным суффиксом: после импорта Id меняются, перенесённые фото сохраняют прежние имена, и простое `item_<id>_obverse.jpg` могло бы совпасть с фото другой монеты. При замене фото старый файл удаляется.
- .gitignore: `Exe/Photos/`.

**u_PhotoRepository — TPhotoRepository (новый модуль)**

- `SetItemPhoto(itemId, side, sourceFile)` / `SetCoinPhoto(coinId, side, sourceFile)`: загрузить изображение (TWICImage), уменьшить до 1200 px по длинной стороне, сохранить JPEG в папку Photos, записать / заменить строку в coin_photos. Не картинка — исключение с понятным текстом.
- `SetItemPhoto(..., TGraphic*)` — то же из картинки в памяти (для вставки из буфера обмена в задаче 15).
- `RemoveItemPhoto(itemId, side)` / `RemoveCoinPhoto(coinId, side)` — строка и файл.
- `PhotoFile(itemId, coinId, side, &isTypePhoto)` — полный путь показываемого фото: фото экземпляра, иначе фото типа, иначе пусто.
- Файл, на который ссылается строка, но которого нет на диске, — считается «нет фото» (без ошибок).

**Удаление монет и импорт**

- TCoinRepository::Delete: после удаления экземпляра (и монеты без экземпляров) удалить их файлы фото (строки уходят каскадом).
- Импорт (ReplaceAll) переносит фото так же, как связи Numista (задача 13b): фото типа — на монету с тем же ключом, фото экземпляра — на экземпляр с теми же полями (или на единственный экземпляр монеты). Решение владельца 26.10.2026 — вместо отвязки всех фото.
- Фото без пары (монеты / экземпляра нет в новом файле или сопоставление неоднозначно): строки удаляются, файлы переносятся в `Photos\_before-import-<дата-время>\` (можно восстановить вручную).
- В подтверждении импорта — «Фото в коллекции: N (останутся у тех же монет и экземпляров)»; в итоге — фото сохранено / без пары.

### Не входит в задачу

- Интерфейс добавления и просмотра фото (задачи 15, 16)
- Загрузка фото из Numista
- Несколько фото на сторону, фото «прочее» (гурт, этикетка слаба)

### Критерий приёмки

- Проект собирается в RAD Studio 13 (Win32, Debug и Release) без ошибок и предупреждений.
- Существующая БД версии 5 обновляется до версии 6 с автокопией `coins.v5.bak`; новая БД создаётся сразу версии 6; данные коллекции не меняются.
- Ограничения таблицы работают: нельзя два фото одной стороны у одного владельца, нельзя строку без владельца или с двумя владельцами.
- Добавление фото из файла уменьшает его до ≤ 1200 px и пишет JPEG в Photos; замена и удаление убирают старый файл.
- Удаление экземпляра удаляет его фото (строки и файлы); повторный импорт того же файла сохраняет все фото, фото монет, которых нет в файле, — в `_before-import-…`.
- Ветка 14-photos-storage смержена в master.

---

## Задача 15 (Фото-2). Фото в карточке монеты

### Цель

Добавлять, заменять и удалять фото аверса и реверса прямо в карточке монеты.

### Ветка

15-photos-card от коммита задачи 14; по завершении — merge в master. Коммит: «15 - Фото в карточке».

### Объём работ

- Карточка fmCoinEdit расширяется вправо: блок «Photo» с двумя рамками (аверс, реверс, ≈ 160 × 160).
- У каждой рамки: «Load…» (TOpenPictureDialog), «Paste» (картинка из буфера обмена), «Remove»; перетаскивание файла из Проводника на рамку.
- В рамке — фото экземпляра; если его нет, но есть фото типа — оно с пометкой «coin type photo».
- Флажок «Save as coin type photo (for all items of this coin)» — куда сохранять добавленное фото: к экземпляру (по умолчанию) или к типу.
- Изменения применяются по OK (для новой записи — после её сохранения, когда есть Id); Cancel — ничего не меняется. Новые изображения до OK хранятся в памяти (`TPhotoEdits`), временных файлов нет; карточка только собирает изменения, применяет их главное окно после сохранения записи.
- «Удалить» действует на выбранного флажком владельца: новое (не сохранённое) фото — отменяется, сохранённое — удаляется по OK. Активна, только если у владельца есть фото.
- Ошибка записи фото после сохранения записи — сообщение «Экземпляр сохранён, но фото не сохранены».
- Тексты — en / ru / uk.

### Не входит в задачу

- Фото в главном окне и окно просмотра (задача 16)
- Обрезка, поворот, редактирование изображения

### Критерий приёмки

- Фото добавляются из файла, буфера и перетаскиванием; заменяются и удаляются; Cancel ничего не меняет.
- Фото типа видно у всех экземпляров монеты, пока у экземпляра нет своего.
- Ветка 15-photos-card смержена в master.

---

## Задача 15a. Поиск в Numista: исторические эмитенты

### Цель

Монеты исторических государств находятся по номеру KM / Y / C, даже если у Numista они числятся не у эмитента страны из uCoin. Пример: Poland, 2 silver grosze, 1766, KM# 184 — у Numista эмитент «Polish–Lithuanian Commonwealth» (`pologne-lituanie`), отдельная ветка, не «Poland».

### Причина (анализ 26.10.2026)

- `issuer=pologne` + KM# 184 → 0 результатов.
- Запасной поиск без эмитента → 118 монет с KM# 184 со всего мира; программа читает одну страницу (50, по алфавиту стран — до Польши не доходит) и отбрасывает эмитентов вне ветки страны (`pologne-lituanie` — свой корень, не `poland_section`).

### Документация

- Catalogue → Search the catalogue (`searchTypes`, `GET /types`): параметры `issuer`, `catalogue`, `number`, `date` (год по григорианскому календарю), `count`; у результата — `issuer.code`, `issuer.name`.
- Документация: https://en.numista.com/api/doc/index.php · спецификация: https://en.numista.com/api/doc/swagger.yaml

### Ветка

15a-numista-historical-issuers от коммита задачи 15; по завершении — merge в master. Коммит: «15a - Поиск в Numista: исторические эмитенты».

### Объём работ

**Миграция схемы v6 → v7** (автокопия `coins.v6.bak`)

- `periods.numista_issuer TEXT` — эмитент Numista периода (NULL — как у страны).

**Правила поиска по номеру KM / Y / C (TNumistaMatcher::Search)**

1. Эмитент периода (если запомнен), иначе страны + каталог + номер — как сейчас.
2. Пусто → каталог + номер + `date=<год монеты>` без эмитента (монета без года — без `date`, как сейчас).
3. Результаты из ветки эмитента страны / периода — как сейчас. Таких нет, но есть другие → они не отбрасываются, а помечаются «другой эмитент».
4. Поиск по номиналу (UC#, без номера) — без изменений.

**Связать вручную**

- Результат с пометкой «другой эмитент» — всегда через окно выбора (даже один), в окне видно название эмитента.
- Выбран тип, эмитент которого не входит в ветку эмитента страны, — запоминается у периода монеты (`periods.numista_issuer`); итог: «Эмитент Numista «…» запомнен для периода «…»».

**Автосвязь отмеченных**

- Единственный результат с пометкой «другой эмитент» не связывается; итог: «Другой эмитент — свяжите вручную: N».
- Эмитент периода (п. 1) используется так же, как при ручной связи.

**Справочник периодов**

- Не входит: правка `numista_issuer` периода в форме Reference (пока только автоматически).

### Не входит в задачу

- Чтение следующих страниц результатов (с фильтром по году не нужно)
- Сравнение названий номиналов (поиск UC# / без номера)
- Правка эмитента периода вручную

### Критерий приёмки

- Проект собирается в RAD Studio 13 (Win32, Debug и Release) без ошибок и предупреждений.
- Миграция v6 → v7 с автокопией; данные коллекции не меняются.
- Poland, 2 silver grosze, 1766, KM# 184: «Связать вручную» показывает окно выбора с эмитентом «Polish–Lithuanian Commonwealth»; после выбора эмитент запомнен для периода «Stanisław August Poniatowski».
- Затем 1 grosz 1768 KM# 177 (тот же период) находится автосвязью сразу (шаг 1).
- Автосвязь не связывает монету с единственным результатом другого эмитента.
- Ветка 15a-numista-historical-issuers смержена в master.

---

## Задача 15b. Фраза поиска Numista

### Цель

Монеты, которые не находятся по номеру каталога или находятся «не те» (пример: Poland, 1 ort 1623 — шесть чужих вариантов), ищутся по фразе, как на сайте Numista («Ort koronny - Sigismund III Vasa 1623»). Фраза строится автоматически, пользователь может её исправить в карточке монеты и прямо в окне выбора типа.

### Документация

- Catalogue → Search the catalogue (`searchTypes`, `GET /types?q=…`).
- Документация: https://en.numista.com/api/doc/index.php · спецификация: https://en.numista.com/api/doc/swagger.yaml

### Ветка

15b-numista-search-phrase от коммита задачи 17a; по завершении — merge в master. Коммит: «15b - Фраза поиска Numista».

### Объём работ

**Миграция схемы v8 → v9** (автокопия `coins.v8.bak`)

- `coins.numista_query TEXT` — своя фраза поиска (NULL — автофраза). Импорт переносит её, как связи Numista (задача 13b).

**Автофраза** — номинал, период, год: `1 ort Sigismund III 1623` (без страны и эмитента).

**Карточка монеты** — поле «Numista search / Пошук Numista» в блоке Coin: пустое — автофраза серой подсказкой (обновляется при правке номинала, периода, года); своя фраза — общая для всех экземпляров монеты.

**Связать вручную**

1. Своя фраза — поиск только по ней.
2. Иначе — как раньше (номер KM / Y / C, затем с годом); ничего — поиск по автофразе (результаты — только с подтверждением).
3. Окно выбора открывается всегда, кроме единственного точного результата — в том числе при пустом списке («Nothing found…»).

**Окно Choose Numista type**

- Поле «Search phrase / Фраза пошуку» и кнопка «Search / Пошук» (Enter в поле — поиск): новый поиск — 1 запрос, ответ кэшируется.
- Link — фраза, если её меняли, сохраняется у монеты (совпала с автофразой — очищается).

**Автосвязь**

- Монеты со своей фразой — поиск по ней (и без номера KM / Y / C); единственный результат связывается.
- Автофраза в автосвязи не используется (лишние запросы, неточные результаты).

### Не входит в задачу

- «Умная» автофраза (словарь названий номиналов uCoin → Numista)
- Фильтр результатов фразы по стране / году

### Критерий приёмки

- Проект собирается в RAD Studio 13 (Win32, Debug и Release) без ошибок и предупреждений.
- Миграция v8 → v9 с автокопией; данные коллекции не меняются.
- Poland, 1 ort 1623: в окне выбора фраза меняется на «Ort koronny - Sigismund III Vasa 1623», Search — нужный тип в списке; после Link фраза видна в карточке монеты.
- Монета без результатов — окно выбора с пустым списком и полем фразы.
- Ветка 15b-numista-search-phrase смержена в master.

---

## Задача 16 (Фото-3). Фото в панели подробностей и окно просмотра

### Цель

Показывать фото текущей монеты в панели подробностей главного окна и открывать их крупно.

### Ветка

16-photos-view от коммита задачи 15a; по завершении — merge в master. Коммит: «16 - Просмотр фото».

### Объём работ

- Рамки «Obverse / Reverse» панели подробностей (задача 10) показывают фото текущей записи (экземпляра, иначе типа — с пометкой «coin type photo»); нет фото — «No photo».
- Двойной клик по фото — окно просмотра fmPhotoView: крупное изображение «по размеру окна», колесо мыши — масштаб, переключение аверс / реверс, Esc — закрыть.
- Фото грузится при смене записи; ошибка чтения файла — «No photo», без сообщений.
- Пометка фото типа — в подписи рамки: «Аверс (фото типа)».
- Окно просмотра: кнопки «Аверс / Реверс / По размеру окна», перетаскивание — сдвиг увеличенного фото, ←/→/пробел — другая сторона, 0 / Home — по размеру окна; маленькое фото не увеличивается «по размеру окна».
- Тексты — en / ru / uk.

### Не входит в задачу

- Миниатюры в списке монет
- Слайд-шоу, печать

### Критерий приёмки

- При переходе по списку фото в панели меняются без заметной задержки.
- Окно просмотра открывается по двойному клику, масштабирует и переключает стороны.
- Ветка 16-photos-view смержена в master.

---

## Задача 17 (Фото-4). Фото типа из Numista — подготовка (загрузка отложена)

### Цель

Подготовить хранение для фото типа из каталога Numista. Автоматическая загрузка изображений отложена: сайт Numista отвечает 403 программам (защита от ботов), обходить её нельзя. Вопрос об условиях использования изображений клиентами API — в письме в Numista (26.10.2026).

### Документация

- Catalogue → Get details about a type (`getType`, `GET /types/{type_id}`): `obverse.picture`, `reverse.picture`, `obverse.picture_copyright`, `reverse.picture_copyright`.
- Документация: https://en.numista.com/api/doc/index.php · спецификация: https://en.numista.com/api/doc/swagger.yaml

### Ветка

17-photos-numista от коммита задачи 16; по завершении — merge в master. Коммит: «17 - Подготовка фото типа из Numista».

### Объём работ

**Миграция схемы v7 → v8** (автокопия `coins.v7.bak`)

- `coin_photos.copyright TEXT` — автор фото (для фото Numista).
- `numista_types`: `obverse_picture`, `reverse_picture`, `obverse_copyright`, `reverse_copyright` (TEXT), `pictures_known INTEGER NOT NULL DEFAULT 0` — ссылки на изображения из getType и признак, что они прочитаны.

**Сохранение и показ**

- getType (ручная связь, «Обновить данные каталога») сохраняет ссылки и авторов изображений.
- Импорт (задача 14) переносит и автора фото.
- Окно просмотра (задача 16): у фото с автором — строка «Фото: <автор> / Numista».

**Фото вручную (уже работает, задача 15)**

- Страница типа на Numista (ссылка N# в панели) → в браузере «Копировать изображение» → карточка монеты → «Вставить» с флажком «Сохранить как фото типа».

### Не входит в задачу

- Автоматическая загрузка изображений с сайта Numista — до ответа Numista об условиях
- Обход защиты сайта (подмена клиента под браузер) — не делается

### Критерий приёмки

- Проект собирается в RAD Studio 13 (Win32, Debug и Release) без ошибок и предупреждений.
- Миграция v7 → v8 с автокопией; данные коллекции и фото не меняются.
- После ручной связи у типа в `numista_types` сохранены ссылки на изображения.
- Ветка 17-photos-numista смержена в master.

---

## Задача 17b. Загрузка фото типа из Numista

### Цель

Изображения аверса и реверса из каталога Numista сохраняются как фото типа монеты. Numista внёс подпись программы `CoinsCollection/` в белый список (письмо основателя Numista, 28.10.2026) — загрузка, отложенная в задаче 17, включается.

### Документация

- Catalogue → Get details about a type (`getType`, `GET /types/{type_id}`): `obverse.picture`, `reverse.picture`, `*.picture_copyright`.
- Изображения — файлы сайта `https://en.numista.com/catalogue/photos/...`, не запросы к API (квоту не тратят).
- Документация: https://en.numista.com/api/doc/index.php · спецификация: https://en.numista.com/api/doc/swagger.yaml

### Ветка

17b-numista-photo-download от коммита задачи 15b; по завершении — merge в master. Коммит: «17b - Загрузка фото типа из Numista».

### Объём работ

- `TNumistaClient::DownloadImage`: только `https://…numista.com/…`, подпись `CoinsCollection/<версия> (uCoin to Numista migration tool)` (как у запросов к API); под браузер не маскируется.
- Фото типа (`source = 'numista'`, автор — `copyright`, схема v8 из задачи 17), уменьшение до 1200 px.
- Своё фото типа (`source = 'file'`) не заменяется; фото экземпляра и так показывается первым.
- «Связать вручную» — после getType: стороны без фото типа.
- «Обновить данные каталога» (отмеченные) — монеты, у которых у Numista есть изображение стороны, а фото нет (или ссылки ещё не прочитаны — getType из кэша).
- «Обновить данные каталога (без кэша)» (одна монета) — недостающие и загруженные раньше из Numista — заново.
- Автосвязь — не загружает.
- Итог команд: «Coin type photos from Numista loaded: N», «Photos not loaded: N».

### Не входит в задачу

- Фото выпусков; своя кнопка «скачать фото» в карточке
- Удалённое пользователем фото Numista не «запоминается»: массовая команда скачает его снова

### Критерий приёмки

- Проект собирается в RAD Studio 13 (Win32, Debug и Release) без ошибок и предупреждений.
- «Связать вручную» на монете без фото — фото аверса / реверса в панели с пометкой «coin type», в окне просмотра — «Photo: <автор> / Numista».
- Массовое «Обновить данные каталога» на связанных монетах догружает фото без запросов к API (getType из кэша).
- Своё фото типа не заменяется.
- Ветка 17b-numista-photo-download смержена в master.

---

## Задача 17c. Автосвязь: характеристики и фото сразу (флажок)

### Цель

Автосвязь по желанию сразу загружает характеристики типа (getType) и фото типа — без отдельного запуска «Обновить данные каталога». Запросов столько же (getType — 1 на тип, фото квоту не тратят), команд — на одну меньше; флажок позволяет отложить это при нехватке квоты.

### Документация

- Catalogue → Get details about a type (`getType`, `GET /types/{type_id}`) — характеристики и ссылки на изображения (задачи 13d, 17b).
- Документация: https://en.numista.com/api/doc/index.php · спецификация: https://en.numista.com/api/doc/swagger.yaml

### Ветка

17c-autolink-details от коммита задачи 17b; по завершении — merge в master. Коммит: «17c - Автосвязь: характеристики и фото».

### Объём работ

- Подтверждение автосвязи — всегда (не только при > 10 монетах), окно Windows TaskDialog с флажком **«Also load type details and photos (+1 request per coin)» / «Також завантажити характеристики й фото (+1 запит на монету)»**; оценка запросов в тексте учитывает флажок.
- Состояние флажка запоминается в ini (`[Numista] AutoLinkDetails`, по умолчанию — включён).
- Флажок включён: для каждой связанной монеты — getType (с кэшем) → характеристики типа и фото типа (как «Обновить данные каталога», задача 17b). Ошибка getType / фото — счётчик в итоге, связь сохраняется.
- Итог автосвязи дополняется: «Type details loaded: N», «Coin type photos loaded: N», «Photos not loaded: N».
- Бюджет запросов автосвязи — +1 на монету при включённом флажке.

### Не входит в задачу

- Флажок в «Связать вручную» (там getType и фото — всегда, задачи 13d, 17b)

### Критерий приёмки

- Проект собирается в RAD Studio 13 (Win32, Debug и Release) без ошибок и предупреждений.
- Автосвязь с флажком: у связанных монет сразу металл в списке и фото в панели; без флажка — как раньше.
- Флажок запоминается между запусками.
- Ветка 17c-autolink-details смержена в master.

---

## Задача 19. Окно хода выполнения массовых операций

### Цель

Массовые операции (на 20 монет — около минуты) не выглядят зависанием: окно с индикатором хода, текущей монетой, числом запросов и кнопкой «Stop».

### Ветка

19-progress от коммита задачи 17c; по завершении — merge в master. Коммит: «19 - Окно хода выполнения».

### Объём работ

**Окно хода (`f_Progress`, форма без .dfm, как f_PhotoView)**

```
Auto-link — 5 of 20
Poland, 1 ort, 1623, KM# 37
[██████░░░░░░░░░░░░░░]  25 %
Requests: 9 · This month: 812 of 2000
                                   [ Stop ]
```

- Заголовок — название команды; строки — «N of M», текущая монета, полоса TProgressBar, запросы к API (этой операции и за месяц).
- «Stop / Зупинити» — остановка после текущей монеты; уже сделанное сохраняется; итог: «Stopped by user / Зупинено користувачем» и «Not processed: N».
- Главное окно на время операции недоступно (окно хода — поверх, без закрытия крестиком); окно перерисовывается между монетами (Application->ProcessMessages), повторный запуск команды невозможен.
- Операция до 3 элементов — окно не показывается (без мелькания).

**Где используется**

- Numista: Auto-link, Upload (отмеченные), Update catalogue data (отмеченные, включая фото), Read rarity index (одна строка «Reading the collection…», полоса — бегущая).
- Импорт из uCoin: разбор файла и запись (бегущая полоса, «Reading the file… / Saving the collection…»).
- Строка состояния больше не используется для хода массовых операций.

**Тексты** — en / uk.

### Не входит в задачу

- Фоновый поток (интерфейс — между монетами; один запрос к Numista по-прежнему блокирует окно на 0,5–2 с)
- Прогресс внутри одного запроса / загрузки картинки
- Отмена посреди импорта (импорт — одна транзакция)

### Критерий приёмки

- Проект собирается в RAD Studio 13 (Win32, Debug и Release) без ошибок и предупреждений.
- Автосвязь 20 монет — окно хода с монетой, полосой и запросами; «Stop» — остановка после текущей монеты, сделанное сохранено, итог с «Stopped by user».
- Главное окно во время операции не реагирует на клики, после — как обычно.
- Ветка 19-progress смержена в master.

---

## Задача 18. Помощь (Help) на английском и украинском; без русского языка

### Цель

Встроенная помощь: HTML-страницы на английском и украинском со скриншотами, F1 открывает раздел о текущем окне. Русский язык из программы убирается; язык по умолчанию — английский.

### Ветка

18-help от коммита задачи 19; по завершении — merge в master. Коммит: «18 - Помощь, без русского языка».

### Объём работ

**1. Языки**

- Удалить `Source\Lang\ru.ini` (меню Settings → Language строится по файлам — пункт исчезнет сам) и `Exe\Lang\ru.ini` (копия после сборки).
- В ini `Language=ru` или неизвестный язык — английский (проверить, что так и есть).
- Язык по умолчанию — английский (без ini, `[UI] Language` пуст).
- Комментарии в коде на русском не меняются.

**2. Файлы помощи**

```
Source\Help\
  images\              скриншоты (PNG, английский интерфейс; общие для обоих языков)
  en\  *.html          английский
  uk\  *.html          украинский
  help.css             общий стиль
```

- После сборки копируются в `Exe\Help\` (как `Lang`).
- Обычный HTML, открывается в браузере по умолчанию; без внешних инструментов (CHM не используется).
- В украинской помощи названия элементов интерфейса — «английское/украинское»: *Link manually/Пов'язати вручну*, *Numista → Connect / Settings/Підключення / налаштування*. В английской — только английские.
- Скриншота ещё нет — на его месте рамка с именем файла (страница работает и без картинок).

**Разделы (одинаковые имена файлов в `en\` и `uk\`)**

| Файл | Раздел |
|---|---|
| `index.html` | Содержание |
| `getting-started.html` | Что делает программа, первый запуск, язык, где лежат данные (Db, Photos, ini) |
| `import.html` | Экспорт из uCoin, импорт, что сохраняется при повторном импорте, копии `before-import` |
| `main-window.html` | Панель инструментов, поиск, дерево, колонки, сортировка, панель подробностей, строка состояния |
| `checks.html` | Отметки, меню заголовка, узел «Checked», «outside the list» |
| `coin-card.html` | Добавление, правка, удаление; блоки Coin / My item |
| `photos.html` | Фото экземпляра и типа, файл / буфер / перетаскивание, окно просмотра; фото с Numista вручную |
| `references.html` | Справочники: страны (континент, исчезнувшие, эмитент Numista), периоды, валюты |
| `numista-connect.html` | Ключ API, подключение, квота и счётчик запросов, кэш |
| `numista-link.html` | Link manually, Choose issue, Auto-link, исторические эмитенты (эмитент периода) |
| `numista-upload.html` | Выгрузка в коллекцию, формат комментария `R:` `S:` `C:`, чтение индекса редкости |
| `numista-catalog.html` | Тираж, характеристики типа, Update catalogue data, «без кэша», n/a |
| `faq.html` | Вопросы и проблемы: монета не находится, квота, файл ini занят, фото Numista, восстановление из копии |

**3. Вызов помощи**

- Меню Help → Contents (F1) — `index.html` текущего языка; нет страницы на этом языке — английская.
- F1 в окне — раздел этого окна: главное окно → `main-window`, карточка → `coin-card`, импорт → `import`, справочники → `references`, Numista Settings → `numista-connect`, выбор типа / выпуска → `numista-link`, окно просмотра фото → `photos`.
- Нет папки Help — сообщение «Help files not found: <путь>».

**4. Скриншоты — делает владелец** (английский интерфейс, PNG, папка `Source\Help\images\`, имена — точно как в таблице; решение 28.10.2026 — не больше 10: главное окно уже показывает дерево, список, подробности и фото, отдельные снимки частей не нужны)

| № | Файл | Что на экране | Страницы |
|---|---|---|---|
| 1 | `01-main-window.png` | Главное окно целиком: дерево раскрыто (континент со странами, Extinct states, Checked), выбрана монета с фото и связью Numista, в списке видны #Numista, ✓, Rarity, Mintage, Composition, внизу — фото и обе колонки подробностей, строка состояния | getting-started, main-window |
| 2 | `02-context-menu.png` | Контекстное меню строки: части «монета» и «Checked: N» | numista-link |
| 3 | `03-coin-card.png` | Карточка монеты целиком: блоки Coin (с полем Numista search), My item, Photo с фото | coin-card |
| 4 | `04-photo-viewer.png` | Окно просмотра фото, фото Numista со строкой «Photo: … / Numista» внизу | photos |
| 5 | `05-numista-settings.png` | Numista → Connect / Settings (**ключ API закрыть / размыть**) | numista-connect |
| 6 | `06-choose-type.png` | Окно Choose Numista type: поле Search phrase, несколько вариантов, колонка Issuer | numista-link |
| 7 | `07-progress.png` | Окно хода автосвязи (Auto-link — N of M, полоса, запросы, Stop) | numista-link |
| 8 | `08-ucoin-export.png` | Сайт uCoin: где делается экспорт коллекции в .xlsx | import |
| 9 | `09-numista-comment.png` | *(по желанию)* Сайт Numista: предмет коллекции, Private comment вида `R:9;S:…;C:…` | numista-upload |
| 10 | `10-header-menu.png` | *(по желанию)* Меню правого щелчка по ячейке флажка в заголовке | checks |

- Ширина — как есть (не уменьшать); личные данные (ключ, токен, e-mail) — закрыть.
- Скриншоты можно добавлять постепенно: страница показывает рамку с именем недостающего файла. После добавления — пересобрать проект (копируются в `Exe\Help\images\`).
- Номера-выноски поверх скриншотов — после того, как скриншоты появятся (их положение зависит от картинки).

**Тексты помощи** — в `Source\Help\build_help.py` (страницы собираются скриптом: `python build_help.py` в `Source\Help`); готовые `en\*.html`, `uk\*.html` хранятся в репозитории.

### Не входит в задачу

- Русская помощь, перевод помощи на другие языки
- Видео, анимация, поиск по помощи
- Формат CHM
- Описание функций, которых ещё нет (резервная копия, окно Settings)

### Критерий приёмки

- Проект собирается в RAD Studio 13 (Win32, Debug и Release) без ошибок и предупреждений.
- В Settings → Language только English и Українська; без ini — английский.
- Help → Contents и F1 открывают нужный раздел на текущем языке; в украинской помощи элементы интерфейса — «английский/український».
- Все 13 страниц на обоих языках; без скриншота — рамка с именем файла, со скриншотом — картинка.
- Ветка 18-help смержена в master.

---

## Задача 20. Импорт монет из своей коллекции Numista

### Цель

Монеты, которые пользователь добавил на Numista вручную и которых нет в uCoin (пример: 11 монет Римской империи), загружаются в локальную базу: по одной или всей категорией (эмитентом) сразу — с данными типа, выпуска, экземпляра, связью с Numista и фото.

### Документация

- User → Get the items owned by a user (`getCollectedItems`, `GET /users/{user_id}/collected_items`): `id`, `type`, `issue`, `quantity`, `grade`, `price`, `acquisition_date`, `private_comment`, `pictures`, `internal_id`. OAuth, scope `view_collection`.
- Catalogue → Get details about a type (`getType`): эмитент, `value` (номинал, валюта), `ruler`, `min_year` / `max_year`, `references`, изображения.
- Catalogue → Get the issues of a type (`getIssues`): год / диапазон выпуска, двор, тираж.
- Изображения (тип и предмет) — файлы сайта, подпись `CoinsCollection/` в белом списке Numista (задача 17b).
- Документация: https://en.numista.com/api/doc/index.php · спецификация: https://en.numista.com/api/doc/swagger.yaml

### Ветка

20-numista-import от коммита задачи 18; по завершении — merge в master. Коммит: «20 - Импорт из своей коллекции Numista».

### Объём работ

**Миграция схемы v9 → v10** (автокопия `coins.v9.bak`)

- `coins.year_to INTEGER` — последний год диапазона (NULL — один год). `coins.year` — первый год (как раньше).
- `coin_items.origin TEXT` — откуда экземпляр: NULL — uCoin / вручную, `numista` — импорт из Numista.

**Годы**

- Диапазон: список, карточка, подробности — «174–179»; сортировка — по первому году.
- До нашей эры — отрицательный год Numista: en «44 BC», uk «44 до н. е.» *(по умолчанию, подтвердить)*.
- Карточка: второе поле года «to / по»; проверка года допускает отрицательные и диапазон (первый ≤ последнего).
- Ключ монеты при импорте uCoin (задача 13b) — учитывает и `year_to`.

**Окно «Import from my Numista collection / Імпорт з моєї колекції Numista»** (меню Numista, часть «эта коллекция»)

1. Токен и коллекция (`getCollectedItems`, 1–2 запроса); список предметов, которых нет в программе (ни один экземпляр не связан по `numista_item_id`): ☐, Issuer, Title, Year, Grade.
2. Фильтр по эмитенту (All / Roman Empire / …), «Check all in the list», двойной клик — открыть тип на Numista.
3. Import — окно хода (задача 19), по каждому отмеченному предмету:
   - `getType` (кэш) → страна, период, валюта, номинал, номер каталога, характеристики типа (задача 13d); `getIssues` (кэш) → год / диапазон и тираж выпуска;
   - монета: найти такую же (ключ — как при импорте uCoin) или создать; `numista_type_id`, `numista_issue_id`;
   - экземпляр: состояние (grade → наша шкала), количество, дата покупки, `private_comment` → обмен / комментарий / индекс R (`TNumistaComment`), `numista_item_id` (✓), `origin = numista`;
   - фото: типа (как в задаче 17b) и **собственные фото предмета** (`pictures`) — как фото экземпляра.
4. Итог: импортировано предметов / монет, создано стран, фото; не импортировано (ошибки); запросы.

**Сопоставление**

| Программа | Numista |
|---|---|
| Страна | эмитент типа: страна с таким `numista_issuer`, иначе с таким названием, иначе — новая (название и код эмитента Numista) в узле «No continent»; континент и «исчезнувшее государство» — пользователь задаёт в справочнике *(по умолчанию, подтвердить)* |
| Период | `ruler[0].name` (нет — пусто) |
| Валюта | `value.currency.name` |
| Номинал | `value.text` |
| Год | выпуск: `year` / `gregorian_year` или `min_year`–`max_year`; нет выпуска — годы типа |
| Номер каталога | первая ссылка `references` («RIC III 123») |
| Состояние | `grade` (g … unc) → наша шкала (обратная задаче 13) |
| My value | `price`, если в гривнах; иначе — в комментарий «Price: 25 EUR» *(по умолчанию, подтвердить)* |

**Повторный импорт из uCoin**

- Экземпляры с `origin = numista` (и их монеты, фото) при импорте uCoin не удаляются; в подтверждении — «Imported from Numista: N (kept)».

**Запросы** — 1–2 на коллекцию + до 2 на новый тип (getType, getIssues; из кэша — 0); 11 монет ≈ 24 запроса. Фото квоту не тратят.

### Не входит в задачу

- Синхронизация в обе стороны (изменения на Numista после импорта)
- Импорт предметов, уже связанных с экземплярами программы
- Конвертация цены по курсу

### Критерий приёмки

- Проект собирается в RAD Studio 13 (Win32, Debug и Release) без ошибок и предупреждений.
- Миграция v9 → v10 с автокопией; данные коллекции не меняются.
- 11 монет Римской империи: в окне фильтр «Roman Empire», импорт всех — монеты в дереве (страна Roman Empire, No continent), годы «174–179», N# и ✓, характеристики, фото типа и свои фото предмета.
- Повторный импорт файла uCoin — эти монеты остаются.
- Повторное открытие окна — импортированные предметы в списке не показываются.
- Ветка 20-numista-import смержена в master.

---

## Задача 21. Резервная копия и восстановление коллекции

### Цель

Пользователь сам делает полную копию коллекции — базу **и фото** — одним zip-файлом и при необходимости восстанавливает её (сбой диска, новый компьютер). Сейчас есть только автоматические копии базы перед обновлением схемы и импортом; фото не копируются никогда, пункт «File → Backup database» не работает.

### Ветка

21-backup от коммита задачи 20; по завершении — merge в master. Коммит: «21 - Резервная копия и восстановление».

### Объём работ

**File → Backup collection… / Файл → Резервна копія колекції…**

- Диалог сохранения: по умолчанию `Documents\CoinsCollection-backup-<yyyy-mm-dd-hhnn>.zip` (последняя выбранная папка запоминается в ini).
- Содержимое zip (System.Zip, TZipFile):
  - `Db\<имя базы>.db` — копия базы (соединение закрывается на время копирования, как в автокопиях);
  - `Photos\*.jpg` — все фото (без подпапок `_before-import-…`);
  - `CoinsCollection.ini` — настройки (язык, ключ API Numista);
  - `backup.txt` — версия программы, версия схемы, дата, число экземпляров и фото.
- Окно хода (задача 19); итог: файл, размер, экземпляров, фото.

**File → Restore from backup… / Файл → Відновити з копії…**

1. Выбор zip; проверка: внутри есть `Db\*.db` (иначе — «Это не резервная копия Coins Collection»); показ `backup.txt`: дата, экземпляров, фото.
2. Подтверждение: «Текущая коллекция будет заменена копией от <дата>. Текущие данные сохраняются: Db\<имя>.before-restore-<время>.bak и Photos\_before-restore-<время>\».
3. Замена: соединение закрывается → текущая база — в `.bak`, копия из zip — на её место (имя текущей базы сохраняется); текущие фото — в `Photos\_before-restore-<время>\`, фото из zip — в `Photos\`.
4. Открытие базы (миграция схемы, если копия старее программы — как обычно), перечитать коллекцию.
- `CoinsCollection.ini` из копии **не** восстанавливается (настройки текущего компьютера остаются); из него берётся только ключ API Numista, если в текущих настройках его нет.
- Копия новее программы (версия схемы больше) — отказ: «Копия сделана более новой версией программы».

**Напоминание**

- Дата последней копии — в ini (`[Backup] Last`).
- При закрытии программы: коллекция не пустая, копии не было больше 30 дней (или никогда) — вопрос «Резервной копии не было N дней. Сделать сейчас?» (Да — диалог копии, Нет — закрыть). Не чаще раза в день (`[Backup] Asked`).

**Помощь** — раздел в `getting-started` / `faq` («Где данные», «Как восстановить») обновить; тексты en / uk.

### Не входит в задачу

- Автоматическая копия по расписанию, копии в облако
- Шифрование копии (в ini — ключ API Numista: копию хранить как личный файл)
- Выборочное восстановление (только фото / только база)

### Критерий приёмки

- Проект собирается в RAD Studio 13 (Win32, Debug и Release) без ошибок и предупреждений.
- Копия: zip с базой, всеми фото, ini и backup.txt; программа продолжает работать.
- Восстановление: коллекция и фото — как на момент копии; прежние данные — в `.bak` и `_before-restore-…`.
- Восстановление копии со старой схемой — база обновляется (с автокопией).
- Напоминание при закрытии — после 30 дней без копии, не чаще раза в день.
- Ветка 21-backup смержена в master.

---

## Задача 22. Окно «О программе»

### Цель

Вместо простого сообщения — окно с названием, версией, контактом автора и указанием источника данных Numista.

### Ветка

22-about от коммита задачи 21; по завершении — merge в master. Коммит: «22 - Окно О программе».

### Объём работ

- Форма `f_About` (без .dfm, как f_PhotoView): иконка программы, «Coins Collection», версия и дата сборки.
- «По всем вопросам и предложениям обращайтесь: **progua@ukr.net**» — ссылка `mailto:` (открывает почтовую программу; рядом — кнопка «Copy / Копіювати» адреса).
- «Каталог, тиражи, характеристики и фото: **Numista** (numista.com)» — ссылка на сайт; «Импорт коллекции: uCoin (ucoin.net)».
- Папка данных программы (ссылка — открыть в Проводнике), версия схемы базы, путь к базе.
- Кнопка OK; Esc — закрыть; F1 — помощь (index).
- Тексты en / uk.

### Не входит в задачу

- Проверка обновлений через интернет
- Лицензионный текст

### Критерий приёмки

- Проект собирается в RAD Studio 13 (Win32, Debug и Release) без ошибок и предупреждений.
- Help → About — окно с версией, адресом progua@ukr.net (ссылка открывает почту), ссылками на Numista и uCoin, папкой данных.
- Ветка 22-about смержена в master.

---

## Задача 23. Инсталлятор (Inno Setup 5)

### Цель

Один файл `CoinsCollection-Setup-<версия>.exe`, который можно отправить другу: ставит программу без прав администратора, создаёт ярлыки, не трогает данные при обновлении и удалении.

### Причина

- Сейчас exe собран с runtime packages и dynamic RTL (`UsePackages=true`, `DynamicRTL=true`): без установленного RAD Studio он не запустится (rtl370.bpl, vcl370.bpl, FireDAC*.bpl, cc32c270mt.dll не найдены).
- SQLite уже вшит (`FireDAC.Phys.SQLiteWrapper.Stat`), sqlite3.dll не нужен.

### Ветка

23-installer от коммита задачи 22; по завершении — merge в master. Коммит: «23 - Инсталлятор».

### Объём работ

**Сборка для раздачи**

- Конфигурация Release: `UsePackages=false`, `DynamicRTL=false` (один самодостаточный exe); Debug — как сейчас (пакеты, быстрая сборка).
- Версия программы: `AppInfo::Version` → 0.2.0.0, VersionInfo exe — та же версия.

**Скрипт `Setup\CoinsCollection.iss` (Inno Setup 5)**

- Установка для текущего пользователя без администратора (`PrivilegesRequired=lowest`) в `{localappdata}\Programs\CoinsCollection` — программа пишет базу, фото и ini рядом с exe.
- Файлы: `_CoinsCollection.exe` (Release), `Lang\en.ini`, `Lang\uk.ini`, `Help\` (страницы, стиль, картинки).
- Не устанавливаются: база, фото, ini, кэш Numista — у нового пользователя создаются при первом запуске (пустая база `Db\coins.db`).
- Ярлыки: меню Пуск, рабочий стол (по выбору), «Удалить Coins Collection».
- Язык мастера установки — English / Українська (Inno Setup 5: `Ukrainian.isl`).
- Обновление: установка поверх, данные остаются; удаление: удаляются только установленные файлы, `Db`, `Photos`, ini и кэш остаются (сообщение об этом в конце удаления).
- `Setup\build-setup.bat`: сборка Release (msbuild) → ISCC → `Setup\Output\CoinsCollection-Setup-0.2.0.exe`.

**Проверка на «чистом» компьютере** (без RAD Studio; владелец): установка, первый запуск (пустая база, английский язык), импорт uCoin, подключение Numista, удаление.

**Помощь** — `getting-started`: установка, обновление, где данные.

### Не входит в задачу

- Подпись инсталлятора сертификатом (Windows SmartScreen может предупреждать о неизвестном издателе — в помощи: «Подробнее → Выполнить в любом случае»)
- Автообновление, 64-битная версия

### Критерий приёмки

- Release-exe запускается без установленного RAD Studio.
- `build-setup.bat` создаёт инсталлятор; установка без прав администратора, ярлыки, первый запуск — пустая коллекция на английском.
- Установка новой версии поверх — коллекция и фото на месте (схема обновляется с автокопией).
- Удаление — данные остаются.
- Ветка 23-installer смержена в master.

---

## Задача 24. README, лицензия MIT, первый релиз

Статус: выполнено (ветка 24-readme-license, коммит «24 - Лицензия и readme»; релиз v0.2.0 опубликован на GitHub 27.10.2026).

- Репозиторий публичный (решение владельца: код и Docs открыты), лицензия MIT (`LICENSE`).
- `README.md` — страница загрузки (en + uk): возможности, установка, SmartScreen, первые шаги, Numista, контакт progua@ukr.net.
- Текст релиза — `Setup/ReleaseNotes/0.2.0.md` (с SHA-256 инсталлятора); порядок публикации — в техдокументе (раздел 8).
- Ссылка для пользователей: https://github.com/dimaburkov/CoinsCollection/releases/latest (скачивание без регистрации на GitHub).

---

## Задача 25. Монеты с номером uCoin (UC#): автофраза и автосвязь

### Цель

Монеты, у которых в экспорте uCoin не номер KM# / Y# / C#, а внутренний номер uCoin (UC#), находятся на Numista автоматически — по фразе «страна + год + сюжет». Окно подтверждения автосвязи показывает, сколько отмеченных монет будет искаться и сколько и почему пропущено.

### Причина (анализ 27.10.2026)

- В экспорте uCoin у монеты один номер. Для многих монет это `UC# …` — нумерация uCoin; на Numista у того же типа номер KM# (пример: 10 hryvnias 2020 «Remembrance Day of the Fallen Defenders of Ukraine» — uCoin `UC# 428`, Numista `KM# 983`, N# 233965). Соответствия UC# → KM# нет нигде.
- Автосвязь ищет только по KM# / Y# / C# — монеты с UC# пропускаются; связать их можно только вручную, по одной.
- В базе владельца: Украина — 93 монеты, из них 48 с UC#, у 41 из них заполнен «Сюжет» (из экспорта uCoin). Памятные монеты одного номинала и года отличаются только сюжетом (2020: три разных 10 hryvnias).
- Текущая автофраза (задача 15b) — номинал + период + год: `10 hryvnias State of Ukraine 2020` — без страны и сюжета, с периодом, которого нет в названиях Numista. Фраза владельца `Ukraine 2020 Remembrance Day of the Fallen Defenders of Ukraine` находит монету сразу.
- Окно подтверждения автосвязи показывает только число монет к поиску (69 отмеченных → «24»), без объяснения, что остальные пропущены.

### Документация

- Catalogue → Search the catalogue (`searchTypes`, `GET /types?q=…`; также `issuer`).
- Документация: https://en.numista.com/api/doc/index.php · спецификация: https://en.numista.com/api/doc/swagger.yaml

### Ветка

25-ucoin-numbers от master (после обновления master до задачи 24 и правки README на GitHub — `git pull`); по завершении — merge в master. Коммит: «25 - Монеты с номером uCoin (UC#)».

### Объём работ

**Новая автофраза (`TNumistaMatcher::AutoQuery`)**

- Есть «Сюжет» → **страна + год + сюжет**: `Ukraine 2020 Remembrance Day of the Fallen Defenders of Ukraine`.
- Нет сюжета → **страна + номинал + год**: `Ukraine 10 hryvnias 2020`.
- Диапазон лет (задача 20) — первый год; год до н. э. — без года. Своя фраза монеты (задача 15b) по-прежнему важнее автофразы.
- Подсказка в карточке монеты и окно выбора типа («Связать вручную») — с новой автофразой.

**Автосвязь: монеты без номера KM / Y / C**

- Отмеченные монеты с UC# или без номера (и без своей фразы) — поиск по автофразе (`searchTypes q=…`, 1 запрос, с кэшем).
- Связывается автоматически, только если: найден ровно один тип, год монеты — в годах типа, эмитент типа — в ветке эмитента страны / периода (если коды известны). Иначе — в итоге «Найдено по фразе, нужна проверка — свяжите вручную: N».
- Бюджет запросов — +1 на такую монету; флажок «характеристики и фото» (задача 17c) — как для остальных.

**Подтверждение автосвязи — расклад отмеченных**

```
Позначено: 69 монет.
• за номером KM# / Y# / C#: 24
• за фразою пошуку (UC# або без номера): 44
• уже пов'язані: 1 — пропускаються
Приблизно запитів: 136 (з кешу — безкоштовно). Цього місяця: 812 з 2000.
```

- Итог автосвязи — отдельно связанные по номеру и по фразе.

**Помощь** — `numista-link`: монеты с номером uCoin (UC#), автофраза, совет заполнять «Сюжет».

### Не входит в задачу

- Таблица соответствия UC# → KM#
- Поиск по нескольким вариантам фразы подряд (только одна автофраза)
- Изменение поиска для монет с KM# / Y# / C#

### Критерий приёмки

- Проект собирается в RAD Studio 13 (Win32, Debug и Release) без ошибок и предупреждений.
- 10 hryvnias 2020 «Remembrance Day…» (UC# 428): автофраза `Ukraine 2020 Remembrance Day of the Fallen Defenders of Ukraine`; автосвязь связывает её с N# 233965.
- Отмечены украинские монеты: подтверждение показывает расклад (по номеру / по фразе / уже связаны); в итоге — сколько связано по фразе и сколько требует ручной проверки.
- Монета с UC# без сюжета, у которой по фразе несколько вариантов, — не связывается автоматически, учтена в «нужна проверка».
- Ветка 25-ucoin-numbers смержена в master.

---

## Задача 26. Отвязать / исправить связь с Numista

### Цель

Ошибочную связь монеты с типом Numista можно снять или заменить: локально (тип, выпуск, фото типа из Numista, фраза поиска) и, если экземпляры уже выгружены, — в коллекции на Numista.

### Причина (анализ 27.10.2026)

- Команды «отвязать» нет: связанную монету нельзя вернуть в состояние «не связана» (например, чтобы связать заново автосвязью).
- «Пов'язати вручну» у связанной монеты молча перезаписывает тип и выпуск, но:
  - фото типа, загруженные из Numista для старого типа, остаются — `DownloadTypePhotos(..., AReplaceNumista = false)` пропускает сторону, где фото уже есть; заменяет их только «Оновити дані каталогу (без кешу)» (2 запроса);
  - своя фраза поиска, которая привела к ошибке, остаётся и используется снова;
  - выгруженный экземпляр на Numista остаётся со старым типом, а программа считает его отправленным и больше не выгружает.

### Документация

- Collection → Edit an item (`editCollectedItem`, `PATCH /users/{user_id}/collected_items/{item_id}`; поля `type`, `issue` — null для неопределённого выпуска); OAuth scope `edit_collection` (уже запрашивается).
- Collection → Delete an item (`deleteCollectedItem`, `DELETE /users/{user_id}/collected_items/{item_id}`).
- Документация: https://en.numista.com/api/doc/index.php · спецификация: https://en.numista.com/api/doc/swagger.yaml

### Ветка

26-unlink от master (после merge задачи 25 — `git switch master`, `git pull --ff-only`); по завершении — merge в master. Коммит: «26 - Отвязать / исправить связь с Numista».

### Объём работ

**Команда «Відв'язати від Numista»** — в меню Numista, контекстном меню, для этой монеты и для отмеченных (как разделено в задаче 13e).

- Подтверждение: монета(ы), N# типа; флажок «Также очистить фразу поиска» (по умолчанию включён).
- Очищается: тип и выпуск монеты; фото типа с источником `numista` (запись и файл) — обе стороны.
- Остаются: свои фото, индекс рідкісності, кэш ответов и характеристики типа в `numista_types` / `numista_issues` (общие для всех монет этого типа), эмитент периода.

**Перепривязка («Пов'язати вручну» у связанной монеты)**

- Сначала вопрос: «Монета пов'язана з N# … . Замінити зв'язок?».
- При выборе нового типа — то же, что «Відв'язати» (фото типа из Numista удаляются, фраза — та, с которой связали), затем связь и загрузка фото нового типа как обычно.

**Выгруженные экземпляры** (есть `numista_item_id`) — при отвязке и перепривязке вопрос, что сделать на Numista:

- **Исправить тип и выпуск экземпляра** (по умолчанию, только при перепривязке): `editCollectedItem` с новыми `type` / `issue`; экземпляр, комментарий, цена, дата сохраняются; 1 запрос на экземпляр.
- **Удалить экземпляр из коллекции на Numista**: `deleteCollectedItem`; экземпляр снова «не выгружен» (✓ снимается); 1 запрос на экземпляр.
- **Ничего не делать на Numista**: связь снимается только в программе, номер экземпляра Numista остаётся (✓ сохраняется).
- Для экземпляров, импортированных из Numista (задача 20, `origin = 'numista'`), «удалить» — с отдельным предупреждением: экземпляр есть только на Numista.
- Ошибка запроса — связь в программе не меняется для этой монеты, причина — в итоге; квота и бюджет запросов — как в задачах 17b / 19.

**Помощь** — `numista-link` (раздел «Ошибочная связь»), `faq`.

### Не входит в задачу

- Удаление из кэша ответов и характеристик старого типа
- Отвязка эмитента периода (задача 15a)
- Отмена (undo) отвязки

### Критерий приёмки

- Проект собирается в RAD Studio 13 (Win32, Debug и Release) без ошибок и предупреждений.
- «Відв'язати» у связанной невыгруженной монеты: #Numista, выпуск, тираж, характеристики в панели пусты; фото типа из Numista удалены (файлы тоже), свои фото на месте; автосвязь снова её находит.
- Перепривязка монеты к другому типу: фото — нового типа, без «Оновити дані каталогу».
- Выгруженная монета, перепривязка с «Исправить»: на Numista у экземпляра новый тип и выпуск, комментарий и цена прежние, ✓ сохранена.
- Отвязка с «Удалить»: экземпляра нет в коллекции на Numista, ✓ снята, монету можно выгрузить снова.
- Ветка 26-unlink смержена в master.

---

## Задача 27. Колонка «Сюжет» в таблице монет

### Цель

В таблице монет после «Номинала» — колонка «Сюжет» (Subject): памятные монеты одного номинала различимы прямо в списке, без щелчка по каждой. Таблица не остаётся узкой, когда колонка «Страна» скрыта (выбрана одна страна).

### Причина (анализ 27.10.2026)

- Выбраны «Все» или континент — в таблице есть колонка «Страна»; выбрана страна — колонка скрывается (`TfmMain::UpdateColumns`), справа от таблицы пустое место.
- Сюжет виден только в панели подробностей (`drSubject`). У памятных монет одного номинала и года строки одинаковые: Украина 2020 — три строки `10 hryvnias 2020`, отличаются только сюжетом («Remembrance Day…», «Air Force…», «State Border Guard Service…»); чтобы понять, какая это монета, надо щёлкнуть по каждой.
- Поиск по сюжету уже есть (строка поиска, `FSearchTexts`).

### Ветка

27-subject-column от master (после merge задачи 26 — `git switch master`, `git pull --ff-only`); по завершении — merge в master. Коммит: «27 - Колонка Сюжет».

### Объём работ

**Колонка «Сюжет»** (`icSubject`, после `icDenomination`)

- Заголовок: `Subject` / `Сюжет` (`Main.Column.Subject`); значение — `coins.subject`, пусто — пустая ячейка.
- Видна только при выбранной стране — вместо скрытой колонки «Страна»; при «Все», «Отмеченные», континенте и т. п. — «Страна» без «Сюжета» (уточнение владельца 28.10.2026).
- Ширина: колонка занимает свободное место справа от таблицы (не меньше 150 по умолчанию); пересчёт при изменении размера окна, показе / скрытии колонки «Страна» и сплиттера дерева. Ширину, заданную мышью, — как у остальных колонок (задача 13c: запоминается по логической колонке в сеансе); пока ширина не задана мышью — растягивается.
- Длинный сюжет — обрезается с «…»; полный текст — в панели подробностей (как сейчас).
- Сортировка щелчком по заголовку — как у строк (`CompareStrings`, «как в Проводнике»); пустые — в начале при возрастании.
- Меню заголовка колонки (задача 13e) — как у остальных колонок.

**Помощь** — `main-window`: колонка «Сюжет».

### Не входит в задачу

- Скрытие / показ колонок пользователем (выбор набора колонок)
- Сохранение ширины колонок между запусками
- Двойные кавычки в сюжетах из экспорта uCoin (`KrAZ-6322 ""Soldier""`) — отдельно, если это ошибка импорта

### Критерий приёмки

- Проект собирается в RAD Studio 13 (Win32, Debug и Release) без ошибок и предупреждений.
- Выбрана Украина: колонка «Сюжет» после «Номинала», три `10 hryvnias 2020` различаются сюжетом; справа от таблицы нет пустого места.
- «Все» / «Отмеченные» / континент: колонка «Страна» видна, «Сюжета» нет; сортировка по «Сюжету» при переходе туда сбрасывается на год.
- Сортировка по «Сюжету» в обе стороны; ширина, заданная мышью, сохраняется при переходе между странами.
- Интерфейс EN / UK — заголовок переведён.
- Ветка 27-subject-column смержена в master.

---

## Задача 28. Автосвязь: монеты с одинаковым номером и честная оценка запросов

### Цель

Монеты одного типа разных лет (обычно у коллекционеров «по годам»: 1 kopiyka 2000–2018) связываются с минимумом запросов: тип берётся от уже связанной монеты той же страны с тем же номером, выпуск и тираж — по своему году из кэша. Окно подтверждения автосвязи показывает реальную оценку запросов с учётом кэша.

### Причина (анализ 28.10.2026)

- В базе владельца Russian Empire 2 kopeks `Y# 10` — три монеты (1870, 1906, 1914), всего 5 групп с повторяющимся номером KM / Y / C в стране; у коллекционеров «по годам» таких групп много.
- Монеты с номером KM# / Y# / C#: поиск `issuer + catalogue + number` без года — у монет одного номера один адрес, вторая и следующие берут ответ из кэша; `getIssues` / `getType` типа — тоже из кэша. 19 монет «1 kopiyka 2000–2018» с одним номером — 2 запроса (3 с характеристиками) вместо 38 (57).
- Пробелы:
  - монеты с номером uCoin (`UC# …`, задача 25) ищутся по автофразе с годом (`Ukraine 1 kopiyka 2005`, `… 2006`) — у каждого года свой адрес и свой запрос: 19 монет — 19 поисков;
  - запасной поиск с `date=<год>` (задача 15a) и разный эмитент периода у монет одного номера — тоже отдельные запросы;
  - подтверждение считает 2 запроса на каждую монету без учёта кэша: для 19 монет одного номера — «≈38», хотя уйдёт 2.
- Один номер — не всегда один тип Numista: Krause даёт `Y# 10` на 1867–1917, Numista может делить его на типы (правитель, металл). Поэтому тип переносится только при проверке годов типа.

### Документация

- Catalogue → `searchTypes` (`GET /types`), `getIssues` (`GET /types/{type_id}/issues`), `getType` (`GET /types/{type_id}`).
- Документация: https://en.numista.com/api/doc/index.php · спецификация: https://en.numista.com/api/doc/swagger.yaml

### Ветка

28-same-number от master (после merge задачи 27 — `git switch master`, `git pull --ff-only`); по завершении — merge в master. Коммит: «28 - Автосвязь: монеты с одинаковым номером».

### Объём работ

**Тип от монеты с тем же номером** (автосвязь, `actNumistaCheckExecute`)

- Перед поиском: в коллекции есть связанная монета той же страны с тем же номером (`catalog_number` целиком, включая букву и подномер: `KM# 6b` ≠ `KM# 6a`, `Y# 10.1` ≠ `Y# 10`; номер UC# — тоже) и без своей фразы поиска.
- Тип берётся от неё без поиска, только если: годы типа известны (`numista_types.min_year` / `max_year`; нет — сначала `getType`, с кэшем), год монеты входит в них, и среди связанных монет с этим номером подходит ровно один тип. Иначе — обычный поиск.
- Выпуск — по своему году и разновидности (`FindIssue`, `getIssues` из кэша); фото типа — как обычно (задача 17b).
- В одном запуске монеты с одинаковым номером идут подряд: первая ищется, следующие берут тип от неё по тому же правилу.
- Итог автосвязи: отдельной строкой «за іншою монетою з тим самим номером: N».

**Честная оценка запросов** в подтверждении автосвязи (задача 25)

- По каждой монете — сколько запросов понадобится: ответ уже в кэше (`TNumistaClient::IsCached` для адреса поиска / `getIssues` / `getType`) — 0; монета с тем же номером уже связана или идёт раньше в этом запуске — 0 на поиск; иначе — как сейчас.
- Текст: `Приблизно запитів: 2 (ще 36 — з кешу або за іншою монетою, безкоштовно). Цього місяця: 812 з 2000.`
- Бюджет запросов (`RequestBudget`) — как сейчас (защита от перерасхода), не по оценке.

**Помощь** — `numista-link` (автосвязь: монеты одного номера разных лет), `numista-connect` (запросы: что берётся из кэша).

### Не входит в задачу

- Перенос связи на монеты с другим номером (`KM# 6a` → `KM# 6b`), по номиналу или по фразе
- Перенос связи в «Пов'язати вручну» (там поиск по номеру и так берётся из кэша)
- Экономия при выгрузке (1 запрос на экземпляр — требование Numista)
- Перенос своей фразы поиска между монетами

### Критерий приёмки

- Проект собирается в RAD Studio 13 (Win32, Debug и Release) без ошибок и предупреждений.
- Russian Empire 2 kopeks `Y# 10` (1870, 1906, 1914), отмечены все три, ничего не в кэше: подтверждение — около 2–3 запросов, а не 6; связываются все три (если годы типа подходят), у каждой свой выпуск; в итоге — «за іншою монетою з тим самим номером».
- Две монеты с одним номером UC# разных лет: вторая связывается без поиска по фразе, если её год в годах типа первой.
- Монета, год которой вне годов типа связанной монеты с тем же номером, — ищется обычным путём.
- Повторная автосвязь уже искавшихся монет: подтверждение показывает 0 запросов (всё из кэша).
- Ветка 28-same-number смержена в master.

---

## Задача 29. Создать монету по образцу

### Цель

Новая монета добавляется по образцу выделенной: карточка открывается со всеми полями выделенной монеты, пользователь меняет год (или другое поле) и сохраняет. Нужно коллекционерам «по годам» (1 kopiyka 2000–2018) и для проверки автосвязи монет одного номера (задача 28).

### Причина (28.10.2026)

- Добавить монету можно только пустой карточкой («Додати», Ins) — все поля вводятся заново.
- Для проверки задачи 28 у владельца мало монет одного номера разных лет (Russian Empire 2 kopeks `Y# 10`: 1870, 1906, 1914).

### Ветка

29-copy-coin от ветки 28-same-number (задача 28 ещё не смержена; проверяется вместе); по завершении — merge в master. Коммит: «29 - Монета по образцу».

### Объём работ

**Команда «Створити за зразком…»** (Create from sample) — меню «Колекція» после «Додати», контекстное меню строки, кнопка на панели инструментов; горячая клавиша Ctrl+Ins. Доступна, когда выделена монета.

- Открывается карточка монеты (как «Додати», заголовок — «Нова монета за зразком»), заполненная полями выделенной: страна, период, валюта, номинал, год, разновидность, сюжет, номер по каталогу, диаметр, правитель и т. п.; поля экземпляра — состояние, цена, комментарий и т. п.
- Не копируются: связь с Numista (тип, выпуск, экземпляр Numista, индекс рідкісності, своя фраза поиска — в ней может быть год), происхождение `numista` (задача 20), фото экземпляра и монеты, дата покупки.
- Фокус — в поле «Рік», текст выделен.
- Сохранение — как у «Додати»: другой год (или другое поле монеты) — новая монета; всё совпало — ещё один экземпляр той же монеты (как сейчас, `FindCoin`), без предупреждения.
- После сохранения — новая строка выделена в списке.

**Помощь** — `main-window` / `coin-card`: команда «Створити за зразком».

### Не входит в задачу

- Создание нескольких монет сразу (диапазон лет)
- Копирование фото и связи с Numista
- Перенос связи с Numista на новую монету — это делает автосвязь (задача 28)

### Критерий приёмки

- Проект собирается в RAD Studio 13 (Win32, Debug и Release) без ошибок и предупреждений.
- Выделена Russian Empire 2 kopeks 1906 `Y# 10` → «Створити за зразком» → год 1909 → OK: в списке новая монета 1909 с теми же полями, без #Numista и фото.
- Без изменения года → OK: ещё один экземпляр той же монеты.
- Новые монеты 1909 и 1910 + автосвязь: связываются по монете с тем же номером (задача 28), без поиска.
- Интерфейс EN / UK — команда переведена.
- Ветка 29-copy-coin смержена в master.

---

## Задача 28a. Ручная связь монет одного номера и определение выпуска

### Цель

Тип, найденный вручную для одной монеты, сразу получают остальные монеты той же страны с тем же номером; «Пов'язати вручну» сначала предлагает тип «соседа» с тем же номером. Выпуск (год, двор) определяется автоматически чаще: двор сравнивается без точек и кириллица / латиница не различаются, обычный выпуск отличается от Proof / BU / наборов по примечанию.

### Причина (анализ 28.10.2026)

- Russian Empire 2 kopeks `Y# 10` (1870, 1906, 1914): автопоиск не нашёл тип — на Numista это N# 3020 «2 Kopecks — Alexander II / III / Nicholas II» (1867–1914), номер Y# 10.1 / 10.2 указан у выпусков, а не у типа (`searchTypes catalogue + number=10` → `count: 0`). Владелец нашёл тип вручную на сайте, ввёл фразу в окне выбора и связал 1870; для 1906 и 1914 пришлось бы повторять. С задачей 28 их связала автосвязь, но об этом надо знать; после ручной связи программа ничего не предлагает.
- Выпуск 1906 и 1914 не определился: у каждого года два выпуска — `Y# 10.2: Nicholas II; St. Petersburg Mint` и `Y# 10.2: Nicholas II Proof`; правило `FindIssue` «из нескольких — единственный без примечания» не срабатывает: примечание есть у обоих.
- Выпуск 1870 (разновидность uCoin `EM`) выбран вручную: у Numista двор `Е.М.` (кириллица, с точками), `SameText("EM", "Е.М.")` — не равны; Санкт-Петербург — `С.П.Б.`.

### Документация

- Catalogue → `getIssues` (`GET /types/{type_id}/issues`: `mint_letter`, `comment`), `searchTypes` (`GET /types`).
- Документация: https://en.numista.com/api/doc/index.php · спецификация: https://en.numista.com/api/doc/swagger.yaml

### Ветка

28a-manual-same-number от master (после merge задачи 29 — `git switch master`, `git pull --ff-only`); по завершении — merge в master. Коммит: «28a - Ручная связь монет одного номера, выпуск».

### Объём работ

**После «Пов'язати вручну» — монеты с тем же номером**

- Найти несвязанные монеты той же страны с тем же номером (`NumberKey`, задача 28; без своей фразы поиска), год которых входит в годы выбранного типа (`numista_types.min_year` / `max_year`; ровно один подходящий тип — правило задачи 28). Отметки не важны.
- Есть такие — вопрос: «Знайдено ще 2 монети Y# 10 (1906, 1914), рік яких входить у роки типу 1867–1914. Пов'язати їх з N# 3020?» (до 10 лет перечислить, дальше «…»).
- Да — связать: выпуск по своему году (`FindIssue`, `getIssues` из кэша), фото типа (задача 17b); в итоге — «Пов'язано ще: 2 (з випуском: 2)».
- Своя фраза поиска первой монеты другим монетам не копируется.

**«Пов'язати вручну» у монеты с «соседом» того же номера**

- Монета не связана, связанная монета той же страны с тем же номером есть, год входит в годы её типа — окно выбора открывается сразу с этим типом первым в списке, с пометкой «як у монети 1870», без поиска (0 запросов). Поиск по фразе в окне — как сейчас.

**Определение выпуска (`TNumistaMatcher::FindIssue`)**

- Двор: сравнение без точек, пробелов и регистра, кириллица и латиница одного начертания — одна буква (`Е.М.` = `EM`, `С.П.Б.` = `SPB`; `Е→E, М→M, С→S, П→P, Б→B, Л→L, Н→N, К→K, А→A, В→V, Т→T` …).
- Из нескольких выпусков года: сначала единственный без примечания (как сейчас); нет — единственный, у которого в примечании нет `Proof`, `BU`, `set`, `Pattern`, `Restrike`, `Specimen`, `Prooflike` (без учёта регистра).
- Правило — и для автосвязи, и для «Пов'язати вручну», и для монет из пункта 1.

**Помощь** — `numista-link`: «Монети одного номера», «Випуск»; `whatsNew-ua.txt` — строки `(#28a)`.

### Не входит в задачу

- Запасной поиск, когда по номеру ничего нет (по эмитенту и году, «kopeks» / «kopecks») — задача 28b
- Своя фраза поиска без года для всех монет номера — задача 28b
- Перенос связи на монеты с другим номером (`KM# 6a` → `KM# 6b`)
- Смена выпуска у уже выгруженного экземпляра на Numista

### Критерий приёмки

- Проект собирается в RAD Studio 13 (Win32, Debug и Release) без ошибок и предупреждений.
- Отвязать 2 kopeks 1906 и 1914, у 1870 — «Пов'язати вручну» и выбрать N# 3020: вопрос «Знайдено ще 2 монети Y# 10 (1906, 1914)…» → Да: обе связаны, выпуск 1906 — N# issue 23948, 1914 — 24248 (не Proof), 0 запросов (из кэша).
- 1870 с разновидностью `EM`: выпуск 67596 (`Е.М.`) определяется автоматически.
- «Пов'язати вручну» у отвязанной 1906 (1870 связана): окно выбора сразу с N# 3020 «як у монети 1870», без запроса.
- Ветка 28a-manual-same-number смержена в master.

---

## Задача 30. Свои фото и фото каталога рядом

### Цель

У монеты видны одновременно свои фото экземпляра (аверс, реверс) и фото типа из каталога Numista (аверс, реверс): своё фото плохой римской монеты сравнивается с каталожным, не переключаясь.

### Причина (обсуждение 28.10.2026)

- Сейчас в панели подробностей и в окне просмотра — две рамки: своё фото экземпляра, а если его нет — фото типа (`TPhotoRepository::PhotoFile`, задача 16). Если есть своё, каталожное не видно.
- У поисковиков и у владельца (римские денарии) свои фото часто плохие: монета в плохом сохране или неудачный снимок; разобрать монету помогает только сравнение с каталогом.
- Хранение уже раздельное (задачи 14, 17b): фото экземпляра (`item_id`) и фото типа монеты (`coin_id`, источник `numista` / `file`). Схему базы менять не нужно.
- Выгрузить свои фото на Numista через API нельзя: в `addCollectedItems` / `editCollectedItem` (https://en.numista.com/api/doc/index.php, swagger.yaml) нет поля для фото — только загрузка на сайте вручную.

### Ветка

30-photos-side-by-side от master (после merge задачи 28a — `git switch master`, `git pull --ff-only`); по завершении — merge в master. Коммит: «30 - Свои фото и фото каталога рядом».

### Объём работ

**Панель подробностей**

- Есть и свои фото, и фото типа — четыре рамки: «Моє фото» (аверс, реверс) и «Каталог» (аверс, реверс) — две строки или два столбца, по ширине панели; подписи и автор фото каталога (как сейчас — в просмотре).
- Есть только один комплект — две рамки, как сейчас, с подписью, чей комплект.
- Решение владельца (28.10.2026, после пробы 4 рамок в панели): **панель подробностей — без изменений** (свои фото редки; 4 рамки занимают место). Вместо этого **карточка монеты шире**: слева — фото типу (каталог, с автором), справа — две новые рамки «моє фото» со своими кнопками; флажок «Зберегти як фото типу» не нужен — владельца определяет колонка. Окно просмотра из панели — с переключателем «Моє фото / Каталог», если есть оба комплекта.
- Ширина панели фото — по высоте панели (рамки квадратные), панель подробностей не уже, чем сейчас.

**Окно просмотра фото** (`TfmPhotoView`)

- Переключатель «Моє фото / Каталог» (кнопки или вкладки, клавиши), если есть оба комплекта; аверс / реверс — как сейчас.
- Двойной щелчок по рамке в панели открывает просмотр на этом комплекте и стороне.

**Карточка монеты** — без изменений (свои фото экземпляра, фото типа — как сейчас).

**Помощь** — `photos`, `main-window`; `whatsNew-ua.txt` — строка `(#30)`.

### Не входит в задачу

- Выгрузка своих фото на Numista (API не позволяет)
- Больше двух фото на сторону, фото гурта
- Изменение схемы хранения фото

### Критерий приёмки

- Проект собирается в RAD Studio 13 (Win32, Debug и Release) без ошибок и предупреждений.
- Монета со своими фото и фото типа из Numista: в панели — четыре рамки с подписями; двойной щелчок — просмотр нужного комплекта, переключение «Моє / Каталог».
- Монета только со своими или только с каталожными фото — две рамки, как раньше.
- Ветка 30-photos-side-by-side смержена в master.

---

## Задача 31. Помощь по ситуациям: как начать и как связать монету

### Цель

Новый пользователь по справке без посторонней помощи проходит свой путь: с коллекцией на uCoin, с коллекцией на Numista (античные монеты), с обеими, или без них; регистрируется на Numista и получает ключ API; связывает монеты в типичных трудных случаях. Справка — опора для первых тестировщиков (задача 32).

### Причина (обсуждение 28.10.2026)

- Тестировщиков пока нет; первые — партнёры владельца по обмену на uCoin (обычные монеты) и Viber-группа поисковиков римских денариев (~800 человек, Украина).
- Коллекционеры из Украины — на uCoin (855 пользователей, в основном активные); на Numista из Украины единицы. Numista нужна для монет, которых нет на uCoin: античные (римские денарии), кельтские. Программа — одна коллекция из двух источников, а не «переезд с uCoin».
- Главный барьер — вход: регистрация на Numista, ключ API, первый импорт. В справке это описано кратко, без картинок.
- `numista-link` описывает функции (8 разделов), а не ситуации: на вопрос «что делать, если монета не нашлась» прямого ответа нет. Скриншотов — 10, для связи — только окно выбора типа и ход операции.

### Ветка

31-help-scenarios от master (после merge задачи 30 — `git switch master`, `git pull --ff-only`); по завершении — merge в master. Коммит: «31 - Помощь по ситуациям».

### Объём работ

**Страница «З чого почати» (`start`)** — первая в оглавлении после «Зміст», вместо общих шагов `getting-started` (установка, язык, где данные — остаются там):

- Колекція на uCoin — експорт `.xlsx` (скриншот), імпорт, далі за бажанням Numista.
- Колекція на Numista (античні, римські, кельтські монети) — реєстрація, ключ API, «Імпорт з моєї колекції Numista».
- Обидві — спершу uCoin, потім імпорт з Numista: монети з Numista зберігаються при повторному імпорті uCoin (задача 20); монети, що є в обох, — зв'язуються, а не дублюються.
- Ні там, ні там — «Додати» / «Додати за зразком» (задача 29); обмеження: довідники періодів і валют заповнюються в міру введення.

**Страница «Реєстрація на Numista і ключ API» (`numista-register`)** — по шагам с картинками: регистрация, подтверждение почты, страница ключа API (поля формы, что писать в «назначение» — личный учёт коллекции), ввод ключа в «Numista → Підключення», проверка; квота 2000 запросов, что тратит запросы. Ключ на скриншотах закрыт.

**Страница «Як пов'язати монету — типові випадки» (`numista-cases`)** — по блоку на случай, каждый: признак → что делать → ссылка на подробности:

1. Є номер KM# / Y# / C# — автозв'язок знаходить сам.
2. Номер uCoin (UC#), пам'ятна монета — фраза «країна + рік + сюжет» (задача 25); заповнити сюжет.
3. Нічого не знайдено — знайти монету на сайті Numista, скопіювати назву типу у фразу пошуку (випадок 2 копійки `Y# 10`: номер на Numista у випусків, не в типу); фраза зберігається.
4. Багато років однієї монети — зв'язати одну, решту — автозв'язком або на пропозицію після ручного зв'язку (задачі 28, 28a).
5. Історична держава (Річ Посполита, Російська імперія) — підтвердження, емітент запам'ятовується для періоду (задача 15a).
6. Випуск не визначився (кілька дворів, Proof) — «Вибрати випуск».
7. Пов'язано неправильно — «Відв'язати» / «Пов'язати вручну» (задача 26).
8. Античні та монети, яких немає на uCoin — додати на Numista, потім «Імпорт з моєї колекції Numista».

**Прочее**

- `index`: новый порядок разделов; `numista-link`, `faq` — ссылки на новые страницы.
- Скриншоты: список для владельца (имя файла, что снять, на каком языке) — в начале работы; страницы собираются с рамками-заглушками (`[[shot:…]]`, задача 18), владелец снимает и кладёт файлы в `Source/Help/images`.
- Не больше 10 новых скриншотов.

### Не входит в задачу

- Изменения в программе (кроме ссылок F1 на новые страницы, если нужно)
- Видеоинструкции
- Перевод справки на другие языки

### Критерий приёмки

- Справка EN / UK собирается (`build_help.py`), все ссылки между страницами работают, в Help\ программы — новые страницы.
- Новичок по странице «З чого почати» выбирает свой путь и доходит до импорта без других источников.
- Каждый из 8 случаев «Як пов'язати монету» описан: признак, действия, ссылка.
- Скриншоты владельца на месте (или заглушки с именем файла, если ещё не сняты).
- Ветка 31-help-scenarios смержена в master.

---

## Задача 32. Импорт из uCoin: файл экспорта не на английском

### Цель

Файл экспорта uCoin не на английском (русский, украинский и т. п.) не вызывает непонятной ошибки: программа распознаёт его, объясняет, что нужно экспортировать коллекцию с uCoin на английском и как это сделать, и коллекцию не меняет. Справка предупреждает об этом заранее.

### Причина (анализ 31.10.2026)

- Владелец экспортировал коллекцию с uCoin при русском языке сайта (`progua (Коллекция), 31.10.2026 - uCoin.net.xlsx`, 2305 строк). Импорт: «У першому рядку немає колонки 'Country'».
- В таком файле переведены **заголовки** (Страна, Период, Валюта, Номинал, Год, Наименование, Состояние, Номер, Комментарий …; порядок и число колонок — те же 23, A–W) и **данные**: страны («Австралия», 188 стран), периоды («Королева Елизавета II»), валюты, номиналы («1 цент»), цвет («Цвет 1»). Не переводятся: состояние (XF, VF …), номер (`KM# 78`), числа и даты.
- Принять такой файл по положению колонок — значит получить «сломанную» коллекцию: страны не совпадут со справочником (187 английских названий) — все окажутся «без континента»; эмитент Numista определяется по английскому названию страны, автофраза (задача 25) по-русски на Numista не находит; повторный импорт английского файла не сопоставит монеты — связи с Numista и фото «потеряются».

### Ветка

32-import-language от master (после merge задачи 31 — `git switch master`, `git pull --ff-only`); по завершении — merge в master. Коммит: «32 - Импорт uCoin не на английском».

### Объём работ

**Распознавание языка файла** (`TCoinImporter::Parse`)

- В первой строке нет английских колонок `Country` / `Denomination` — проверить, похож ли файл на экспорт uCoin на другом языке: известные заголовки других языков (ru: «Страна», «Номинал», «Состояние»; uk: «Країна», «Номінал», «Стан»; при необходимости — de, pl …) или кириллица в заголовках, или 23 колонки с `Var.` / `Grading company` на своих местах.
- Похож — отдельная ошибка (не `Import.Error.NoColumn`): «Файл експортовано з uCoin не англійською (схоже — російською). Програма читає лише англійський експорт: назви країн, періодів і валют мають бути англійською, інакше країни не потраплять у континенти, а пошук на Numista не працюватиме.» + как исправить:
  1. uCoin → внизу (или вверху) сторінки перемкніть мову сайту на **English**;
  2. Моя колекція → експорт у Excel;
  3. імпортуйте новий файл.
- Колекция не меняется, резервная копия не делается (проверка — до замены базы, как сейчас).
- Не похож на uCoin вовсе — как сейчас (`Import.Error.NoColumn`).

**Файл открыт в Excel** — если файл не читается, потому что занят (временный `~$…` рядом), сообщение «Закрийте файл в Excel і повторіть імпорт» вместо общего «Не вдалося відкрити файл» (если это различимо по ошибке открытия).

**Помощь** — `import` (раздел «Export from uCoin»: язык сайта English, по шагам), `start` (путь 1: напоминание), `faq` («Імпорт: немає колонки Country / файл не англійською»); `numista-connect` (раздел о запросах): «квота — 2000 запитів за календарний місяць, оновлюється 1-го числа; програма рахує лише власні запити» (условия Numista API: https://en.numista.com/api/pricing.php, https://en.numista.com/api/license.php); `whatsNew-ua.txt` — строка `(#32)`.

### Не входит в задачу

- Импорт неанглийских файлов (перевод названий стран, периодов, валют, номиналов)
- Таблица соответствия названий стран ru / uk → en — возможная отдельная задача
- Другие форматы (`.xls`, `.csv`)

### Критерий приёмки

- Проект собирается в RAD Studio 13 (Win32, Debug и Release) без ошибок и предупреждений.
- Импорт `progua (Коллекция), 31.10.2026 - uCoin.net.xlsx` (русский): сообщение о языке файла с шагами исправления; коллекция и база не изменены, резервной копии нет.
- Импорт английского экспорта (`Exe/Collection_uCoin.net.xlsx`) — как раньше.
- Произвольный `.xlsx` без колонок uCoin — прежнее сообщение «немає колонки 'Country'».
- Справка: экспорт на английском описан в «Імпорт з uCoin» и «З чого почати»; в «Numista: підключення» — квота за календарный месяц.
- Ветка 32-import-language смержена в master.

---

## Задача 33. Настройки Numista: вкладки «что загружать / что выгружать / запросы»

### Цель

Всё, что программа берёт с Numista и отправляет на Numista, пользователь настраивает в одном окне. Окно **Numista → Підключення / налаштування** получает вкладки; существующие настройки переносятся туда, добавляются выбор полей для выгрузки и управление счётчиком запросов. Это основа для цен Numista (задача 34): их настройки появятся на вкладке «Що завантажувати».

### Сейчас (анализ 02.11.2026)

- Окно `f_NumistaSettings` — одна страница: ключ API, «Показати», «Перевірити підключення», статус, «Запитів цього місяця: N з 2000», «Оновити списки Numista».
- «Також завантажити характеристики й фото» — галочка только в окне автосвязи (`f_Main.cpp`, ini `[Numista] AutoLinkDetails`).
- Квота — ini `[Numista] MonthlyQuota` (2000), в окне не меняется. Счётчик (`RequestsMonth` / `RequestsCount`) программа ведёт сама и обнуляет 1-го числа; запросы с тем же ключем в других местах не видит.
- Выгрузка (`TNumistaUploader::ItemJson`) всегда отправляет: состояние (`grade`), мою цену (`price`, UAH, если My value > 0), дату покупки (`acquisition_date`), приватный комментарий (обмен + комментарий, `private_comment`).
- Фото типа загружаются всегда вместе с характеристиками (`TfmMain::DownloadTypePhotos`).

### Ветка

33-numista-settings от master (после merge задачи 32 — `git switch master`, `git pull --ff-only`); по завершении — merge в master. Коммит: «33 - Настройки Numista на вкладках».

### Документация Numista API

- https://en.numista.com/api/doc/index.php, https://en.numista.com/api/doc/swagger.yaml
- `addCollectedItems` (POST /users/{user_id}/collected_items), `editCollectedItem` (PATCH /users/{user_id}/collected_items/{item_id}) — поля `grade`, `price {value, currency}`, `acquisition_date`, `private_comment`
- `getType` (GET /types/{type_id}) — `obverse.picture`, `reverse.picture` (сами картинки — файлы сайта, не запросы API)
- Квота: бесплатный тариф — 2000 запросов за календарный месяц (https://en.numista.com/api/pricing.php, https://en.numista.com/api/license.php); API не сообщает, сколько использовано, только ошибка 429.

### Объём работ

**Окно `f_NumistaSettings`** — `TPageControl` с вкладками; кнопки OK / Скасувати внизу общие. Размер окна — по самой большой вкладке, на 100 % и 125 % масштаба ничего не обрезается.

1. **«Підключення»** — всё, что есть сейчас (ключ, показать, проверить, статус, списки Numista), без изменений поведения.
2. **«Що завантажувати з Numista»**
   - ☑ Характеристики типу при зв'язуванні (вага, розмір, склад, тираж…) — ini `AutoLinkDetails` (как сейчас). Галочка в окне автосвязи остаётся и берёт значение отсюда; изменение там сохраняется сюда же (как сейчас).
   - ☑ Фото типу (зображення з каталогу) — новый ini `[Numista] LoadTypePhotos` (по умолчанию да). Выключено — `DownloadTypePhotos` не вызывается при автосвязи, ручной связи, «Оновити дані каталогу», импорте своей коллекции Numista; уже загруженные фото не удаляются. Подсказка: «Фото — файли сайту Numista, квоту запитів не витрачають, але займають місце на диску».
   - Место под блок «Ціни Numista» — пусто; появится в задаче 34.
3. **«Що вивантажувати на Numista»** — какие поля отправлять при выгрузке примірників (`addCollectedItems`, `editCollectedItem`):
   - ☑ Стан (`grade`) — ini `UploadGrade`;
   - ☑ Моя ціна (`price`, UAH) — ini `UploadPrice`;
   - ☑ Дата покупки (`acquisition_date`) — ini `UploadDate`;
   - ☑ Коментар і обмін (приватний коментар, `private_comment`) — ini `UploadComment`.
   Все по умолчанию включены (как сейчас). Тип, выпуск, количество, `internal_id` отправляются всегда. Подсказка: «Діє для наступних вивантажень; вже вивантажені примірники на Numista не змінюються».
4. **«Запити»**
   - «Використано цього місяця: N з M» и «Оновлюється 1-го числа. Програма рахує лише власні запити».
   - Місячна квота: поле-число (ini `MonthlyQuota`, 100…100000) — для платного тарифа.
   - Виправити лічильник: поле-число (0…квота) — например, если ключ использовался в другой программе; сохраняется в `RequestsCount` текущего месяца.
   - Все проверки квоты (автосвязь, выгрузка, отвязка, «Оновити дані каталогу», прогресс) используют новые значения сразу после OK.

**Конфигурация** — `TAppConfig`: `NumistaLoadTypePhotos`, `NumistaUploadGrade/Price/Date/Comment`; чтение/запись в `[Numista]`; Отмена ничего не меняет.

**Переводы** — en.ini / uk.ini: названия вкладок, галочек, подсказок.

**Помощь** — `numista-connect` (вкладки окна, квота и лічильник), `numista-upload` / `numista-link` (что выгружается, ссылка на настройки), `faq` («Місячну квоту майже вичерпано» — ссылка на вкладку «Запити»); скриншот 05 (`05-numista-settings.png`) — переснять (я, английский интерфейс, ключ скрыт). `whatsNew-ua.txt` — строка `(#33)`.

**Тех. документ** — `Docs/Tech/CoinsCollection-tech.md`: новые ключи ini `[Numista]`.

### Не входит в задачу

- Цены Numista (`getPrices`) и их настройки — задача 34
- Аукционные продажи (`getSalesRecords`)
- Язык данных Numista (en / es / fr, параметр `lang`) — отложенная задача про экспорт uCoin на французском и испанском
- Предупреждение «осталось мало запросов» по порогу; изменение уже выгруженных примірників на Numista при смене галочек

### Критерий приёмки

- Проект собирается в RAD Studio 13 (Win32, Debug и Release) без ошибок и предупреждений.
- Окно настроек — 4 вкладки; «Підключення» работает как раньше; OK сохраняет, Скасувати — нет.
- Галочка характеристик синхронна с окном автосвязи.
- Фото типу выключены — при ручной связи монеты характеристики загружаются, фото нет; включены — как раньше.
- Выгрузка с выключенной «Моя ціна» — на Numista у примірника нет цены; остальные поля есть. Все включены — как раньше.
- Квота 3000 и исправленный лічильник видны в окне, в подтверждениях операций и в окне прогресса.
- Справка обновлена; ветка 33-numista-settings смержена в master.

---

## Задача 34. Цены Numista: оценка по состоянию

> Разделена (решение владельца 02.11.2026): **34** — схема, настройки, команды загрузки, колонка, подробности; **34a** — загрузка вместе с характеристиками и сумма в строке состояния (текст 34a — ниже).

### Цель

Для монет, связанных с выпуском Numista, программа показывает оценку цены Numista: для состояния моей монеты — в колонке, для всех состояний — в подробностях (сумма в строке состояния — задача 34a). Загрузка цен включается и настраивается во вкладке «Що завантажувати з Numista» (задача 33); квота тратится экономно: 1 запрос на выпуск, повторно — только если цена устарела.

### Сейчас (анализ 02.11.2026)

- Цены с Numista не загружаются. В программе есть «Value, UAH [uCoin]» (оценка uCoin из импорта) и «Value, UAH [My]» (моя цена); «Value» в строке состояния — сумма.
- Выпуск монеты (`coins.numista_issue_id`) известен после автосвязи / ручной связи / «Вибрати випуск»; у части монет выпуска нет.
- Схема БД — v10; `numista_issues` (выпуски), `numista_types` (характеристики).
- Состояния (`conditions`): P, FR, G, VG, F, VF, XF, AU, UNC, PRF. Шкала Numista: g, vg, f, vf, xf, au, unc (как в выгрузке, `TNumistaUploader::Grade`).

### Документация Numista API

- https://en.numista.com/api/doc/index.php, https://en.numista.com/api/doc/swagger.yaml
- `getPrices` — `GET /types/{type_id}/issues/{issue_id}/prices?currency=UAH&lang=en`: `{ "currency": "EUR", "prices": [ { "grade": "f", "price": 180 }, … ] }`; оценка Numista; `prices` может быть пустым; ошибки 400 (неверный параметр, например валюта), 404 (выпуск не найден), 429 (квота).
- Квота: 2000 запросов за календарный месяц (https://en.numista.com/api/pricing.php).
- **Условия использования** (https://en.numista.com/api/license.php) — страница закрыта проверкой Cloudflare для программ; владелец до merge читает её в браузере: можно ли показывать и хранить оценки цен локально (хранить данные каталога Numista разрешила, переписка 27.10.2026). Если есть ограничения — задачу не мержим, обсуждаем.

### Ветка

34-numista-prices от коммита задачи 33; по завершении — merge в master. Коммит: «34 - Цены Numista по состоянию».

### Объём работ

**Схема v11** — таблица `numista_prices`: `issue_id`, `currency`, `g`, `vg`, `f`, `vf`, `xf`, `au`, `unc` (REAL, NULL — нет оценки), `updated_at`; ключ (`issue_id`, `currency`). Пустой ответ — строка со всеми NULL (выпуск проверен, оценки нет — не запрашивать снова до срока обновления). Резервная копия перед обновлением схемы — как при прежних миграциях.

**Настройки** (вкладка «Що завантажувати з Numista», ini `[Numista]`):
- ☐ Ціни Numista (оцінка за станом) — `LoadPrices` (по умолчанию выключено);
- Валюта: UAH / USD / EUR — `PriceCurrency` (по умолчанию UAH). Цены других валют в базе остаются, показываются цены выбранной;
- (задача 34a) Коли завантажувати: «разом з характеристиками» / «лише за командою» — `PriceMode`; в задаче 34 — только по команде;
- Оновлювати, якщо старші за N днів — `PriceDays` (по умолчанию 90, 1…3650);
- подсказка: «1 запит на випуск; монети одного випуску — один запит».

**Загрузка**
- Только монеты с выпуском. Монеты одного выпуска — один запрос. Выпуск с ценой моложе N дней (для выбранной валюты) — не запрашивается.
- **Команды** (видны, только если цены включены): одна монета — «Завантажити ціни Numista» (Numista и контекстное меню; запрос всегда, если цене больше 1 дня); отмеченные — «Ціни Numista…» (группа «Позначені»): подтверждение «монет N, випусків M, запитів K (з кешу / свіжі — L), без випуску — P; використано X з Y», окно прогресса со «Стоп», итог (загружено, без оценки, без выпуска, ошибки).
- (задача 34a) **С характеристиками** (`PriceMode` = разом): автосвязь с характеристиками, ручная связь, «Вибрати випуск», «Оновити дані каталогу» загружают и цену; оценки запросов в подтверждениях учитывают +1 на выпуск без свежей цены.
- Ошибка 400 на валюте (Numista её не принимает) — понятное сообщение «Numista не підтримує валюту %s — виберіть іншу в налаштуваннях», загрузка останавливается.

**Показ**
- Колонка «Оцінка Numista» после «Value»: цена для состояния монеты (P, FR — нет; PRF — нет; G…UNC — своя), с валютой в заголовке («Оцінка Numista, UAH»); сортировка по числу. Пусто — нет выпуска, нет цены или нет оценки для этого состояния. Видна, только если цены включены.
- Подробности: строка «Ціни Numista: G 50 · F 180 · VF 220 · XF 380 · UNC 900 UAH (02.11.2026)»; состояние монеты выделено; ссылка не нужна.
- (задача 34a) Строка состояния: «Оцінка Numista: N UAH» — сумма (цена × количество) по показанным монетам; монеты без оценки не считаются; при наличии таких — «(без оцінки: K)».

**Переводы** — en.ini / uk.ini.

**Помощь** — `numista-catalog` (раздел «Ціни Numista»: что это, как включить, сколько стоит запросов, когда обновляются), `numista-connect` (вкладка «Що завантажувати»: цены), `main-window` (колонка; строка состояния — в 34a); скриншоты вкладки 05 и подробностей (сниму я). `whatsNew-ua.txt` — строка `(#34)`. Тех. документ — схема v11, ключи ini.

### Не входит в задачу

- Аукционные продажи (`getSalesRecords`) — отдельная задача
- Цены для монет без выпуска (выбор выпуска — как сейчас, «Вибрати випуск»)
- Пересчёт валют самой программой; история цен
- Выгрузка цены Numista куда-либо; изменение «Value» (оценки uCoin) и моей цены

### Критерий приёмки

- Проект собирается в RAD Studio 13 (Win32, Debug и Release) без ошибок и предупреждений; база обновляется до v11 с резервной копией.
- Цены выключены (по умолчанию) — программа выглядит и работает как раньше, запросов цен нет.
- Включены, «лише за командою»: одна монета — 1 запрос, колонка и подробности заполнены; вторая монета того же выпуска — без запроса; отмеченные — подтверждение с правильным числом запросов, прогресс, итог.
- Смена валюты на EUR — показываются цены EUR (после загрузки), цены UAH остаются в базе.
- Монеты без выпуска пропускаются и считаются в итоге.
- Владелец прочитал условия API Numista о ценах — ограничений нет.
- Ветка 34-numista-prices смержена в master.

---

## Задача 34a. Цены Numista вместе с характеристиками, сумма оценки

### Цель

Цены Numista загружаются без отдельной команды — вместе с характеристиками типа, если пользователь так выбрал; в строке состояния видна сумма оценки Numista по показанным монетам.

### Документация Numista API

- https://en.numista.com/api/doc/index.php, https://en.numista.com/api/doc/swagger.yaml
- `getPrices` — `GET /types/{type_id}/issues/{issue_id}/prices`; `getType` — `GET /types/{type_id}`; `getIssues` — `GET /types/{type_id}/issues`

### Ветка

34a-prices-with-details от коммита задачи 34; по завершении — merge в master. Коммит: «34a - Цены Numista вместе с характеристиками».

### Объём работ

- **Настройка** «Коли завантажувати ціни»: «лише за командою» (как в 34, по умолчанию) / «разом з характеристиками» — ini `[Numista] PriceMode`.
- **Разом з характеристиками**: автосвязь с характеристиками, ручная связь, «Вибрати випуск», «Оновити дані каталогу» (одна монета и отмеченные), импорт своей коллекции Numista загружают и цену выпуска (если цены включены и цена старше N дней). Оценки запросов в подтверждениях учитывают +1 на выпуск без свежей цены; итог — «цін завантажено: N».
- **Строка состояния**: «Оцінка Numista: N UAH» — сумма (цена × количество) по показанным монетам; монеты без оценки не считаются, при наличии — «(без оцінки: K)». Только если цены включены.
- **Единообразно с автосвязью** (замечание владельца): в подтверждении автосвязи вместо галочки «характеристики и фото» — выбор «Лише зв'язати» / «Зв'язати + характеристики й фото» / «Зв'язати + характеристики, фото й ціни Numista» (третий — если цены включены); выбор меняет те же настройки (`AutoLinkDetails`, `PriceMode`); на вкладке настроек вместо списка «Коли завантажувати» — галочка «Завантажувати разом з характеристиками».
- **Отметки после цен**: после «Ціни Numista...» с монет, у выпуска которых цены загружены (или свежие), отметка снимается; без выпуска, с ошибкой, не дошедшие из-за остановки — остаются.
- **Колонки — в ширину окна** (замечание владельца при проверке 34: колонка «Numista, UAH» добавлялась за правым краем и была не видна): не помещаются — текстовые колонки (страна, период, валюта, номинал, сюжет, металл) сужаются пропорционально до наименьшей ширины, текст с «…»; свободное место — «Сюжету» (как в задаче 27); ширина, заданная мышью, не меняется; не хватает и наименьших — горизонтальная прокрутка.
- **Помощь** — `numista-catalog`, `numista-connect`, `main-window`; `whatsNew-ua.txt` — строка `(#34a)`; тех. документ — ключ `PriceMode`.

### Критерий приёмки

- Сборка Debug / Release без ошибок и предупреждений.
- «Разом з характеристиками»: ручная связь монеты загружает и цену (+1 запрос); подтверждение автосвязи показывает запросы с учётом цен.
- «Лише за командою» — как в задаче 34.
- Сумма в строке состояния меняется при фильтре по дереву и поиске.
- Ветка 34a-prices-with-details смержена в master.

---

## Задача 35. Поиск по номеру KM / Y / C: год сразу в запросе с эмитентом

### Цель

Монеты с номером KM# / Y# / C# у стран, которые на Numista объединяют много государств (Германия, Италия, Индия …), находятся автоматически: автосвязь связывает их однозначно, «Пов'язати вручну» показывает нужный тип, а не длинный список чужих монет с тем же номером.

### Причина (анализ 03.11.2026)

- Владелец: Germany, 1 pfennig 1917, KM# 24 — автосвязь не связывает, ручной поиск показывает десятки неподходящих типов; фраза «Germany 1 pfennig 1917 KM# 24» на сайте сразу находит нужный.
- Первый запрос программы для монеты с номером — `searchTypes` с `catalogue` + `number` + `issuer` **без года** (`TNumistaMatcher::SearchAll`, `FirstSearchPath`). Эмитент страны Germany — `germany`, группа верхнего уровня Numista: в неё входят все германские государства (Германская империя `allemagne-pre1945`, ГДР, Аахен, Пруссия …), у каждого своя нумерация KM. Ответ: `count` = 56 типов «KM# 24»; читается одна страница (50) — нужного нет; отбор по годам типа не помогает → «неоднозначно» / длинный список.
- Год (`date`) программа добавляет только во втором запросе, без эмитента, — до него не доходит: первый уже что-то нашёл.
- Проверка 03.11.2026: `catalogue=3&number=24&issuer=germany&date=1917` → ровно 1 тип: N# 7156 «1 Pfennig (type 1 - large shield)», `allemagne-pre1945`, 1916–1918.
- В базе владельца все 12 монет Германии 1871–1918 с номером KM связаны вручную по фразе — автосвязь их не находила.

### Документация Numista API

- https://en.numista.com/api/doc/index.php, https://en.numista.com/api/doc/swagger.yaml
- `searchTypes` — `GET /types`: `catalogue` (ID каталога), `number` (номер в каталоге, только вместе с `catalogue`), `issuer` (код эмитента), `date` (год выпуска по григорианскому календарю или диапазон), `year` (год как на монете), `count` (не больше 50), ответ `{ "count": N, "types": [...] }`.
- `getIssuers` — `GET /issuers`: иерархия эмитентов (группы верхнего уровня и их государства).

### Ветка

35-search-by-year от коммита задачи 34a; по завершении — merge в master. Коммит: «35 - Поиск по номеру KM с годом».

### Объём работ

**Порядок запросов для монеты с номером KM / Y / C** (`TNumistaMatcher::SearchAll`):
1. `catalogue` + `number` + `issuer` + `date=<год монеты>` — найдено → результат.
2. Пусто (год у uCoin и Numista разошёлся, недатированная монета) — тот же запрос без `date` (как сейчас); результат берётся, только если `count` ≤ 50 (ответ полный); больше — ответ неполный, переход к шагу 3.
3. Без эмитента, с `date`, отбор по ветке эмитента; не из ветки — «другой эмитент» (как сейчас, задача 15a).
- Год монеты 0 (без года) — шаг 1 без `date` (как сейчас).
- Своя фраза монеты, автофраза (UC# / без номера), монеты одного номера (задача 28) — без изменений.

**Оценка запросов** — `FirstSearchPath` возвращает путь шага 1 (с `date`): подтверждение автосвязи по-прежнему честно считает, что уже в кэше; бюджет запросов автосвязи на монету +1 (шаги 1–3 + выпуски).

**Ширина колонок** (просьба владельца при проверке): «Сюжет» уже примерно на 40 % (по умолчанию 200 → 120, наименьшая при растягивании 150 → 90, при подгонке под окно 100 → 60), «Рідкість» и «Стан» — на 10 % (70 → 63, 65 → 58).

**Помощь** — `numista-link` (как ищется монета с номером: с годом, затем без года, затем без эмитента; пример Германии 1917), `numista-cases` (случай «Найдено много типов, нужного нет» — у стран с многими государствами программа теперь ищет с годом). `whatsNew-ua.txt` — строка `(#35)`. Тех. документ — описание поиска.

### Не входит в задачу

- Чтение второй и следующих страниц ответа `searchTypes`
- Поиск по фразе с номером («Germany 1 pfennig 1917 KM# 24») — при необходимости отдельно
- Переделка случая «3. Нічого не знайдено» в справке (отложенная задача)

### Критерий приёмки

- Сборка Debug / Release без ошибок и предупреждений.
- Germany, 1 pfennig 1917, KM# 24 (без связи): автосвязь связывает с N# 7156; «Пов'язати вручну» показывает один этот тип.
- Монеты, которые находились и раньше (например, Украина KM#), находятся так же; расход запросов на них не растёт.
- Монета с номером, у которой год на Numista другой (шаг 1 пусто) — находится шагом 2 или 3, как раньше.
- Ветка 35-search-by-year смержена в master.

---

## Задача 36. Тип не по году монеты — не связывать молча; ручная связь — всегда через окно выбора

### Цель

Программа не связывает монету с типом Numista, годы которого не включают год монеты, без вопроса пользователю; «Пов'язати вручну» всегда открывает окно выбора, где можно исправить фразу поиска и найти нужный тип.

### Причина (анализ 03.11.2026)

- Владелец: France, 5 centimes 1917, в uCoin `KM# 865`, была связана с N# 147473 «5 Centimes (Big modul, Nickel, Trial)» — пробная монета **1914**; правильный тип — N# 700 (на Numista `KM# 865a`). После отвязки «Пов'язати вручну» снова сразу связывает с 147473 — исправить фразу негде.
- Ход поиска (`TNumistaMatcher::Search` / `SearchAll`, задача 35): KM# 865 + France + `date=1917` — пусто; без года — один тип 147473 (1914); отбор по году (`MinYear ≤ год ≤ MaxYear`) — пусто → показываются все найденные (`result.empty() ? all : result`), т. е. 147473.
- `actNumistaFindExecute`: один результат (не другой эмитент, не автофраза) — связь сразу, без окна выбора (`TfmNumistaChoose`). Автосвязь (`actNumistaCheckExecute`) так же связывает единственный тип.
- Фраза «France, 5 centimes, 1917, KM# 865a» на Numista сразу находит N# 700.

### Документация Numista API

- https://en.numista.com/api/doc/index.php, https://en.numista.com/api/doc/swagger.yaml
- `searchTypes` — `GET /types` (`q`, `catalogue`, `number`, `issuer`, `date`): у каждого типа `min_year`, `max_year`
- `getIssues` — `GET /types/{type_id}/issues`

### Ветка

36-year-mismatch от коммита задачи 35; по завершении — merge в master. Коммит: «36 - Тип не по году — только с подтверждением».

### Объём работ

**Не по году** (`TNumistaMatcher::Search`): у монеты есть год, у найденных типов годы известны, и ни один тип их не включает — типы помечаются `YearMismatch` (новое поле `TNumistaType`, как `OtherIssuer`). Типы без лет (`MinYear` = 0) не помечаются.

**Автосвязь**: единственный тип с `YearMismatch` не связывается — монета считается «потрібна перевірка» (как неоднозначная автофраза, задача 25); итог — та же строка.

**«Пов'язати вручну»** — окно выбора открывается всегда, в том числе при одном найденном типе (он выделен — достаточно «Пов'язати»). Фраза поиска в окне — как сейчас (своя фраза монеты или автофраза); новый поиск и сохранение фразы при Link — как сейчас.

**Окно выбора** — тип с `YearMismatch`: годы в колонке «Роки» красным и подсказка «Роки типу 1914–1914 не включають рік монети 1917».

**Помощь** — `numista-cases`: случай «Номер у uCoin не збігається з Numista (KM# 865 / 865a)» — что видно (тип не того року, пробна монета), что делать («Пов'язати вручну» → фраза з номером Numista, наприклад `France 5 centimes 1917 KM# 865a`); `numista-link` — ручна прив'язка завжди через вікно вибору. `whatsNew-ua.txt` — строка `(#36)`.

### Не входит в задачу

- Поиск по соседним номерам (865 → 865a) автоматически
- Перепроверка уже связанных монет на несовпадение года (возможная отдельная задача: «Перевірити зв'язки»)

### Критерий приёмки

- Сборка Debug / Release без ошибок и предупреждений.
- France 5 centimes 1917 KM# 865 (без связи): автосвязь не связывает (потрібна перевірка); «Пов'язати вручну» открывает окно с 147473, годы красным; фраза `France 5 centimes 1917 KM# 865a` → «Пошук» → N# 700 → «Пов'язати» — связано с 700, фраза сохранена у монеты.
- Монета, у которой найден один подходящий по году тип, — в ручной связи окно с ним выделенным; автосвязь — как раньше.
- Ветка 36-year-mismatch смержена в master.

---

## Задача 37. Релиз 0.3.0 и набор для тестировщиков

### Цель

Выпустить версию 0.3.0 (задачи 25–36) и подготовить всё, чтобы 3–5 тестировщиков (Viber-группа римских денариев, коллекционеры uCoin) могли установить программу, понять, что проверить, и сообщить о проблеме в один клик.

### Ветка

37-release-0.3.0 от master (задачи 35 и 36 смержены, `git pull` — через TortoiseGit); по завершении — merge в master, тег `v0.3.0`, релиз на GitHub. Коммиты: «37 - Набор для тестировщиков», затем «Версия 0.3.0».

### Документация Numista API

- https://en.numista.com/api/doc/index.php — для страницы «Що перевірити» (что проверяется: `searchTypes`, `getIssues`, `getType`, `getPrices`, `getCollectedItems`, `addCollectedItems`)
- Условия: https://en.numista.com/api/license.php, https://en.numista.com/api/pricing.php — владелец читает до релиза (цены Numista, задача 34)

### Объём работ

**1. «Повідомити про проблему»** — Довідка → «Повідомити про проблему…» (новое действие `actReportProblem`): письмо на progua@ukr.net (`mailto:`) — тема «Coins Collection 0.3.0 — проблема», в теле: версия программы, версия Windows, язык интерфейса, число монет в коллекции, место «Що сталося / що робили / що очікували»; приложить скриншот — подсказка в тексте письма. Без почтовой программы — сообщение с адресом и кнопкой «Скопіювати».

**2. Ссылка на группу поддержки** — константа адреса Telegram-группы (`AppInfo::SupportUrl`, пока пусто): «Про програму» — строка «Група підтримки: …»; справка «З чого почати» и «FAQ» — абзац «Питання та пропозиції»; README. Пустой адрес — строки не показываются (ссылку владелец впишет, когда создаст группу; можно в этой же задаче).

**3. Страница справки «Що перевірити»** (`testing`, en / uk; ссылка со «З чого почати»): по шагам, по 3–6 пунктов, с ожидаемым результатом:
- установка и первый запуск (пустая база, язык);
- импорт из uCoin (английский экспорт; русский — сообщение о языке);
- Numista: ключ, проверка подключения;
- автозв'язок отмеченных; «Пов'язати вручну» (окно выбора, своя фраза);
- импорт своей коллекции Numista (денарии), индекс редкости;
- свои фото рядом с каталожными, ⇄;
- цены Numista (включить, одна монета, отмеченные);
- резервная копия и восстановление;
- что прислать при проблеме («Повідомити про проблему», скриншот, файл экспорта при ошибке импорта).

**4. Выпуск 0.3.0** (по тех. документу, раздел 8):
- версия в трёх местах (`versionConfig.cpp`, `.cbproj`, `.iss`) → 0.3.0;
- `whatsNew-ua.txt`: блок «Наступна версія (у розробці)» → «2026-11-xx 0.3.0» (дата сборки);
- `Setup/ReleaseNotes/0.3.0.md` — английский и украинский (кратко: что нового с 0.2.0, установка, SHA-256);
- `Setup\build-setup.bat` → `CoinsCollection-Setup-0.3.0.exe`, проверка установки во временную папку, SHA-256 в release notes и README;
- тег и релиз на GitHub — владелец (текст из `0.3.0.md`).

**5. Приглашение тестировщиков** — `Setup/ReleaseNotes/0.3.0-testers-uk.md`: короткий текст для Viber: что умеет программа (uCoin + Numista, свои фото рядом с каталогом, рідкість, ціни), кому подходит, что нужно (Windows 10 / 11, по желанию ключ Numista), ссылка на релиз, «Що перевірити», как сообщить о проблеме.

**Тех. документ** — новые действия и константа `SupportUrl`; справка — новая страница в списке.

### До релиза — владелец

- Условия API Numista о ценах (license.php) — ограничений нет.
- Скриншоты сайтов для справки: 12, 13 (ключ скрыт), 14.
- Публичность кода на GitHub: оставить или отдельный репозиторий для релизов.
- Telegram-группа (если готова — ссылка в п. 2).

### Не входит в задачу

- Цифровая подпись инсталлятора
- Автообновление
- Отложенные: ширина окна и колонок / `layout.ini`, «Перевірити зв'язки», французский и испанский экспорт uCoin

### Критерий приёмки

- Сборка Debug / Release без ошибок и предупреждений.
- «Повідомити про проблему» открывает письмо с заполненными версией, Windows, языком.
- «Про програму» показывает 0.3.0; при пустом `SupportUrl` строки группы нет.
- Справка «Що перевірити» (en / uk) открывается со «З чого почати».
- `CoinsCollection-Setup-0.3.0.exe` устанавливается во временную папку и запускается; SHA-256 в release notes совпадает.
- Ветка 37-release-0.3.0 смержена в master; релиз v0.3.0 опубликован владельцем.

---

## Задача 38. Продажи на аукционах (Numista)

### Цель

Для монеты, связанной с Numista, по команде показать прошлые продажи на аукционах — как блок «Past sales» на странице типа Numista: дата, аукцион, состояние, цена (в валюте настроек), ссылка на лот — и сводку цен для состояния монеты. Это реальные сделки, дополнение к оценке Numista (задача 34).

### Сейчас (анализ 04.11.2026)

- Цены Numista — только оценка по состоянию (`getPrices`, задачи 34, 34a). Продаж в программе нет.
- Выпуск монеты (`coins.numista_issue_id`) известен не всегда; тип (`numista_type_id`) — у всех связанных.
- Кэш ответов API — `Numista\cache\<md5>.json` (`TNumistaClient::GetCached`), бессрочно; «без кэша» — флаг `ARefresh`.

### Документация Numista API

- https://en.numista.com/api/doc/index.php, https://en.numista.com/api/doc/swagger.yaml
- `getSalesRecords` — `GET /types/{type_id}/sales_records`: параметры `issue_id` (только этот выпуск), `currency` (пересчёт по историческому курсу), `page`, `count` (по умолчанию 50, максимум 500). Ответ `{ "sales_count": N, "sales_records": [...] }`, запись: `auction_house {id, name}`, `auction_title`, `auction_date` (YYYY-MM-DD), `lot_number`, `lot_url`, `issue_id` (может быть null), `grade` (g … unc), `grade_details`, `price {amount, currency, premium_included (true / false / null), converted_amount (может не быть)}`, `pictures [{url, thumbnail, picture_copyright, picture_copyright_url}]`. Ошибки 400, 401, 404, 429.
- Условия (https://en.numista.com/api/license.php): бесплатный тариф — весь API, кроме поиска по фото (п. 5); источник «Numista» должен быть указан (п. 4); фото лотов — «should not be used without consent from their owner» (документация) — не сохраняем и не показываем, только ссылка на лот.
- Квота: 1 запрос на загрузку (до 500 продаж), 2000 запросов в календарный месяц.

### Ветка

38-auction-sales от коммита «37 - Версия 0.3.0»; по завершении — merge в master. Коммит: «38 - Продажи на аукционах (Numista)».

### Объём работ

**Команда** «Продажі на аукціонах…» — меню Numista (часть «одна монета») и контекстное меню; доступна для монеты, связанной с типом Numista. Также ссылка «продажі на аукціонах» в строке «Ціни Numista» подробностей (если цены включены).

**Загрузка** (`TNumistaMatcher::LoadSales`): `getSalesRecords` с `currency` = валюта цен из настроек (по умолчанию UAH), `count=500`; с `issue_id`, если у монеты есть выпуск, иначе по типу. Проверка 04.11.2026: Numista отдаёт продажи от старых к новым, параметра порядка нет — при `sales_count` > 500 дочитываются последние страницы (`page`, до 2 запросов), показываются 500 новейших. Кэш — файл ответа (`GetCached`); старше 7 дней — запрос заново; кнопка «Оновити» — без кэша. Перед запросом — проверка квоты. В базу не пишется.

**Окно продаж** (новая форма `f_NumistaSales`, размер — как у окна выбора типа):
- заголовок — монета (страна, номинал, год, N#, выпуск); «Джерело: Numista» со ссылкой на страницу типа;
- переключатель «Мій випуск» / «Увесь тип» (второй — отдельная загрузка без `issue_id`; без выпуска у монеты — только «Увесь тип»);
- флажок «Лише мій стан» (стан монеты G…UNC; P, FR, PRF — флажок недоступен);
- таблица: дата, аукціонний дім, аукціон, стан (+ уточнение), ціна в оригінальній валюті, ціна у валюті налаштувань (нет пересчёта — «—»), «з комісією» (так / ні / ?); сортировка по колонке, по умолчанию — новые сверху;
- двойной клик / «Відкрити лот» — `lot_url` в браузере;
- сводка над таблицей по показанным строкам: «Продажів: N (за 3 роки: M). Ціна у <валюта>: від … до …, медіана …»; пусто — «Продажів не знайдено»;
- «Продажів у Numista: N, показано 500» — если `sales_count` больше загруженного.

**Переводы** — en.ini / uk.ini. **Помощь** — `numista-catalog` (раздел «Продажі на аукціонах»: что это, откуда, 1 запит, комісія покупця, курс), `main-window` (команда). `whatsNew-ua.txt` — строка `(#38)`. Тех. документ — `getSalesRecords`, кэш 7 дней.

### Не входит в задачу

- Загрузка продаж для всех / отмеченных монет, сумма коллекции по продажам
- Фото лотов (только ссылка на лот)
- Хранение продаж в базе, графики цен
- Вторая и следующие страницы (больше 500 продаж)

### Критерий приёмки

- Сборка Debug / Release без ошибок и предупреждений.
- Монета с выпуском и продажами (например, римский денарий или Литва ½ гроша 1549): окно со списком, сводка, ссылка на лот открывается; 1 запрос; повторное открытие в течение 7 дней — без запроса; «Оновити» — 1 запрос.
- «Лише мій стан» и «Увесь тип» меняют список и сводку.
- Монета без продаж — «Продажів не знайдено»; не связанная монета — команда недоступна.
- Ветка 38-auction-sales смержена в master.

---

## Задача 39. Название Numista: добавка к номиналу

### Цель

Важная часть названия типа Numista — правитель, разновидность, легенда («Denarius - Crispina (CONCORDIA)», «10 Lekë (Non-magnetic)», «Ducat (Early type 2)») — видна в программе без новой колонки: в колонке «Номінал» серым после номинала uCoin; полное название — в подробностях; по нему работает поиск.

### Сейчас (анализ 04.11.2026)

- Название типа приходит в `getType` (`title`) и в результатах поиска `searchTypes` (`types[].title`); сохраняется только в `numista_types.title` — когда загружены характеристики типа; нигде не показывается (в подробностях — только «N# 265541»).
- Автосвязь без характеристик, ручная связь до загрузки `getType` — название не сохраняется.
- На сайте добавка оформлена отдельно, в API — в самом названии: проверка 304 названий в базе владельца — со скобками 192, с « - » 97, без добавки 65. Примеры: `Denarius - Crispina (CONCORDIA)`, `Ducat (Early type 2)`, `10 Lekë (Magnetic)`, `20 Centesimi - Victor Emmanuel III (magnetic; reeded edge)`, `10 Pfennigs (type 2 - small shield)`, `5 Hryven (Chernivtsi)` (памятная, сюжет uCoin «600th Anniversary - City of Chernivtsi»), `10 Markkaa`.

### Документация Numista API

- https://en.numista.com/api/doc/index.php, https://en.numista.com/api/doc/swagger.yaml
- `searchTypes` — `GET /types`: `types[].id`, `types[].title`
- `getType` — `GET /types/{type_id}`: `title`
- Условия: N# и данные — с указанием источника Numista (п. 4); названия типов — данные каталога, хранение — по письменному разрешению Numista (27.10.2026).

### Ветка

39-numista-title от коммита задачи 38; по завершении — merge в master. Коммит: «39 - Название Numista: добавка к номиналу».

### Объём работ

**Схема v12** — `coins.numista_title` (TEXT): название типа Numista на момент связи. Показ — `numista_types.title`, если тип загружен, иначе `coins.numista_title`. Резервная копия перед обновлением — как обычно.

**Сохранение названия** — при каждой связи монеты с типом: автосвязь (из ответа поиска / типа соседа с тем же номером), «Пов'язати вручну» (из окна выбора), монеты одного номера (задача 28a), импорт своей коллекции Numista; при отвязке — очищается; при импорте uCoin — переносится вместе со связью (как N#, выпуск). Без лишних запросов. Уже связанные монеты без названия — «Оновити дані каталогу» (загружает `getType`, 1 запрос на тип или из кэша); итог показывает, у скольких монет теперь есть название.

**Добавка** (`NumistaTitleExtra`, отдельная функция с проверкой на примерах выше):
1. есть « - » вне скобок — всё после первого такого « - » («Crispina (CONCORDIA)», «Victor Emmanuel III (magnetic; reeded edge)», «Stanisław August Poniatowski (Warszawa)»);
2. иначе название заканчивается скобками — их содержимое («Early type 2», «Magnetic», «type 2 - small shield»);
3. иначе — нет добавки («10 Markkaa»);
4. у монеты есть сюжет uCoin (памятная) — добавка не показывается.

**Показ**
- колонка «Номінал»: номинал uCoin, затем добавка серым (выбранная строка — цветом выделения); не помещается — «…»; сортировка — по номиналу uCoin, как сейчас;
- заголовок подробностей: «1 Denarius — Crispina (CONCORDIA), 182 — Roman Empire»;
- строка «Numista» подробностей: «N# 265541 — Denarius - Crispina (CONCORDIA)» (ссылка на тип, как сейчас);
- поиск (строка поиска) — и по полному названию Numista;
- окна с названием монеты (`CoinText`: выбор выпуска, продажи, итоги, просмотр фото) — номинал с добавкой.

**Помощь** — `main-window` (колонка «Номінал»: добавка Numista серым; поиск), `numista-catalog` (название Numista). `whatsNew-ua.txt` — строка `(#39)`. Тех. документ — схема v12.

### Не входит в задачу

- Новая колонка в списке; замена номинала uCoin названием Numista
- Перевод названий Numista (`lang=en`)
- Изменение названий вручную

### Критерий приёмки

- Сборка Debug / Release без ошибок и предупреждений; база обновляется до v12 с резервной копией.
- Денарий Криспины (N# 265541): в «Номінал» — «1 Denarius  Crispina (CONCORDIA)» (добавка серым); в подробностях — полное название; поиск «Crispina» находит монету.
- 10 lekë с N# 2874 / 26510: добавка «Non-magnetic» / «Magnetic»; N# 2815 — без добавки.
- Памятная монета с сюжетом uCoin — без добавки.
- Новая автосвязь без характеристик — название есть сразу; отвязка — пропадает.
- Ветка 39-numista-title смержена в master.

---

## Задача 40. Импорт из своей коллекции Numista: номер без подномера и ручной выбор монеты

### Цель

При «Імпорт з моєї колекції Numista» предмет Numista связывается с уже существующей монетой программы (из uCoin), а не добавляется второй монетой: автоматически — и когда в uCoin номер без подномера (C# 118 при C# 118.1–118.5 у Numista); вручную — выбором монеты программы для строки импорта.

### Причина (анализ 05.11.2026)

- Владелец: Russian Empire, 2 kopeks 1813 EM, uCoin `C# 118`; на Numista — N# 3021 «2 Kopecks - Alexander I / Nikolai I» (1810–1830), ссылки `C# 118.1` … `C# 118.5` (по дворам). В окне импорта — «нова монета».
- `TfmMain::FindExistingItem`: совпадение — тот же N# или номер каталога монеты **точно** равен одной из ссылок типа (без пробелов, без учёта регистра) + год + ветка эмитента. «C#118» ≠ «C#118.1».
- Ручного выбора в окне импорта нет — только «нова монета» / «Пов'язати з …» / «неоднозначно».
- Проверка 05.11.2026: `searchTypes` `catalogue=8&number=118&date=1813` → 0 типов — Numista ищет номер точно; автосвязь таких монет — вне этой задачи.

### Документация Numista API

- https://en.numista.com/api/doc/index.php, https://en.numista.com/api/doc/swagger.yaml
- `getCollectedItems` — `GET /users/{user_id}/collected_items`: предметы (`type`, `issue`, `grade`, …)
- `getType` — `GET /types/{type_id}`: `references[] {catalogue {code}, number}`, `issuer`, `min_year`, `max_year`

### Ветка

40-link-existing-manual от коммита задачи 39; по завершении — merge в master. Коммит: «40 - Импорт из Numista: подномер и ручной выбор монеты».

### Объём работ

**Номер без подномера** (`FindExistingItem`): номер монеты совпадает и с ссылкой типа, у которой есть числовой подномер через точку (`C# 118` = `C# 118.3`); буквенные суффиксы — другие типы (`KM# 865` ≠ `KM# 865a`, задача 36). Остальное — как сейчас (год, ветка эмитента, один кандидат; больше — «неоднозначно»).

**Ручной выбор** — в окне импорта кнопка «Монета в програмі…» (и двойной клик по колонке «У програмі»; двойной клик по остальным — тип на Numista, как сейчас): окно со списком монет программы-кандидатов для выбранной строки:
- не выгруженные экземпляры (без ✓), не связанные с другим типом;
- страна в ветке эмитента типа (или эмитент страны не известен);
- год в годах типа (или год не известен);
- сначала — с тем же номером каталога (без подномера), потом — с тем же номиналом (первое число), потом — остальные; внутри — по году;
- первая строка — «Нова монета» (вернуть как было);
- уже выбранные для других строк этого импорта — не предлагаются.

Выбор → в колонке «У програмі» — «Пов'язати з …»; при «Імпортувати» строка связывается с монетой (как сейчас для найденных: тип, выпуск, ✓, характеристики, фото), новой монеты нет.

**Помощь** — `import` (раздел «Імпорт з вашої колекції Numista»: «нова монета» / «Пов'язати з …» / «Монета в програмі…»), `numista-cases`. `whatsNew-ua.txt` — строка `(#40)`.

### Не входит в задачу

- Автосвязь монет с номером без подномера (Numista ищет номер точно) — возможная отдельная задача
- Связь двух предметов Numista с одним экземпляром программы

### Критерий приёмки

- Сборка Debug / Release без ошибок и предупреждений.
- 2 kopeks 1813 EM C# 118 (не связана) + предмет N# 3021 на Numista: в окне импорта — «Пов'язати з Russian Empire, 2 kopeks, 1813 EM, C# 118»; после импорта — монета связана, ✓, новой монеты нет.
- Строка «нова монета» → «Монета в програмі…» → выбор → «Пов'язати з …»; выбор «Нова монета» — обратно.
- Ветка 40-link-existing-manual смержена в master.

---

## Задача 41. Выбор колонок и миниатюры фото в списке

### Цель

Пользователь сам выбирает, какие колонки видеть в списке монет, может включить колонки с миниатюрами аверса и реверса и увеличить высоту строк — чтобы видеть монеты прямо в списке (замечание тестировщика: «дуже незручно, коли міні-зображень монет в списку немає», пример — OpenNumismat).

### Сейчас (анализ 06.11.2026)

- Набор колонок фиксирован (`TfmMain::TItemColumn`, `UpdateColumns`): скрываются только «Країна» ↔ «Сюжет» (выбрана страна, задача 27) и «Numista, UAH» (цены выключены, задача 34). Правый клик по заголовку — меню отметок (`pmHeader`) только для колонки флажков.
- Высота строк — 18 px (`dgItems->DefaultRowHeight`).
- Фото: свои (экземпляра) и типа (из Numista или свои) — файлы в папке Photos (`TPhotoRepository::PhotoFile`); в списке не показываются — только в подробностях (`ShowDetailPhotos`, задача 30) и карточке.
- Подгонка колонок под окно — `FitColumns` (задачи 34a, 35).

### Ветка

41-columns-thumbnails от коммита задачи 40; по завершении — merge в master. Коммит: «41 - Выбор колонок и миниатюры фото в списке».

### Объём работ

**Выбор колонок** — правый клик по заголовку любой колонки (кроме флажков — там прежнее меню отметок): меню «Стовпці» со списком колонок с галочками — Країна, Період, Валюта, Номінал, Сюжет, #Numista, ✓, Рідкість, Тираж, Метал, Рік, Стан, Вартість, Numista UAH, Аверс, Реверс; клик — показать / скрыть.
- Правила остаются: «Країна» скрыта при выбранной стране (вместо неё «Сюжет»), «Сюжет» — только при выбранной стране, «Numista UAH» — только при включённых ценах; галочка в меню — желание пользователя, правило применяется поверх.
- «Номінал» скрыть нельзя (пункт недоступен) — по нему строка узнаётся.
- Пункт «Типові стовпці» — вернуть набор по умолчанию.
- Сортировка по скрытой колонке — как сейчас (по году).

**Колонки «Аверс» и «Реверс»** (новые `TItemColumn`, по умолчанию скрыты): миниатюра фото стороны — своё фото экземпляра, иначе фото типа (как в подробностях без переключателя ⇄); нет фото — пусто.
- Миниатюры — по высоте строки, пропорционально; загружаются только при отрисовке видимых строк, уменьшаются один раз и хранятся в памяти (кэш по файлу + размеру; сброс при смене высоты строк и после изменения фото — карточка, загрузка из Numista, импорт).
- Двойной клик по миниатюре — просмотр фото (как двойной клик по фото в подробностях).
- Ширина колонки — по высоте строки (квадрат + отступ), подгонкой под окно не сужается.

**Высота строк** — в том же меню: «Висота рядків» → «Звичайна» (18 px) / «Середня» (40 px) / «Велика» (64 px). Включение «Аверс» / «Реверс» при обычной высоте — высота сама становится «Середня».

**Запоминание** — видимые колонки и высота строк в `CoinsCollection.ini`, раздел `[Grid]` (`Columns` — список ключей скрытых / показанных колонок, `RowHeight`); при запуске восстанавливаются. Ширины колонок и размер окна — не входят (отложенная задача `layout.ini`).

**Переводы** — en.ini / uk.ini (пункты меню, заголовки «Аверс» / «Реверс»). **Помощь** — `main-window` (выбор колонок, миниатюры, высота строк; скриншот главного окна с миниатюрами — сниму я). `whatsNew-ua.txt` — строка `(#41)`. Тех. документ — раздел `[Grid]` ini.

### Не входит в задачу

- Перестановка колонок мышью; сохранение ширин колонок и размера окна (отложенная задача `layout.ini`)
- Флаги стран в колонке «Країна»
- Миниатюры в окне выбора типа Numista и в окне импорта из Numista

### Критерий приёмки

- Сборка Debug / Release без ошибок и предупреждений.
- Правый клик по заголовку → снять «Тираж» и «Метал» → колонки скрыты, остальные подгоняются; после перезапуска — так же.
- Включить «Аверс» и «Реверс» → высота «Середня», миниатюры видны (своё фото, иначе каталог); прокрутка 2000+ монет без заметных задержек; «Велика» — миниатюры крупнее.
- «Типові стовпці» — набор по умолчанию.
- Двойной клик по миниатюре — просмотр фото.
- Ветка 41-columns-thumbnails смержена в master.

---

## Задача 42. Перетаскивание колонок и сглаживание фото

### Цель

Два замечания тестировщика после задачи 41: колонки списка можно переставлять мышью (как в OpenNumismat), а фото в подробностях выглядит «зернистым», хотя на Numista то же фото того же размера выглядит нормально.

### Сейчас (анализ 06.11.2026)

- Порядок колонок фиксирован: `FColumns` (номер столбца сетки → `TItemColumn`) строится в `UpdateColumns` в порядке enum; ключи колонок для ini — `cColumnIni`. Флажки — всегда первая колонка (`icCheck`, `FixedCols = 0`).
- Сортировка — клик по заголовку (`dgItemsFixedCellClick`, `goFixedRowClick`); ширины — `FitColumns` / `FUserWidth` / `FFitWidth`.
- `TDrawGrid` умеет перестановку сам: опция `goColMoving`, событие `OnColumnMoved` (сетка переставляет ширины, данные — наша забота).
- Фото в подробностях — `imgObverse` / `imgReverse` (`TImage`, `Stretch = True`, `Proportional`), загрузка в `ShowDetailPhotos`; в карточке — `TImage` со `Stretch` (`f_CoinEdit.cpp`, `ShowPhoto`). `TImage` уменьшает картинку без сглаживания (`COLORONCOLOR`) — пиксели выбрасываются, отсюда «зерно». Со сглаживанием (`HALFTONE`) уже рисуют просмотр фото (`f_PhotoView`) и миниатюры списка (`Thumbnail`, задача 41).

### Ветка

42-column-move-smooth-photos от коммита задачи 41; по завершении — merge в master. Коммит: «42 - Перетаскивание колонок и сглаживание фото».

### Объём работ

**Перетаскивание колонок** — заголовок колонки тянется мышью на новое место (`goColMoving`).
- `OnColumnMoved` — переставить `FColumns` и ширины (`FUserWidth` / `FFitWidth`) вслед за сеткой; подгонка под окно — как сейчас.
- Колонка флажков остаётся первой: её не перетащить, и другую на её место не поставить.
- Клик по заголовку без перетаскивания сортирует как раньше; после перетаскивания сортировка не меняется. Правый клик — меню колонок (задача 41) — как раньше.
- Скрытые колонки (меню «Стовпці», правила «Країна» ↔ «Сюжет», «Numista UAH») сохраняют своё место в порядке: показанная снова колонка встаёт туда, где была.
- Запоминание — `CoinsCollection.ini`, `[Grid] Order` — ключи колонок через запятую (`cColumnIni`); неизвестные ключи пропускаются, новые колонки будущих версий — в конец, на своё место по умолчанию. «Типові стовпці» сбрасывает и порядок.

**Сглаживание фото** — в подробностях и в карточке монеты фото уменьшается один раз со сглаживанием (`HALFTONE`, как в просмотре) под размер рамки, пропорционально, по центру; при изменении размера рамки — заново. Файл повторно не читается (как сейчас). Миниатюры списка и просмотр фото не меняются.

**Помощь** — `main-window`: абзац о колонках (задача 41) — дополнить перетаскиванием. `whatsNew-ua.txt` — строка `(#42)`. Тех. документ — `[Grid] Order`.

### Не входит в задачу

- Сохранение ширин колонок и размера окна (отложенная задача `layout.ini`)
- Перестановка колонок в других окнах (импорт, выбор типа, продажи)

### Критерий приёмки

- Сборка Debug / Release без ошибок и предупреждений.
- Перетащить «Рік» перед «Номінал» → колонка на новом месте, данные в ней правильные, сортировка по клику работает; после перезапуска — так же.
- Колонку флажков сдвинуть нельзя.
- Скрыть и снова показать перемещённую колонку — она на своём новом месте; «Типові стовпці» — порядок по умолчанию.
- Фото в подробностях и в карточке — без «зерна» (сравнить с Numista), двойной клик — просмотр, как раньше.
- Ветка 42-column-move-smooth-photos смержена в master.

---

## Задача 43. Сглаживание миниатюр и фото без «зерна»

### Цель

Миниатюры в списке (задача 41) остаются «зернистыми», а фото в подробностях, карточке и просмотре сглажены не полностью (замечание тестировщика).

### Сейчас (анализ 06.11.2026)

- Перед уменьшением ставится `SetStretchBltMode(HALFTONE)` (`Thumbnail`, `ShowFittedPhoto`, `f_PhotoView`, `SaveScaledJpeg` для не-WIC картинок), затем `Canvas->StretchDraw`.
- `TCanvas::StretchDraw` для `TBitmap` (и JPEG — он рисует через свой `TBitmap`) вызывает `TBitmap.Draw`, а тот на экране 16+ бит сам ставит `STRETCH_DELETESCANS` (`Vcl.Graphics.pas`, `TBitmap.Draw`) — сглаживание отменяется, лишние строки и столбцы просто выбрасываются. Сильнее всего — у миниатюр (фото 600–1000 px → 32–56 px).

### Ветка

43-smooth-thumbnails от коммита задачи 42; по завершении — merge в master. Коммит: «43 - Сглаживание миниатюр и фото».

### Объём работ

- `SmoothStretchDraw(canvas, rect, graphic)` в `u_PhotoRepository`: картинка рисуется 1:1 во временный bitmap (фон — кисть холста, под прозрачностью PNG) и уменьшается напрямую `StretchBlt` с `HALFTONE` — VCL режим не подменяет.
- Используется в миниатюрах списка (`Thumbnail`), в подробностях и карточке (`ShowFittedPhoto`), при сохранении фото (`SaveScaledJpeg`, не-WIC) и в просмотре фото — только при уменьшении (увеличение — как есть: видны пиксели снимка, перерисовка крупного масштаба не тормозит).
- `whatsNew-ua.txt` — строка `(#43)`.

### Не входит в задачу

- Кубическая интерполяция WIC для миниатюр; кэш миниатюр на диске

### Критерий приёмки

- Сборка Debug / Release без ошибок и предупреждений.
- Миниатюры «Середня» / «Велика» — гладкие, без «зерна»; прокрутка 2000+ монет без заметных задержек.
- Фото в подробностях, карточке, просмотре (уменьшенное) — гладкое; увеличение в просмотре и перетаскивание — как раньше.
- Ветка 43-smooth-thumbnails смержена в master.

---

## Задача 44. Запоминать размеры окна, панелей и колонок

### Цель

Программа открывается так, как её оставили: положение и размер главного окна, ширина дерева, высота подробностей, ширины колонок, заданные мышью, размеры окон с таблицами. Сейчас, когда колонки можно выбирать и переставлять (задачи 41, 42), их ширины и размер окна теряются при каждом запуске.

### Сейчас (анализ 06.11.2026)

- Главное окно — `Position = poScreenCenter`, 1430×660 из `f_Main.dfm`; ничего из размеров не сохраняется. `CoinsCollection.ini` хранит только `[Grid] Hidden / RowHeight / Order`.
- Панели: дерево `tvNav` + `Splitter`, подробности `pnlDetails` + `splDetails`.
- Колонки: ширина, изменённая мышью, — `FUserWidth` / `FColWidths` по логической колонке (`SyncUserWidths`); остальные подгоняются под окно (`FitColumns`, задачи 34a, 35). При перезапуске ширины мышью теряются.
- Окна с изменяемым размером: выбор типа Numista (`f_NumistaChoose`, 640×340), продажи (`f_NumistaSales`, 800×440), импорт из Numista (`f_NumistaImport`, без dfm, 920×520), просмотр фото (`f_PhotoView`, без dfm, до 1080×720) — все `poOwnerFormCenter`. Карточка и настройки — диалоги фиксированного размера, не входят.
- Отложенная задача `layout.ini` (34a): в PawnShop — отдельный `%APPDATA%\...\layout.ini`; здесь все настройки в одном `CoinsCollection.ini`.

### Ветка

44-window-layout от коммита задачи 43; по завершении — merge в master. Коммит: «44 - Запоминать размеры окна, панелей и колонок».

### Объём работ

**Главное окно** — `CoinsCollection.ini`, раздел `[Window]`: положение и размер в обычном состоянии и признак «развёрнуто» (`Left`, `Top`, `Width`, `Height`, `Maximized`); пишется при закрытии, читается до показа.
- Развёрнутое окно: запоминается и обычный размер — «Восстановить» возвращает к нему.
- Сохранённое место не попадает на видимые мониторы (отключили второй монитор, сменили разрешение) — окно по центру с размером по умолчанию; размер больше рабочей области — уменьшается до неё.
- Свёрнутое при закрытии — открывается обычным.
- Другой масштаб экрана (DPI) — размеры пересчитываются (в ini — `PixelsPerInch`).

**Панели** — ширина дерева (`TreeWidth`) и высота подробностей (`DetailsHeight`), в разумных пределах (дерево и список не меньше минимума).

**Ширины колонок** — `[Grid] Widths` — только заданные мышью, по ключам `cColumnIni` (`year:60,value:90`); остальные подгоняются под окно как сейчас. «Типові стовпці» — сбрасывает и ширины.

**Окна с таблицами** — выбор типа Numista, продажи, импорт из Numista, просмотр фото: размер (не положение — по-прежнему по центру главного окна), раздел `[Windows]` (`NumistaChoose=640x340` …); не меньше `Constraints`, не больше рабочей области.

**Помощь** — `main-window`: одна фраза «размеры окна, панелей и колонок запоминаются». `whatsNew-ua.txt` — строка `(#44)`. Тех. документ — разделы `[Window]`, `[Windows]`, `[Grid] Widths`.

### Не входит в задачу

- Ширины колонок в окнах выбора типа, продаж и импорта
- Отдельный `layout.ini` в `%APPDATA%`; сброс всех размеров одной командой (достаточно удалить раздел из ini)

### Критерий приёмки

- Сборка Debug / Release без ошибок и предупреждений.
- Изменить размер и положение окна, ширину дерева, высоту подробностей, ширину «Рік» мышью → перезапуск → всё так же; остальные колонки подогнаны, последняя не обрезана.
- Развернуть окно → перезапуск → развёрнуто; «Восстановить» — прежний обычный размер.
- В ini подставить положение за пределами экрана → окно по центру.
- «Типові стовпці» — ширины по умолчанию.
- Окно продаж растянуть → закрыть → открыть снова — тот же размер.
- Ветка 44-window-layout смержена в master.

---

## Задача 45. Выпуск 0.4.0

### Цель

Выпустить версию 0.4.0 с задачами 38–44 и отправить тестировщикам: в ней исправлены их замечания (миниатюры, выбор и перестановка колонок, «зерно» фото, размеры окна) и добавлены продажи на аукционах.

### Сейчас (анализ 06.11.2026)

- Последний выпуск — 0.3.0 (задача 37, 03.11.2026, релиз v0.3.0 на GitHub).
- `whatsNew-ua.txt`: блок «Наступна версія (у розробці)» — строки #38–#44.
- Версия — в трёх местах: `Source/versionConfig.cpp` (`0.3.0.0`), `Source/_CoinsCollection.cbproj` (`VerInfo_MinorVer`, `FileVersion` / `ProductVersion`), `Setup/CoinsCollection.iss` (`AppVersion`).
- `README.md` — имя установщика `CoinsCollection-Setup-0.3.0.exe` в строке о SHA-256.
- Справка `testing` («Що перевірити») — по возможностям 0.3.0.

### Ветка

45-release-0.4.0 от коммита задачи 44; по завершении — merge в master, тег `v0.4.0`, релиз на GitHub (владелец). Коммит: «45 - Версия 0.4.0».

### Документация Numista API

- https://en.numista.com/api/doc/index.php, https://en.numista.com/api/doc/swagger.yaml — новое в выпуске: `getSalesRecords` (продажи, задача 38), `getType` (`title`, задача 39), `getCollectedItems` (импорт своей коллекции, задача 40)

### Объём работ

**Версия** — 0.4.0 в трёх местах (`versionConfig.cpp`, `.cbproj`, `.iss`); «Про програму» — 0.4.0.0.

**`whatsNew-ua.txt`** — «Наступна версія (у розробці)» → «2026-11-xx / 0.4.0» (дата сборки), пустой блок «Наступна версія» сверху.

**Release notes** — `Setup/ReleaseNotes/0.4.0.md`, английский и украинский: что нового с 0.3.0 (по строкам whatsNew #38–#44, коротко, по группам: Numista — продажи, название; список монет — колонки, миниатюры, перестановка, размеры; фото; импорт), установка поверх 0.3.0 (база и настройки сохраняются, при первом запуске резервная копия схемы не нужна — схема v12 от задачи 39 обновляется автоматически, копия `.v11.bak`), SHA-256.

**Сообщение тестировщикам** — `Setup/ReleaseNotes/0.4.0-testers-uk.md`: коротко, что исправлено по их замечаниям и что нового, ссылка на релиз, как обновиться (установить поверх), группа https://t.me/CoinsCol.

**Справка «Що перевірити»** (`testing`, en / uk) — пункты для новых возможностей: продажи на аукционах (одна монета), выбор / перестановка колонок и миниатюры, импорт своей коллекции Numista с ручным выбором монеты; размеры окна после перезапуска.

**Установщик** — `Setup\build-setup.bat` → `CoinsCollection-Setup-0.4.0.exe`; проверка: установка во временную папку и запуск; установка поверх 0.3.0 на копии (база v11 → v12, настройки сохранены); SHA-256 — в release notes и README (имя файла 0.4.0).

**Тех. документ** — раздел выпуска: строка 0.4.0, если там ведётся список версий.

### До релиза — владелец

- Проверить установщик у себя поверх 0.3.0 (своя база).
- Тег `v0.4.0` и релиз на GitHub — текст из `0.4.0.md`, файл установщика; «Source code» — как в 0.3.0.

### Не входит в задачу

- Ручной ввод тиража и металла (следующая задача)
- Скриншоты справки 12 / 13 / 14, тема на форуме Numista
- Цифровая подпись, автообновление

### Критерий приёмки

- Сборка Debug / Release без ошибок и предупреждений.
- «Про програму» — 0.4.0.0; whatsNew — блок 0.4.0 с датой.
- `CoinsCollection-Setup-0.4.0.exe` устанавливается во временную папку и запускается; поверх 0.3.0 — база обновляется до v12, настройки и фото на месте.
- SHA-256 в release notes и README совпадает с файлом.
- Ветка 45-release-0.4.0 смержена в master; релиз v0.4.0 опубликован владельцем.

---

## Задача 46. Колонки: без скрытия страны, выравнивание; чек-лист выпуска

### Цель

1. Колонка «Країна» не исчезает сама: пользователи видят галочку в меню «Стовпці», а колонки нет (замечание тестировщиков).
2. Выравнивание текста в колонке выбирает пользователь — по левому краю, по центру или по правому, как в Office (пожелание тестировщика «всё по правому краю»).
3. Чек-лист выпуска, чтобы не забыть инсталлятор в *Assets* (релиз 0.4.0 сначала вышел без файла).

### Сейчас (анализ 09.11.2026)

- `UpdateColumns`: при выбранной стране «Країна» скрыта, вместо неё «Сюжет»; «Сюжет» — только при выбранной стране (задача 27); правило действует поверх галочек меню (задача 41).
- Выравнивание зашито в `dgItemsDrawCell`: вправо — Рік, Вартість, #Numista, Рідкість, Тираж, Numista UAH; ✓ — по центру; остальные — влево; заголовки — влево.
- «Номінал» рисуется из двух частей: номинал и серая добавка из названия Numista (задача 39).
- Тех. документ, «Публикация на GitHub» — абзац, шаг «в Assets — инсталлятор» в середине; `Setup\build-setup.bat` в конце печатает только папку.

### Ветка

46-columns-align от коммита задачи 45; по завершении — merge в master. Коммит: «46 - Колонки: страна без скрытия, выравнивание».

### Объём работ

**Страна и сюжет** — обычные колонки: что отмечено в меню «Стовпці», то и видно, независимо от выбранного узла дерева. По умолчанию включены обе; «Сюжет» по-прежнему занимает свободное место. Правило «Numista UAH — только при включённых ценах» остаётся.

**Выравнивание** — в меню правого клика по заголовку пункт «Вирівнювання» для колонки под курсором: «Ліворуч» / «По центру» / «Праворуч» (отмечено текущее).
- По умолчанию — как сейчас.
- Заголовок колонки выравнивается так же (стрелка сортировки — справа, как сейчас).
- «Номінал» с серой добавкой: по центру / справа — номинал и добавка вместе как одна строка; не помещается — «…» в конце добавки, как сейчас.
- Для «Аверс» / «Реверс» пункт недоступен (миниатюры по центру).
- Запоминание — `CoinsCollection.ini`, `[Grid] Align` — только отличающиеся от умолчания: `year:l,value:c`; «Типові стовпці» сбрасывает.

**Чек-лист выпуска**
- `Setup\build-setup.bat` в конце печатает путь к инсталлятору, его SHA-256 (`Get-FileHash` через PowerShell) и короткий список: тег на master, заголовок, текст из `Setup\ReleaseNotes\<версия>.md`, **файл в Assets**, после Publish — проверить *Assets* и скачать.
- Тех. документ, «Публикация на GitHub» — нумерованный чек-лист; последний пункт — «после Publish: в Assets есть инсталлятор, скачивается, SHA-256 совпадает».

**Помощь** — `main-window`: абзац о колонках — без «страна скрывается», плюс выравнивание. `whatsNew-ua.txt` — строка `(#46)`. Тех. документ — `[Grid] Align`.

### Не входит в задачу

- Выравнивание в других окнах (выбор типа, продажи, импорт)
- Перенос по словам в ячейках

### Критерий приёмки

- Сборка Debug / Release без ошибок и предупреждений.
- Выбрать страну в дереве — «Країна» видна, если отмечена; снять галочку — скрыта при любом узле.
- «Рік» → «Вирівнювання → Ліворуч» — значения и заголовок слева; после перезапуска — так же; «Типові стовпці» — снова справа.
- «Номінал» по центру — номинал с добавкой Numista выглядит одной строкой.
- `build-setup.bat` печатает SHA-256 и чек-лист.
- Ветка 46-columns-align смержена в master.

---

## Задача 47. Список обмена из uCoin

### Цель

Импортировать список обмена uCoin (экспорт «Swap list») — монеты, которые пользователь предлагает на обмен, и показывать их отдельно от коллекции. Выгрузка на Numista как предметы «на обмен» — задача 47a: новый пользователь Numista быстро заполнит свой список обмена.

### Сейчас (анализ 09.11.2026)

- Образец: `progua (Swap list), 09.11.2026 - uCoin.net.xlsx` (в корне проекта, в git не добавлять) — 556 строк, 51 страна. Колонки: `Country`, `Denomination`, `Year`, `Var.`, `Subject`, `Condition`, `Value, UAH`, `Quantity`, `Number`, `Currency`, `Information`, `Reserve`, `Published`, `Information (Private)`.
  - **Нет `Period`** (в экспорте коллекции есть); есть `Currency` — 52 валюты.
  - `Year` — всегда один год; `Number` — KM# (467), Y# (62), UC# (23).
  - `Condition`: VF 316, XF 196, F 33, UNC 8, VG 1, пусто 2; `Quantity` 1–11.
  - `Information` (30 строк) — заметка для партнёров по обмену: «VF-», «F, 50% of price», «Заводской брак…»; `Reserve` — «reserve» (1 строка); `Information (Private)` — пусто.
- Сверка с коллекцией владельца (2321 монета): 137 строк — та же монета (страна, номинал, год, номер) есть в коллекции (дубли), 419 — только на обмен. Значит, обмен — отдельные экземпляры, а не отметка у монеты коллекции.
- В программе обмена нет. Колонка `Swap` экспорта коллекции — заметка «с кем был обмен» (`swap_info`), не список обмена.
- Модель: `coins` (монета: период, номинал, год, номер…) + `coin_items` (экземпляры); список строится по экземплярам (`LoadAll`: `FROM coin_items JOIN coins`).
- Импорт коллекции (`TCoinImporter`) требует колонку `Period` — файл обмена сейчас не импортируется (ошибка колонок).

### Ветка

47-swap-list от коммита задачи 46; по завершении — merge в master. Коммит: «47 - Список обмена из uCoin».

### Объём работ

**Схема v13** — `coin_items.list TEXT`: `NULL` — коллекция, `swap` — обмен (`wish` — задача 48). Резервная копия `.v12.bak` — как обычно.

**Импорт** — та же команда «Файл → Імпорт з uCoin (.xlsx)» сама узнаёт файл по заголовку: коллекция (есть `Period`), обмен (`Reserve` / `Information`), желаемое (задача 48; пока — сообщение «буде в наступній версії»). Проверка языка (задача 32) — для всех.
- Монета — как при импорте коллекции (страна, номинал, год, разновидность, номер); такая монета уже есть (например, в коллекции) — экземпляр обмена добавляется к ней, иначе новая монета.
- Период (в файле его нет; решение владельца 10.11.2026): в базе есть монета той же страны с тем же номером (`Number`, например `KM# 79`) — её период; нет — период **не заполняется**: страна монеты держится через период, поэтому у страны заводится период с пустым названием, в колонке «Період» пусто. Позже период выбирается в карточке или при добавлении «по образцу» (добавление на обмен прямо в программе, в обход uCoin).
- Валюта — из `Currency` файла.
- Поля: `Condition`, `Quantity`, `Value, UAH` → оценка, `Published` → дата публикации, `Information` → комментарий экземпляра, `Reserve` → в комментарий экземпляра «reserve», `Information (Private)` → в комментарий экземпляра с пометкой «приватно:».
- Повторный импорт — синхронизация списка обмена: совпавшие экземпляры обмена обновляются (состояние, количество, оценка, комментарий), новые добавляются, отсутствующие в файле — список и вопрос «удалить из обмена?»; экземпляры коллекции не трогаются.
- Итог импорта — добавлено / обновлено / удалено, сколько монет новых, сколько уже были в коллекции.

**Связь с Numista из кэша** (дополнение владельца 10.11.2026; пример — Austria 2 hellers KM# 2801: в коллекции 1912 связан, на обмен 1902 и 1908 — тот же тип) — после импорта (и повторного) монеты обмена без связи связываются **без запросов к Numista**:
- тип — от монеты той же страны с тем же номером (как в «Автозв'язок», задача 28); номер ведёт к нескольким типам — по годам типа из `numista_types`, не однозначно — не связывать;
- выпуск — из `numista_issues` по году, если такой год у типа один; иначе — без выпуска (N# серым);
- характеристики и цены — уже в базе по типу и выпуску;
- фото типа из Numista — копия с монеты того же типа (локально), если у монеты фото типа нет;
- в итоге импорта — «Пов'язано з Numista з кешу: N (з випуском: M)».

**Дерево** — узел «На обмін (N)» (как «Позначені»): экземпляры обмена всех стран. Остальные узлы (Усі, континенты, страны) и итоги в строке состояния — только коллекция; в узле «На обмін» — итоги обмена.

**Карточка монеты** — у экземпляра выбор «Колекція / На обмін»: перенести экземпляр между списками.

**Добавление вручную** — монету, которой нет в коллекции, можно сразу добавить на обмен: в карточке новой монеты выбрать «На обмін» — монета появляется только в узле «На обмін». Выбран узел «На обмін» — «Додати» и «Додати за зразком» сразу ставят «На обмін».

**Подробности** — строка «На обмін: N шт.» у монеты коллекции, у которой есть экземпляры обмена; у экземпляра обмена — «У колекції: N шт.».

**Колонка «Обмін»** (меню «Стовпці», по умолчанию включена, сортируется): в коллекции — сколько таких же монет на обмен (пусто — нет); в узле «На обмін» — ✓, если такая монета есть в коллекции (дубль). «Такая же» — та же запись монеты (страна, номинал, год, разновидность, номер): импорт прикрепляет экземпляр обмена к ней.

**Помощь** — `import` (список обмена: как выгрузить на uCoin, что импортируется), `main-window` (узел «На обмін»). `whatsNew-ua.txt` — строка `(#47)`. Тех. документ — схема v13, распознавание файлов uCoin.

### Задача 47a (следом, отдельный коммит) — обмен на Numista

Документация: https://en.numista.com/api/doc/index.php, https://en.numista.com/api/doc/swagger.yaml — `addCollectedItems` / `editCollectedItem` (поле `for_swap` — «Indicate whether the item is available for swap», `public_comment`), `getCollectedItems` (возвращает `for_swap`), `deleteCollectedItem`.
- Выгрузка экземпляров обмена — с `for_swap = true`, `Information` → `public_comment` (видно партнёрам). Отдельного списка обмена на Numista нет: предмет на обмен — предмет коллекции с отметкой `for_swap`; монета, которая в программе только на обмен, на Numista будет предметом с этой отметкой.
- Перенос выгруженного экземпляра между «Колекція» / «На обмін» — `editCollectedItem` (`for_swap`).
- Импорт своей коллекции Numista (задачи 20, 40): предметы с `for_swap` — в список обмена.
- Удаление из обмена при повторном импорте у выгруженного — вопрос: удалить и на Numista / оставить.

### Не входит в задачу

- Список желаемого (задача 48)
- Экспорт списка обмена в файл; сопоставление «у кого что есть» между пользователями

### Критерий приёмки

- Сборка Debug / Release без ошибок и предупреждений; база v12 → v13 с копией.
- Импорт образца: 556 строк — экземпляры обмена; 137 — к существующим монетам коллекции, остальные — новые монеты; узел «На обмін (556)»; итоги коллекции не изменились.
- Повторный импорт того же файла — ничего не добавлено, не удалено.
- Импорт файла коллекции — как раньше.
- Новая монета с «На обмін» в карточке — только в узле «На обмін», итоги коллекции не изменились.
- Колонка «Обмін»: у 137 монет коллекции — количество на обмен; в узле «На обмін» у тех же 137 — ✓.
- Ветка 47-swap-list смержена в master.

---

## Задача 48. Список желаемого из uCoin

### Цель

Импортировать список желаемого uCoin (экспорт «Wish list») — монеты, которые пользователь ищет, и показывать их отдельно: что искать, с данными и фото из каталога Numista; видеть, когда желаемая монета уже появилась в коллекции.

### Сейчас (анализ 15.11.2026)

- Образец: `D:\My_project\progua (Wish list), 09.11.2026 - uCoin.net.xlsx` (вне репозитория) — 231 строка, 31 страна. Колонки: `Country`, `Denomination`, `Year`, `Var.` (пусто), без названия (колонка E — сюжет, 19 строк: «Nikola Tesla», «Kennedy Half Dollar»), `Condition`, `Number`.
  - **Нет `Period`, `Currency`, `Quantity`, цены.**
  - `Year`: диапазон «1994-2022» — 123 строки (любой год типа), один год — 108.
  - `Condition` — желаемое наименьшее состояние: VF 225, XF 3, пусто 3.
  - `Number` — KM# 216, Y# 8, UC# 6.
- Сверка с коллекцией владельца (09.11): ни одна строка не совпадает с типом (страна + номер) в коллекции.
- Уже есть (задачи 47–47b):
  - `coin_items.list` (схема v13) — `NULL` коллекция, `swap` обмен; `wish` предусмотрен.
  - «Файл → Імпорт списку бажаних з uCoin (.xlsx)...» (`actImportWish`) — файл узнаётся по заголовку (`ufWish`: есть `Number`, нет `Quantity` и `Period`), пока сообщение «буде в наступній версії».
  - `TCoinRepository::SyncList` — синхронизация списка: период по номеру, историческое государство-«страна» -> страна и период коллекции («German Empire» -> Germany / German Empire), пробный проход, отсутствующие в файле.
  - `ImportSwapList` — окно с кнопками-действиями, копия базы, связь из кэша (`LinkSwapFromCache`).
  - «Видалити позначені» (47b), импорт коллекции не трогает списки (`list IS NULL`).
  - Диапазон лет монеты — `coins.year` / `year_to` (задача 20).
- API Numista (https://en.numista.com/api/doc/index.php, https://en.numista.com/api/doc/swagger.yaml): операций со списком желаемого (wishlist / want list) **нет** — список живёт только в программе; связь с каталогом — обычная (`searchTypes`, `getType`, `getIssues`).

### Ветка

48-wish-list от коммита задачи 47b; по завершении — merge в master. Коммит: «48 - Список желаемого из uCoin».

### Объём работ

**Модель** — экземпляр с `list = 'wish'`: состояние — желаемое наименьшее (пусто — любое), количество 1; монета — с диапазоном лет («2008–2026»), сюжет из колонки E.

**Импорт** — «Імпорт списку бажаних з uCoin (.xlsx)...» (тот же путь, что у обмена: `SyncList` с `wish`).
- Разбор желаемого: год «гггг-гггг» -> `Year` / `YearTo`; сюжет — из колонки без заголовка между `Var.` и `Condition`; количество 1.
- Период и валюта (в файле их нет; решение владельца 10.11.2026): монета той же страны с тем же номером в базе — её период и валюта; нет — не заполняются (период с пустым названием у страны, валюта пустая). Историческое государство-«страна» — как в обмене.
- Монета ищется как при импорте коллекции (с диапазоном лет); нет — новая монета.
- Повторный импорт — синхронизация, как у обмена: окно с итогом и кнопками «Імпортувати» / «Імпортувати й прибрати відсутні (N)» / «Імпортувати, відсутні залишити» / «Скасувати»; отсутствующие — списком.
- Связь с Numista из кэша (как у обмена, без запросов): тип — от монеты той же страны с тем же номером; выпуск — только для одного года (для диапазона — без выпуска); фото типа — копия.

**Дерево** — узел «Бажані (N)» (en: «Wish list») после «На обмін». Итоги коллекции его не включают; в узле — итоги желаемого.

**«Вже є в колекції»** — строка желаемого выделяется (жирным / цветом), если в коллекции есть экземпляр той же монеты: тот же тип Numista или та же страна и номер, год коллекции — в годах желаемого. В подробностях — «Є в колекції: 1912, 1914» (годы). Пора убрать из желаемого — «Видалити позначені» или карточка.

**Колонки** — «Обмін» и ✓ у желаемого пустые (на Numista желаемого нет).

**Numista** — желаемое связывается с каталогом как обычные монеты (автозв'язок по номеру и стране, ручная связь); «Вивантажити» желаемое пропускает — в итоге выгрузки строка «Бажані на Numista не вивантажуються: N»; «Вивантажити в Numista» для одной монеты желаемого недоступно.

**Карточка монеты** — «Список: Колекція / На обмін / Бажані». В узле «Бажані» «Додати» и «Додати за зразком» сразу ставят «Бажані».

**Помощь** — `import` (список бажаних), `main-window` (узел, выделение «вже є»), `numista-upload` (бажані не вивантажуються). `whatsNew-ua.txt` — строка `(#48)`. Тех. документ — разбор желаемого.

### Не входит в задачу

- Выгрузка желаемого на Numista (нет в API)
- Подбор партнёров по обмену («у кого есть то, что я ищу»)
- Добавление в желаемое прямо с Numista (поиск типа -> «хочу»)

### Критерий приёмки

- Сборка Debug / Release без ошибок и предупреждений.
- Импорт образца: 231 экземпляр в «Бажані», диапазоны лет сохранены («2008–2026»), сюжеты на месте; итоги коллекции и обмена не изменились; повторный импорт — «без змін 231».
- Файл желаемого в команде импорта коллекции / обмена — подсказка нужной команды.
- Автозв'язок желаемого находит типы по номеру; «Вивантажити» их пропускает.
- Экземпляр той же монеты (год в диапазоне) в коллекции — строка желаемого выделена, в подробностях — годы.
- Ветка 48-wish-list смержена в master.

---

## Задача 47b. Удалить отмеченные

### Цель

Удалить сразу все отмеченные экземпляры — например, весь список обмена, чтобы импортировать его заново с нуля (владелец не может проверить импорт обмена с начала, база уже с обменом). Пригодится и для коллекции.

### Сейчас (анализ 11.11.2026)

- «Колекція → Видалити» (`actDelete`) — только текущая строка; экземпляр и монета без экземпляров удаляются (`TCoinRepository::Delete`, фото — тоже).
- Отметки — `FChecked`; команды для отмеченных — в меню Numista и в контекстном меню (раздел «Позначені: N»).
- Выгруженные экземпляры при отвязке (задача 26) — вопрос: удалить на Numista (`deleteCollectedItem`) или оставить.

### Ветка

47b-delete-checked от коммита задачи 47a; по завершении — merge в master. Коммит: «47b - Удалить отмеченные».

### Документация Numista API

https://en.numista.com/api/doc/index.php, https://en.numista.com/api/doc/swagger.yaml — `deleteCollectedItem` (DELETE /users/{user_id}/collected_items/{item_id}).

### Объём работ

**Команда** «Колекція → Видалити позначені...» и в контекстном меню (раздел «Позначені»): все отмеченные экземпляры — коллекции и обмена, из любого узла; нет отмеченных — команда недоступна.
- Подтверждение: сколько экземпляров (из них на обмен), «перед видаленням робиться копія бази».
- Монета без оставшихся экземпляров удаляется вместе с фото (как «Видалити»); остались экземпляры (например, коллекции) — монета остаётся.
- Выгруженные на Numista — отдельный вопрос: «Так» — удалить и на Numista (запрос на каждый; квота проверяется), «Ні» — оставить там, «Скасувати» — ничего не удалять. Ошибка Numista — остановка: удалённые на Numista удаляются и в программе, остальные остаются (с отметкой), в итоге — ошибка.
- Копия базы перед удалением — `<база>.before-delete-<время>.bak`.
- Итог: удалено экземпляров, монет, на Numista.

**Помощь** — `main-window` (или `checks`): удаление отмеченных. `whatsNew-ua.txt` — строка `(#47b)`.

### Не входит в задачу

- Корзина / отмена удаления (есть копия базы)

### Критерий приёмки

- Сборка Debug / Release без ошибок и предупреждений.
- «На обмін» → флажок в заголовке → «Видалити позначені» → подтверждение → список обмена пуст, коллекция не изменилась (монеты коллекции с обменом остались).
- Выгруженные на Numista: «Ні» — остаются на Numista; «Скасувати» — ничего не удалено.
- Копия базы `before-delete-…` создана.
- Ветка 47b-delete-checked смержена в master.

---

## Задача 49. Выпуск 0.5.0

### Цель

Выпустить версию 0.5.0 с задачами 46–48 и отправить тестировщикам: списки обмена и желаемого из uCoin, обмен на Numista, «Видалити позначені», колонки (выравнивание, страна без скрытия).

### Сейчас (анализ 15.11.2026)

- Последний выпуск — 0.4.0 (задача 45, 06.11.2026).
- `whatsNew-ua.txt`: «Наступна версія (у розробці)» — строки #46–#48.
- Версия — `Source/versionConfig.cpp` (`0.4.0.0`), `Source/_CoinsCollection.cbproj` (`VerInfo_MinorVer`, `FileVersion` / `ProductVersion`), `Setup/CoinsCollection.iss` (`AppVersion`).
- Схема базы — v13 (задача 47); у 0.4.0 — v12: при установке поверх обновится автоматически, копия `.v12.bak`.
- `Setup\build-setup.bat` печатает SHA-256 и чек-лист публикации (задача 46); тех. документ — «Публикация на GitHub», нумерованный чек-лист.
- Справка: список желаемого на Numista добавляется только на сайте (в API нет) — шаги нашёл владелец 15.11.2026: страница типа → «Manage my collection» → «I wish to get this coin»; список — https://en.numista.com/souhaits/liste_veux.php?wish=1.

### Ветка

49-release-0.5.0 от коммита задачи 48; по завершении — merge в master, тег `v0.5.0`, релиз на GitHub (владелец). Коммит: «49 - Версия 0.5.0».

### Документация Numista API

- https://en.numista.com/api/doc/index.php, https://en.numista.com/api/doc/swagger.yaml — новое в выпуске: `addCollectedItems` / `editCollectedItem` с `for_swap` и `public_comment` (обмен, задача 47a), `deleteCollectedItem` (задачи 47a, 47b); операций со списком желаемого в API нет.

### Объём работ

**Версия** — 0.5.0 в трёх местах; «Про програму» — 0.5.0.0.

**`whatsNew-ua.txt`** — «Наступна версія» -> «2026-11-xx / 0.5.0 — списки обміну й бажаних» (дата сборки), сверху пустой блок «Наступна версія».

**Справка** — `import`, «Список бажаних з uCoin»: абзац «Список бажаних на Numista» — в API Numista его нет, программа не выгружает; добавить вручную: страница типа (ссылка «N# …» в подробностях) -> «I wish to get this coin»; где посмотреть список. «Що перевірити» (`testing`): пункты для обмена (импорт, «Обмін», выгрузка одной монеты, «Видалити позначені»), желаемого (импорт, подсветка «вже є»), выравнивания колонок.

**Release notes** — `Setup/ReleaseNotes/0.5.0.md`, английский и украинский: что нового с 0.4.0 (по группам: списки обмена и желаемого; Numista — обмен; колонки; удаление отмеченных), установка поверх 0.4.0 (схема v13, копия `coins.v12.bak`), SHA-256; заголовок релиза — «Coins Collection 0.5.0 — swap and wish lists» (без дублирующего `## ...` в описании).

**Сообщение тестировщикам** — `Setup/ReleaseNotes/0.5.0-testers-uk.md`: что нового, как обновиться, как импортировать списки обмена и желаемого (экспорт на uCoin, команды меню), группа https://t.me/CoinsCol.

**Установщик** — `Setup\build-setup.bat` -> `CoinsCollection-Setup-0.5.0.exe`; проверка: установка поверх 0.4.0 во временную папку (база v12 -> v13, настройки сохранены), удаление тестовой установки; SHA-256 — из вывода скрипта в release notes; README — имя файла 0.5.0 в строке проверки SHA-256 и строка о списках обмена и желаемого.

### До релиза — владелец

- Установить поверх своей 0.4.0 (своя база) — проверить.
- По чек-листу `build-setup.bat`: тег `v0.5.0`, заголовок, текст из `0.5.0.md`, **файл в Assets**, после Publish — проверить Assets и SHA-256.

### Не входит в задачу

- Выгрузка желаемого на Numista (нет в API; письмо в Numista — отдельно)
- Ручной ввод тиража и металла; колонка «На обмін» в окне импорта из Numista

### Критерий приёмки

- Сборка Debug / Release без ошибок и предупреждений.
- «Про програму» — 0.5.0.0; whatsNew — блок 0.5.0 с датой.
- `CoinsCollection-Setup-0.5.0.exe` устанавливается поверх 0.4.0 во временную папку: база обновляется до v13, настройки на месте.
- SHA-256 в release notes совпадает с файлом.
- Ветка 49-release-0.5.0 смержена в master; релиз v0.5.0 опубликован владельцем, установщик в Assets.

---

## Задача 50. Вложенные страны (перетаскивание в дереве)

### Цель

Тестировщику неудобно, что исчезнувшие государства лежат отдельно в «Зниклі держави», а страны без континента — в «Без континенту». Нужно, чтобы страну можно было перетащить мышью в дереве:
- **на другую страну** — она становится вложенной: Prussia, Germany - GDR, Germany - Third Reich внутри Germany;
- **на континент** — Ceylon в Asia;
- **обратно** — на «Без континенту» или «Зниклі держави».

Страна при вложении **не сливается** с другой: она остаётся страной со своими периодами, эмитентом Numista и монетами. Повторный импорт из uCoin и Numista работает как раньше.

### Сейчас (анализ 16.11.2026)

- **Схема v13.** `countries (id, name, id_continent, is_exist, numista_issuer)`. Исчезнувшая страна: реальный континент и `is_exist = 0` (`u_Database.cpp`, `SeedReferenceData`). `TCountry` (`u_CoinTypes.h:210`): `Id`, `Name`, `ContinentId`, `IsExist`, `NumistaIssuer`.
- **Дерево** (`TfmMain::BuildTree`, `f_Main.cpp:3579`): «Моя колекція» → континенты (существующие страны с монетами) → «Без континенту» (если есть монеты) → «Зниклі держави» (все `is_exist = 0`, независимо от континента). Счётчики — экземпляры коллекции по странам (`byCountry`). Узлы: `nkAll`, `nkContinent`, `nkNoContinent`, `nkExtinct`, `nkCountry`, ключ `Kind:Id` хранит раскрытие и выбор.
- **Фильтр** — `TfmMain::MatchNode` (`f_Main.cpp:3700`): страна записи → узел по `IsExist` / `ContinentId` / `Id`.
- **Перетаскивания в дереве нет.** `tvNav` без `DragMode` и без контекстного меню.
- **Справочник** «Довідники → Країни» (`f_Reference`): континент (`cbContinent`), «Існує» (`chkExists`), фильтр «Лише без континенту». `TLookupRepository::UpdateCountry` пишет `id_continent`, `is_exist`. `DeleteCountry` удаляет только страну без монет.
- **Импорт** (uCoin, Numista, списки) ищет страну по названию (`FindOrCreateCountry`, `u_LookupRepository.cpp:127`). У найденной страны ничего не меняет, новую создаёт без континента. Страны и периоды импорт не удаляет. Значит, вложение повторный импорт не затронет.
- **Пример** (база владельца, число монет): Germany 74, Prussia 2 (зникла), Germany - GDR 23 (зникла), Germany - Third Reich 11 (зникла), Ceylon 1 (зникла).

### Ветка

50-nested-countries от коммита задачи 49. Коммит: «50 - Вложенные страны».

### Документация Numista API

- https://en.numista.com/api/doc/index.php, https://en.numista.com/api/doc/swagger.yaml — запросы к API в задаче не меняются. Эмитент Numista остаётся у страны и периода, поиск и выгрузка работают как раньше.

### Объём работ

**База — v14.** `ALTER TABLE countries ADD COLUMN id_parent INTEGER REFERENCES countries(id)`. NULL — страна верхнего уровня. `TCountry::ParentId` (0 — нет), `Countries()` читает поле, `UpdateCountry` / `AddCountry` пишут. Копия `coins.v13.bak` — как при прошлых миграциях.

**Правила вложения:**
- один уровень: родитель — страна без родителя; страну, в которую уже вложены другие, нельзя вложить (сообщение: «Спочатку вийміть вкладені країни»);
- в саму себя — нельзя;
- вложенная страна показывается **только под родителем**, там, где находится родитель (континент, «Без континенту», «Зниклі держави»). Свои `id_continent` и `is_exist` у неё сохраняются для случая, когда её вынут.

**Дерево:**
- под узлом страны — вложенные страны с монетами (по алфавиту);
- счётчик родителя = свои монеты + монеты вложенных;
- родитель показывается, если монеты есть у него или у вложенных;
- счётчики континента, «Без континенту», «Зниклі» считают вложенные страны по месту родителя.

**Фильтр.**
- Узел родителя показывает монеты родителя и вложенных; узел вложенной страны — только её монеты.
- `MatchNode` для континента, «Без континенту», «Зниклі» берёт место родителя.

**Перетаскивание** (`tvNav`: начало перетаскивания только с узла страны; подсветка допустимой цели; курсор «нельзя» на недопустимой):

| Куда бросить | Что меняется |
|---|---|
| страна | `id_parent` = эта страна (по правилам выше) |
| континент | `id_parent` = NULL, `id_continent` = континент, `is_exist` = 1 — страна уходит из «Зниклі» под континент (**подтвердить**) |
| «Без континенту» | `id_parent` = NULL, `id_continent` = NULL, `is_exist` = 1 |
| «Зниклі держави» | `id_parent` = NULL, `is_exist` = 0, континент сохраняется |
| «Моя колекція», «На обмін», «Бажані», «Відмічені» | нельзя |

После броска:
- дерево перестраивается, узел-цель раскрыт, выбрана перенесённая страна;
- вопросов нет, всё обратимо перетаскиванием обратно, копия базы не нужна.

**Справочник «Країни»:**
- поле «Входить у країну» (список стран верхнего уровня, пусто — нет) с теми же правилами;
- `DeleteCountry` у страны без монет делает её вложенные страны верхнего уровня.

**Тексты** — `Lang/en.ini`, `Lang/uk.ini` (поле справочника, сообщения о запрете).

**Справка:**
- `main-window` — дерево: как перетащить страну на страну или континент, как вынуть обратно, что вложение не меняет импорт;
- `references` — поле «Входить у країну».

**Документация** — `whatsNew-ua.txt` (#50), тех. документ: миграция v14.

**Чек-лист выпуска** (после 0.5.0: версия и справка не попали в коммит, тег был `v0.5.5`) — `Setup\build-setup.bat`: предупреждение, если есть незакоммиченные изменения (`git status`); в шагах — точная версия из имени инсталлятора (`ReleaseNotes\a.b.c.md`, тег `va.b.c`); тех. документ — шаг «всё закоммичено» и «тег точно как версия».

**Название и версия в заголовке** (по просьбе владельца 16.11.2026) — название не переводится: «Coins Collection» и в украинском интерфейсе (`uk.ini` `[fmMain] Caption`, заголовок справки, первая фраза `index`). Заголовок главного окна — «Coins Collection 0.5.0» (версия без последнего «.0»), не меняется при смене языка.

### Не входит в задачу

- Слияние стран (перенос периодов в другую страну).
- Периоды как отдельный уровень дерева.
- Вложение больше одного уровня; ручной порядок стран.
- Перетаскивание монет между странами.

### Критерий приёмки

- Сборка Debug / Release без ошибок и предупреждений.
- База v13 открывается, обновляется до v14 (копия `coins.v13.bak`), данные на месте.
- Prussia, Germany - GDR, Germany - Third Reich перетаскиваются на Germany. Они показываются внутри Germany, счётчик Germany = его счётчик + счётчики трёх вложенных, «Зниклі держави» уменьшается на счётчики трёх вложенных.
- Ceylon перетаскивается на Asia и показывается там. Prussia, перетащенная на «Зниклі держави», возвращается туда.
- Страну с вложенными нельзя вложить в другую; страну нельзя вложить в себя или во вложенную.
- Повторный импорт коллекции из uCoin: вложение и континенты сохраняются, монеты на местах.
- Вложение и континент видны и меняются в «Довідники → Країни»; после перезапуска всё на месте.

---

## Задача 51. Миниатюры: свои фото и фото Numista отдельными колонками

### Цель

Замечание тестировщика: если загружены свои фото, в миниатюрах таблицы видны только они, фото каталога пропадает. Нужно видеть и то, и другое, например «моя монета и эталон» у динариев. Решение (вариант владельца):
- колонки «Аверс» и «Реверс» показывают **только свои** фото, иначе пусто;
- новые колонки «Аверс Numista» и «Реверс Numista» показывают **только фото каталога**.

### Сейчас (анализ 16.11.2026)

- **Колонки миниатюр** (задача 41): `icObverse`, `icReverse` в `TItemColumn` (`f_Main.h`). Ключи ini — `obverse`, `reverse` (`cColumnIni`), заголовки — `Main.Column.Obverse` / `Reverse`.
- **Что в ячейке** — `TfmMain::ThumbFile` (`f_Main.cpp:4178`): фото экземпляра, иначе фото типа (`FPhotos->PhotoFile(0, CoinId, …)`). Кэш `FThumbFiles` по ключу `Id * 2 + сторона`, битмапы — `FThumbs`.
- **Двойной клик** по миниатюре (`dgItemsDblClick`) — `OpenPhotoView(индекс, сторона, isType)`; пустая ячейка — картка монеты.
- **Ширина** колонок миниатюр — `SetRowHeight`: `max(56, высота строки + 8)`; ширины мышью и выравнивание для них не сохраняются. При включении в узкой строке — средняя высота (`ColumnMenuClick`).
- **Настройки** — `[Grid] Hidden` (ключи скрытых, по умолчанию `obverse,reverse`), `Order`, `Align`, `Widths` — по текстовым ключам. Колонки, которой нет в `Hidden`, показываются: без миграции новые колонки появились бы у всех.
- **Панель подробностей** (свои фото и фото типа, переключатель ⇄, задача 30) и просмотр фото не меняются.

### Ветка

51-thumb-columns от коммита задачи 50. Коммит: «51 - Миниатюры своих фото и фото Numista».

### Документация Numista API

- https://en.numista.com/api/doc/index.php, https://en.numista.com/api/doc/swagger.yaml — запросов к API в задаче нет. Фото типа уже в `Photos\` (getType, задача 17b).

### Объём работ

**Колонки** (`TItemColumn` — в конец, перед `icCount`: `icTypeObverse`, `icTypeReverse`; `cColumnKeys`, `cColumnIni` = `typeobverse`, `typereverse`, `cDefaultWidths`):

| Колонка | en | uk | Что в ячейке |
|---|---|---|---|
| `icObverse` / `icReverse` | My obverse / My reverse | Мій аверс / Мій реверс | своё фото экземпляра, иначе пусто |
| `icTypeObverse` / `icTypeReverse` | Numista obverse / Numista reverse | Аверс Numista / Реверс Numista | фото типа (каталога), иначе пусто |

- `ThumbFile(запись, сторона, тип)` — фото только экземпляра или только типа; кэш по ключу с учётом типа.
- Все места, где сейчас `c == icObverse || c == icReverse` (ширина, выравнивание по центру, без сохранения ширины мышью, средняя высота при включении, «Типові стовпці» — скрыты), — для всех четырёх (функция `IsThumbColumn`).
- Ширина колонок миниатюр — не уже заголовка (заголовок «Аверс Numista» не обрезается): `max(ширина текста заголовка + отступы, высота строки + 8)`.
- Двойной клик: своя колонка — просмотр своих фото, колонка Numista — фото каталога; пустая ячейка — картка, как сейчас.

**Миграция настроек** — чтобы у тех, кто уже включил миниатюры, фото каталога не пропали:
- новый ключ `[Grid] TypeThumbs=1` (новые колонки известны);
- нет ключа: `typeobverse` / `typereverse` скрыты или показаны так же, как `obverse` / `reverse` сейчас; затем ключ записывается;
- по умолчанию (новая установка) — `Hidden=obverse,reverse,typeobverse,typereverse`.

**Тексты** — `Lang/en.ini`, `Lang/uk.ini`: заголовки четырёх колонок (они же в меню «Стовпці»).

**Справка** — `main-window` (колонки, миниатюры): свои фото и фото Numista — разные колонки, можно включить все четыре; `photos` — где видны свои фото и фото каталога (таблица, панель с ⇄, картка). **Документация** — `whatsNew-ua.txt` (#51), тех. документ: `[Grid] TypeThumbs`.

### Не входит в задачу

- Четыре фото одновременно на панели подробностей (переключатель ⇄ остаётся).
- Фото в отдельной колонке у списков обмена и желаемого иначе, чем у коллекции (колонки общие).

### Критерий приёмки

- Сборка Debug / Release без ошибок и предупреждений.
- Монета со своими фото и фото каталога (денарий 174): «Мій аверс / реверс» — свои, «Аверс / Реверс Numista» — каталог.
- Монета только с фото каталога: свои колонки пустые, колонки Numista — фото; монета только со своими фото — наоборот.
- Двойной клик по каждой из четырёх колонок открывает нужное фото; по пустой — картка.
- Настройки 0.5.0 с включёнными «Аверс / Реверс»: после обновления включены все четыре колонки; с выключенными — новые тоже скрыты. «Типові стовпці» — все четыре скрыты.
- Заголовки не обрезаются; ширина, порядок и видимость колонок сохраняются после перезапуска.

---

## Задача 52. Выпуск 0.6.0

### Цель

Выпустить 0.6.0 с задачами 50 и 51 сегодня (21.11.2026): тестировщики ждут больше недели. Релиз — на GitHub (по нему видна статистика скачиваний). На этом компьютере вход на сайт GitHub временно недоступен (восстановление 2FA, 1–3 рабочих дня), push по SSH работает; PR и релиз владелец делает с соседнего компьютера, где сессия `dimaburkov` действует: туда переносится **тот же файл** инсталлятора.

### Сейчас (анализ 21.11.2026)

- Последний выпуск — 0.5.0 (задача 49, 15.11.2026). `whatsNew-ua.txt`: «Наступна версія» — #50, #51.
- Версия — `Source/versionConfig.cpp` (`0.5.0.0`), `Source/_CoinsCollection.cbproj` (`VerInfo_MinorVer`, `FileVersion` / `ProductVersion`), `Setup/CoinsCollection.iss` (`AppVersion`); тех. документ — версия в двух местах.
- Схема базы — v14 (задача 50), у 0.5.0 — v13: при установке поверх обновится сама, копия `coins.v13.bak`. Настройки миниатюр — миграция `[Grid] TypeThumbs` (задача 51).
- Заголовок окна показывает версию (задача 50): после сборки — «Coins Collection 0.6.0».
- `Setup\build-setup.bat` — SHA-256, предупреждение о незакоммиченных изменениях, чек-лист (задача 50).

### Ветка

52-release-0.6.0 от коммита задачи 51. Коммит: «52 - Выпуск 0.6.0». Push по SSH отсюда; PR и merge — с соседнего компьютера (или локальное слияние в TortoiseGit и push master).

### Документация Numista API

- https://en.numista.com/api/doc/index.php, https://en.numista.com/api/doc/swagger.yaml — в выпуске запросы к API не менялись.

### Объём работ

**Версия** — 0.6.0 в трёх местах и в тех. документе; «Про програму» — 0.6.0.0, заголовок окна — «Coins Collection 0.6.0».

**`whatsNew-ua.txt`** — блок «2026-11-21 / 0.6.0 — вкладені країни, мініатюри своїх фото й фото Numista», сверху пустой «Наступна версія».

**Release notes** — `Setup/ReleaseNotes/0.6.0.md` (en + uk, как 0.5.0): что нового с 0.5.0, установка поверх 0.5.0 (схема v14, копия `coins.v13.bak`), SHA-256; заголовок релиза — «Coins Collection 0.6.0 — nested countries and photo columns».

**Сообщение тестировщикам** — `Setup/ReleaseNotes/0.6.0-testers-uk.md`: что нового; ссылка на релиз `v0.6.0`; как установить поверх; что проверить (перетаскивание стран, четыре колонки фото).

**Справка** — «Що перевірити» (`testing`): пункты 10 «Вкладені країни» и 11 «Колонки фото».

**Установщик** — `Setup\build-setup.bat` → `CoinsCollection-Setup-0.6.0.exe`; проверка: установка поверх 0.5.0 во временную папку (база v13 → v14, настройки на месте), удаление тестовой установки. SHA-256 — в release notes и сообщении тестировщикам.

**Тех. документ** — «Публикация на GitHub», абзац «Если на этом компьютере сайт GitHub недоступен»: релиз с другого компьютера, где есть вход, — переносится файл из `Setup\Output` и текст `ReleaseNotes`, **инсталлятор не пересобирать** (каждая сборка меняет SHA-256); крайний случай — файл в группу Telegram с SHA-256, на GitHub позже тот же файл.

### До релиза — владелец

- Установить поверх своей 0.5.0 — проверить.
- Коммит, push по SSH.
- С соседнего компьютера: PR и merge в master; релиз `v0.6.0` на master по чек-листу, файл `CoinsCollection-Setup-0.6.0.exe` отсюда (флешка / сеть), проверить Assets и SHA-256.
- Telegram: сообщение из `0.6.0-testers-uk.md`.

### Не входит в задачу

- Новые функции; исправления, кроме найденных при проверке выпуска.

### Критерий приёмки

- Сборка Debug / Release без ошибок и предупреждений.
- «Про програму» — 0.6.0.0, заголовок — «Coins Collection 0.6.0»; whatsNew — блок 0.6.0 с датой.
- `CoinsCollection-Setup-0.6.0.exe` устанавливается поверх 0.5.0 во временную папку: база v14, настройки на месте.
- SHA-256 в release notes совпадает с файлом.

---

## Задача 53. Авторство фото Numista на панели и в мини-фото

### Цель

Замечание с форума Numista (тема https://en.numista.com/forum/topic184425.html, 21.11.2026): «All the copyrights have been stripped from the pictures». Фото каталога Numista принадлежат их авторам: API прямо пишет «Pictures should not be used without consent from their owner». Автор фото должен быть виден везде, где программа показывает фото Numista, а не только в окне просмотра.

### Сейчас (анализ 21.11.2026)

- **Хранение.** Автор сохраняется (схема v8, задача 17): `coin_photos.copyright`, `numista_types.obverse_copyright` / `reverse_copyright`. Заполняется из getType: `obverse.picture_copyright` (`u_NumistaMatcher.cpp:562`), при загрузке фото — `DownloadTypePhotos` → `SetCoinPhoto(…, L"numista", AType.PictureCopyright[s])` (`f_Main.cpp:5120`), копирование фото типа — `f_Main.cpp:901`. Ссылка на автора и лицензия не сохраняются.
- **Где автор показан:** окно просмотра фото — подпись внизу `PhotoView.Copyright` «Photo: %s / Numista» (`f_PhotoView.cpp:158`); картка монеты — подпись под фото типа (`f_CoinEdit.cpp:423`).
- **Где не показан:**
  - панель подробностей внизу главного окна: `ShowDetailPhotos` заполняет `FDetailCopyrights[s]` (`f_Main.cpp:5073`), но нигде их не выводит; подпись — только «Аверс (фото типу)»;
  - мини-фото в колонках «Аверс Numista / Реверс Numista» (задача 51, `ThumbFile`, отрисовка `f_Main.cpp:4539`) — ни подписи, ни подсказки;
  - фото без автора в API (`picture_copyright` пустой) — подписи нет вообще.
- **API getType** (swagger, `type_side`): `picture_copyright` — имя владельца, `picture_copyright_url` — его сайт, `picture_license_name` / `picture_license_url` — лицензия, если владелец её указал.

### Ветка

53-photo-copyright от коммита задачи 52. Коммит: «53 - Авторство фото Numista».

### Документация Numista API

- https://en.numista.com/api/doc/index.php, https://en.numista.com/api/doc/swagger.yaml — `GET /types/{type_id}`: `obverse` / `reverse` → `picture_copyright`, `picture_copyright_url`, `picture_license_name`, `picture_license_url`. Новых видов запросов нет.

### Объём работ

**Схема v15** — `numista_types`: `obverse_copyright_url`, `reverse_copyright_url`, `obverse_license`, `reverse_license`, `obverse_license_url`, `reverse_license_url` (TEXT), `credits_known` (0 — тип сохранён до v15). `coin_photos` не меняется: автор фото — как сейчас (`copyright`), сайт и лицензия берутся из типа монеты, если автор тот же — так не нужно трогать перенос фото при повторном импорте uCoin. `TPhotoRepository::PhotoFile` / `FileOf` возвращают структуру `TPhotoCredit` (автор, сайт, лицензия) вместо строки.

**Заполнение:**
- getType → сайт и лицензия каждой стороны в `numista_types` (`SaveNumistaType`);
- типы, сохранённые раньше: при запуске (и после восстановления копии) `BackfillPhotoCredits` читает их ответы getType **из кэша, без запросов** и записывает только эти поля; типа нет в кэше — заполнится при «Оновити дані каталогу»;
- `picture_copyright` пустой — подпись «Photo: Numista»; ссылки — только `http(s)://`.

**Показ:**

| Где | Что |
|---|---|
| Панель подробностей | под фото Numista мелкая серая подпись «© автор / Numista» (обрезается по ширине с «…»); подсказка — полный текст и лицензия; клик по подписи — сайт автора (`picture_copyright_url`), если есть |
| Колонки «Аверс / Реверс Numista» | подсказка при наведении на мини-фото: «Photo: автор / Numista» (+ лицензия) |
| Окно просмотра фото, картка | как сейчас + лицензия; подпись — ссылка на сайт автора |
| «Про програму» | строка «Фото каталогу — Numista та їхні автори» |

Свои фото — без подписи, как сейчас.

**Тексты** — en/uk: подпись, «без автора», лицензия, строка в «Про програму». **Справка** — `photos`: чьи фото каталога, где виден автор, что фото нельзя публиковать без согласия автора. **Документация** — `whatsNew-ua.txt` (#53), тех. документ: v15.

### Не входит в задачу

- Водяной знак (надпись поверх изображения) и автор в самих файлах фото.
- Автор в экспорте / резервной копии — фото и база копируются как есть.

### Критерий приёмки

- Сборка Debug / Release без ошибок и предупреждений; база v14 → v15 с копией.
- Монета с фото Numista: на панели под фото — автор; клик открывает сайт автора; подсказка на мини-фото колонки Numista — автор.
- После «Оновити дані каталогу» у старых фото появляются ссылка и лицензия, файлы фото не загружаются заново (запросы — только getType, если его нет в кэше).
- Фото без автора в API — «Photo: Numista»; свои фото — без подписи.

---

## Задача 54. Страны из Numista — на своих континентах

### Цель

Замечание с форума Numista (21.11.2026): «What's with the US and others being grouped under "No continent"?» Пользователь начал с импорта из Numista. Страны должны попадать на свой континент сами, без перетаскивания каждой.

### Сейчас (анализ 21.11.2026)

- **Новая база** содержит встроенный список стран с континентами — названия как в uCoin (`u_SeedData.cpp`: `USA` → North America, `Russia` → Europe, исчезнувшие — `IsExist = false`).
- **Импорт из Numista** — `ImportCountry` (`f_Main.cpp:3200`): ищет страну по коду эмитента (`countries.numista_issuer`), затем по названию, затем по ветке эмитентов; не нашёл — `FindOrCreateCountry(AType.IssuerName)`, новая страна без континента (`u_LookupRepository.cpp:139`).
- **Почему США в «Без континенту»:** у встроенной `USA` код эмитента ещё пустой. Его проставляет `TNumistaMatcher::EnsureCountryIssuers` (псевдонимы `cIssuerAliases`: `USA` → `united-states`, `Russia` → `russie`…, затем по названию из `issuers.json`), но вызывается он только при автосвязи (`f_Main.cpp:1579`, `1834`), а в `actNumistaImportExecute` (`f_Main.cpp:2982`) — нет. Название эмитента Numista «United States» ≠ «USA» → создаётся вторая страна, без континента; встроенная `USA` остаётся пустой. Страны, у которых название Numista совпадает со встроенным (Italy, Greece, Spain, Canada), попадают на континент. У пользователя форума (скриншот 22.11.2026) в «Без континенту» — 1063 монеты из 1621: United States, «Germany, Federal Republic of» и др.
- У Numista в API континентов нет (`GET /issuers`: `code`, `name`, `flag`, `wikidata_id`, `parent`, `level`).

### Ветка

54-country-continents от коммита задачи 53. Коммит: «54 - Страны из Numista на своих континентах».

### Документация Numista API

- https://en.numista.com/api/doc/index.php, https://en.numista.com/api/doc/swagger.yaml — `GET /issuers` (уже кэшируется в `issuers.json`); новых запросов нет.

### Объём работ

**Импорт из Numista:**
- перед сопоставлением стран — `matcher.EnsureCountryIssuers(FRepository->Lookups())`: встроенные страны получают коды эмитентов, и «United States» попадает во встроенную `USA` (North America);
- новая страна, которую всё же пришлось создать, — континент и «існує» по **встроенной таблице эмитентов Numista** (`SeedIssuerContinents` в `u_SeedData`): разделы верхнего уровня `issuers.json` (321: Gabon → Africa, Rome → Europe / исчезнувшее…) и заморские территории (38: Bermuda, Guadeloupe, Hawaii…). Поиск — по цепочке эмитент → родители (`TNumistaMatcher::IssuerContinent`). Встроенный список стран собран по коллекции владельца на uCoin, и многих стран (особенно африканских) в нём нет — поэтому таблица по Numista, а не по списку uCoin (замечание владельца 21.11.2026). Заморская территория не сливается со страной ветки (Bermuda — своя страна, не United Kingdom). Вымышленные государства и микронации в таблице не указаны — «Без континенту»;
- проверить по `issuers.json` типичных эмитентов Numista с другим названием, чем в uCoin, — дополнить `cIssuerAliases`.

**Уже созданные страны** (у тех, кто импортировал из Numista до этой версии) — команда «Довідники → Країни → Розставити по континентах»: страны без континента и не вложенные, у которых код эмитента совпадает с кодом встроенной страны или ветка эмитента — со страной на континенте, получают её континент и «існує». Перед изменением — список «страна → континент» и подтверждение; страны не сливаются и не переименовываются. Уточнить при анализе: показывается ли в дереве пустая встроенная страна (`USA` без монет) рядом с «United States».

**Импорт из uCoin** не меняется (названия совпадают со встроенным списком).

**Тексты** — en/uk: команда, подтверждение со списком, «нечего расставлять». **Справка** — `references`, `import` (Numista): страны попадают на континенты; команда для старых баз; перетаскивание — для остальных. **Документация** — `whatsNew-ua.txt` (#54).

### Не входит в задачу

- Отдельные строки таблицы для эмитентов ниже раздела, кроме заморских территорий (12 000 эмитентов Numista — по разделу верхнего уровня).
- Слияние двух стран (`USA` и «United States») в одну.

### Критерий приёмки

- Сборка Debug / Release без ошибок и предупреждений.
- Новая база, импорт из Numista (тестовая коллекция): США, Германия, Украина — на своих континентах, без вторых стран с названиями Numista; страны не из встроенного списка (Gabon, Cayman Islands) — на своих континентах; исчезнувшие — в «Зниклі держави».
- База с «United States» в «Без континенту»: команда показывает список, после подтверждения — North America; повторный импорт ничего не сдвигает.
- Импорт из uCoin работает как раньше.

---

## Задача 55. Экраны 4K: масштаб 150–250%

### Цель

Замечание с форума Numista (21.11.2026): «I couldn't use it at my normal screen resolution 3840 X 2160 but it looks good at 1920 X 1080». На 4K Windows обычно ставит масштаб 150–200%. Программа должна выглядеть правильно при любом масштабе.

### Сейчас (анализ 21.11.2026)

- **Проект** — `AppDPIAwarenessMode = PerMonitorV2` (`_CoinsCollection.cbproj`): формы из `.dfm` (`PixelsPerInch = 96`) VCL масштабирует сам.
- **Не масштабируется** то, что задано в пикселях в коде:
  - окна, созданные в коде: импорт из Numista (`f_NumistaImport.cpp:31–34`, `40`, `70`, `270–276`), просмотр фото (`f_PhotoView.cpp:44`, `55`, `92`), ход операции (`f_Progress.cpp:30–31`), «Про програму» (`f_About.cpp:20`, `86`);
  - главное окно: ширины колонок по умолчанию `cDefaultWidths` (`f_Main.cpp:109`), мин. ширина «Сюжету» (`111`), раскладка панели подробностей (`f_Main.cpp:5225`: отступы, ширина подписей), высоты строк таблицы (`u_AppConfig.cpp:187`, «звичайна / середня / велика»), ширина колонок мини-фото (`SetRowHeight`);
  - ini: главное окно пересчитывается по `[Window] PixelsPerInch` (`u_AppConfig.cpp:193`), ширины колонок и высота строк — нет.
- **Скриншот пользователя** (форум, 22.11.2026, масштаб Windows **250%**): дерево и панель кнопок — нормально; в таблице высота строк не масштабирована (около 18 px при тексте 250%) — строки налезают друг на друга, флажки в первой колонке крошечные. 4K-монитора у владельца нет.

### Ветка

55-high-dpi от коммита задачи 54. Коммит: «55 - Экраны 4K (масштаб 150–250%)».

### Документация Numista API

- https://en.numista.com/api/doc/index.php, https://en.numista.com/api/doc/swagger.yaml — запросов к API в задаче нет.

### Объём работ

- Функция масштабирования `Scaled(форма, пиксели)` = `MulDiv(v, CurrentPPI, 96)` (или `ScaleValue` формы) — для всех размеров, заданных в коде (список выше плюс поиск `Width =`, `Height =`, `Left =`, `Top =`, `Font->Size`, `DefaultRowHeight` в `.cpp`).
- Высоты строк и ширины колонок в ini — в «логических» пикселях (как при 96 dpi), пересчёт при чтении и записи; старые ini — по `[Window] PixelsPerInch`.
- Мини-фото, подписи, кнопка ⇄ на панели — по масштабу; иконки — не мельче текста.
- Перенос окна на монитор с другим масштабом (`OnAfterMonitorDpiChanged`) — пересчёт раскладки панели подробностей и колонок.
- Окна выбора и сообщения (импорт, вибір типу Numista, продажи, налаштування, довідники) — проверить, что ничего не обрезается.

**Проверка** — владелец ставит масштаб Windows 150%, 200%, 250% (Параметры → Дисплей → Масштаб; на 1920×1080 при необходимости — «Настраиваемое масштабирование»), после проверки возвращает 100%. Скриншоты — только окна программы (PrintWindow).

**Справка** — нет. **Документация** — `whatsNew-ua.txt` (#55), тех. документ: правило «размеры в коде — через масштаб».

### Не входит в задачу

- Новые иконки высокого разрешения.
- Изменение раскладки окон, кроме масштаба.

### Критерий приёмки

- Сборка Debug / Release без ошибок и предупреждений.
- При 100%, 150%, 200%, 250%: главное окно, панель подробностей, импорт из Numista, просмотр фото, ход операции, «Про програму», налаштування Numista, довідники — без обрезанных и наложенных элементов, текст читается.
- Ширины колонок и высота строк, сохранённые при 100%, при 200% выглядят так же (вдвое больше в пикселях), и наоборот.
- Если пользователь с форума пришлёт скриншот — его случай проверен отдельно.

---

## Задача 56. Каталог Numista в дереве

### Цель

Коллекционеры сравнивают с uCoin: там у периода страны видны **все монеты каталога**, а не только свои, — сразу понятно, чего не хватает. Добавить в дерево узел **«Каталог Numista»** (первым, над «Моя колекція»): континенты → страны (разделы Numista) → эмитенты, у Roman Empire — императоры; справа — типы Numista выбранного узла с отметками «є у колекції / на обмін / бажана / немає». Решения владельца (25.11.2026): «Інше» (вигадані держави, мікронації) скрыть; римские правители — встроенным списком (вариант а); Византия — позже; страны между каталогом и коллекцией не переносятся.

### Сейчас (анализ 25.11.2026)

- **Дерево** (`f_Main`): `TNavKind { nkAll, nkContinent, nkNoContinent, nkExtinct, nkCountry, nkChecked, nkSwap, nkWish }`, `BuildTree`, `AddNavNode(parent, kind, id, name, count)`, узлы — индекс в `FNav`. «На обмін», «Бажані» — узлы верхнего уровня после «Моя колекція» (`f_Main.cpp:3858–3860`). Перетаскивание (`tvNavDragOver`, задача 50) — только `nkCountry`.
- **Эмитенты Numista**: `TNumistaClient::LoadIssuers` — `GET /issuers` в `Numista\issuers.json` (11 963 эмитента, уровни 1–5, `parent`); `TNumistaMatcher::LoadReferences` читает его в `FIssuerParent` (код → родитель), `FLevel`, `FIssuersByName`, `FParentName`. Списка «код → название» и «код → дети» нет.
- **Континенты разделов** — `SeedIssuerContinents` (задача 54): 321 раздел level 1 (Europe 55, Asia 50, Africa 61, North America 24, South America 12, Oceania 20, исторические — 99) и 38 заморских территорий; в этих разделах — 11 742 эмитента. Остальные (~220, вымышленные и микронации) — «Інше».
- **Иерархия Numista**, пример: Rome → Rome → Roman Republic / **Roman Empire (код `rome`, один эмитент, без деления по императорам)**; Rome → Roman provinces (43), Roman Imperial usurpations (11)…; Germany → FRG, GDR, Germany (1871-1948), German States (476)…; у многих разделов единственный подраздел с тем же названием (Afghanistan → Afghanistan).
- **Поиск типов** `GET /types` (swagger): `issuer`, `ruler` (ID правителя), `object_type` (147 — монеты), `date` / `year`, `order` (`value`, `ruler`, `date`, `reference`), `page`, `count` (≤ 100). В ответе у типа: `id`, `title`, `issuer`, `min_year`, `max_year`, `obverse_thumbnail`, `reverse_thumbnail` — **без правителя**. Списка правителей в API нет; правитель с ID — в getType (`ruler[] {id, name, group {id, name}}`).
- **Римские правители в кэше getType** — только 6: Hadrian 74, Antoninus Pius 75, Marcus Aurelius 77, Commodus 78, Caracalla 82, Severus Alexander 87 (группы Nerva-Antonine, Severan).
- **Кэш** — `TNumistaClient::GetCached` (ответ на адрес — файл, `ARefresh` — мимо кэша), `IsCached`, `CachedAt`; учёт запросов и проверка квоты — `[Numista] RequestsCount`.
- **Статусы** — по `NumistaTypeId` экземпляров `FAll` и `List` (NULL — коллекция, `swap`, `wish`; задачи 47–48). Монеты без связи с Numista в каталоге не узнаются.

### Ветка

56-numista-catalog от коммита задачи 55. Коммит: «56 - Каталог Numista в дереве».

### Документация Numista API

- https://en.numista.com/api/doc/index.php, https://en.numista.com/api/doc/swagger.yaml — `GET /issuers` (уже кэшируется), `GET /types` (`issuer`, `ruler`, `object_type`, `order`, `page`, `count` ≤ 100), `GET /types/{id}` (правители — при подготовке списка императоров). Только API, страницы сайта не разбираются.

### Объём работ

**Встроенный список римских правителей** (`u_SeedData`, `SeedRulers`: эмитент `rome`, ID правителя Numista, имя, группа-династия, годы правления — для порядка): от Augustus до Theodosius I, вместе с соправителями и императрицами, которые у Numista — отдельные правители (Faustina II, Julia Domna…). ID — из getType: 6 уже в кэше, остальные разово собираются при разработке (`/types?issuer=rome&ruler=N&count=1` и getType одного типа — около 2 запросов на правителя, порядка 100–200 запросов с ключа владельца, **с его разрешения**; ключ не попадает в лог и в репозиторий). Таблица — по данным на дату сбора; новых правителей Numista дописывать туда же.

**Дерево:**
- узел «Каталог Numista» — **первым**, над «Моя колекція»;
- внутри — континенты (как в коллекции) и «Зниклі держави» (разделы с `IsExist = false` в таблице задачи 54); «Інше» не показывается;
- раздел Numista → его эмитенты по иерархии `issuers.json` (уровни 2–5); единственный подраздел с тем же названием схлопывается; узлы раскрываются по требованию (дети добавляются при раскрытии, а не все 11 742 сразу);
- Roman Empire (`rome`) — дети: династии → императоры из `SeedRulers`;
- `TNumistaMatcher` — справочник «код → название, дети» из `issuers.json`; нет `issuers.json` — в узле каталога подсказка «Завантажте списки Numista (Numista → Підключення / налаштування)»;
- перетаскивание: страны каталога не перетаскиваются, бросить страну коллекции в каталог нельзя (`tvNavDragOver`).

**Типы выбранного узла:**
- эмитент (или император) выбран впервые — справа подсказка «Типи ще не завантажені» и кнопка «Завантажити з Numista» с числом запросов; загрузка — `/types?issuer=…[&ruler=…]&object_type=147&order=date&count=100&page=…`: первый запрос даёт `count`, дальше страницы; больше 10 запросов — подтверждение; ход с «Зупинити»; проверка месячной квоты, как у массовых операций;
- загружено — сразу из кэша, без запросов; «Оновити з Numista» (кнопка и правый клик по узлу) — мимо кэша; загрузка старше 7 дней — подсказка обновить;
- эмитент, у которого есть и свои типы, и подразделы, показывает только свои типы.

**Дополнено по проверке владельца (25.11.2026):** больше 100 типов — после первого запроса всегда вопрос «Завантажити решту (N запитів)» (раньше — только больше 10 запросов: Trajan, 9 страниц, загрузился молча); отказ оставляет первые 100 и кнопку «Завантажити решту»; кнопка над таблицей — слева, подпись — справа с переносом; меню строки (правый клик): «Завантажити характеристики з Numista» — getType по N#, без поиска, в `numista_types`, и «Відкрити на Numista». Годы у узлов дерева не показываются (решение владельца: неполные интервалы вводили бы в заблуждение).

**Таблица каталога** (отдельная сетка на месте списка монет, когда выбран узел каталога): статус (✓ є у колекції / ⇄ на обмін / ★ бажана / пусто — немає), N#, название Numista, годы (`min_year–max_year`, до н. е.); сортировка по колонкам; фильтр «тільки ті, яких немає»; поиск по названию — тот же `edSearch`; двойной клик — страница типа на Numista; строка состояния — «Типів: 812 · у колекції 23 · на обмін 2 · бажаних 4 · немає 783». Панель подробностей — название, годы, ссылка на Numista; если тип уже есть в базе (`numista_types`) — его характеристики и фото типа.

**Тексты** — en/uk: узел, подсказки, кнопки, статусы, колонки, итог, подтверждение числа запросов. **Справка** — новая страница `catalog` («Каталог Numista»: откуда страны, как загружаются типы и сколько это стоит, статусы, обновление); `main-window` — узел в дереве. **Документация** — `whatsNew-ua.txt` (#56), тех. документ: `SeedRulers`, кэш каталога, правило «каталог только для чтения».

### Не входит в задачу (следующие)

- Мини-фото типов в таблице каталога (ссылки `obverse_thumbnail` уже есть в ответе; картинки квоту не тратят).
- «Додати в бажані» из каталога.
- Годы и дворы выпуска типа, отметка «яких років не вистачає» (getIssues по клику).
- Византийские правители; правители других эмитентов.
- Загрузка «всего каталога» разом.

### Критерий приёмки

- Сборка Debug / Release без ошибок и предупреждений.
- «Каталог Numista» — первый узел; континенты, «Зниклі держави», разделы и эмитенты — без запросов (из `issuers.json`); вымышленных государств нет; Afghanistan → Afghanistan — один узел.
- Roman Empire → династия → Marcus Aurelius: у «Завантажити» число запросов показано заранее; после загрузки — типы с отметками: монеты коллекции с этим N# — «є у колекції», из обмена и бажаних — свои отметки; повторный выбор — без запросов.
- Страну нельзя перетащить из каталога и в каталог; «Моя колекція», обмен, бажані работают как раньше.
- Без `issuers.json` — понятная подсказка, программа не падает.

---

## Задача 57. Цена покупки с валютой, ручной тираж и металл

### Цель

Просьбы пользователей (25.11.2026):
- **тираж и металл** — вписывать вручную: у многих монет (римские, без связи с Numista, выпуск не определён) тиража и металла нет, а пользователь их знает;
- **цена покупки** — сколько заплатил за монету.

При разборе выяснилось: цена покупки уже есть — поле «Моя ціна», но название непонятное, валюта только гривна, и его не видно в таблице. А колонка «Вартість» показывает не вашу цену, а оценку uCoin — пользователи их путают.

### Сейчас (анализ 25.11.2026)

**Цены экземпляра** (`coin_items`):

| Поле | Картка | Таблица / итог | Откуда |
|---|---|---|---|
| `catalog_value_uah` | «Ціна за каталогом» | колонка «Вартість» (`icValue`), итог «Вартість: … грн» | импорт uCoin `Value, UAH [uCoin]` (в списке обмена — цена обмена); у монет из Numista пусто |
| `my_value_uah` | «Моя ціна» (справа в той же строке) | нет | импорт uCoin `Value, UAH [My]`; импорт Numista — `price.value`, только если `price.currency = UAH`, иначе цена уходит в комментарий (`f_Main.cpp:3456`); вручную |
| `numista_prices` | — | «Numista, UAH», «Оцінка Numista» | оценки Numista по состоянию |

- Выгрузка на Numista (`u_NumistaUploader.cpp:133`): `my_value_uah` → предмет `price {value, currency: "UAH"}` — это и есть цена покупки на Numista.
- «Дата купівлі» (`purchase_date`) — рядом в картке, выгружается как `acquisition_date`.

**Тираж и металл** — только из Numista:
- тираж — `numista_issues.mintage` выпуска монеты (`u_CoinRepository.cpp:26`, `NumistaMintage`); нет выпуска — пусто, выпуск без тиража — «н/д»;
- металл — `numista_types.composition` типа (`NumistaComposition`);
- колонки `icMintage`, `icComposition`, строки в подробностях; «Оновити дані каталогу» перезаписывает данные Numista.
- Монета (`coins`) при повторном импорте uCoin пересоздаётся (`ReplaceAll`); связи с Numista, индекс и фраза поиска переносятся через `ReadLinks` / `RestoreLinks` (`u_CoinRepository.cpp:429–`) — ручные поля должны переноситься так же.

### Ветка

57-purchase-price от коммита задачи 58. Коммит: «57 - Цена покупки с валютой, ручной тираж и металл».

### Документация Numista API

- https://en.numista.com/api/doc/index.php, https://en.numista.com/api/doc/swagger.yaml — предмет коллекции: `price` (`value`, `currency` — код ISO 4217) в `addCollectedItems` / `editCollectedItem` и в ответе `getCollectedItems`. Новых видов запросов нет.

### Объём работ

**Схема v16:**
- `coins.mintage_manual INTEGER`, `coins.composition_manual TEXT` — свои значения монеты (общие для её экземпляров, как тип); NULL — данные Numista;
- `coin_items.purchase_currency TEXT` — валюта цены покупки (код ISO: UAH, USD, EUR…); NULL — UAH (старые записи). Колонка `my_value_uah` остаётся (переименование колонки SQLite не нужно), в коде — «цена покупки».

**Цена покупки:**
- картка: «Моя ціна» → **«Ціна купівлі»** (en «Purchase price») + выбор валюты рядом (UAH, USD, EUR, GBP, PLN, можно вписать другой трёхбуквенный код);
- таблица: новая колонка «Ціна купівлі» (`icPurchasePrice`: «1 200,00 UAH», «85 USD»), по умолчанию скрыта; сортировка — внутри валюты по сумме;
- итог в строке состояния — «Витрачено: 12 300 грн + 150 USD» (по валютам, сумма × количество) — только если у показанных монет есть цена покупки;
- импорт Numista: `price` в любой валюте → цена + валюта (больше не в комментарий);
- выгрузка Numista: `price.currency` — валюта экземпляра;
- импорт uCoin: `Value, UAH [My]` → цена в UAH, как сейчас.

**«Вартість» → «Ціна за каталогом»:** колонка `icValue` и итог «Вартість: … грн» — «Ціна за каталогом» (en «Catalogue value») — то же название, что в картке. Данные не меняются.

**Ручные тираж и металл:**
- картка, группа «Монета»: поля «Тираж» и «Метал»; пустое поле — серая подсказка со значением Numista (`TextHint`, как у «Пошук Numista»); вписанное значение — своё;
- показ (колонки, подробности, поиск, сортировка): своё значение, иначе Numista; своё — с пометкой в подробностях («120 000 (вручну)»);
- «Оновити дані каталогу», автосвязь, смена выпуска своих значений не трогают;
- повторный импорт uCoin сохраняет `mintage_manual` / `composition_manual` (в `TOldCoin` и `RestoreLinks`);
- «Додати за зразком» — копирует и свои значения.

**Тексты** — en/uk: подписи картки, колонка, итог «Витрачено», «(вручну)», ошибки ввода (тираж — целое ≥ 0). **Справка** — `coin-card` (цена покупки и валюта, свои тираж и металл), `main-window` (колонки «Ціна за каталогом», «Ціна купівлі», итог), `numista-upload` (цена с валютой), `import` (цена из Numista в любой валюте). **Документация** — `whatsNew-ua.txt` (#57), тех. документ: v16.

### Не входит в задачу

- Пересчёт цен в одну валюту по курсу.
- Свои значения других характеристик (вес, диаметр) — при необходимости тем же способом позже.
- Перенос цен, ранее попавших в комментарий при импорте из Numista, в поле цены (можно вручную; повторный импорт тех же предметов не повторяется).

### Критерий приёмки

- Сборка Debug / Release без ошибок и предупреждений; база v15 → v16 с копией.
- Картка: цена покупки 85 USD сохраняется; колонка «Ціна купівлі» — «85 USD»; итог «Витрачено» — по валютам.
- Выгрузка на Numista — цена с валютой USD; импорт предмета с ценой в EUR — цена и валюта в поле, не в комментарии.
- Тираж и металл, вписанные вручную, видны в колонках и подробностях с пометкой, переживают «Оновити дані каталогу» и повторный импорт uCoin; очищенное поле — снова данные Numista.
- Колонка и итог называются «Ціна за каталогом»; старые базы: цена без валюты показывается в UAH.

---

## Задача 58. Каталог Numista: категории и мини-фото

### Цель

1. **Категории**, как на uCoin: обиходные, памятные обиходные, коллекционные (необиходные), пробные. Сейчас у Ukraine все 1123 типа — одним списком.
2. **Мини-фото** аверса и реверса в таблице каталога и фото в подробностях для любого типа каталога, а не только для связанных с монетами коллекции.

Всё нужное уже есть в загруженных страницах каталога — **без новых запросов к API**.

### Сейчас (анализ 25.11.2026)

- **Тип в ответе `GET /types`** (страница каталога, задача 56) — 9 полей: `id`, `title`, `object_type {id, name}`, `issuer {code, name}`, `min_year`, `max_year`, `obverse_thumbnail`, `reverse_thumbnail` (ссылки на картинки 180 px), `category` (устаревшее, всегда `coin`). Программа берёт `id`, `title`, годы, эмитента (`TNumistaMatcher::CatalogPage` → `TNumistaType`); категорию и мини-фото отбрасывает.
- **Категории** в кэше владельца: Ukraine — 1 Standard circulation coins 22, 2 Circulating commemorative coins 31, 3 Non-circulating coins 1067, 6 Patterns 3; Roman Empire (Trajan) — все 939 — 1 Standard circulation coins. Фильтр загрузки `object_type=147` даёт все монетные категории (медали и жетоны — другие объекты Numista).
- **Картинки Numista** — файлы `*.numista.com`, квоту не тратят (`TNumistaClient::DownloadImage`, подпись `CoinsCollection/…` в белом списке Numista).
- **Мини-фото в списке коллекции** (задачи 41, 51): `Thumbnail(file, size)` — вписывание со сглаживанием, кэш битмапов; высота строк — «звичайна / середня / велика».
- **Подробности типа каталога** (задача 56) — `ShowCatalogDetails` → `ShowRecordDetails` с записью-типом; фото — только если тип связан с монетой коллекции (`CoinId`). Автор фото (задача 53) — из `numista_types`, если тип загружен getType.

### Ветка

58-catalog-categories от коммита предыдущей выполненной задачи (56 или 57 — в каком порядке будут делаться). Коммит: «58 - Каталог Numista: категории и мини-фото».

### Документация Numista API

- https://en.numista.com/api/doc/index.php, https://en.numista.com/api/doc/swagger.yaml — `GET /types`: `object_type` (`id`, `name`), `obverse_thumbnail`, `reverse_thumbnail`; `GET /object_types` — список категорий (не запрашивается: названия берутся из ответов). Новых запросов нет.

### Объём работ

**Категории:**
- `CatalogPage` сохраняет `object_type.id` / `name` и ссылки на мини-фото (поля `TNumistaType` / `TCatType`);
- колонка «Категорія» в таблице каталога (короткие названия en/uk для известных: 1 — Обігові, 2 — Пам'ятні обігові, 3 — Колекційні, 6 — Пробні; другие — название Numista);
- над таблицей — выбор «Категорія: усі / …» (только категории, которые есть у загруженных типов, с числом типов); вместе с «Лише відсутні» и «За століттями»;
- итог в строке состояния — по выбранной категории;
- выбор категории запоминается на сеанс (при переходе к другому эмитенту остаётся, если такая категория есть).

**Мини-фото в таблице каталога:**
- флажок «Мініатюри» над таблицей (запоминается в ini, `[Catalog] Thumbs`); включён — колонки «Аверс» и «Реверс» и средняя высота строк (как у списка коллекции);
- картинки загружаются **в фоне** (интерфейс не ждёт), только для видимых строк, по одной; готовая — строка перерисовывается; кэш на диске — `Numista\thumbs\` (имя — по адресу картинки), повторно не загружаются;
- нет ссылки или ошибка загрузки — пусто, без сообщений;
- двойной клик по мини-фото — окно просмотра (как у коллекции), остальное — страница на Numista.

**Фото в подробностях** для типа каталога без связанной монеты — мини-фото из кэша (вписанные в рамку, без растягивания больше натурального размера), подпись «© … / Numista»: автор — если тип загружен getType (задача 53), иначе «© Numista». У типа, связанного с монетой, — как сейчас (полные фото типа).

**Тексты** — en/uk: категории, выбор категории, «Мініатюри», колонки. **Справка** — `catalog`: категории и мини-фото. **Документация** — `whatsNew-ua.txt` (#58), тех. документ: кэш `Numista\thumbs\`, `[Catalog] Thumbs`.

### Не входит в задачу

- Категории в «Моя колекція» (фильтр по `numista_types.object_type` для связанных монет) — при необходимости отдельно.
- Полные фото типа для каталога без getType (только мини-фото 180 px).
- «Додати в бажані» / «Додати в колекцію» из каталога (решение владельца 25.11.2026 — пока не делать).
- Годы у узлов дерева (решение владельца — не показывать).

### Критерий приёмки

- Сборка Debug / Release без ошибок и предупреждений.
- Ukraine: «Категорія: Обігові (22)» — 22 типа, итог по ним; «Колекційні (1067)»; «усі» — 1123. Запросов к API — 0 (страницы уже в кэше).
- «Мініатюри»: картинки появляются по мере загрузки, прокрутка не замирает; повторное открытие — из кэша; без интернета — пустые ячейки, без ошибок.
- Подробности типа без связанной монеты — мини-фото и «© Numista»; связанного — полные фото с автором, как раньше.
- «Моя колекція» и прежние функции каталога (загрузка, вопрос о числе запросов, меню, по векам) работают как раньше.

---

## Задача 59. Выпуск 0.7.0

### Цель

Выпустить 0.7.0 с задачами 53–58: после 0.6.0 (21.11.2026) сделано шесть задач, ответы на вопросы с форума Numista (4K, континенты, авторство фото) пользователи ещё не получили. Релиз — на GitHub (статистика скачиваний), объявления — Telegram, Viber, тема на форуме Numista.

### Сейчас (анализ 26.11.2026)

- Последний выпуск — 0.6.0 (задача 52). `whatsNew-ua.txt`: «Наступна версія» — #53–#58.
- Версия — `Source/versionConfig.cpp` (`0.6.0.0`), `Source/_CoinsCollection.cbproj` (`VerInfo_MinorVer`, `FileVersion` / `ProductVersion`), `Setup/CoinsCollection.iss` (`AppVersion`); тех. документ — версия в двух местах.
- Схема базы — v16 (задача 57), у 0.6.0 — v14: при установке поверх обновится сама (v14 → v15 → v16), копия `coins.v14.bak`. При первом запуске `BackfillPhotoCredits` (задача 53) заполняет сайт и лицензию фото из кэша getType без запросов.
- Настройки: новые `[Catalog] Thumbs` (задача 58), `[Grid] PurchasePrice` (задача 57 — колонка «Ціна купівлі» у прежних настроек скрыта).
- Новые папки рядом с программой: `Numista\thumbs\` (мини-фото каталога, задача 58) — создаётся сама; в резервную копию не входит (кэш).
- Вход на GitHub с этого компьютера восстановлен (25.11.2026): PR и релиз можно делать отсюда.
- `Setup\build-setup.bat` — SHA-256, предупреждение о незакоммиченных изменениях и о теге, чек-лист.

### Ветка

59-release-0.7.0 от коммита задачи 57. Коммит: «59 - Выпуск 0.7.0».

### Документация Numista API

- https://en.numista.com/api/doc/index.php, https://en.numista.com/api/doc/swagger.yaml — в выпуске новые виды запросов: страница каталога `GET /types?issuer=…&ruler=…&object_type=…&order=…` (задачи 56, 58); картинки мини-фото — файлы `*.numista.com`, квоту не тратят.

### Объём работ

**Версия** — 0.7.0 в трёх местах и в тех. документе; «Про програму» — 0.7.0.0, заголовок окна — «Coins Collection 0.7.0».

**`whatsNew-ua.txt`** — блок «2026-11-xx / 0.7.0 — каталог Numista, ціна купівлі, екрани 4K», сверху пустой «Наступна версія».

**Release notes** — `Setup/ReleaseNotes/0.7.0.md` (en + uk, как 0.6.0): что нового с 0.6.0 (каталог Numista в дереве с категориями и мини-фото, поиск через «+», цена покупки с валютой и «Витрачено», свои тираж и металл, «Ціна за каталогом», экраны 150–250 %, страны из Numista на своих континентах, авторство фото Numista); установка поверх 0.6.0 (схема v16, копия `coins.v14.bak`); каталог тратит запросы — 1 на 100 типов, программа спрашивает перед загрузкой больших списков; SHA-256. Заголовок релиза — «Coins Collection 0.7.0 — Numista catalogue, purchase price, 4K screens».

**Сообщение тестировщикам** — `Setup/ReleaseNotes/0.7.0-testers-uk.md` (Telegram): что нового; ссылка на релиз `v0.7.0`; как установить поверх; что проверить.

**Тексты объявлений** — в тот же файл: короткое сообщение для Viber-группы (римские денарии: каталог Roman Empire по императорам, «Лише відсутні», поиск «Denarius + COS IIII», свой металл Billon / Orichalcum); ответ в теме на форуме Numista (en): 4K, континенты, авторство фото, каталог.

**Справка** — «Що перевірити» (`testing`): пункты 12 «Каталог Numista» (континент → страна, загрузка, «Лише відсутні», категории, мини-фото, «Завантажити характеристики») и 13 «Ціна купівлі, тираж і метал» (валюта, колонка, «Витрачено», «(вручну)»).

**Установщик** — `Setup\build-setup.bat` → `CoinsCollection-Setup-0.7.0.exe`; проверка: установка поверх 0.6.0 во временную папку (база v14 → v16, копия `coins.v14.bak`, настройки на месте, каталог открывается), удаление тестовой установки. SHA-256 — в release notes и сообщении тестировщикам.

### До релиза — владелец

- Установить поверх своей 0.6.0 — проверить (база v16, коллекция, каталог).
- Коммит, push; PR и merge в master; релиз `v0.7.0` на master по чек-листу, проверить Assets и SHA-256.
- Объявления: Telegram, Viber, форум Numista.

### Не входит в задачу

- Новые функции; исправления, кроме найденных при проверке выпуска.

### Критерий приёмки

- Сборка Debug / Release без ошибок и предупреждений.
- «Про програму» — 0.7.0.0, заголовок — «Coins Collection 0.7.0»; whatsNew — блок 0.7.0 с датой.
- `CoinsCollection-Setup-0.7.0.exe` устанавливается поверх 0.6.0 во временную папку: база v16, копия `coins.v14.bak`, настройки на месте.
- SHA-256 в release notes совпадает с файлом.

---

## Задача 60. Надписи на монетах: хранение, поиск, загрузка для отмеченных

### Цель

Просьба владельца (26.11.2026): в каталоге загружены сотни римских денариев, а нужный быстро не найти. Денарии ищут по **надписи** (легенде), например `ANTONINVS AVG PIVS P P TR P COS III` (N# 259842), а в названии типа Numista её обычно нет.

Нужно:
- хранить надписи аверса и реверса;
- искать по ним в каталоге и в коллекции;
- показывать их в подробностях;
- одной командой загружать характеристики для всех типов узла.

Заодно у этих типов появятся металл, вес и диаметр. Они нужны для фильтров из следующей задачи.

### Сейчас (анализ 26.11.2026)

- **Надпись есть только в характеристиках типа** — `GET /types/{id}` (`obverse.lettering`, `reverse.lettering`, `edge.lettering`; переводы — `*.lettering_translation`).
  - Проверено на N# 259842 в кэше разработческой копии: аверс `ANTONINVS AVG PIVS P P TR P COS III`, реверс `CONCORDIA AVG`.
  - В странице каталога `GET /types` (100 типов на запрос) надписей нет.
- **Характеристики типа:**
  - `TNumistaMatcher::LoadType` (`u_NumistaMatcher.cpp:621`) читает ответ getType (кэш `Numista\cache\<md5>.json`; из кэша — без запроса) и берёт сплав, вес, размеры, правителей, фото, авторов фото.
  - Надписи не берёт.
  - `TCoinRepository::SaveNumistaType` пишет в `numista_types` (схема — `u_Database.cpp:246`, `MigrateTo5`); колонок надписей нет.
- **Загрузка характеристик в каталоге** — только по одному типу: правое меню «Завантажити характеристики з Numista» (`CatMenuLoadTypeClick`, `f_Main.cpp:6566`).
- **Массовая загрузка** уже есть для монет коллекции: «Оновити дані каталогу», вопрос `Numista.Catalog.Confirm` с числом запросов и квотой (`f_Main.cpp:2929–2968`). Для типов узла каталога её нет.
- **Дозаполнение из кэша при запуске** — образец: `BackfillPhotoCredits` (`f_Main.cpp:5422`, задача 53) читает уже скачанные ответы getType без запросов.
- **Поиск:**
  - каталог — только название и N# (`f_Main.cpp:6015`);
  - коллекция — `FSearchTexts` (`f_Main.cpp:3721`): поля монеты, название Numista, металл;
  - части через «+» (задача 58).

### Ветка

60-lettering от коммита задачи 59. Коммит: «60 - Надписи на монетах: хранение, поиск, загрузка для отмеченных».

### Документация Numista API

- https://en.numista.com/api/doc/index.php, https://en.numista.com/api/doc/swagger.yaml — `GET /types/{type_id}`: `obverse.lettering`, `reverse.lettering`, `edge.lettering`.
- Новых видов запросов нет: getType уже используется, 1 запрос на тип.

### Объём работ

**Схема v17** — `numista_types`:
- `obverse_lettering TEXT`, `reverse_lettering TEXT`, `edge_lettering TEXT`;
- `lettering_known INTEGER` — надписи прочитаны (как `credits_known` задачи 53).

**Чтение и хранение:**
- `LoadType` берёт три надписи (переводы строк Numista `\r\n` → пробел для поиска; для показа — как есть);
- `SaveNumistaType` пишет их;
- при запуске — дозаполнение из кэша getType без запросов, как `BackfillPhotoCredits`: типы с `lettering_known = 0`, ответ которых есть в кэше. Нет в кэше — остаются до загрузки характеристик.

**Поиск:**
- **каталог** — название + N# + надписи типа (если характеристики загружены). *Denarius + COS III* находит и типы, где «COS III» только на монете. Надписи узла читаются из `numista_types` одним запросом при открытии узла, не по строке;
- **коллекция** — надписи связанного типа добавляются в `FSearchTexts`;
- регистр не важен, части через «+» — как сейчас.

**Показ** — подробности (коллекция и каталог): строки «Аверс» / «Реверс» / «Гурт» с надписью — только если она есть; длинная надпись переносится.

**Загрузка характеристик для узла каталога:**
- флажки на начале строк каталога (пробел — тоже), флажок в заголовке — все показанные строки; отметки сбрасываются при смене узла;
- меню правого клика — как у коллекции: «Позначити всі у списку», «Зняти позначки у списку», «Зняти всі позначки (N)», «Показати позначені (N)» (только отмеченные строки, повторно — все);
- кнопка над списком «Характеристики…» (и пункт правого меню) — только для **отмеченных** типов (решение владельца 08.12.2026: одним нажатием на Украину ушло бы больше 1000 запросов — больше половины квоты); ничего не отмечено — кнопка недоступна;
- считается, у скольких отмеченных типов характеристик нет;
- вопрос: «Типів без характеристик: 412. Це до 412 запитів (решта — з кешу). Цього місяця: N з 2000»;
- не хватает квоты — предложение загрузить, сколько осталось (как у «Оновити дані каталогу»);
- загрузка — с окном прогресса и «Скасувати», по одному типу; отменённое и не загруженное догружается следующим нажатием;
- уже загруженные (в базе или в кэше) пропускаются;
- после загрузки список и подробности обновляются, поиск по надписям сразу работает;
- в строке над списком — «Характеристики: 380 з 412», если загружены не все.

**Тексты** — en/uk: надписи в подробностях, кнопка, вопрос, прогресс, «Характеристики: N з M».

**Справка** — `catalog` (поиск по надписям, загрузка характеристик для всего узла и её цена в запросах), `main-window` (поиск по надписям в коллекции).

**Документация** — `whatsNew-ua.txt` (#60), тех. документ: v17, дозаполнение надписей из кэша.

### Не входит в задачу

- Фильтры по годам, номиналу, металлу — задача 61.
- Поиск по Numista (параметры `material`, `size`, `weight` в `GET /types`) — решение владельца: только локально.
- Переводы надписей (`lettering_translation`), шрифты надписей, описания изображений.

### Критерий приёмки

- Сборка Debug / Release без ошибок и предупреждений; база v16 → v17 с копией.
- N# 259842 (ответ getType в кэше): после запуска без запросов в подробностях — аверс `ANTONINVS AVG PIVS P P TR P COS III`, реверс `CONCORDIA AVG`; поиск в узле Antoninus Pius `COS III + CONCORDIA` находит его.
- «Завантажити характеристики…» для узла: вопрос с верным числом запросов; отмена посередине — повторное нажатие догружает только остаток; повторная загрузка — 0 запросов.
- Поиск в коллекции находит монету по надписи связанного типа.
- Прежний поиск (название, N#, «+»), категории, «Лише відсутні», мини-фото работают как раньше.

---

## Задача 61. Каталог: фильтры по годам, номиналу и металлу

Задача на будущее (решение владельца 08.12.2026 — записать, не делать сейчас).

### Цель

Просьба владельца (26.11.2026): в каталоге загружены сотни римских денариев, а нужный быстро не найти. Помогли бы:
- **год** — для римских монет;
- **металл** — для других монет;
- **номинал**.

Только **локально**, по уже загруженным типам, **без запросов к Numista** (решение владельца: поиск по Numista с параметрами `material` / `size` / `weight` не нужен).

Заодно — **исправление** (владелец, 08.12.2026): подпись между кнопкой «Refresh from Numista» и «Thumbnails» не помещается и обрезается — видно только начало, «…дата». Так в английском и в украинском интерфейсе.

### Сейчас (анализ 08.12.2026)

**Тип узла каталога** (`TCatType`, `f_Main.h:351`):
- поля: `Id`, `Title`, `MinYear` / `MaxYear`, `Category` / `CategoryName`, мини-фото;
- берутся из страницы каталога `GET /types` (`ReadCatalogCache`, `f_Main.cpp:5928`).

**Строки списка** — `RebuildCatalogRows` (`f_Main.cpp:5999`). Сейчас отбор такой:
- «Лише відсутні» (`FCatMissing`);
- категория (`FCatCategory`, задача 58);
- поиск по названию / N# с частями через «+» (задача 58).

Итоги в строке состояния считаются по показанным строкам.

**Номинал** стоит в начале названия типа Numista, до « - ». В кэше разработческой копии:
- римские: Denarius 397, Sestertius 297, Aureus 141, Dupondius 135, As 119, Quinarius 26;
- другие: «1 Thaler», «1 Pfennig», «½ Thaler»…

**Металл, вес, диаметр** есть только у типов с загруженными характеристиками (`numista_types`, getType):
- монеты коллекции;
- «Завантажити характеристики» (задача 56; для всего узла — задача 60).

У сотен скачанных денариев металла нет. Для них он и не нужен: почти все — серебро.

**Годы** — у всех типов из страницы каталога. Римские — н. э.; до н. э. — отрицательные.

**Подпись над списком** — `UpdateCatalogTop` (`f_Main.cpp:6103`), `FCatInfo`:
- раскладка: кнопка слева; подпись — от кнопки до самого левого из флажков / категории, с переносом слов (`WordWrap`), высота — строка панели;
- тексты:
  - «Loaded from Numista on dd.mm.yyyy.» / «Завантажено з Numista dd.mm.yyyy.»;
  - после недели к ним добавляется «More than a week ago: new types may have appeared.» / «Понад тиждень тому: могли з'явитися нові типи.»;
  - `Catalog.NotLoaded`, `Catalog.Partial`.
- справа — категория, «Мініатюри», «Лише відсутні», «За століттями»; при узком окне и длинной кнопке «Refresh from Numista» на подпись остаётся мало места. Перенесённые строки не помещаются по высоте и не видны.
- Новые поля фильтров этой задачи отнимут место ещё больше.

### Ветка

61-catalog-filters от коммита предыдущей выполненной задачи. Коммит: «61 - Каталог: фильтры по годам, номиналу и металлу».

### Документация Numista API

- https://en.numista.com/api/doc/index.php, https://en.numista.com/api/doc/swagger.yaml — `GET /types`: `title`, `min_year`, `max_year`; `GET /types/{type_id}`: `composition`. Новых запросов нет.

### Объём работ

**Строка фильтров над списком каталога** (рядом с категорией, «Лише відсутні», «За століттями»):

- **Роки від – до** — два поля:
  - тип подходит, если его годы пересекаются с диапазоном (98–117 — все типы времён Траяна);
  - пустое поле — без ограничения с этой стороны;
  - до н. э. — с минусом (−44);
  - неверный ввод — поле подсвечивается, фильтр не применяется.
- **Номінал** — выпадающий список:
  - строится из начала названий загруженных типов узла (до « - »), с числом типов: «Denarius (412)», «Antoninianus (95)»;
  - сортировка по числу типов;
  - первый пункт — «Усі номінали»;
  - тип без « - » в названии — в «Інше».
- **Метал** — выпадающий список:
  - строится из `numista_types.composition` типов узла (одним запросом к базе при открытии узла);
  - первый пункт — «Усі метали»;
  - в подсказке — «Метал відомий для N з M типів»;
  - при выбранном металле типы без характеристик скрываются;
  - нет ни одного типа с металлом — список недоступен, подсказка про «Завантажити характеристики».
- **«✕»** — сброс всех фильтров строки.

**Работа фильтров:**
- сочетаются с категорией, «Лише відсутні», поиском через «+» и «За століттями»;
- итоги в строке состояния и надпись над списком («Показано N з M») — по отфильтрованному списку;
- при переходе к другому узлу номинал и металл сбрасываются (у другой страны свои), годы — тоже;
- характеристики, загруженные для узла (задача 60), сразу пополняют список металлов.

**Исправление: подпись над списком видна целиком:**
- панель над списком — в **две строки**:
  - первая — кнопка загрузки и подпись (на всю оставшуюся ширину);
  - вторая — фильтры: категория, годы, номинал, металл, «✕», «Лише відсутні», «За століттями», «Мініатюри»;
- подпись короче:
  - «Numista: 12.11.2026» / «Numista: 12.11.2026» — дата загрузки;
  - устаревшие данные — та же строка + «(понад тиждень — можна оновити)»;
  - полный текст — во всплывающей подсказке подписи;
- не помещается и короткий текст — обрезается с «…», полный — в подсказке;
- проверить на ширине окна 1024 px и масштабах 100 / 150 / 250 % (задача 55), en и uk.

**Тексты** — en/uk: подписи полей, «Усі номінали», «Усі метали», «Інше», подсказки, «Показано N з M», короткие подписи даты загрузки.

**Справка** — `catalog`: фильтры, металл только для типов с характеристиками.

**Документация** — `whatsNew-ua.txt`, тех. документ (если появятся настройки).

### Не входит в задачу

- Поиск по Numista с фильтрами (`material`, `size`, `weight`, `year` в `GET /types`) — решение владельца: только локально.
- Фильтры по весу и диаметру — данных мало (только у типов с характеристиками); позже тем же способом, что и металл.
- Теги, форма, монетный двор, гравёр, серии — в API для поиска их нет.
- Фильтры в «Моя колекція» — при необходимости отдельно.

### Критерий приёмки

- Сборка Debug / Release без ошибок и предупреждений.
- Antoninus Pius: «Номінал: Denarius» — только денарии, итог по ним. Годы 140–143 — только типы с пересекающимися годами. Вместе с «Лише відсутні» и поиском «COS III» — пересечение всех условий.
- Ukraine: металл из списка — только типы с этим металлом (с загруженными характеристиками); подсказка с числом известных.
- «✕» и переход к другому узлу сбрасывают фильтры; запросов к Numista — 0.
- Подпись с датой загрузки видна целиком (en и uk) при ширине окна 1024 px и масштабах 100 / 150 / 250 %; полный текст — в подсказке.
- Прежние функции каталога (категории, мини-фото, «За століттями», загрузка) работают как раньше.

---

## Задача 62. Справочник римских типов (RIC) в программе

Задача на будущее (решение владельца 08.12.2026 — записать, не делать сейчас).

Фильтры задачи 61 (годы, номинал) при наличии применимы и к списку RIC.

### Цель

- Римские монеты ищут по **легенде** и **номеру RIC**. В Numista легенды есть только в характеристиках типа, по 1 запросу на тип (задача 60). На сотни денариев императора это заметная часть месячной квоты.
- Есть открытый академический каталог римских типов с легендами. Его нужно **встроить в установщик**: справочник работает сразу после установки, без скачиваний, без VPN, без запросов и без квоты.

### Сейчас (анализ 08.12.2026)

**Источник — CANOA** (canoanumis.org, «Corpus Apertum Nummorum Orbis Antiqui»):
- API без ключа: `/api/coins` (фильтры authority, mint, denomination, material, date_from/to), карточка `/api/coins/<slug>/`, `/api/search`.
- **Полная выгрузка** `/dumps/coin_types.jsonl.gz` — 4,9 МБ, 131 313 типов (на 06.12.2026). Римские:
  - `ocre` — 55 076, Империя по RIC;
  - `crro` — 2 602, Республика по RRC.
- **Поля типа:** `ocre_id` (`ric.3.ant.1000`), `pref_label` («RIC III Antoninus Pius 1000»), `authority_id`, `mint_id`, `denomination_id`, `material_id`, `start_date` / `end_date`, `obverse_legend`, `obverse_description`, `reverse_legend`, `reverse_description`. Справочники правителей, дворов, номиналов — отдельные файлы выгрузки (`authorities.jsonl.gz`, `mints.jsonl.gz`…).
- **Пример:**
  - аверс `ANTONINVS AVG PIVS P P TR P COS III` + реверс `CONCORDIA AVG` → RIC III Antoninus Pius 65a, 65c, 66;
  - у Антонина Пия 2 692 типа, из них денариев 607.
- **Лицензия:**
  - данные типов — **ODbL 1.0**;
  - фото — права музеев (не ODbL), копии лежат на хранилище CANOA (reg.ru);
  - манифест — `/licenses.json`.
- **Доступность:** сайт российский (хостинг reg.ru, Яндекс.Метрика). Из Украины без VPN не открывается — проверено 08.12.2026: выгрузка скачана через VPN владельца.

**Первоисточник — OCRE / CRRO** (American Numismatic Society, numismatics.org):
- римские типы CANOA взяты оттуда (`uri` = `http://numismatics.org/ocre/id/…`);
- из Украины открывается без VPN, но 08.12.2026 работал нестабильно: ответы 16–29 с, обрывы, затем 503 «capacity problems». Как живой источник не годится; выгрузка — проверить.

**Связь с Numista:**
- в характеристиках типа Numista (`references`, ответ getType) есть ссылка на OCRE. Пример — N# 259842: `RIC III | 66` и `OCRE | ric.3.ant.66`;
- `ric.3.ant.66` — это `ocre_id` CANOA; точная связь без поиска по тексту;
- в странице каталога (`GET /types`) ссылок нет — только у типов с загруженными характеристиками (кэш getType).

**Римский каталог в программе:**
- узлы Roman Empire → династия → император (задача 56);
- ID правителей Numista — `u_SeedData.h`, имена — английские, как у nomisma (`Antoninus Pius`).

### Ветка

62-roman-types от коммита предыдущей выполненной задачи. Коммит: «62 - Справочник римских типов (RIC)».

### Документация

- https://en.numista.com/api/doc/index.php, https://en.numista.com/api/doc/swagger.yaml — `GET /types/{type_id}`: `references` (`catalogue.code`, `number`). Новых запросов к Numista нет.
- CANOA: https://canoanumis.org/ (раздел API), `/dumps/index.json`, `/licenses.json`, `/LICENSES.md`.
- ODbL 1.0: https://opendatacommons.org/licenses/odbl/1-0/.
- OCRE: https://numismatics.org/ocre/, CRRO: https://numismatics.org/crro/.

### Объём работ

**Данные (подготовка — скрипт разработчика, не программа):**
- скрипт `Tools/roman_types/build.py`: выгрузка → отбор `ocre` + `crro` → `Catalog\roman.db` (SQLite, только чтение):
  - `types`: ocre_id, label, правитель, двор, номинал, металл, годы, 4 текста (легенды и описания);
  - справочники правителей, дворов, номиналов;
  - индекс для поиска по легендам;
- источник:
  - **сначала проверить выгрузку ANS** (OCRE / CRRO), если доступна — брать её, тогда в источниках только ANS;
  - иначе выгрузка CANOA (через VPN);
- в файл — дата и версия выгрузки, источник, лицензия;
- фото не берутся;
- `roman.db` в git не хранится (собирается скриптом); путь к готовому файлу — в `build-setup.bat`. Решить при постановке: хранить ли готовый файл в репозитории (несколько МБ).

**Установщик:**
- `Catalog\roman.db` + `Catalog\roman-LICENSE.txt` (ODbL, источник) ставятся рядом с программой;
- обновляются при каждой установке новой версии;
- в резервную копию не входят — это не данные пользователя;
- нет файла — справочник не показывается, остальное работает.

**Показ в каталоге:**
- узел императора (и Республики) → над списком переключатель **«Numista / RIC»**;
- **RIC**: список типов из `roman.db` — номер RIC, номинал, годы, легенды аверса и реверса, двор, металл; сортировка по колонкам;
- поиск — по номеру, легендам и описаниям, части через «+» (*COS III + CONCORDIA*); регистр не важен;
- подробности — описания аверса и реверса, ссылка «Відкрити на OCRE» (`uri`);
- отметки:
  - ✓ — монета коллекции связана с типом Numista, у которого в `references` есть этот `ocre_id`;
  - ⇄ / ★ — так же для обмена и бажаних;
  - ссылки берутся из `numista_types` / кэша getType; без характеристик отметки нет;
- соответствие правителей CANOA ↔ узлов Numista — по имени, таблица исключений в коде при расхождениях.

**Связь в другую сторону:**
- в подробностях типа Numista с ссылкой OCRE — легенды и номер RIC из `roman.db` (без запросов);
- поиск в каталоге Numista находит такие типы и по легендам RIC.

**Лицензия и источник** (ODbL) — в «Про програму», справке и `roman-LICENSE.txt`:
- «Дані римських типів: OCRE / CRRO (American Numismatic Society)» плюс CANOA, если данные взяты оттуда;
- ODbL 1.0;
- `roman.db` остаётся под ODbL, код — MIT.

**Тексты** — en/uk: переключатель, колонки, «Відкрити на OCRE», источник данных.

**Справка:**
- `catalog` — справочник RIC, поиск по легенде, отметки;
- `about` — источник и лицензия.

**Документация:**
- `whatsNew-ua.txt`;
- тех. документ — сборка `roman.db`, обновление выгрузки, файлы установщика.

### Не входит в задачу

- Фото типов RIC — права музеев; при необходимости — только ссылка на страницу OCRE.
- Греческие, провинциальные, византийские типы — тот же механизм позже, если понадобится.
- Загрузка выгрузки программой у пользователя — решение владельца: только в установщике.
- Связь по тексту легенд с типами Numista без ссылки OCRE.

### Критерий приёмки

- Сборка Debug / Release без ошибок и предупреждений; установщик ставит `Catalog\roman.db` и лицензию.
- Antoninus Pius → RIC: 2 692 типа (по выгрузке), денариев 607; поиск `COS III + CONCORDIA` находит RIC III 65a, 65c, 66; запросов к Numista — 0.
- Монета коллекции, связанная с N# 259842 (`OCRE | ric.3.ant.66`), отмечена ✓ у RIC III Antoninus Pius 66; в подробностях N# 259842 — легенды из RIC.
- Без `roman.db` переключатель скрыт, каталог Numista работает как раньше.
- Источник и ODbL указаны в «Про програму» и справке.

---
