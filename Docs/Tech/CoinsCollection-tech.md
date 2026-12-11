# CoinsCollection — Технический документ

Как устроена программа и как с ней работать: сборка, выпуск версии, база, локализация, помощь, Numista. Документ задач (`Docs/Jobs/CoinsCollection-tasks.md`) отвечает на вопрос «что делаем», этот — «как устроено и как делать».

Правило: задача, которая меняет сборку, структуру файлов, схему базы, настройки или порядок выпуска, обновляет и этот документ (в той же ветке).

Собрать .docx (нужен Python 3): `python Docs/Jobs/build_docx.py Docs/Tech/CoinsCollection-tech.md Docs/Tech/CoinsCollection-tech.docx`.

---

## 1. Среда разработки

| Что | Где / версия |
|---|---|
| IDE | RAD Studio 13 (BDS 37.0), C++Builder, VCL, компилятор Clang (Win32) |
| Проект | `Source/_CoinsCollection.cbproj` |
| Инсталлятор | Inno Setup 5: `C:\Program Files (x86)\Inno Setup 5\ISCC.exe` |
| Python | 2.5 — генератор помощи `build_help.py` (`python` в PATH); 3.x — генератор .docx `build_docx.py` (на машине разработчика пока не установлен) |
| База | SQLite, вшит в программу (FireDAC, `FireDAC.Phys.SQLiteWrapper.Stat`) — `sqlite3.dll` не нужен |

Глобальные настройки IDE, пути библиотек и установленные пакеты ради этого проекта не меняются: всё нужное — внутри `.cbproj`.

---

## 2. Структура репозитория

| Папка / файл | Что внутри |
|---|---|
| `Docs/Jobs/` | Документ задач, генератор .docx |
| `Docs/Tech/` | Этот документ |
| `Source/` | Исходники (плоская раскладка), проект, `Lang/`, `Help/` |
| `Source/Lang/` | Переводы интерфейса: `en.ini` (базовый), `uk.ini` |
| `Source/Help/` | Помощь: `build_help.py` (тексты), `en/`, `uk/` (сгенерированные страницы), `images/` (скриншоты), `help.css` |
| `Setup/` | Инсталлятор: `CoinsCollection.iss`, `build-setup.bat`; `Build/` и `Output/` — результаты (в git не попадают) |
| `Exe/` | Рабочая папка разработчика: exe, база, фото, ini, кэш Numista (в git не попадает) |

---

## 3. Модули

| Модуль | Назначение |
|---|---|
| `_CoinsCollection.cpp` | Точка входа: загрузка настроек, переводов, создание форм |
| `dm_Data` | Датамодуль: соединение FireDAC с SQLite |
| `u_AppConfig` | Настройки (`CoinsCollection.ini` рядом с exe), пути базы и фото |
| `u_Database` | Открытие базы, лестница миграций схемы, автокопии `.bak` |
| `u_SeedData` | Начальные справочники (континенты, страны uCoin, шкала состояний); континенты эмитентов Numista (`SeedIssuerContinents`, задача 54); правители Roman Empire с ID Numista (`SeedRulers`, задача 56) |
| `u_CoinTypes` | Типы данных (`TCoinRecord`, `TNumistaIssue`, `TNumistaTypeInfo` …), `YearText` |
| `u_CoinRepository` | Коллекция: чтение, сохранение, удаление, импорт uCoin с переносом связей и фото |
| `u_LookupRepository` | Справочники: страны, периоды, валюты, состояния, эмитенты |
| `u_PhotoRepository` | Фото: файлы `Photos\*.jpg`, таблица `coin_photos` |
| `u_ImportSource`, `u_CoinImporter` | Чтение экспорта uCoin `.xlsx`; вид файла по заголовку (`TUcoinFile`, задача 47): коллекция — есть `Period`; обмен — `Reserve` / `Information` без `Period` (даты — текст `дд.мм.гггг`, оценка — `Value, UAH`); желаемое — `Number` без `Quantity` (задача 48: год «гггг-гггг» -> `Year` / `YearTo`, сюжет — колонка без заголовка, список `wish`; та же `SyncList`; «вже є в колекції» — `TfmMain::FWishOwned`). Обмен — `TCoinRepository::SyncList` (пробный проход с откатом -> вопрос -> синхронизация). Обмен на Numista (задача 47a): `TNumistaUploader::ItemJson` — `for_swap: true`, `public_comment` (части комментария без «приватно:» / «private:»), `TakeForeign` — только с той же отметкой; перенос в карточке — `TNumistaClient::EditCollectedItemSwap` (PATCH `for_swap`); импорт из Numista — `for_swap` -> список `swap` |
| `u_NumistaClient` | HTTP к Numista API (ключ, OAuth, счётчик запросов, кэш, подпись программы, загрузка картинок) |
| `u_NumistaMatcher` | Поиск типов и выпусков, эмитенты, `getType` |
| `u_NumistaUploader` | Выгрузка экземпляров в коллекцию Numista |
| `u_NumistaComment` | Разбор / сборка Private comment (`R:` `S:` `C:`), самопроверка |
| `u_Backup` | Резервная копия (zip) и чтение копии |
| `u_Translator` | Переводы (`Tr()`, перевод форм) |
| `u_Help` | Помощь: открыть тему, F1 в окнах |
| `versionConfig` | Имя и версия программы (`AppInfo`) |
| `f_Main` | Главное окно, все команды меню |
| `f_CoinEdit` | Карточка монеты |
| `f_Reference` | Справочники |
| `f_NumistaSettings`, `f_NumistaChoose`, `f_NumistaIssue`, `f_NumistaImport` | Окна Numista |
| `f_PhotoView`, `f_Progress`, `f_About` | Просмотр фото, окно хода, «О программе» (формы без .dfm) |

Формы без `.dfm` создаются конструктором `TForm(AOwner, 0)` и строят элементы в коде.

---

## 4. Данные программы

Программа хранит всё рядом с exe — поэтому папка установки должна быть доступна для записи (не Program Files).

| Путь | Что |
|---|---|
| `Db\coins.db` | База (имя по умолчанию; другое — `[Database] Path` в ini) |
| `Db\*.vN.bak` | Автокопия перед обновлением схемы с версии N |
| `Db\*.before-import-<время>.bak` | Автокопия перед импортом uCoin |
| `Db\*.before-restore-<время>.bak` | Автокопия перед восстановлением из резервной копии |
| `Photos\*.jpg` | Фото (имя — владелец, сторона, время: `item_123_obverse_<время>.jpg`) |
| `Photos\_before-import-…\`, `Photos\_before-restore-…\` | Фото, убранные импортом / восстановлением |
| `Numista\` | Кэш: справочники (`issuers.json`, `catalogues.json`), ответы API (`cache\<md5 адреса>.json`) |
| `CoinsCollection.ini` | Настройки (раздел 5) |
| `Lang\`, `Help\` | Переводы и помощь (ставятся инсталлятором) |

---

## 5. Настройки (CoinsCollection.ini)

| Раздел / ключ | Значение |
|---|---|
| `[Database] Path` | Путь к базе (пусто — `Db\coins.db`); относительный — от папки exe |
| `[Photos] Path` | Папка фото (пусто — `Photos\`) |
| `[UI] Language` | `en` (по умолчанию) / `uk` |
| `[Numista] ApiKey` | Ключ API пользователя |
| `[Numista] AccessToken`, `TokenExpires`, `UserId` | OAuth (client credentials) |
| `[Numista] RequestsMonth`, `RequestsCount`, `MonthlyQuota` | Счётчик запросов за месяц, квота (2000); квоту и счётчик можно изменить в настройках Numista, вкладка «Запити» |
| `[Numista] AutoLinkDetails` | Автосвязь сразу загружает характеристики (и фото, если `LoadTypePhotos`) |
| `[Numista] LoadTypePhotos` | Загружать фото типа из Numista (1 по умолчанию) |
| `[Numista] LoadPrices`, `PriceCurrency`, `PriceDays` | Цены Numista (задача 34): включены (0 по умолчанию), валюта (UAH), обновлять старше N дней (90) |
| `[Grid] Hidden`, `RowHeight` | Список монет (задача 41): скрытые колонки — ключи через запятую (по умолчанию `obverse,reverse,typeobverse,typereverse`), высота строк 18 / 40 / 64 |
| `[Grid] TypeThumbs` | Задача 51: колонки фото типа `typeobverse` / `typereverse` известны (`obverse` / `reverse` — только свои фото). Нет ключа при есть `Hidden` (настройки 0.5.0) — новые колонки видны так же, как `obverse` / `reverse`, скрытые сразу дописываются в `Hidden`, ключ = 1 |
| `[Grid] Order` | Порядок колонок, перетаскивание мышью (задача 42): ключи всех колонок через запятую; пусто — по умолчанию; неизвестные ключи пропускаются, недостающие — после соседа слева по умолчанию |
| `[Grid] Align` | Выравнивание колонок (задача 46): `ключ:l|c|r` через запятую, только отличные от умолчания (числа — справа, ✓ и миниатюры — по центру, текст — слева); «Типові стовпці» очищает |
| `[Grid] Widths` | Ширины колонок, заданные мышью (задача 44): `ключ:ширина` через запятую; остальные подгоняются под окно; миниатюры не пишутся (по высоте строк); «Типові стовпці» очищает |
| `[Window] Left`, `Top`, `Width`, `Height`, `Maximized`, `TreeWidth`, `DetailsHeight`, `PixelsPerInch` | Главное окно (задача 44): обычные положение и размер (и у развёрнутого — `GetWindowPlacement`), развёрнуто, ширина дерева, высота подробностей; пишется при закрытии. Не видно на мониторах (часть меньше 100×50) — по центру; больше рабочей области — уменьшается. Размеры записаны при `PixelsPerInch` — при другом масштабе пересчитываются при загрузке. Развёрнутое при старте: VCL создаёт окно с обычным размером из .dfm (`ClientWidth`/`ClientHeight`, `TCustomForm.CreateParams`) — обычный размер ставится в `TfmMain::CreateWnd` (`SetWindowPlacement`) |
| `[Windows] NumistaChoose`, `NumistaSales`, `NumistaImport`, `PhotoView` | Размеры окон с таблицами, `ШиринаxВысота` (задача 44): `TAppConfig::RestoreFormSize` в конструкторе, `StoreFormSize` после `ShowModal`; положение — по центру главного окна |
| `[Numista] PriceMode` | 0 — цены только командой, 1 — и вместе с характеристиками (задача 34a, `TfmMain::PriceWithDetails`) |
| `[Numista] UploadGrade`, `UploadPrice`, `UploadDate`, `UploadComment` | Какие поля примірника отправлять при выгрузке (`grade`, `price`, `acquisition_date`, `private_comment`; все 1 по умолчанию) |
| `[Backup] Folder`, `Last`, `Asked` | Папка последней копии, дата копии, дата напоминания |

---

## 6. Схема базы и миграции

Версия схемы — `PRAGMA user_version`; текущая — `TDatabase::CurrentSchemaVersion`.

| Версия | Задача | Что добавлено |
|---|---|---|
| 1 | 3 | Нормализованная схема: справочники, `coins` (тип), `coin_items` (экземпляр) |
| 2 | 12 | Связь с Numista: эмитент страны, тип и выпуск монеты, предмет коллекции у экземпляра |
| 3 | 13a | `coins.numista_rarity` — индекс редкости |
| 4 | 13c | `numista_issues` — выпуски (тираж, примечание) |
| 5 | 13d | `numista_types` — характеристики типа |
| 6 | 14 | `coin_photos` — фото |
| 7 | 15a | `periods.numista_issuer` — эмитент периода |
| 8 | 17 | Автор фото, ссылки на изображения типа |
| 9 | 15b | `coins.numista_query` — своя фраза поиска |
| 10 | 20 | `coins.year_to` — диапазон лет, `coin_items.origin` — монеты из Numista |
| 11 | 34 | `numista_prices` — оценки цен выпуска по состояниям (строка на выпуск и валюту) |
| 12 | 39 | `coins.numista_title` — название типа Numista на момент связи (показ: `numista_types.title`, иначе это поле) |
| 13 | 47 | `coin_items.list` — список экземпляра: NULL — коллекция, `swap` — обмен (`wish` — желаемое, задача 48). Импорт коллекции (`ReplaceAll`) удаляет только `list IS NULL`; монеты с экземплярами обмена остаются со своими связями и фото |
| 14 | 50 | `countries.id_parent` — страна, в которую вложена (один уровень; NULL — верхнего уровня). Только показ в дереве: импорт находит страну по имени и поле не трогает; `DeleteCountry` выносит вложенные на верхний уровень |
| 15 | 53 | `numista_types`: `obverse_/reverse_copyright_url`, `_license`, `_license_url` — сайт автора фото и лицензия (getType), `credits_known` — поля прочитаны (0 — тип сохранён до v15). Подпись фото: автор — `coin_photos.copyright`, сайт и лицензия — из типа монеты, если автор тот же (`TPhotoRepository::FileOf`). При запуске и после восстановления `BackfillPhotoCredits` заполняет `credits_known = 0` из кэша getType без запросов; типа нет в кэше — при «Оновити дані каталогу» |
| 16 | 57 | `coins.mintage_manual`, `coins.composition_manual` — свои тираж и металл монеты (NULL — данные Numista; показ — `TCoinRecord::Composition()`, `MintageCell` / `MintageKey`; переносятся при повторном импорте uCoin в `ReadLinks` / `RestoreLinks`; список металлов в картке — `TCoinRepository::Compositions`: `numista_types.composition` + `coins.composition_manual` + базовый набор, без отдельной таблицы); `coin_items.purchase_currency` — валюта цены покупки (`my_value_uah` — цена покупки, `TCoinRecord::PurchasePrice`; NULL — UAH). Колонка `icPurchasePrice` (`[Grid] PurchasePrice` — колонка уже учтена в `Hidden`, у прежних настроек скрыта), итог «Витрачено» — панель 5 строки состояния. Numista: `price {value, currency}` — цена и валюта экземпляра |
| 17 | 60 | `numista_types`: `obverse_lettering`, `reverse_lettering`, `edge_lettering` — надписи сторон (getType `*.lettering`, как в Numista, с переводами строк), `lettering_known` — надписи прочитаны (0 — тип сохранён до v17). При запуске и после восстановления `BackfillFromTypeCache` (бывший `BackfillPhotoCredits`) заполняет `credits_known = 0` и `lettering_known = 0` из кэша getType без запросов. Поиск: коллекция — надписи связанного типа в `FSearchTexts`; каталог — `TCatType::Lettering` (`TCoinRepository::NumistaLetterings` при открытии узла). Каталог: флажки типов (`FCatChecked`, логическая колонка 7, сбрасываются при смене узла; заголовок — все показанные), «Характеристики...» — getType для отмеченных типов, которых нет в `numista_types` (`CatLoadDetailsClick`) |

**Как добавить версию:**

- `u_Database.h`: `CurrentSchemaVersion = N`, объявить `MigrateToN()`.
- `u_Database.cpp`: строка лестницы `if (version < N) { MigrateToN(); version = N; }` и сам метод (только `ALTER TABLE` / `CREATE …`; данные пользователей не удаляются).
- Автокопия `<имя>.v<N-1>.bak` делается сама перед миграцией.
- Обновить таблицу выше и, если меняется ключ монеты (поля, по которым импорт uCoin находит «ту же» монету), — `FindCoin`, `ReplaceAll`, `CoinKey` в `u_CoinRepository.cpp`.
- Проверка: копия рабочей базы в отдельную папку, запуск тестовой сборки оттуда, `PRAGMA user_version` и число записей.

---

## 7. Сборка

**Конфигурации**

| | Debug | Release |
|---|---|---|
| Runtime packages | да (`UsePackages=true`, `DynamicRTL=true`) — быстрая сборка; exe работает только там, где есть RAD Studio | нет — статическая сборка (`AllPackageLibs`: rtl, vcl, dbrtl, xmlrtl, FireDAC*, vclFireDAC, vclimg), один exe ~8 МБ, зависит только от системных DLL Windows |
| Где используется | ежедневная разработка (IDE) | инсталлятор |

Блок `<PackageImport>` в `.cbproj` подключается только при `UsePackages=true` (иначе статическая сборка всё равно тянула бы `.bpl`).

**Из командной строки**

- `call "C:\Program Files (x86)\Embarcadero\Studio\37.0\bin\rsvars.bat"`
- `msbuild Source\_CoinsCollection.cbproj /t:Build /p:Config=Debug /p:Platform=Win32` — в `Exe\`
- Чтобы не трогать рабочий `Exe\` (программа может быть запущена): `/p:FinalOutputDir=<другая папка>\`.

**После сборки (PostBuildEvent)** копирует в папку exe: `Lang\*.ini`, `Help\help.css`, `Help\en\`, `Help\uk\`, `Help\images\*.png`; удаляет устаревший `Lang\ru.ini`. Команды — **в одну строку через `&&`** (RAD Studio склеивает многострочное событие без разделителей → ошибка xcopy, код 4); `if exist …` — в скобках.

**Требование к сборке:** Debug и Release — 0 ошибок и 0 предупреждений.

**Зависимости exe:** `"C:\Program Files (x86)\Embarcadero\Studio\37.0\bin\tdump.exe" <exe>` → строки «Imports from»: у Release не должно быть `*.bpl`.

---

## 8. Выпуск версии (инсталлятор)

**Номер версии** — `a.b.c` (в exe — `a.b.c.0`). Меняется в трёх местах, одинаково:

- `Source/versionConfig.cpp` — `AppInfo::Version` (`L"0.7.0.0"`); там же `AppInfo::Email` и `AppInfo::SupportUrl` (группа поддержки, задача 37: «Про програму», «Повідомити про проблему»);
- `Source/_CoinsCollection.cbproj` — `VerInfo_MajorVer` / `VerInfo_MinorVer` / `VerInfo_Release`, `FileVersion` и `ProductVersion` в `VerInfo_Keys`;
- `Setup/CoinsCollection.iss` — `#define AppVersion "0.7.0"`.

**Порядок выпуска**

- Все задачи версии закоммичены и смержены в master; рабочее дерево чистое.
- Помощь актуальна: если менялись тексты — `python build_help.py` в `Source\Help`; скриншоты — в `Source\Help\images\`.
- Поднять версию (три места выше), закоммитить «Версия a.b.c».
- Запустить `Setup\build-setup.bat` (двойной клик или из консоли): Rebuild Release → `Setup\Build\` (exe, Lang, Help) → ISCC → `Setup\Output\CoinsCollection-Setup-a.b.c.exe`. Рабочий `Exe\` не трогается.
- Проверить установку (ниже), отправить файл из `Setup\Output\`.

**Проверка инсталлятора на своём компьютере (без ярлыков, во временную папку)**

- Установка: `CoinsCollection-Setup-a.b.c.exe /VERYSILENT /SUPPRESSMSGBOXES /NOICONS /LANG=ukrainian /DIR="C:\Temp\cc-test"`.
- Запустить `C:\Temp\cc-test\CoinsCollection.exe`: открывается, пустая коллекция, язык — как у мастера.
- Удаление: `C:\Temp\cc-test\unins000.exe /VERYSILENT` — должны остаться только `Db\` и `CoinsCollection.ini`.
- **Если программа на этом компьютере уже установлена** (0.7.0: так испортились ярлыки владельца): у всех версий один `AppId`, поэтому тестовая установка перезаписывает запись удаления `HKCU\Software\Microsoft\Windows\CurrentVersion\Uninstall\{1789D0DF-…}_is1` и ярлыки «Пуск» / рабочего стола (`/NOICONS` без `AllowNoIcons=yes` не действует; задачи берутся из прежней установки — `desktopicon`), а `unins000.exe` тестовой папки удалил бы запись и ярлыки совсем. Порядок: до установки — `reg export` этого ключа; после проверки — удалить тестовую папку **без** `unins000.exe`, `reg delete` + `reg import` ключа, ярлыки `Coins Collection.lnk` в `%APPDATA%\Microsoft\Windows\Start Menu\Programs\Coins Collection\` и на рабочем столе вернуть на `%LOCALAPPDATA%\Programs\CoinsCollection\CoinsCollection.exe`, удалить ярлык удаления, созданный тестовой установкой (`Видалити Coins Collection.lnk` при `/LANG=ukrainian`).

**Публикация на GitHub** (репозиторий публичный, лицензия MIT; README — страница загрузки)

Чек-лист (задача 46; `Setup\build-setup.bat` печатает его в конце вместе с SHA-256):

1. Текст релиза — `Setup/ReleaseNotes/<версия>.md` (en + uk, что нового, установка, SmartScreen, SHA-256).
2. SHA-256 инсталлятора — из вывода `build-setup.bat` (или PowerShell `Get-FileHash Setup\Output\CoinsCollection-Setup-a.b.c.exe`) — вписать в текст релиза. После финальной сборки: каждая сборка меняет сумму.
3. **Всё закоммичено** (`git status` чистый — `build-setup.bat` предупреждает; в 0.5.0 версия и справка остались незакоммиченными), смержено в master, запушено.
4. github.com → репозиторий → **Releases → Draft a new release**: тег точно `va.b.c` (как версия; в 0.5.0 по ошибке был `v0.5.5` — ссылка `…/tag/v0.5.0` не открывалась) на коммите master, заголовок «Coins Collection a.b.c — <главное>», описание — из `ReleaseNotes`.
5. **В *Assets* — инсталлятор** `Setup\Output\CoinsCollection-Setup-a.b.c.exe` (перетащить в поле «Attach binaries»), дождаться загрузки. **Publish release**.
6. После Publish: на странице релиза в *Assets* есть инсталлятор, скачивается, SHA-256 скачанного совпадает с текстом. Забыли файл — **Edit** → «Attach binaries» → **Update release**.

Ссылка для пользователей всегда одна: https://github.com/dimaburkov/CoinsCollection/releases/latest

**Если на этом компьютере сайт GitHub недоступен** (0.6.0: восстановление 2FA) — push по SSH работает; PR и релиз — с другого компьютера, где есть вход: перенести `Setup\Output\CoinsCollection-Setup-a.b.c.exe` и текст `ReleaseNotes\a.b.c.md`. **Инсталлятор не пересобирать** — каждая сборка меняет SHA-256. Крайний случай — файл в группу Telegram с SHA-256, на GitHub позже тот же файл.
Статистика скачиваний — только через API (на странице релиза её нет): `(Invoke-RestMethod "https://api.github.com/repos/dimaburkov/CoinsCollection/releases") | % { $r=$_; $r.assets | % { "$($r.tag_name)  $($_.name)  $($_.download_count)" } }`.

**Проверка на «чистом» компьютере** (без RAD Studio) — перед первой раздачей и после изменений сборки: установка, первый запуск, импорт uCoin, подключение Numista, установка поверх, удаление.

**Что делает инсталлятор** (`Setup/CoinsCollection.iss`)

- Для текущего пользователя, без прав администратора; по умолчанию `%LOCALAPPDATA%\Programs\CoinsCollection`; папку внутри Program Files не принимает.
- Ставит: `CoinsCollection.exe` (из `_CoinsCollection.exe`), `Lang\`, `Help\`. Не ставит и не удаляет: `Db\`, `Photos\`, ini, кэш Numista.
- Язык мастера — English / Українська; язык программы — как у мастера (если ещё не выбран).
- `AppId` (GUID в .iss) не менять — по нему установка поверх находит прежнюю.
- Файл .iss — **UTF-8 с BOM** (Inno Setup 5 иначе читает его как ANSI, украинские тексты ломаются).
- Инсталлятор не подписан: SmartScreen может предупредить («Подробнее → Выполнить в любом случае»).

---

## 9. Локализация

- Базовый язык — английский: тексты в `.dfm` и `Source/Lang/en.ini`; перевод — `uk.ini` (русский убран, задача 18).
- Название программы не переводится: «Coins Collection» во всех языках (окно, справка `APP` в `build_help.py`). Заголовок главного окна — `TfmMain::ApplyTexts`: «Coins Collection » + `AppInfo::Version` без последнего «.0» (задача 50).
- Строки из кода — `Tr(L"Модуль.Назначение")`, раздел `[Strings]`; подписи форм — раздел `[<имя формы>]`, ключ `<компонент>.<свойство>`.
- Литералы на русском / украинском в коде запрещены (кроме комментариев).
- В ini нет экранирования: `\r\n` в значении — это четыре символа. Многострочное сообщение — несколько ключей, склеенных в коде.
- Нет ключа в `uk.ini` — берётся английский (`en.ini`). В Debug-сборке отсутствующие ключи можно найти `TTranslator::ReportMissingKeys`.
- Язык по умолчанию — `en`; список языков — по файлам `Lang\*.ini` (`[Language] Code`, `Name`).

**Масштаб экрана (задача 55).** Проект — `PerMonitorV2`. Формы из `.dfm` VCL масштабирует сам при загрузке (`Loaded` → `ScaleForCurrentDPI`) и при переносе на другой монитор. Правила для кода:
- размер, заданный в коде после загрузки формы, — через `ScaleValue(n)` (n — пиксели при 100%): ширины колонок по умолчанию, высота строк, отступы раскладки, флажки, стрелка сортировки;
- в ini высота строк — при 100% (`[Grid] RowHeight` = 18 / 40 / 64), ширины и размеры окон — в пикселях экрана с `[Window] PixelsPerInch` (пересчёт при чтении);
- окна без `.dfm` (`TForm(AOwner, 0)` — просмотр фото, импорт из Numista, ход операции, «Про програму», выбор строки): VCL их не масштабирует. В начале конструктора `BeginCodeForm(this)` (шрифт — к 96 dpi), элементы — в размерах 100%, в конце `EndCodeForm(this)` (`u_AppConfig`), размеры после этого — через `ScaleValue`, `RestoreFormSize` — после `EndCodeForm`;
- главное окно: `FormAfterMonitorDpiChanged` пересчитывает ширины колонок, высоту строк и панель подробностей.
Проверка — масштаб Windows 150–250% (на 1920×1080 — «Настраиваемое масштабирование»).

---

## 10. Помощь

- Тексты всех страниц — в `Source/Help/build_help.py`; страницы `en/*.html`, `uk/*.html` **генерируются**: `python build_help.py` в `Source\Help`. HTML руками не править.
- Разметка в текстах: `[[ui:English|Українська]]` — элемент интерфейса (в украинской помощи — «English/Українська»), `[[shot:file.png|подпись]]` — скриншот (нет файла — рамка с именем), `[[page:id|текст]]` — ссылка.
- Скриншоты — английский интерфейс, `Source/Help/images/NN-name.png`; ключ API и личные данные закрывать.
- F1: `InstallHelpKey(this, L"<тема>")` в конструкторе формы; Help → Contents — `ShowHelp(L"index")`. Нет страницы на текущем языке — английская.

---

## 11. Numista

- Документация API: https://en.numista.com/api/doc/index.php · спецификация: https://en.numista.com/api/doc/swagger.yaml. Ключ пользователь получает сам: https://en.numista.com/api/api_key.php
- Каждый пользователь — свой ключ; бесплатно 2000 запросов в месяц. Программа считает запросы (`[Numista] RequestsCount`) и проверяет квоту перед массовыми операциями.
- Подпись всех запросов (API и картинок): `CoinsCollection/<версия> (uCoin to Numista migration tool)` — `TNumistaClient::UserAgent()`. Префикс `CoinsCollection/` внесён Numista в белый список (переписка с основателем Numista, 27–28.10.2026); без него сайт отвечает 403 на картинки. Под браузер не маскироваться.
- Разрешено (та же переписка): бесплатно раздавать программу с пустой базой, каждый пользователь — со своим ключом; хранить данные каталога в локальной базе.
- Кэш ответов каталога (`searchTypes`, `getIssues`, `getType`) — в `Numista\cache\`, бессрочно; «без кэша» — только команда для одной монеты.
- Изображения (`obverse/reverse.picture`, `pictures` предмета) — файлы `*.numista.com`, квоту не тратят; хранятся как фото с источником `numista` и автором.
- Цены (`getPrices`, задача 34): 1 запрос на выпуск, всегда мимо кэша файлов; свежесть — `numista_prices.updated_at` и `[Numista] PriceDays`. UAH Numista принимает (проверено 02.11.2026). Пустой ответ хранится строкой со всеми NULL.
- Продажи на аукционах (`getSalesRecords`, задача 38): по кнопке для одной монеты, `count=500`, `currency` — валюта цен; Numista отдаёт продажи от старых к новым (порядка нет) — больше 500: дочитываются 1–2 последние страницы, остаются 500 новейших. Ответ — кэш файлов, старше 7 дней — заново (`TNumistaClient::CachedAt`); в базу не пишется; фото лотов не используются (документация: только с согласия владельцев).
- Страны при импорте из Numista (`ImportCountry`, задача 54): перед сопоставлением — `EnsureCountryIssuers` (коды эмитентов встроенных стран: псевдонимы `cIssuerAliases`, затем по названию из `issuers.json`); затем тот же код → то же название → та же ветка эмитентов (`SameBranch`) → новая страна. Континент новой — `TNumistaMatcher::IssuerContinent`: цепочка эмитент → родители до первой строки `SeedIssuerContinents` (321 раздел level 1 и 38 заморских территорий; вымышленные и микронации не указаны — «Без континенту»). Заморская территория (`Territory`: Bermuda, Guadeloupe, Hawaii…) — своя страна, не сливается с веткой (United Kingdom, France, USA). Старые базы — «Довідники → Розставити країни по континентах»: тот же код у страны на континенте → таблица → ветка; список и подтверждение, страны не сливаются. Таблица составлена по `issuers.json` от 25.10.2026; новые разделы Numista — дописывать туда же.
- Каталог Numista (задача 56): узлы дерева `nkCat…` (первый узел — «Каталог Numista»), только для чтения, дети добавляются при раскрытии (`tvNavExpanding`, заглушка `nkCatDummy`). Иерархия — `issuers.json` (`TNumistaMatcher::IssuerName` / `IssuerChildren`), континенты разделов — `SeedIssuerContinents` без территорий, «Інше» не показывается. Roman Empire (`rome`) — один эмитент Numista: династии и императоры из `SeedRulers` (ID собраны 25.11.2026 запросами `/types?issuer=rome&ruler=N` и getType; 133/134 — дубликаты 12915/11652). Типы узла — `GET /types?issuer=…[&ruler=…]&object_type=147&order=date&count=100&page=N` (`CatalogPage`), кэш файлов бессрочно, «Оновити з Numista» — мимо кэша, старше 7 дней — подсказка. Статусы — по `NumistaTypeId` экземпляров (коллекция / `swap` / `wish`). Таблица каталога — `FCatGrid` на месте `dgItems`; подробности — `ShowRecordDetails` с записью-типом. Задача 58: из страницы каталога берутся и `object_type` (категория: 1 обиходные, 2 памятные обиходные, 3 необиходные, 6 пробные) и `obverse/reverse_thumbnail`; мини-фото — фоновый поток `TThumbLoader` (`TNumistaClient::DownloadFile` — файл как есть, без графики VCL), кэш `Numista\thumbs\<md5 адреса>.jpg`, перерисовка по таймеру; `[Catalog] Thumbs` — флажок «Мініатюри». Поиск (список коллекции и каталог) — `SearchParts` / `MatchesSearch`: части через «+», все обязательны (подстроки без учёта регистра); в каталоге — по названию типа или точному N#.
- Индекс редкости в API нет (запрошено у Numista 28.10.2026): пользователь пишет его в Private comment предмета.
- Своя коллекция (OAuth `view_collection,edit_collection`): `getCollectedItems`, `addCollectedItems` (выгрузка), `editCollectedItem` (смена типа / выпуска при перепривязке, задача 26), `deleteCollectedItem` (отвязка с удалением). Отвязка снимает у монеты тип, выпуск и фото с источником `numista`; кэш и `numista_types` не трогает.
- Поиск типа (`TNumistaMatcher`): номер KM# / Y# / C# — `catalogue` + `number` + эмитент + `date` (год монеты; задача 35: эмитент страны бывает группой государств — `germany` включает `allemagne-pre1945`, ГДР, Пруссию… с разной нумерацией KM); пусто — без `date`, только если ответ полный (`count` ≤ 50); затем без эмитента с `date` и отбором по ветке эмитента. Ни один найденный тип не включает год монеты — типы с известными годами помечаются `YearMismatch` (задача 36): автосвязь их не связывает, «Пов'язати вручну» всегда открывает окно выбора; своя фраза монеты (`coins.numista_query`) — только по ней. Номер uCoin (`UC# …`) Numista не знает: автофраза `AutoQuery` — «страна + год + сюжет» или без сюжета «страна + номинал + год» (задача 25). Автосвязь по автофразе (`SearchAutoQuery`) связывает, только если остался ровно один тип с годом монеты и эмитентом в ветке страны / периода; иначе — «нужна проверка».

**Private comment** (`u_NumistaComment`): атрибуты `Код:значение` через `;` — `R` индекс редкости 0–100, `S` обмен, `C` комментарий (последний, до конца строки). Индекс можно записать и числом в начале: `97`, `97;текст`. Самопроверка `TNumistaComment::SelfTest` выполняется при каждом запуске Debug-сборки (ошибка — окно «Debug»).

---

## 12. Порядок работы над задачей

- Текст задачи — в `Docs/Jobs/CoinsCollection-tasks.md` (цель, документация, ветка, объём, не входит, критерий приёмки); владелец одобряет текст до кода.
- Ветка от предыдущего коммита: `<номер>-<кратко>` (например `21-backup`); коммиты и merge делает владелец.
- После merge задачи на GitHub — обновить локальный master перед следующей веткой: `git switch master`, `git pull --ff-only` (правки, сделанные прямо на GitHub, например README, тоже придут).
- `whatsNew-ua.txt` (корень репозитория, формат как в PawnShop): к каждой задаче — строка `[+] / [-] / [*] (#номер) кратко` в блок «Наступна версія»; при выпуске блок получает дату и номер версии.
- Перед сдачей: Debug и Release — 0 ошибок и 0 предупреждений; миграция — на копии базы; окна, собранные кодом, — снимок окна в тестовой копии.
- Новые файлы — добавить в `.cbproj` (`CppCompile`, `BuildOrder`) и сообщить владельцу (git add).
