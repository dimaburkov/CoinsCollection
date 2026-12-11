# -*- coding: utf-8 -*-
# Сборка страниц помощи (задача 18): Help\en\*.html и Help\uk\*.html из текстов ниже.
# Запуск (Python 2.5+): python build_help.py   — из папки Source\Help.
# Разметка в текстах:
#   [[ui:English|Українська]]  — элемент интерфейса: en — "English", uk — "English/Українська"
#   [[shot:file.png|подпись]]  — скриншот из images\ (нет файла — рамка с именем)
#   [[page:id|текст]]          — ссылка на другую страницу помощи
import re, os

LANGS = ('en', 'uk')
APP = {'en': u'Coins Collection — Help', 'uk': u'Coins Collection — Довідка'}
NAV = {'en': (u'Contents', u'Українською'), 'uk': (u'Зміст', u'In English')}
MISSING = {'en': u'Screenshot', 'uk': u'Скриншот'}

PAGES = [
 # id, title_en, title_uk
 ('index', 'Contents', 'Зміст'),
 ('start', 'Where to start', 'З чого почати'),
 ('testing', 'What to check (for testers)', 'Що перевірити (для тестувальників)'),
 ('getting-started', 'Installation and settings', 'Встановлення та налаштування'),
 ('import', 'Import from uCoin', 'Імпорт з uCoin'),
 ('main-window', 'Main window', 'Головне вікно'),
 ('catalog', 'Numista catalogue', 'Каталог Numista'),
 ('checks', 'Checking coins', 'Позначки монет'),
 ('coin-card', 'Coin card', 'Картка монети'),
 ('photos', 'Photos', 'Фото'),
 ('references', 'Reference lists', 'Довідники'),
 ('numista-register', 'Numista: registration and API key', 'Numista: реєстрація та ключ API'),
 ('numista-connect', 'Numista: connection and requests', 'Numista: підключення та запити'),
 ('numista-cases', 'How to link a coin — typical cases', "Як пов'язати монету — типові випадки"),
 ('numista-link', 'Numista: linking coins', "Numista: зв'язок монет"),
 ('numista-upload', 'Numista: upload and rarity index', 'Numista: вивантаження та індекс рідкісності'),
 ('numista-catalog', 'Numista: mintage and type details', 'Numista: тираж і характеристики'),
 ('faq', 'Questions and problems', 'Питання та проблеми'),
]

T = {}  # (id, lang) -> body

# =====================================================================
T['index', 'en'] = u"""
<p>Coins Collection keeps your whole coin collection on your computer — in one place, from two sources:
modern coins from <b>uCoin</b> (import of the uCoin export file) and coins that uCoin does not have, such as ancient,
Roman or Celtic coins, from <b>Numista</b>. The program finds every coin in the Numista catalogue, loads mintage,
details and pictures, and can add your coins to your Numista collection.</p>
<p>New here? Start with [[page:start|Where to start]].</p>
<ol class="toc">
[[toc]]
</ol>
<div class="note">Press <b>F1</b> in any window to open the help page about that window.</div>
"""
T['index', 'uk'] = u"""
<p>Coins Collection («Колекція монет») зберігає всю вашу колекцію на комп'ютері — в одному місці, з двох джерел:
сучасні монети з <b>uCoin</b> (імпорт файлу експорту uCoin) і монети, яких немає на uCoin, — античні, римські,
кельтські — з <b>Numista</b>. Програма знаходить кожну монету в каталозі Numista, завантажує тираж,
характеристики й зображення та може додати ваші монети до вашої колекції на Numista.</p>
<p>Уперше тут? Почніть зі сторінки [[page:start|З чого почати]].</p>
<ol class="toc">
[[toc]]
</ol>
<div class="note">Назви елементів програми подано так: <b>англійською/українською</b> — наприклад,
[[ui:Link manually|Пов'язати вручну]]. Натисніть <b>F1</b> у будь-якому вікні, щоб відкрити довідку про це вікно.</div>
"""

# =====================================================================
T['getting-started', 'en'] = u"""
[[shot:01-main-window.png|The main window: countries on the left, the coin list, coin details and photos below.]]
<h2>Installation and update</h2>
<ol>
<li>Run <code>CoinsCollection-Setup-&lt;version&gt;.exe</code>. Administrator rights are not needed.</li>
<li>If Windows SmartScreen warns about an unknown publisher, press <b>More info → Run anyway</b>.</li>
<li>The program is installed for the current user into <code>%LOCALAPPDATA%\Programs\CoinsCollection</code> (you can choose another folder, but not inside Program Files: the program keeps its data in its own folder).</li>
</ol>
<p><b>Update:</b> install the new version over the old one — your collection, photos and settings stay; the database is upgraded automatically (with a backup copy).<br>
<b>Removal:</b> the program files are removed, your collection, photos and settings stay in the folder.</p>
<h2>First steps</h2>
<p>Your way depends on where your collection is now — uCoin, Numista, both or neither: [[page:start|Where to start]].</p>
<h2>Language</h2>
<p>[[ui:Settings → Language|Налаштування → Мова]] — English or Ukrainian. English is used by default.</p>
<h2>Where the data is</h2>
<table>
<tr><th>Folder / file next to the program</th><th>What is inside</th></tr>
<tr><td><code>Db\\</code></td><td>The collection database and its automatic backup copies (<code>*.bak</code>): before every database upgrade and before every import.</td></tr>
<tr><td><code>Photos\\</code></td><td>Coin photos (JPEG). The database keeps only the file names.</td></tr>
<tr><td><code>Numista\\</code></td><td>Cached Numista answers: a coin type that was found once is never requested again.</td></tr>
<tr><td><code>CoinsCollection.ini</code></td><td>Settings: language, your Numista API key, request counter for the month.</td></tr>
</table>
<div class="note">To move the collection to another computer, make a backup ([[page:faq|Backup and restore]]) and restore it there.</div>
"""
T['getting-started', 'uk'] = u"""
[[shot:01-main-window.png|Головне вікно: країни ліворуч, список монет, подробиці про монету та фото внизу.]]
<h2>Встановлення та оновлення</h2>
<ol>
<li>Запустіть <code>CoinsCollection-Setup-&lt;версія&gt;.exe</code>. Права адміністратора не потрібні.</li>
<li>Якщо Windows SmartScreen попереджає про невідомого видавця, натисніть <b>Детальніше → Однаково запустити</b>.</li>
<li>Програма встановлюється для поточного користувача в <code>%LOCALAPPDATA%\Programs\CoinsCollection</code> (можна вибрати іншу папку, але не в Program Files: програма зберігає дані у своїй папці).</li>
</ol>
<p><b>Оновлення:</b> встановіть нову версію поверх старої — колекція, фото та налаштування залишаються; база оновлюється автоматично (з резервною копією).<br>
<b>Видалення:</b> файли програми видаляються, колекція, фото та налаштування залишаються в папці.</p>
<h2>Перші кроки</h2>
<p>Ваш шлях залежить від того, де зараз ваша колекція — на uCoin, на Numista, там і там чи ніде: [[page:start|З чого почати]].</p>
<h2>Мова</h2>
<p>[[ui:Settings → Language|Налаштування → Мова]] — English або Українська. Без налаштування — англійська.</p>
<h2>Де зберігаються дані</h2>
<table>
<tr><th>Папка / файл поруч із програмою</th><th>Що всередині</th></tr>
<tr><td><code>Db\\</code></td><td>База колекції та її автоматичні резервні копії (<code>*.bak</code>): перед кожним оновленням бази й перед кожним імпортом.</td></tr>
<tr><td><code>Photos\\</code></td><td>Фото монет (JPEG). У базі — лише імена файлів.</td></tr>
<tr><td><code>Numista\\</code></td><td>Збережені відповіді Numista: тип монети, знайдений один раз, більше не запитується.</td></tr>
<tr><td><code>CoinsCollection.ini</code></td><td>Налаштування: мова, ваш ключ API Numista, лічильник запитів за місяць.</td></tr>
</table>
<div class="note">Щоб перенести колекцію на інший комп'ютер, зробіть резервну копію ([[page:faq|Резервна копія та відновлення]]) і відновіть її там.</div>
"""

# =====================================================================
T['import', 'en'] = u"""
[[shot:08-ucoin-export.png|uCoin: exporting the collection to an .xlsx file.]]
<h2>Export from uCoin</h2>
<ol>
<li>On the uCoin website switch the site language to <b>English</b> (language selector at the top or bottom of the page).</li>
<li>Open your collection and export it to Excel (<code>.xlsx</code>). Save the file on your computer.</li>
</ol>
<div class="note">The export must be in English. In an export made in another language (Russian, Ukrainian…) uCoin translates
the column headers and the names of countries, periods, currencies and denominations — the program does not accept such a file:
countries would not get into continents and Numista search would not work. The program recognizes such a file, explains
how to fix it and does not change the collection.</div>
<h2>Import</h2>
<ol>
<li>[[ui:File → Import collection from uCoin (.xlsx)...|Файл → Імпорт колекції з uCoin (.xlsx)...]] (or the [[ui:Import|Імпорт]] button) and choose the file.</li>
<li>The program shows how many rows were read and which rows have errors (skipped). Confirm the import.</li>
<li>The current collection is <b>replaced</b> by the file. A backup copy of the database is made first: <code>Db\\…before-import-&lt;date&gt;.bak</code>.</li>
</ol>
<h2>What is kept on a repeated import</h2>
<p>You can import a newer uCoin export at any time. For coins that are in the new file, the program keeps:</p>
<ul>
<li>Numista links (#Numista, issue, rarity index, Numista search phrase) and the ✓ of uploaded items;</li>
<li>photos of coins and items.</li>
</ul>
<p>The result shows how many links and photos were kept and lost. Photos of coins that are no longer in the file are moved to <code>Photos\\_before-import-&lt;date&gt;\\</code>.</p>
<div class="note">Countries are matched by name. If you rename a country in [[page:references|Reference lists]], the old uCoin name will appear again after the next import.</div>
<h2>Swap list from uCoin</h2>
<p>On uCoin open your swap list and export it to Excel (the site in English), then
[[ui:File → Import swap list from uCoin (.xlsx)...|Файл → Імпорт списку обміну з uCoin (.xlsx)...]]. The program checks the file by its columns:
a collection export chosen here (or a swap list chosen in the collection import) is not imported, the message names the right command.</p>
<ul>
<li>The coins go to the node [[ui:For swap|На обмін]]; the collection does not change. A coin that is also in the collection is the same coin
(the column [[ui:Swap|Обмін]] shows it); a coin that is only for swap is a new coin.</li>
<li>The swap export has no period: it is taken from a coin of the same country with the same catalogue number, otherwise it stays empty
(choose it in the coin card). A historical state that uCoin writes as the country (<i>German Empire</i>) goes to the country and period
from your collection (<i>Germany</i> / <i>German Empire</i>).</li>
<li>Information, reserve and the private note go to the item comment.</li>
<li>A repeated import updates the swap list: new items are added, changed ones are updated. If some items for swap are not in the file,
the program lists them and offers: [[ui:Import and remove the missing ones|Імпортувати й прибрати відсутні]],
[[ui:Import, keep the missing ones|Імпортувати, відсутні залишити]] or [[ui:Cancel|Скасувати]] (nothing changes).</li>
<li>A coin for swap gets the Numista link at once, without requests, from a linked coin of the same country with the same catalogue number:
the type, the issue (if it is already known for that year) and the catalogue pictures. The others — [[ui:Auto-link|Автозв'язок]] as usual.</li>
<li>Upload to your Numista swap list — [[page:numista-upload|Numista: upload]], <i>Swap list</i>.</li>
</ul>
<p>An item can be moved between the collection and the swap list in the coin card ([[ui:List|Список]]).
In the node [[ui:For swap|На обмін]] the commands [[ui:Add|Додати]] and [[ui:Add from sample...|Додати за зразком...]] add a coin for swap.
A repeated import of the collection does not change the swap list.</p>
<h2>Wish list from uCoin</h2>
<p>On uCoin export your wish list to Excel (the site in English), then
[[ui:File → Import wish list from uCoin (.xlsx)...|Файл → Імпорт списку бажаних з uCoin (.xlsx)...]]. The coins go to the node
[[ui:Wish list|Бажані]]; the collection and the swap list do not change.</p>
<ul>
<li>A year range (<i>2008-2026</i> — any year of the type) is kept; the condition is the lowest one you want.</li>
<li>Period and currency are not in the file: they are taken from a coin of the same country with the same catalogue number, otherwise they stay empty.</li>
<li>A wanted coin gets the Numista link without requests from a linked coin with the same number, like the swap list (an issue — only for one year);
the others — [[ui:Auto-link|Автозв'язок]] as usual. Numista has no wish list in its API, so wanted coins are not uploaded.</li>
<li>When the same coin (the same Numista type or country and number, a year within the wanted years) is in your collection,
the row in [[ui:Wish list|Бажані]] is <b style="color:green">bold green</b> and the details show the years — time to remove it from the wish list.</li>
<li>A repeated import updates the wish list the same way as the swap list.</li>
</ul>
<h3>Wish list on Numista</h3>
<p>Numista has a wish list on its website, but not in its API, so the program cannot upload it. To add a coin by hand: open the type page
(the link <i>N# …</i> in the coin details), in the block <i>Manage my collection</i> choose <i>I wish to get this coin</i>.
Your list: <a href="https://en.numista.com/souhaits/liste_veux.php?wish=1">en.numista.com/souhaits/liste_veux.php?wish=1</a>.
Numista compares it with the swap lists of other members (the block <i>Get this coin</i> on the type page).</p>
<h2>Import from your Numista collection</h2>
<p>Coins that you added on Numista yourself and that are not in uCoin (for example ancient coins) can be imported too:
[[ui:Numista → Import from my Numista collection|Numista → Імпорт з моєї колекції Numista]].</p>
<ol>
<li>The window lists the items of your Numista collection that are not in the program yet.</li>
<li>Filter by [[ui:Issuer|Емітент]] (for example Roman Empire), check the items and press [[ui:Import|Імпортувати]].</li>
<li>For each item the program creates the coin (country by the Numista issuer, period by the ruler, currency, denomination,
years, catalogue number) and your item (grade, quantity, purchase date, comment), links it with Numista (✓) and loads
the type details and photos — the type photos and your own photos of the item on Numista.</li>
</ol>
<p>Countries are matched with the program's countries by the Numista issuer (<i>United States</i> goes to <i>USA</i>).
A new country gets its continent from the built-in list of Numista issuers (<i>Gabon</i> — Africa, <i>Bermuda</i> — North America,
ancient states like <i>Roman Empire</i> — [[ui:Extinct states|Зниклі держави]]). Countries the list does not know
(fantasy and private issues) stay under [[ui:No continent|Без континенту]] — drag them onto a continent in the tree. Years can be a range (<code>174–179</code>) and before Christ (<code>44 BC</code>).
The price of the item goes to [[ui:Purchase price|Ціна купівлі]] with its currency.</p>
<h3>The coin is already in the program (from uCoin)</h3>
<p>The column [[ui:In the program|У програмі]] shows what happens to each item:</p>
<ul>
<li><b>Link to …</b> — the same coin is already in the program: it is linked with the item (✓, details, photos), no second coin.
It is found by the Numista type or by the catalogue number with the year and country; a number without the sub-number
also counts (<code>C# 118</code> in uCoin = <code>C# 118.3</code> on Numista).</li>
<li><b>new coin</b> — a new coin is added. If the coin is in fact in the program (other number, other name), select the row and press
[[ui:Coin in the program...|Монета в програмі...]] (or double-click the column [[ui:In the program|У програмі]]) and choose it:
coins of the same number come first, then of the same denomination. The first line, <i>new coin</i>, undoes the choice.</li>
<li><b>ambiguous</b> — several coins fit: choose one the same way, otherwise the item is skipped.</li>
</ul>
<div class="note">Coins imported from Numista are kept when you import a uCoin file again.</div>
"""
T['import', 'uk'] = u"""
[[shot:08-ucoin-export.png|uCoin: експорт колекції у файл .xlsx.]]
<h2>Експорт з uCoin</h2>
<ol>
<li>На сайті uCoin перемкніть мову сайту на <b>English</b> (вибір мови вгорі або внизу сторінки).</li>
<li>Відкрийте свою колекцію та експортуйте її в Excel (<code>.xlsx</code>). Збережіть файл на комп'ютері.</li>
</ol>
<div class="note">Експорт має бути англійською. В експорті іншою мовою (російською, українською…) uCoin перекладає заголовки
колонок і назви країн, періодів, валют і номіналів — такий файл програма не приймає: країни не потрапили б у континенти,
а пошук на Numista не працював би. Програма розпізнає такий файл, пояснює, як виправити, і колекцію не змінює.</div>
<h2>Імпорт</h2>
<ol>
<li>[[ui:File → Import collection from uCoin (.xlsx)...|Файл → Імпорт колекції з uCoin (.xlsx)...]] (або кнопка [[ui:Import|Імпорт]]) і виберіть файл.</li>
<li>Програма показує, скільки рядків прочитано і в яких рядках помилки (вони пропускаються). Підтвердьте імпорт.</li>
<li>Поточна колекція <b>замінюється</b> файлом. Перед цим робиться копія бази: <code>Db\\…before-import-&lt;дата&gt;.bak</code>.</li>
</ol>
<h2>Що зберігається при повторному імпорті</h2>
<p>Новіший експорт uCoin можна імпортувати будь-коли. Для монет, які є в новому файлі, програма зберігає:</p>
<ul>
<li>зв'язки з Numista (#Numista, випуск, індекс рідкісності, фразу пошуку Numista) і ✓ вивантажених примірників;</li>
<li>фото монет і примірників.</li>
</ul>
<p>У підсумку видно, скільки зв'язків і фото збережено та втрачено. Фото монет, яких більше немає у файлі, переносяться до <code>Photos\\_before-import-&lt;дата&gt;\\</code>.</p>
<div class="note">Країни зіставляються за назвою. Якщо перейменувати країну в [[page:references|Довідниках]], стара назва з uCoin з'явиться знову після наступного імпорту.</div>
<h2>Список обміну з uCoin</h2>
<p>На uCoin відкрийте свій список обміну й експортуйте його в Excel (сайт англійською), потім —
[[ui:File → Import swap list from uCoin (.xlsx)...|Файл → Імпорт списку обміну з uCoin (.xlsx)...]]. Програма перевіряє файл за колонками:
експорт колекції, вибраний тут (або список обміну в імпорті колекції), не імпортується — у повідомленні буде потрібна команда.</p>
<ul>
<li>Монети потрапляють у вузол [[ui:For swap|На обмін]]; колекція не змінюється. Монета, яка є й у колекції, — та сама монета
(це видно в колонці [[ui:Swap|Обмін]]); монета лише на обмін — нова монета.</li>
<li>В експорті обміну немає періоду: він береться з монети тієї ж країни з тим самим номером у каталозі, інакше лишається порожнім
(виберіть його в картці монети). Історична держава, яку uCoin пише країною (<i>German Empire</i>), потрапляє до країни й періоду
з вашої колекції (<i>Germany</i> / <i>German Empire</i>).</li>
<li>Інформація, бронь і приватна примітка записуються в коментар примірника.</li>
<li>Повторний імпорт оновлює список обміну: нові примірники додаються, змінені — оновлюються. Якщо частини примірників на обмін немає у файлі,
програма показує їх і пропонує: [[ui:Import and remove the missing ones|Імпортувати й прибрати відсутні]],
[[ui:Import, keep the missing ones|Імпортувати, відсутні залишити]] або [[ui:Cancel|Скасувати]] (нічого не змінюється).</li>
<li>Монета на обмін одразу, без запитів, отримує зв'язок з Numista від пов'язаної монети тієї ж країни з тим самим номером у каталозі:
тип, випуск (якщо він уже відомий для цього року) і зображення з каталогу. Решта — [[ui:Auto-link|Автозв'язок]], як завжди.</li>
<li>Вивантаження у ваш список обміну на Numista — [[page:numista-upload|Numista: вивантаження]], «Список обміну».</li>
</ul>
<p>Примірник можна перенести між колекцією та списком обміну в картці монети ([[ui:List|Список]]).
У вузлі [[ui:For swap|На обмін]] команди [[ui:Add|Додати]] і [[ui:Add from sample...|Додати за зразком...]] додають монету на обмін.
Повторний імпорт колекції список обміну не змінює.</p>
<h2>Список бажаних з uCoin</h2>
<p>На uCoin експортуйте свій список бажаних в Excel (сайт англійською), потім —
[[ui:File → Import wish list from uCoin (.xlsx)...|Файл → Імпорт списку бажаних з uCoin (.xlsx)...]]. Монети потрапляють у вузол
[[ui:Wish list|Бажані]]; колекція й список обміну не змінюються.</p>
<ul>
<li>Діапазон років (<i>2008-2026</i> — будь-який рік типу) зберігається; стан — найнижчий, який вас влаштовує.</li>
<li>Періоду й валюти у файлі немає: вони беруться з монети тієї ж країни з тим самим номером у каталозі, інакше лишаються порожніми.</li>
<li>Бажана монета без запитів отримує зв'язок з Numista від пов'язаної монети з тим самим номером, як у списку обміну (випуск — лише для одного року);
решта — [[ui:Auto-link|Автозв'язок]], як завжди. В API Numista немає списку бажаних, тож бажані не вивантажуються.</li>
<li>Коли така сама монета (той самий тип Numista або країна й номер, рік у межах бажаних років) є у вашій колекції,
рядок у [[ui:Wish list|Бажані]] — <b style="color:green">жирний зелений</b>, а в подробицях видно роки — час прибрати її з бажаних.</li>
<li>Повторний імпорт оновлює список бажаних так само, як список обміну.</li>
</ul>
<h3>Список бажаних на Numista</h3>
<p>На сайті Numista список бажаних є, але в його API — ні, тож програма не може його вивантажити. Додати монету вручну: відкрийте сторінку типу
(посилання <i>N# …</i> у подробицях монети), у блоці <i>Manage my collection</i> виберіть <i>I wish to get this coin</i>.
Ваш список: <a href="https://en.numista.com/souhaits/liste_veux.php?wish=1">en.numista.com/souhaits/liste_veux.php?wish=1</a>.
Numista порівнює його зі списками обміну інших учасників (блок <i>Get this coin</i> на сторінці типу).</p>
<h2>Імпорт з вашої колекції Numista</h2>
<p>Монети, які ви самі додали на Numista і яких немає в uCoin (наприклад античні), теж можна імпортувати:
[[ui:Numista → Import from my Numista collection|Numista → Імпорт з моєї колекції Numista]].</p>
<ol>
<li>У вікні — предмети вашої колекції Numista, яких ще немає в програмі.</li>
<li>Відберіть за [[ui:Issuer|Емітент]] (наприклад Roman Empire), позначте предмети й натисніть [[ui:Import|Імпортувати]].</li>
<li>Для кожного предмета програма створює монету (країна — за емітентом Numista, період — за правителем, валюта, номінал,
роки, номер у каталозі) і ваш примірник (стан, кількість, дата купівлі, коментар), пов'язує його з Numista (✓) і завантажує
характеристики типу та фото — фото типу й ваші власні фото предмета на Numista.</li>
</ol>
<p>Країни зіставляються з країнами програми за емітентом Numista (<i>United States</i> потрапляє в <i>USA</i>).
Нова країна отримує континент із вбудованого списку емітентів Numista (<i>Gabon</i> — Африка, <i>Bermuda</i> — Північна Америка,
античні держави, як <i>Roman Empire</i>, — [[ui:Extinct states|Зниклі держави]]). Країни, яких список не знає
(вигадані й приватні випуски), залишаються в [[ui:No continent|Без континенту]] — перетягніть їх у дереві на континент. Роки можуть бути діапазоном (<code>174–179</code>) і до нашої ери (<code>44 до н. е.</code>).
Ціна примірника потрапляє в [[ui:Purchase price|Ціна купівлі]] разом з валютою.</p>
<h3>Монета вже є в програмі (з uCoin)</h3>
<p>Колонка [[ui:In the program|У програмі]] показує, що буде з кожним предметом:</p>
<ul>
<li><b>Пов'язати з …</b> — така монета вже є в програмі: її буде пов'язано з предметом (✓, характеристики, фото), без другої монети.
Вона знаходиться за типом Numista або за номером у каталозі з роком і країною; номер без підномера теж підходить
(<code>C# 118</code> в uCoin = <code>C# 118.3</code> на Numista).</li>
<li><b>нова монета</b> — додасться нова монета. Якщо насправді монета в програмі є (інший номер, інша назва), виділіть рядок,
натисніть [[ui:Coin in the program...|Монета в програмі...]] (або двічі клацніть колонку [[ui:In the program|У програмі]]) і виберіть її:
спершу — монети того ж номера, потім — того ж номіналу. Перший рядок, <i>нова монета</i>, скасовує вибір.</li>
<li><b>неоднозначно</b> — підходить кілька монет: виберіть одну так само, інакше предмет буде пропущено.</li>
</ul>
<div class="note">Монети, імпортовані з Numista, зберігаються при повторному імпорті файлу uCoin.</div>
"""

# =====================================================================
T['main-window', 'en'] = u"""
[[shot:01-main-window.png|The main window.]]
<h2>Navigation tree</h2>
<p>At the top: [[ui:Numista catalogue|Каталог Numista]] — all coins of the Numista catalogue with marks of what you have, see [[page:catalog|Numista catalogue]].
Below it: [[ui:My collection|Моя колекція]], continents with their countries, [[ui:No continent|Без континенту]],
[[ui:Extinct states|Зниклі держави]], [[ui:For swap|На обмін]] and [[ui:Wish list|Бажані]] (your swap and wish lists, see [[page:import|Import from uCoin]])
and [[ui:Checked|Позначені]] (all checked coins from any country, see [[page:checks|Checking coins]]).
The number in brackets is the number of items. The collection nodes and the totals in the status bar do not include the swap and wish lists.</p>
<h3>Moving countries in the tree</h3>
<p>Drag a country with the mouse:</p>
<ul>
<li><b>onto another country</b> — it is put inside it: for example <i>Prussia</i>, <i>Germany - GDR</i> and <i>Germany - Third Reich</i> inside <i>Germany</i>.
The country node then shows its own coins and the coins of the countries inside; the country inside shows only its own coins;</li>
<li><b>onto a continent</b> — the country is shown under it (for example <i>Ceylon</i> under <i>Asia</i>); an extinct state leaves [[ui:Extinct states|Зниклі держави]];</li>
<li><b>onto [[ui:No continent|Без континенту]] or [[ui:Extinct states|Зниклі держави]]</b> — the country is shown there again (also to take it out of another country).</li>
</ul>
<p>Only one level: a country can be put only into a country that is not inside another one, and a country that has others inside cannot be put into another one.
The country stays a country with its periods, Numista issuer and coins, so a repeated import from uCoin or Numista keeps everything in place.
The same settings are in [[page:references|Reference → Countries]] ([[ui:Continent|Континент]], [[ui:Part of|Входить у]]).</p>
<h2>Search</h2>
<p>The search field on the toolbar filters the list by country, period, currency, denomination, year, subject, variety, catalogue number, comment, the Numista title (for example <i>Crispina</i>) and the lettering of the linked Numista type, if its details are loaded
(for example <i>PIVS</i>). Several parts joined with <b>+</b> must all be found, in any order:
<i>Denarius + COS IIII</i>.</p>
<h2>Coin list</h2>
<table>
<tr><th>Column</th><th>Meaning</th></tr>
<tr><td>☐</td><td>Check box for mass operations ([[page:checks|Checking coins]]).</td></tr>
<tr><td>Country, Period, Currency, Denomination</td><td>From uCoin.
For a coin linked with Numista, the denomination is followed (in grey) by what the Numista title adds: the ruler, the variety
or the legend — for example <i>1 Denarius</i> <span style="color:gray">Crispina (CONCORDIA)</span>,
<i>10 lekë</i> <span style="color:gray">Non-magnetic</span>. Commemorative coins with a subject do not get it.</td></tr>
<tr><td>[[ui:Subject|Сюжет]]</td><td>Subject of a commemorative coin (from uCoin or the coin card). The column takes the free width of the list;
after you change its width with the mouse, it keeps your width.</td></tr>
<tr><td>#Numista</td><td>Numista type number (N#). Grey — the issue is not chosen yet.</td></tr>
<tr><td>✓</td><td>The item is uploaded to your Numista collection; in [[ui:For swap|На обмін]] — the same coin in your collection is uploaded
(whether the item for swap is uploaded — see the column [[ui:Swap|Обмін]]).</td></tr>
<tr><td>[[ui:Swap|Обмін]]</td><td>How many you have for swap: in [[ui:For swap|На обмін]] — the quantity of the item, in the collection — all items for swap
of the same coin. <b>✓</b> after the number — uploaded to your Numista swap list (in the collection — all of them).</td></tr>
<tr><td>Rarity</td><td>Rarity index from your Numista collection comment ([[page:numista-upload|Numista: upload]]).</td></tr>
<tr><td>Mintage</td><td>Mintage of the issue. <code>n/a</code> — Numista has no mintage for it; empty — not loaded yet.
A mintage entered in the [[page:coin-card|coin card]] is shown instead.</td></tr>
<tr><td>Composition</td><td>Metal of the type from Numista, or the metal entered in the coin card.</td></tr>
<tr><td>Year, Condition, [[ui:Catalogue value|Ціна за каталогом]]</td><td>From uCoin (the catalogue value is the uCoin estimate, not your price).</td></tr>
<tr><td>[[ui:Purchase price|Ціна купівлі]]</td><td>What you paid, with the currency: <code>85.00 USD</code>. Hidden by default — turn it on
in the [[ui:Columns|Стовпці]] menu. Sorted by currency, then by amount.</td></tr>
<tr><td>[[ui:Numista, UAH|Numista, UAH]]</td><td>Numista price estimate for the condition of the coin; shown when Numista prices are on
([[page:numista-catalog|Numista catalogue data]]).</td></tr>
</table>
<p>Click a column header to sort, click it again to reverse. By default the list is sorted by year, then by denomination.</p>
<p>Right-click a column header: the menu [[ui:Columns|Стовпці]] shows or hides columns (the denomination always stays),
[[ui:Row height|Висота рядків]] — normal, medium or large, [[ui:Default columns|Типові стовпці]] — back to the default set.
The columns [[ui:My obverse|Мій аверс]] and [[ui:My reverse|Мій реверс]] show small photos of your coin (empty if you have not added them),
[[ui:Numista obverse|Аверс Numista]] and [[ui:Numista reverse|Реверс Numista]] — the catalogue pictures; turn on the ones you need, for example
all four to compare your coin with the catalogue. Double-click a photo to open the photo viewer. Drag a column header with the mouse to move the column
(the check box column always stays first). [[ui:Alignment|Вирівнювання]] — left, center or right for the column under the mouse.
The choice, the order and the alignment are remembered.</p>
<p>The program remembers the size and position of the window, the width of the country tree, the height of the details
and the column widths you set with the mouse; [[ui:Default columns|Типові стовпці]] also resets the column widths and alignment.</p>
[[shot:01b-main-thumbnails.png|The list with photo columns, medium row height.]]
<p>All columns fit into the window: if they do not, the text columns (country, period, currency, denomination, subject, composition)
get narrower, long text ends with “…” (the full text is in the coin details). A column whose width you changed with the mouse
keeps your width.</p>
<h2>Coin details</h2>
<p>Under the list: obverse and reverse photos (double-click — [[page:photos|photo viewer]]) and the coin data in two columns.
The #Numista value is a link to the type page on Numista. The right column shows the type details loaded from Numista
(weight, size, shape, ruler, series, years, mints, demonetization). With Numista prices on — the row
[[ui:Numista prices|Ціни Numista]].</p>
<h2>Status bar</h2>
<p>Number of shown items, their quantity and catalogue value, and the number of checked items. With Numista prices on — the Numista
estimate of the shown coins (estimate × quantity) and how many of them have no estimate. If the shown coins have a purchase price —
[[ui:Spent|Витрачено]]: price × quantity for each currency (<i>12 300.00 UAH + 150.00 USD</i>; currencies are not converted).</p>
"""
T['main-window', 'uk'] = u"""
[[shot:01-main-window.png|Головне вікно.]]
<h2>Дерево навігації</h2>
<p>Угорі: [[ui:Numista catalogue|Каталог Numista]] — усі монети каталогу Numista з позначками, що у вас є, див. [[page:catalog|Каталог Numista]].
Нижче: [[ui:My collection|Моя колекція]], континенти з країнами, [[ui:No continent|Без континенту]],
[[ui:Extinct states|Зниклі держави]], [[ui:For swap|На обмін]] і [[ui:Wish list|Бажані]] (ваші списки обміну й бажаних, див. [[page:import|Імпорт з uCoin]])
і [[ui:Checked|Позначені]] (усі позначені монети з будь-яких країн, див. [[page:checks|Позначки монет]]).
Число в дужках — кількість примірників. Вузли колекції й підсумки в рядку стану не враховують списки обміну й бажаних.</p>
<h3>Перенесення країн у дереві</h3>
<p>Перетягніть країну мишею:</p>
<ul>
<li><b>на іншу країну</b> — вона вкладається в неї: наприклад, <i>Prussia</i>, <i>Germany - GDR</i> і <i>Germany - Third Reich</i> у <i>Germany</i>.
Вузол країни тоді показує свої монети й монети вкладених країн; вкладена країна — лише свої;</li>
<li><b>на континент</b> — країна показується під ним (наприклад, <i>Ceylon</i> під <i>Asia</i>); зникла держава виходить із [[ui:Extinct states|Зниклі держави]];</li>
<li><b>на [[ui:No continent|Без континенту]] або [[ui:Extinct states|Зниклі держави]]</b> — країна знову показується там (так само її виймають з іншої країни).</li>
</ul>
<p>Лише один рівень: вкладати можна тільки в країну, яка сама не вкладена, а країну, у яку вкладені інші, не можна вкласти в іншу.
Країна залишається країною зі своїми періодами, емітентом Numista й монетами, тож повторний імпорт з uCoin чи Numista нічого не зсуває.
Те саме налаштовується в [[page:references|Довідники → Країни]] ([[ui:Continent|Континент]], [[ui:Part of|Входить у]]).</p>
<h2>Пошук</h2>
<p>Поле пошуку на панелі інструментів фільтрує список за країною, періодом, валютою, номіналом, роком, сюжетом, різновидом, номером у каталозі, коментарем, назвою Numista (наприклад <i>Crispina</i>) і надписами пов'язаного типу Numista, якщо його характеристики завантажені
(наприклад <i>PIVS</i>). Кілька частин через <b>+</b> мають знайтися всі, у будь-якому порядку:
<i>Denarius + COS IIII</i>.</p>
<h2>Список монет</h2>
<table>
<tr><th>Колонка</th><th>Значення</th></tr>
<tr><td>☐</td><td>Позначка для масових операцій ([[page:checks|Позначки монет]]).</td></tr>
<tr><td>[[ui:Country|Країна]], [[ui:Period|Період]], [[ui:Currency|Валюта]], [[ui:Denomination|Номінал]]</td><td>З uCoin.
У монети, пов'язаної з Numista, після номіналу сірим — те, що додає назва Numista: правитель, різновид чи легенда —
наприклад <i>1 Denarius</i> <span style="color:gray">Crispina (CONCORDIA)</span>,
<i>10 lekë</i> <span style="color:gray">Non-magnetic</span>. Пам'ятні монети із сюжетом цього не мають.</td></tr>
<tr><td>[[ui:Subject|Сюжет]]</td><td>Сюжет пам'ятної монети (з uCoin або картки монети). Колонка займає вільну ширину списку;
якщо змінити її ширину мишею, залишається ваша ширина.</td></tr>
<tr><td>#Numista</td><td>Номер типу Numista (N#). Сірим — випуск ще не вибрано.</td></tr>
<tr><td>✓</td><td>Примірник вивантажено у вашу колекцію на Numista; у [[ui:For swap|На обмін]] — вивантажено цю ж монету з вашої колекції
(чи вивантажено сам примірник на обмін — див. колонку [[ui:Swap|Обмін]]).</td></tr>
<tr><td>[[ui:Swap|Обмін]]</td><td>Скільки у вас на обмін: у [[ui:For swap|На обмін]] — кількість примірника, у колекції — усі примірники на обмін
тієї ж монети. <b>✓</b> після числа — вивантажено у ваш список обміну на Numista (у колекції — усі).</td></tr>
<tr><td>[[ui:Rarity|Рідкість]]</td><td>Індекс рідкісності з коментаря вашої колекції на Numista ([[page:numista-upload|Numista: вивантаження]]).</td></tr>
<tr><td>[[ui:Mintage|Тираж]]</td><td>Тираж випуску. <code>н/д</code> — у Numista тиражу немає; порожньо — ще не завантажено.
Тираж, вписаний у [[page:coin-card|картці монети]], показується замість нього.</td></tr>
<tr><td>[[ui:Composition|Метал]]</td><td>Метал типу з Numista або метал, вписаний у картці монети.</td></tr>
<tr><td>[[ui:Year|Рік]], [[ui:Condition|Стан]], [[ui:Catalogue value|Ціна за каталогом]]</td><td>З uCoin (ціна за каталогом — оцінка uCoin, а не ваша ціна).</td></tr>
<tr><td>[[ui:Purchase price|Ціна купівлі]]</td><td>Скільки ви заплатили, з валютою: <code>85,00 USD</code>. Типово прихована — увімкніть
у меню [[ui:Columns|Стовпці]]. Сортування — за валютою, потім за сумою.</td></tr>
<tr><td>[[ui:Numista, UAH|Numista, UAH]]</td><td>Оцінка ціни Numista для стану монети; показується, коли ціни Numista увімкнено
([[page:numista-catalog|Дані каталогу Numista]]).</td></tr>
</table>
<p>Клацніть заголовок колонки, щоб відсортувати, ще раз — у зворотному порядку. Типово — за роком, потім за номіналом.</p>
<p>Праве клацання по заголовку колонки: меню [[ui:Columns|Стовпці]] показує або ховає колонки (номінал лишається завжди),
[[ui:Row height|Висота рядків]] — звичайна, середня чи велика, [[ui:Default columns|Типові стовпці]] — повернути типовий набір.
Колонки [[ui:My obverse|Мій аверс]] і [[ui:My reverse|Мій реверс]] показують мініатюри ваших фото монети (порожньо, якщо ви їх не додали),
[[ui:Numista obverse|Аверс Numista]] і [[ui:Numista reverse|Реверс Numista]] — зображення з каталогу; увімкніть потрібні, наприклад
усі чотири, щоб порівняти свою монету з каталогом. Подвійне клацання по мініатюрі відкриває перегляд фото. Перетягніть заголовок колонки мишею, щоб переставити колонку
(колонка позначок завжди перша). [[ui:Alignment|Вирівнювання]] — ліворуч, по центру чи праворуч для колонки під курсором.
Вибір, порядок і вирівнювання запам'ятовуються.</p>
<p>Програма запам'ятовує розмір і положення вікна, ширину дерева країн, висоту подробиць
і ширини колонок, змінені мишею; [[ui:Default columns|Типові стовпці]] скидає і ширини колонок, і вирівнювання.</p>
[[shot:01b-main-thumbnails.png|Список зі стовпцями фото, середня висота рядків.]]
<p>Усі колонки вміщуються у вікно: якщо ні, текстові колонки (країна, період, валюта, номінал, сюжет, метал) звужуються,
довгий текст закінчується «…» (повний текст — у подробицях монети). Колонка, ширину якої ви змінили мишею, зберігає вашу ширину.</p>
<h2>Подробиці про монету</h2>
<p>Під списком: фото аверсу й реверсу (подвійне клацання — [[page:photos|перегляд фото]]) і дані монети у дві колонки.
Значення #Numista — посилання на сторінку типу на Numista. У правій колонці — характеристики типу з Numista
(вага, розмір, форма, правитель, серія, роки, монетні двори, демонетизація). Якщо ціни Numista увімкнено — рядок
[[ui:Numista prices|Ціни Numista]].</p>
<h2>Рядок стану</h2>
<p>Кількість показаних примірників, їх кількість і ціна за каталогом, кількість позначених. Якщо ціни Numista увімкнено — оцінка Numista
показаних монет (оцінка × кількість) і скільки з них без оцінки. Якщо в показаних монет є ціна купівлі —
[[ui:Spent|Витрачено]]: ціна × кількість для кожної валюти (<i>12 300,00 UAH + 150,00 USD</i>; валюти не перераховуються).</p>
"""

# =====================================================================
T['checks', 'en'] = u"""
[[shot:10-header-menu.png|The menu of the check box column header.]]
<p>Mass Numista operations (auto-link, upload, update catalogue data, rarity index) work with <b>checked</b> items.
Checks are kept for the whole collection, also when you switch to another country.</p>
<ul>
<li>Click the check box in a row, or press <b>Space</b>.</li>
<li>Click the check box in the column header — check / uncheck all items of the current list.</li>
<li>Right-click the check box column header: [[ui:Check all in the list|Позначити всі у списку]],
[[ui:Uncheck all in the list|Зняти позначки у списку]], [[ui:Uncheck everywhere|Зняти всі позначки]] (whole collection),
[[ui:Show checked|Показати позначені]].</li>
</ul>
<h2>Checks outside the current list</h2>
<p>If some checked items are not in the current list (another country, search), the status bar shows
<code>Checked: 14 (outside the list: 3)</code>. Open [[ui:Checked|Позначені]] in the tree to see all of them.</p>
<h2>Delete checked</h2>
<p>[[ui:Collection → Delete checked...|Колекція → Видалити позначені...]] (also in the context menu) deletes all checked items — for example the whole
swap list: [[ui:For swap|На обмін]] → the check box in the column header → [[ui:Delete checked...|Видалити позначені...]].
A coin without other items is deleted with its photos; a coin that still has items (for example in the collection) stays.
A backup copy of the database is made first (<code>Db\&lt;database&gt;.before-delete-&lt;time&gt;.bak</code>).</p>
<p>If some of the items are uploaded to Numista, the program asks: [[ui:Delete on Numista too|Видалити й на Numista]] (one request per item),
[[ui:Keep them on Numista|Залишити на Numista]] or [[ui:Cancel|Скасувати]] (nothing is deleted).</p>
"""
T['checks', 'uk'] = u"""
[[shot:10-header-menu.png|Меню заголовка колонки позначок.]]
<p>Масові операції Numista (автозв'язок, вивантаження, оновлення даних каталогу, індекс рідкісності) працюють з <b>позначеними</b> примірниками.
Позначки зберігаються для всієї колекції, також коли ви переходите до іншої країни.</p>
<ul>
<li>Клацніть позначку в рядку або натисніть <b>Пробіл</b>.</li>
<li>Клацніть позначку в заголовку колонки — позначити / зняти всі примірники поточного списку.</li>
<li>Праве клацання на заголовку колонки позначок: [[ui:Check all in the list|Позначити всі у списку]],
[[ui:Uncheck all in the list|Зняти позначки у списку]], [[ui:Uncheck everywhere|Зняти всі позначки]] (уся колекція),
[[ui:Show checked|Показати позначені]].</li>
</ul>
<h2>Позначки поза поточним списком</h2>
<p>Якщо частина позначених примірників не в поточному списку (інша країна, пошук), рядок стану показує
<code>Позначено: 14 (поза списком: 3)</code>. Відкрийте [[ui:Checked|Позначені]] у дереві, щоб побачити їх усі.</p>
<h2>Видалити позначені</h2>
<p>[[ui:Collection → Delete checked...|Колекція → Видалити позначені...]] (також у контекстному меню) видаляє всі позначені примірники — наприклад, увесь
список обміну: [[ui:For swap|На обмін]] → позначка в заголовку колонки → [[ui:Delete checked...|Видалити позначені...]].
Монета без інших примірників видаляється разом із фото; монета, у якої лишилися примірники (наприклад, у колекції), залишається.
Спочатку робиться копія бази (<code>Db\&lt;база&gt;.before-delete-&lt;час&gt;.bak</code>).</p>
<p>Якщо частина примірників вивантажена на Numista, програма питає: [[ui:Delete on Numista too|Видалити й на Numista]] (запит на кожен),
[[ui:Keep them on Numista|Залишити на Numista]] або [[ui:Cancel|Скасувати]] (нічого не видаляється).</p>
"""

# =====================================================================
T['coin-card', 'en'] = u"""
[[shot:03-coin-card.png|The coin card: Coin, My item and Photo.]]
<p>[[ui:Collection → Add / Edit / Delete|Колекція → Додати / Змінити / Видалити]], or double-click a row to edit it.</p>
<p>[[ui:Add from sample|Додати за зразком]] (Ctrl+Ins, also in the right-click menu) opens the card filled with the selected coin —
change the year and press OK. The Numista link, the search phrase, photos and dates are not copied; auto-link then finds
the new coin by the coin with the same number. With the same year the card adds one more item of the same coin.</p>
<h2>Coin and My item</h2>
<ul>
<li><b>Coin</b> — data of the coin type: country, period, currency, denomination, year (a range — the second field; before Christ — a negative year, <code>-44</code>), variety, diameter, catalogue number, subject.
They are shared by all items of this coin; if there are several items, the card warns you.</li>
<li>[[ui:Mintage|Тираж]] and [[ui:Metal|Метал]] — your own values for coins Numista has no data for (Roman coins, coins without a link or issue).
Choose the metal from the list (metals already in your collection and Numista types, and a basic set: Gold, Silver, Billon, Orichalcum, Bronze…)
or type your own.
An empty field shows the Numista value in grey; a value you type wins over Numista and is marked <i>(manual)</i> in the details.
[[ui:Update catalogue data|Оновити дані каталогу]], linking and re-import from uCoin keep it; clear the field to show the Numista value again.</li>
<li>[[ui:Numista search|Пошук Numista]] — your own search phrase for Numista. Empty — an automatic phrase is used (shown in grey):
country, year and subject (or country, denomination, year if there is no subject). See [[page:numista-link|Numista: linking coins]].</li>
<li><b>My item</b> — your copy: condition, quantity, prices, dates, swap, comment, grading.
[[ui:Catalog value|Ціна за каталогом]] — the uCoin estimate; [[ui:Purchase price|Ціна купівлі]] — what you paid, with the currency next to it
(UAH, USD, EUR, GBP, PLN or any other three-letter code). The purchase price with its currency is uploaded to Numista.</li>
</ul>
<h2>Photo</h2>
<p>Two columns: on the left the <b>coin type</b> photos (pictures from the Numista catalogue or your own type photo, shared by all items
of the coin; the picture author is shown below), on the right <b>my photo</b> — your own shots of this item.
Each frame: [[ui:File...|Файл...]], [[ui:Paste|Вставити]] (from the clipboard), [[ui:Remove|Видалити]], or drag a file from Explorer onto the frame.
See [[page:photos|Photos]].</p>
<p>Changes are saved with <b>OK</b>; <b>Cancel</b> changes nothing.</p>
"""
T['coin-card', 'uk'] = u"""
[[shot:03-coin-card.png|Картка монети: Монета, Мій примірник і Фото.]]
<p>[[ui:Collection → Add / Edit / Delete|Колекція → Додати / Змінити / Видалити]] або подвійне клацання по рядку — змінити.</p>
<p>[[ui:Add from sample|Додати за зразком]] (Ctrl+Ins, також у меню правого клацання) відкриває картку, заповнену даними виділеної монети, —
змініть рік і натисніть OK. Зв'язок з Numista, фраза пошуку, фото й дати не копіюються; автозв'язок потім знайде нову монету
за монетою з тим самим номером. З тим самим роком картка додасть ще один примірник тієї ж монети.</p>
<h2>Монета і Мій примірник</h2>
<ul>
<li><b>[[ui:Coin|Монета]]</b> — дані типу монети: країна, період, валюта, номінал, рік (діапазон — друге поле; до н. е. — від'ємний рік, <code>-44</code>), різновид, діаметр, номер у каталозі, сюжет.
Вони спільні для всіх примірників цієї монети; якщо примірників кілька, картка попереджає.</li>
<li>[[ui:Mintage|Тираж]] і [[ui:Metal|Метал]] — свої значення для монет, про які Numista не має даних (римські, без зв'язку чи без випуску).
Метал виберіть зі списку (метали, що вже є у вашій колекції й типах Numista, і базовий набір: Gold, Silver, Billon, Orichalcum, Bronze…)
або впишіть свій.
Порожнє поле показує значення Numista сірим; вписане значення важливіше за Numista і в подробицях позначається <i>(вручну)</i>.
[[ui:Update catalogue data|Оновити дані каталогу]], зв'язок і повторний імпорт з uCoin його не змінюють; очистіть поле — знову значення Numista.</li>
<li>[[ui:Numista search|Пошук Numista]] — власна фраза пошуку на Numista. Порожньо — автоматична фраза (сірим):
країна, рік і сюжет (або країна, номінал, рік, якщо сюжету немає). Див. [[page:numista-link|Numista: зв'язок монет]].</li>
<li><b>[[ui:My item|Мій примірник]]</b> — ваш примірник: стан, кількість, ціни, дати, обмін, коментар, грейдинг.
[[ui:Catalog value|Ціна за каталогом]] — оцінка uCoin; [[ui:Purchase price|Ціна купівлі]] — скільки ви заплатили, валюта — поруч
(UAH, USD, EUR, GBP, PLN або інший код із трьох літер). Ціна купівлі з валютою вивантажується на Numista.</li>
</ul>
<h2>Фото</h2>
<p>Дві колонки: ліворуч фото <b>типу</b> (зображення з каталогу Numista або ваше фото типу, спільне для всіх примірників монети;
під ним — автор зображення), праворуч <b>моє фото</b> — ваші знімки цього примірника.
Для кожної рамки: [[ui:File...|Файл...]], [[ui:Paste|Вставити]] (з буфера обміну), [[ui:Remove|Видалити]] або перетягніть файл із Провідника на рамку.
Див. [[page:photos|Фото]].</p>
<p>Зміни зберігаються кнопкою <b>OK</b>; <b>[[ui:Cancel|Скасувати]]</b> нічого не змінює.</p>
"""

# =====================================================================
T['photos', 'en'] = u"""
[[shot:04-photo-viewer.png|The photo viewer.]]
<h2>Item photo and coin type photo</h2>
<ul>
<li>An <b>item photo</b> is your own shot of your copy.</li>
<li>A <b>coin type photo</b> is shared by all items of the coin (usually the picture from the Numista catalogue).</li>
<li>The [[page:coin-card|coin card]] shows both side by side: coin type on the left, <i>my photo</i> on the right —
a poor photo of a worn coin can be compared with the catalogue at once.</li>
<li>The coin details show the item photo; without it — the coin type photo, marked <i>coin type</i>.
If the coin has both, the button <b>⇄</b> in the corner of the obverse switches between your photo and the catalogue;
the choice stays while you move through the list.</li>
<li>In the coin list, the columns [[ui:My obverse|Мій аверс]] / [[ui:My reverse|Мій реверс]] show item photos and
[[ui:Numista obverse|Аверс Numista]] / [[ui:Numista reverse|Реверс Numista]] — coin type photos; see [[page:main-window|Main window]].</li>
</ul>
<h2>Adding photos</h2>
<p>In the [[page:coin-card|coin card]]: [[ui:File...|Файл...]] (JPEG, PNG, BMP, GIF, TIFF), [[ui:Paste|Вставити]],
or drag a file onto the frame. Photos are reduced to 1200 px and saved as JPEG in <code>Photos\\</code>.</p>
<h2>Photos from Numista</h2>
<p>When a coin is linked with Numista, the obverse and reverse pictures of the type are downloaded automatically as coin type photos
([[page:numista-link|linking]], [[page:numista-catalog|update catalogue data]]). Your own coin type photo is never replaced.</p>
<p>Numista catalogue pictures belong to their authors (collectors, auction houses, museums). The author is shown wherever
the program shows a catalogue picture:</p>
<ul>
<li>in the coin details — a grey line at the bottom of the photo frame: <i>© &lt;author&gt; / Numista</i>;</li>
<li>in the coin list — the tooltip over a picture in the columns [[ui:Numista obverse|Аверс Numista]] / [[ui:Numista reverse|Реверс Numista]];</li>
<li>in the viewer and the coin card — <i>Photo: &lt;author&gt; / Numista</i> and the license, if the author gave one (for example <i>CC BY-NC-SA</i>).</li>
</ul>
<p>If the author has a website, a click on the line opens it. A picture without an author on Numista is marked <i>Photo: Numista</i>.</p>
<div class="note">Catalogue pictures are for your own collection. Do not publish them elsewhere without the author's consent
(unless the license allows it).</div>
<h2>Viewer</h2>
<p>Double-click a photo in the coin details. If the coin has both your photos and catalogue photos, the buttons
[[ui:My photo|Моє фото]] / [[ui:Catalogue|Каталог]] (or ↑/↓) switch between them. Mouse wheel — zoom, drag — move, ←/→ or Space — other side,
<b>0</b> or Home — fit to window, Esc — close.</p>
"""
T['photos', 'uk'] = u"""
[[shot:04-photo-viewer.png|Вікно перегляду фото.]]
<h2>Фото примірника і фото типу</h2>
<ul>
<li><b>Фото примірника</b> — ваш власний знімок вашого примірника.</li>
<li><b>Фото типу</b> спільне для всіх примірників монети (зазвичай зображення з каталогу Numista).</li>
<li>У [[page:coin-card|картці монети]] видно обидва поруч: ліворуч фото типу, праворуч <i>моє фото</i> —
погане фото стертої монети можна одразу порівняти з каталогом.</li>
<li>У подробицях монети показується фото примірника; без нього — фото типу з позначкою <i>фото типу</i>.
Якщо в монети є обидва, кнопка <b>⇄</b> у куті аверсу перемикає між вашим фото й каталогом;
вибір зберігається, поки ви переходите між монетами.</li>
<li>У списку монет колонки [[ui:My obverse|Мій аверс]] / [[ui:My reverse|Мій реверс]] показують фото примірника, а
[[ui:Numista obverse|Аверс Numista]] / [[ui:Numista reverse|Реверс Numista]] — фото типу; див. [[page:main-window|Головне вікно]].</li>
</ul>
<h2>Додавання фото</h2>
<p>У [[page:coin-card|картці монети]]: [[ui:File...|Файл...]] (JPEG, PNG, BMP, GIF, TIFF), [[ui:Paste|Вставити]]
або перетягніть файл на рамку. Фото зменшуються до 1200 px і зберігаються як JPEG у <code>Photos\\</code>.</p>
<h2>Фото з Numista</h2>
<p>Коли монету пов'язано з Numista, зображення аверсу й реверсу типу завантажуються автоматично як фото типу
([[page:numista-link|зв'язок]], [[page:numista-catalog|оновлення даних каталогу]]). Ваше власне фото типу ніколи не замінюється.</p>
<p>Зображення каталогу Numista належать їхнім авторам (колекціонерам, аукціонам, музеям). Автор показується скрізь,
де програма показує зображення каталогу:</p>
<ul>
<li>у подробицях монети — сірий рядок унизу рамки фото: <i>© &lt;автор&gt; / Numista</i>;</li>
<li>у списку монет — підказка над зображенням у колонках [[ui:Numista obverse|Аверс Numista]] / [[ui:Numista reverse|Реверс Numista]];</li>
<li>у вікні перегляду й картці монети — <i>Фото: &lt;автор&gt; / Numista</i> і ліцензія, якщо автор її вказав (наприклад, <i>CC BY-NC-SA</i>).</li>
</ul>
<p>Якщо в автора є сайт, клацання по рядку відкриває його. Зображення без автора на Numista позначене <i>Фото: Numista</i>.</p>
<div class="note">Зображення каталогу — для вашої колекції. Не публікуйте їх деінде без згоди автора
(якщо ліцензія цього не дозволяє).</div>
<h2>Перегляд</h2>
<p>Подвійне клацання по фото в подробицях. Якщо в монети є і ваші фото, і фото каталогу, кнопки
[[ui:My photo|Моє фото]] / [[ui:Catalogue|Каталог]] (або ↑/↓) перемикають між ними. Коліщатко миші — масштаб, перетягування — зсув, ←/→ або Пробіл — інша сторона,
<b>0</b> або Home — за розміром вікна, Esc — закрити.</p>
"""

# =====================================================================
T['catalog', 'en'] = u"""
<p>The node [[ui:Numista catalogue|Каталог Numista]] at the top of the tree shows <b>all coins of the Numista catalogue</b>
for a country, an issuer or a Roman emperor — not only yours. You see at once what you have and what you are missing.</p>
<h2>Where the countries come from</h2>
<p>The tree is built from the list of Numista issuers (it is loaded once with the Numista lists:
[[ui:Numista → Connect / Settings|Numista → Підключення / налаштування]]): continents, [[ui:Extinct states|Зниклі держави]],
then the Numista countries and their issuers — for example <i>Switzerland → Swiss cantons → Basel</i>
or <i>Central and Eastern Europe (ancient) → Celts</i>. Opening the tree costs no requests.
Fantasy states and micronations are not shown.</p>
<p><i>Roman Empire</i> is one issuer on Numista; in the program it is divided into dynasties and emperors
(from Augustus to Theodosius I).</p>
<h2>Loading the coins</h2>
<p>Choose an issuer or an emperor and press [[ui:Load from Numista|Завантажити з Numista]].
One request loads 100 types: a small issuer — 1–2 requests, a big emperor — 10–30. If more than 10 requests are needed,
the program asks first. Loaded types stay on your computer: choosing the node again costs nothing, also without internet.
[[ui:Refresh from Numista|Оновити з Numista]] loads the list again (the program suggests it after a week:
new types appear on Numista).</p>
<h2>The list</h2>
<ul>
<li>Column [[ui:Mine|У мене]]: ✓ — in your collection, ⇄ — in the swap list, ★ — in the wish list, empty — you do not have it.
Only coins linked with Numista are recognized — link your coins first ([[page:numista-link|Numista: linking coins]]).</li>
<li>[[ui:Only missing|Лише відсутні]] — only the types you do not have; [[ui:By century|За століттями]] — grouped by century.</li>
<li><b>Category</b> (the list above the table): [[ui:Circulation|Обігові]], [[ui:Circulating commemorative|Пам'ятні обігові]],
[[ui:Non-circulating (collector)|Колекційні (необігові)]], [[ui:Patterns|Пробні]] — as Numista divides them; the number of types is shown
for each, the totals below count only the chosen category. For example, Ukraine: 22 circulation coins of 1123 types.</li>
<li>[[ui:Thumbnails|Мініатюри]] — small obverse and reverse pictures in the list. They are downloaded in the background only for the rows
you see and kept on your computer; pictures do not use Numista requests. Double-click a picture — the photo viewer.</li>
<li>Click a column header to sort; the search field above the list searches the titles of the loaded types, their lettering
(legends of the obverse, reverse and edge — for types with loaded details) or the N#; parts joined with <b>+</b> must all be found
(<i>COS III + CONCORDIA</i> finds a denarius with COS III only in the legend).</li>
<li>Right-click a type: [[ui:Load type details from Numista|Завантажити характеристики з Numista]] (1 request by the N#, no search) — lettering, composition, weight, size, ruler and other details appear below; [[ui:Open on Numista|Відкрити на Numista]].</li>
<li>Check boxes at the start of the rows mark types (also the Space key); the box in the header checks or clears all shown types
(after the search, category and [[ui:Only missing|Лише відсутні]]); the right-click menu has the same commands as the collection:
[[ui:Check all in the list|Позначити всі у списку]], [[ui:Uncheck all in the list|Зняти позначки у списку]],
[[ui:Uncheck everywhere|Зняти всі позначки]], [[ui:Show checked|Показати позначені]] (only the checked rows; once more — all).
[[ui:Type details...|Характеристики...]] (next to the load button,
also in the right-click menu) loads the details of the <b>checked</b> types that do not have them yet: 1 request per type, the program
asks first and shows how many requests it takes. Only the checked types — so one click does not use the quota for a whole country:
Ukraine has more than 1000 types, more than half of the monthly quota (2000). The details are kept. If the quota is not enough,
the program offers to load as many as it allows; the rest — next month. [[ui:Stop|Зупинити]] interrupts the loading, the next click continues
with the rest. Above the list: <i>Details: 380 of 412</i> while not all are loaded.</li>
<li>Double-click — the type page on Numista. The details below show the type and its pictures (© Numista; with the author's name
after the type details are loaded); if the type is linked with one of your coins — its characteristics and full catalogue photos.</li>
</ul>
<div class="note">The catalogue is read-only: countries cannot be dragged into it or out of it.</div>
"""
T['catalog', 'uk'] = u"""
<p>Вузол [[ui:Numista catalogue|Каталог Numista]] угорі дерева показує <b>усі монети каталогу Numista</b>
країни, емітента чи римського імператора — не лише ваші. Одразу видно, що у вас є, а чого бракує.</p>
<h2>Звідки країни</h2>
<p>Дерево будується зі списку емітентів Numista (він завантажується один раз разом зі списками Numista:
[[ui:Numista → Connect / Settings|Numista → Підключення / налаштування]]): континенти, [[ui:Extinct states|Зниклі держави]],
далі країни Numista та їхні емітенти — наприклад, <i>Switzerland → Swiss cantons → Basel</i>
або <i>Central and Eastern Europe (ancient) → Celts</i>. Розгортання дерева запитів не витрачає.
Вигадані держави й мікронації не показуються.</p>
<p><i>Roman Empire</i> у Numista — один емітент; у програмі він поділений на династії та імператорів
(від Августа до Феодосія I).</p>
<h2>Завантаження монет</h2>
<p>Виберіть емітента чи імператора й натисніть [[ui:Load from Numista|Завантажити з Numista]].
Один запит — 100 типів: невеликий емітент — 1–2 запити, великий імператор — 10–30. Якщо потрібно понад 10 запитів,
програма спершу спитає. Завантажені типи залишаються на вашому комп'ютері: повторний вибір вузла нічого не коштує, навіть без інтернету.
[[ui:Refresh from Numista|Оновити з Numista]] завантажує список заново (програма підкаже це через тиждень:
на Numista з'являються нові типи).</p>
<h2>Список</h2>
<ul>
<li>Колонка [[ui:Mine|У мене]]: ✓ — у вашій колекції, ⇄ — у списку обміну, ★ — у бажаних, порожньо — у вас немає.
Розпізнаються лише монети, пов'язані з Numista, — спершу пов'яжіть свої монети ([[page:numista-link|Numista: зв'язок монет]]).</li>
<li>[[ui:Only missing|Лише відсутні]] — лише типи, яких у вас немає; [[ui:By century|За століттями]] — групування за століттями.</li>
<li><b>Категорія</b> (список над таблицею): [[ui:Circulation|Обігові]], [[ui:Circulating commemorative|Пам'ятні обігові]],
[[ui:Non-circulating (collector)|Колекційні (необігові)]], [[ui:Patterns|Пробні]] — так, як їх ділить Numista; біля кожної — кількість типів,
підсумки внизу — лише за вибраною категорією. Наприклад, Україна: 22 обігові монети з 1123 типів.</li>
<li>[[ui:Thumbnails|Мініатюри]] — маленькі фото аверсу й реверсу у списку. Завантажуються у фоні лише для рядків, які ви бачите,
і зберігаються на комп'ютері; фото не витрачають запитів Numista. Подвійне клацання по фото — перегляд.</li>
<li>Клацання по заголовку колонки — сортування; поле пошуку над списком шукає в назвах завантажених типів, їхніх надписах
(легенди аверсу, реверсу й гурту — у типів із завантаженими характеристиками) або за N#; частини через <b>+</b> мають знайтися всі
(<i>COS III + CONCORDIA</i> знаходить денарій, у якого COS III лише в легенді).</li>
<li>Праве клацання по типу: [[ui:Load type details from Numista|Завантажити характеристики з Numista]] (1 запит за N#, без пошуку) — надписи, сплав, вага, розмір, правитель та інші характеристики зявляться унизу; [[ui:Open on Numista|Відкрити на Numista]].</li>
<li>Прапорці на початку рядків позначають типи (також клавіша «Пробіл»); прапорець у заголовку позначає або знімає всі показані типи
(після пошуку, категорії та [[ui:Only missing|Лише відсутні]]); у меню правого клацання — ті самі команди, що в колекції:
[[ui:Check all in the list|Позначити всі у списку]], [[ui:Uncheck all in the list|Зняти позначки у списку]],
[[ui:Uncheck everywhere|Зняти всі позначки]], [[ui:Show checked|Показати позначені]] (лише позначені рядки; повторно — усі).
[[ui:Type details...|Характеристики...]] (поруч із кнопкою завантаження,
а також у меню правого клацання) завантажує характеристики <b>позначених</b> типів, у яких їх ще немає: 1 запит на тип, програма
спершу питає й показує, скільки це запитів. Лише позначені — щоб одним натисканням не витратити квоту на цілу країну: в Україні
понад 1000 типів, це більше половини місячної квоти (2000). Характеристики зберігаються. Якщо квоти не вистачає, програма
пропонує завантажити, скільки дозволяє квота, решту — наступного місяця. [[ui:Stop|Зупинити]] перериває завантаження, наступне натискання
продовжує з решти. Над списком — <i>Характеристики: 380 з 412</i>, поки завантажені не всі.</li>
<li>Подвійне клацання — сторінка типу на Numista. Унизу — подробиці типу та його фото (© Numista; з іменем автора — після
завантаження характеристик); якщо тип пов'язаний з вашою монетою, — його характеристики й повні фото каталогу.</li>
</ul>
<div class="note">Каталог лише для перегляду: країни не перетягуються ні в нього, ні з нього.</div>
"""

# =====================================================================
T['references', 'en'] = u"""
<p>[[ui:Reference → Countries / Periods / Currencies|Довідники → Країни / Періоди / Валюти]].</p>
<h2>Countries</h2>
<ul>
<li>[[ui:Continent|Континент]] — where the country is shown in the tree.</li>
<li>[[ui:Exists (not an extinct state)|Існує (не зникла держава)]] — unchecked: the country is shown under [[ui:Extinct states|Зниклі держави]].</li>
<li>[[ui:Part of|Входить у]] — the country is shown inside another country in the tree (for example <i>Prussia</i> inside <i>Germany</i>);
empty — on its own. The same is done by dragging in the tree, see [[page:main-window|Main window]].</li>
<li>[[ui:Reference → Place countries on continents|Довідники → Розставити країни по континентах]] — for countries under
[[ui:No continent|Без континенту]] (for example imported from Numista by an earlier version): the program shows which country goes
to which continent (by the Numista issuer) and moves them after your confirmation. Countries are not merged or renamed.</li>
<li>[[ui:Numista issuer|Емітент Numista]] — the Numista issuer code used to search coins of this country. It is filled automatically;
change it only if coins of the country are not found.</li>
</ul>
<h2>Periods and currencies</h2>
<p>Names can be corrected; an entry can be deleted only if no coin uses it.</p>
<div class="note">The uCoin import matches countries by name: after renaming, the old name is created again on the next import.</div>
"""
T['references', 'uk'] = u"""
<p>[[ui:Reference → Countries / Periods / Currencies|Довідники → Країни / Періоди / Валюти]].</p>
<h2>Країни</h2>
<ul>
<li>[[ui:Continent|Континент]] — де країна показується в дереві.</li>
<li>[[ui:Exists (not an extinct state)|Існує (не зникла держава)]] — знято: країна показується в [[ui:Extinct states|Зниклі держави]].</li>
<li>[[ui:Part of|Входить у]] — країна показується в дереві всередині іншої країни (наприклад, <i>Prussia</i> у <i>Germany</i>);
порожньо — окремо. Те саме робиться перетягуванням у дереві, див. [[page:main-window|Головне вікно]].</li>
<li>[[ui:Reference → Place countries on continents|Довідники → Розставити країни по континентах]] — для країн у
[[ui:No continent|Без континенту]] (наприклад, імпортованих з Numista попередньою версією): програма показує, яка країна на який
континент піде (за емітентом Numista), і переносить їх після підтвердження. Країни не об'єднуються й не перейменовуються.</li>
<li>[[ui:Numista issuer|Емітент Numista]] — код емітента Numista для пошуку монет цієї країни. Заповнюється автоматично;
змінюйте його, лише якщо монети країни не знаходяться.</li>
</ul>
<h2>Періоди та валюти</h2>
<p>Назви можна виправити; запис можна видалити, лише якщо жодна монета його не використовує.</p>
<div class="note">Імпорт з uCoin зіставляє країни за назвою: після перейменування стара назва створиться знову при наступному імпорті.</div>
"""

# =====================================================================
T['numista-connect', 'en'] = u"""
[[shot:05-numista-settings.png|Numista → Connect / Settings.]]
<h2>Your API key</h2>
<p>Step by step with pictures: [[page:numista-register|Numista: registration and API key]].</p>
<ol>
<li>Register on <a href="https://en.numista.com/">numista.com</a>.</li>
<li>Request your API key (signed in to Numista): <a href="https://en.numista.com/api/api_key.php">en.numista.com/api/api_key.php</a>.</li>
<li>Enter the key in [[ui:Numista → Connect / Settings|Numista → Підключення / налаштування]] and press
[[ui:Check connection|Перевірити підключення]].</li>
</ol>
<p>Each user uses their own key. The key is stored only in <code>CoinsCollection.ini</code> next to the program.</p>
<h2>Settings tabs</h2>
<ul>
<li>[[ui:Connection|Підключення]] — the key, connection check, Numista lists.</li>
<li>[[ui:What to load from Numista|Що завантажувати з Numista]] — type details on auto-link (the same check box as in the
auto-link confirmation) and type photos (catalogue pictures). With photos off, linking and updating catalogue data load
only the details; photos already loaded stay. Numista prices: on / off, currency, whether to load them together with type details, after how many days to update them —
[[page:numista-catalog|Numista catalogue data]].</li>
<li>[[ui:What to upload to Numista|Що вивантажувати на Numista]] — which fields of an item are sent on upload: condition,
purchase price (with its currency), purchase date, comment and swap. Type, issue and quantity are always sent. Items already on Numista are not changed.</li>
<li>[[ui:Requests|Запити]] — requests used this month, the monthly quota (change it if you have a paid Numista plan) and the
counter (correct it if the same key was used elsewhere).</li>
</ul>
[[shot:05b-numista-upload.png|The tab “What to upload to Numista”.]]
<h2>Requests and quota</h2>
<p>The free Numista key allows <b>2000 requests per month</b>. Every result window shows how many requests the operation used
and how many are used this month.</p>
<p>The quota is 2000 requests per calendar month; it is renewed on the 1st. The program counts only its own requests:
requests made with the same key elsewhere (another computer, another program) are not counted — correct the counter
on the tab [[ui:Requests|Запити]].</p>
[[shot:05c-numista-requests.png|The tab “Requests”.]]
<ul>
<li>Answers are cached in <code>Numista\\</code>: the same type is never requested twice. Coins of one type from different
years with the same catalogue number cost requests only once — the other years take the answers from the cache.
The auto-link confirmation shows how many requests will really be sent.</li>
<li>Photos are files of the Numista website, not API requests — they do not use the quota.</li>
<li>Typical costs: linking a coin — 3–5 requests; uploading checked items — 1 per item plus 2 per run; rarity index — 1 per run.</li>
</ul>
"""
T['numista-connect', 'uk'] = u"""
[[shot:05-numista-settings.png|Numista → Підключення / налаштування.]]
<h2>Ваш ключ API</h2>
<p>Крок за кроком з картинками: [[page:numista-register|Numista: реєстрація та ключ API]].</p>
<ol>
<li>Зареєструйтеся на <a href="https://en.numista.com/">numista.com</a>.</li>
<li>Запросіть свій ключ API (увійшовши на Numista): <a href="https://en.numista.com/api/api_key.php">en.numista.com/api/api_key.php</a>.</li>
<li>Введіть ключ у [[ui:Numista → Connect / Settings|Numista → Підключення / налаштування]] і натисніть
[[ui:Check connection|Перевірити підключення]].</li>
</ol>
<p>Кожен користувач використовує власний ключ. Ключ зберігається лише в <code>CoinsCollection.ini</code> поруч із програмою.</p>
<h2>Вкладки налаштувань</h2>
<ul>
<li>[[ui:Connection|Підключення]] — ключ, перевірка підключення, списки Numista.</li>
<li>[[ui:What to load from Numista|Що завантажувати з Numista]] — характеристики типу при автозв'язку (та сама позначка, що й
у підтвердженні автозв'язку) і фото типу (зображення з каталогу). Якщо фото вимкнено, зв'язок і оновлення даних каталогу
завантажують лише характеристики; вже завантажені фото залишаються. Ціни Numista: увімк. / вимк., валюта, чи завантажувати разом з характеристиками,
через скільки днів оновлювати — [[page:numista-catalog|Дані каталогу Numista]].</li>
<li>[[ui:What to upload to Numista|Що вивантажувати на Numista]] — які поля примірника надсилати при вивантаженні: стан,
ціна купівлі (з валютою), дата покупки, коментар і обмін. Тип, випуск і кількість надсилаються завжди. Примірники, вже вивантажені на Numista, не змінюються.</li>
<li>[[ui:Requests|Запити]] — використано цього місяця, місячна квота (змініть, якщо у вас платний тариф Numista) і
лічильник (виправте, якщо той самий ключ використовувався деінде).</li>
</ul>
[[shot:05b-numista-upload.png|Вкладка «Що вивантажувати на Numista».]]
<h2>Запити та квота</h2>
<p>Безкоштовний ключ Numista дає <b>2000 запитів на місяць</b>. Кожне вікно з підсумком показує, скільки запитів використала операція
і скільки використано цього місяця.</p>
<p>Квота — 2000 запитів за календарний місяць, оновлюється 1-го числа. Програма рахує лише власні запити:
запити з тим самим ключем деінде (інший комп'ютер, інша програма) не враховуються — виправте лічильник
на вкладці [[ui:Requests|Запити]].</p>
[[shot:05c-numista-requests.png|Вкладка «Запити».]]
<ul>
<li>Відповіді зберігаються в <code>Numista\\</code>: той самий тип ніколи не запитується двічі. Монети одного типу різних
років з тим самим номером у каталозі витрачають запити лише один раз — інші роки беруть відповіді з кешу.
Підтвердження автозв'язку показує, скільки запитів справді буде надіслано.</li>
<li>Фото — файли сайту Numista, а не запити API: квоту вони не витрачають.</li>
<li>Звичайні витрати: зв'язок монети — 3–5 запитів; вивантаження позначених — 1 на примірник плюс 2 на запуск; індекс рідкісності — 1 на запуск.</li>
</ul>
"""

# =====================================================================
T['numista-link', 'en'] = u"""
[[shot:02-context-menu.png|Right-click menu of a coin: this coin (top) and checked coins (bottom).]]
<p>Linking finds the Numista type (#Numista) and issue of a coin. Then the program loads the mintage, the type details and the photos.</p>
<div class="note">A coin is not found or something went wrong? See [[page:numista-cases|How to link a coin — typical cases]].</div>
<h2>One coin — Link manually</h2>
<p>Right-click a coin → [[ui:Link manually|Пов'язати вручну]] (or the [[ui:Numista|Numista]] menu).</p>
<ol>
<li>The program searches by the catalogue number (KM#, Y#, C#) of the country together with the coin's year; nothing found —
by the number without the year; then by number and year in all countries; then by the search phrase. The year matters
for countries that Numista builds from many states: Germany includes the German Empire, Prussia, Bavaria, the GDR…,
each with its own KM numbering — <i>Germany KM# 24</i> without a year gives dozens of types, with 1917 exactly one.</li>
<li>The type list always opens, even with one result (it is selected — press [[ui:Link|Пов'язати]]). You can edit the search
phrase and search again. A type whose years do not include the year of the coin has its years in red and the note
“⚠ the type years do not include …” — usually a pattern or another catalogue number (case 9 in
[[page:numista-cases|typical cases]]). Auto-link does not link such a type.</li>
<li>Choose the issue (year, mint) if it is not found automatically: [[ui:Choose issue|Вибрати випуск]].</li>
</ol>
[[shot:06-choose-type.png|Choose Numista type: the search phrase can be changed and searched again.]]
<h2>Search phrase</h2>
<p>If the right type is not in the list, edit [[ui:Search phrase|Фраза пошуку]] and press [[ui:Search|Пошук]] (or Enter),
for example <code>Ort koronny - Sigismund III Vasa 1623</code>. The phrase you link with is saved in the coin card
([[ui:Numista search|Пошук Numista]]) and used next time.</p>
<h2>Coins with a uCoin number (UC#)</h2>
<p>uCoin exports many coins with its own number <code>UC# …</code> instead of KM#, Y# or C#. Numista does not know these numbers,
so such coins are searched by an automatic phrase: <b>country + year + subject</b>, for example
<code>Ukraine 2020 Remembrance Day of the Fallen Defenders of Ukraine</code>; without a subject — <b>country + denomination + year</b>
(<code>Ukraine 10 hryvnias 2020</code>). Commemorative coins of one denomination and year differ only by the subject,
so keep the [[ui:Subject|Сюжет]] field filled in the coin card. Your own search phrase always wins over the automatic one.</p>
<h2>Wrong link — unlink or link again</h2>
<p>If a coin is linked with the wrong type, right-click it → [[ui:Unlink from Numista|Відв'язати від Numista]]
(for checked coins — [[ui:Unlink|Відв'язати]] in the lower part of the menu). The type, the issue and the type photos loaded from Numista
are removed; your own photos and the rarity index stay. The check box [[ui:Also clear the search phrase|Також очистити фразу пошуку]]
removes the search phrase that led to the wrong type.</p>
<p>Or simply use [[ui:Link manually|Пов'язати вручну]] again: the program asks whether to replace the link, and the photos of the old type
are replaced by the photos of the new one.</p>
<p>If the coin is already uploaded to your Numista collection, the program asks what to do there:</p>
<ul>
<li><b>change the type and issue</b> of the item on Numista (when you link again; the comment, price and date stay) — 1 request per item;</li>
<li><b>delete the item</b> from your Numista collection — it can be uploaded again later; 1 request per item;</li>
<li><b>nothing on Numista</b> — only the link in the program changes.</li>
</ul>
<h2>Historical states</h2>
<p>Some coins are listed on Numista under another issuer than the uCoin country (for example Poland 1766 →
<i>Polish–Lithuanian Commonwealth</i>). Such results always need your confirmation. When you choose one, the issuer is remembered
for the coin's period, and the next coins of that period are found at once.</p>
<h2>Many coins — Auto-link</h2>
<p>Check coins ([[page:checks|Checking coins]]) → [[ui:Auto-link|Автозв'язок]]. The confirmation shows how the checked coins
will be searched: by the KM# / Y# / C# number, by the search phrase (UC# or no number) and how many are already linked (skipped).
Only unambiguous results are linked. A coin found by the automatic phrase is linked only if exactly one type fits
its year and country; otherwise it is counted as <i>needs checking</i> — link it manually.
If another coin of the same country with exactly the same number (for example <code>KM# 6b</code> or <code>UC# 1</code>)
is already linked, the coin takes its type without a search — when the coin's year is within the years of that type.
The issue and mintage are found by the coin's own year.
In the confirmation choose what to load together with the link: [[ui:Only link|Лише зв'язати]],
[[ui:Link + type details and photos|Зв'язати + характеристики й фото]] (+1 request per coin) or, when Numista prices are on,
[[ui:Link + type details and photos and Numista prices|Зв'язати + характеристики й фото і ціни Numista]] (+1 more per issue).
The choice is remembered — it is the same setting as on the tab [[ui:What to load from Numista|Що завантажувати з Numista]].</p>
[[shot:07-progress.png|Progress of a mass operation. Stop — stops after the current coin.]]
<h2>Coins of one number from different years</h2>
<p>When you link a coin manually, the program looks for other coins of the same country with the same number that are not linked yet
and whose year is within the years of the chosen type, and offers to link them too — each with the issue of its own year.
[[ui:Link manually|Пов'язати вручну]] for such a coin opens the type list at once with the type of the linked coin
(<i>as the coin of 1870</i>) — without a search.</p>
<h2>Issue</h2>
<p>The issue is chosen by the coin's year and, if the variety is filled in, by the mint mark. Mint marks are compared without dots
and spaces, Cyrillic letters as Latin ones: <code>EM</code> = <code>Е.М.</code>, <code>SPB</code> = <code>С.П.Б.</code>.
If Numista has several issues for the year, the regular one is taken (not Proof, BU, a set, a pattern or a restrike).
Otherwise choose the issue yourself: [[ui:Choose issue|Вибрати випуск]].</p>
"""
T['numista-link', 'uk'] = u"""
[[shot:02-context-menu.png|Меню правого клацання: ця монета (вгорі) і позначені монети (внизу).]]
<p>Зв'язок знаходить тип Numista (#Numista) і випуск монети. Потім програма завантажує тираж, характеристики типу та фото.</p>
<div class="note">Монета не знаходиться або щось пішло не так? Див. [[page:numista-cases|Як пов'язати монету — типові випадки]].</div>
<h2>Одна монета — Пов'язати вручну</h2>
<p>Праве клацання по монеті → [[ui:Link manually|Пов'язати вручну]] (або меню <span class="ui">Numista</span>).</p>
<ol>
<li>Програма шукає за номером у каталозі (KM#, Y#, C#) країни разом із роком монети; нічого — за номером без року;
далі за номером і роком у всіх країнах; потім за фразою пошуку. Рік важливий для країн, які на Numista складаються з багатьох
держав: Germany — це Німецька імперія, Пруссія, Баварія, НДР…, у кожної своя нумерація KM — <i>Germany KM# 24</i>
без року дає десятки типів, з 1917 — рівно один.</li>
<li>Список типів відкривається завжди, навіть з одним результатом (його виділено — натисніть [[ui:Link|Пов'язати]]). Фразу пошуку
можна змінити й шукати знову. Тип, роки якого не включають рік монети, має роки червоним і примітку
«⚠ роки типу не включають …» — зазвичай це пробна монета або інший номер у каталозі (випадок 9 у
[[page:numista-cases|типових випадках]]). Автозв'язок такий тип не пов'язує.</li>
<li>Виберіть випуск (рік, двір), якщо його не знайдено автоматично: [[ui:Choose issue|Вибрати випуск]].</li>
</ol>
[[shot:06-choose-type.png|Вибір типу Numista: фразу пошуку можна змінити й шукати знову.]]
<h2>Фраза пошуку</h2>
<p>Якщо потрібного типу немає у списку, змініть [[ui:Search phrase|Фраза пошуку]] і натисніть [[ui:Search|Пошук]] (або Enter),
наприклад <code>Ort koronny - Sigismund III Vasa 1623</code>. Фраза, з якою ви пов'язали монету, зберігається в картці
([[ui:Numista search|Пошук Numista]]) і використовується наступного разу.</p>
<h2>Монети з номером uCoin (UC#)</h2>
<p>uCoin експортує багато монет із власним номером <code>UC# …</code> замість KM#, Y# або C#. Numista таких номерів не знає,
тому такі монети шукаються за автоматичною фразою: <b>країна + рік + сюжет</b>, наприклад
<code>Ukraine 2020 Remembrance Day of the Fallen Defenders of Ukraine</code>; без сюжету — <b>країна + номінал + рік</b>
(<code>Ukraine 10 hryvnias 2020</code>). Пам'ятні монети одного номіналу й року відрізняються лише сюжетом,
тому заповнюйте поле [[ui:Subject|Сюжет]] у картці монети. Власна фраза пошуку завжди важливіша за автоматичну.</p>
<h2>Помилковий зв'язок — відв'язати або пов'язати знову</h2>
<p>Якщо монету пов'язано з неправильним типом, клацніть по ній правою кнопкою → [[ui:Unlink from Numista|Відв'язати від Numista]]
(для позначених монет — [[ui:Unlink|Відв'язати]] у нижній частині меню). Тип, випуск і фото типу, завантажені з Numista,
видаляються; власні фото та індекс рідкісності залишаються. Позначка [[ui:Also clear the search phrase|Також очистити фразу пошуку]]
прибирає фразу пошуку, яка привела до неправильного типу.</p>
<p>Або просто ще раз виберіть [[ui:Link manually|Пов'язати вручну]]: програма запитає, чи замінити зв'язок, а фото старого типу
заміняться фото нового.</p>
<p>Якщо монету вже вивантажено у вашу колекцію Numista, програма запитає, що зробити там:</p>
<ul>
<li><b>змінити тип і випуск</b> примірника на Numista (при повторному зв'язку; коментар, ціна й дата залишаються) — 1 запит на примірник;</li>
<li><b>видалити примірник</b> з вашої колекції Numista — пізніше його можна вивантажити знову; 1 запит на примірник;</li>
<li><b>нічого не змінювати на Numista</b> — змінюється лише зв'язок у програмі.</li>
</ul>
<h2>Історичні держави</h2>
<p>Деякі монети на Numista записані за іншим емітентом, ніж країна uCoin (наприклад Poland 1766 →
<i>Polish–Lithuanian Commonwealth</i>). Такі результати завжди потребують вашого підтвердження. Коли ви вибираєте такий, емітента запам'ятовується
для періоду монети, і наступні монети цього періоду знаходяться одразу.</p>
<h2>Багато монет — Автозв'язок</h2>
<p>Позначте монети ([[page:checks|Позначки монет]]) → [[ui:Auto-link|Автозв'язок]]. Підтвердження показує, як шукатимуться
позначені монети: за номером KM# / Y# / C#, за фразою пошуку (UC# або без номера) і скільки вже пов'язано (пропускаються).
Пов'язуються лише однозначні результати. Монета, знайдена за автоматичною фразою, пов'язується, лише якщо її року й країні
відповідає рівно один тип; інакше вона рахується як <i>потрібна перевірка</i> — пов'яжіть її вручну.
Якщо вже пов'язана інша монета тієї ж країни з точно таким самим номером (наприклад <code>KM# 6b</code> або <code>UC# 1</code>),
монета бере її тип без пошуку — якщо рік монети входить у роки цього типу. Випуск і тираж визначаються за власним роком монети.
У підтвердженні виберіть, що завантажити разом зі зв'язком: [[ui:Only link|Лише зв'язати]],
[[ui:Link + type details and photos|Зв'язати + характеристики й фото]] (+1 запит на монету) або, якщо ціни Numista увімкнено,
[[ui:Link + type details and photos and Numista prices|Зв'язати + характеристики й фото і ціни Numista]] (ще +1 на випуск).
Вибір запам'ятовується — це те саме налаштування, що й на вкладці [[ui:What to load from Numista|Що завантажувати з Numista]].</p>
[[shot:07-progress.png|Хід масової операції. Зупинити — після поточної монети.]]
<h2>Монети одного номера різних років</h2>
<p>Коли ви пов'язуєте монету вручну, програма шукає інші ще не пов'язані монети тієї ж країни з тим самим номером,
рік яких входить у роки вибраного типу, і пропонує пов'язати їх теж — кожну з випуском свого року.
[[ui:Link manually|Пов'язати вручну]] для такої монети одразу відкриває список типів з типом пов'язаної монети
(<i>як у монети 1870 року</i>) — без пошуку.</p>
<h2>Випуск</h2>
<p>Випуск вибирається за роком монети і, якщо заповнено різновид, за знаком монетного двору. Знаки двору порівнюються без крапок
і пробілів, кирилиця — як латиниця: <code>EM</code> = <code>Е.М.</code>, <code>SPB</code> = <code>С.П.Б.</code>.
Якщо на Numista за рік кілька випусків, береться звичайний (не Proof, BU, набір, пробна монета чи рестрайк).
Інакше виберіть випуск самі: [[ui:Choose issue|Вибрати випуск]].</p>
"""

# =====================================================================
T['numista-upload', 'en'] = u"""
[[shot:09-numista-comment.png|Numista: the private comment of a collection item with the rarity index.]]
<h2>Upload to your Numista collection</h2>
<p>One coin: right-click → [[ui:Upload to Numista|Вивантажити в Numista]]. Many: check items → [[ui:Upload|Вивантажити]].
Only items linked with Numista (#Numista) are uploaded: condition, purchase price with its currency, purchase date and comment. Photos are not uploaded.
Which of these fields are sent — [[page:numista-connect|Numista settings]], tab [[ui:What to upload to Numista|Що вивантажувати на Numista]].</p>
<ul>
<li>Uploaded items get ✓ and are not sent again.</li>
<li>An item that you have already added on the Numista website is not duplicated: it is linked with that item and gets ✓.</li>
</ul>
<h3>Swap list</h3>
<p>Items of the node [[ui:For swap|На обмін]] are uploaded the same way, with the mark <i>for swap</i>: on Numista they are items of
your collection that appear in your swap list. The swap note (for example <i>VF-, 50% of price</i>) becomes the public comment
that other collectors see; a note marked <i>private:</i> stays in the private comment.</p>
<ul>
<li>Moving an uploaded item between the collection and the swap list in the coin card ([[ui:List|Список]]) changes the mark on Numista too.</li>
<li>Import from your Numista collection puts items marked for swap into [[ui:For swap|На обмін]].</li>
<li>A repeated import of the uCoin swap list asks whether uploaded items that are no longer in the file should be removed on Numista too.</li>
</ul>
<h2>Private comment</h2>
<p>The program writes the comment as attributes <code>Code:value</code> separated by <code>;</code>:</p>
<table>
<tr><th>Code</th><th>Meaning</th></tr>
<tr><td><code>S</code></td><td>Swap (uCoin)</td></tr>
<tr><td><code>C</code></td><td>Your comment (always last)</td></tr>
<tr><td><code>R</code></td><td>Rarity index 0–100 — you add it yourself on Numista</td></tr>
</table>
<h2>Rarity index</h2>
<p>The Numista API does not provide the rarity index. Copy it from the type page on Numista into the private comment of your
collection item, for example <code>R:9;S:…;C:…</code> — or simply as a number at the beginning: <code>9</code> or <code>9;my comment</code> — then use [[ui:Read rarity index|Прочитати індекс рідкісності]].
One request reads the whole collection, so check many coins and read them at once.</p>
"""
T['numista-upload', 'uk'] = u"""
[[shot:09-numista-comment.png|Numista: приватний коментар предмета колекції з індексом рідкісності.]]
<h2>Вивантаження у вашу колекцію на Numista</h2>
<p>Одна монета: праве клацання → [[ui:Upload to Numista|Вивантажити в Numista]]. Багато: позначте примірники → [[ui:Upload|Вивантажити]].
Вивантажуються лише примірники, пов'язані з Numista (#Numista): стан, ціна купівлі з валютою, дата купівлі та коментар. Фото не вивантажуються.
Які з цих полів надсилати — [[page:numista-connect|налаштування Numista]], вкладка [[ui:What to upload to Numista|Що вивантажувати на Numista]].</p>
<ul>
<li>Вивантажені примірники отримують ✓ і повторно не надсилаються.</li>
<li>Примірник, який ви вже додали на сайті Numista, не дублюється: його пов'язано з тим предметом, і він отримує ✓.</li>
</ul>
<h3>Список обміну</h3>
<p>Примірники вузла [[ui:For swap|На обмін]] вивантажуються так само, з позначкою <i>на обмін</i>: на Numista це предмети
вашої колекції, які з'являються у вашому списку обміну. Примітка для обміну (наприклад <i>VF-, 50% of price</i>) стає публічним коментарем,
який бачать інші колекціонери; примітка з позначкою <i>приватно:</i> лишається в приватному коментарі.</p>
<ul>
<li>Перенесення вивантаженого примірника між колекцією та списком обміну в картці монети ([[ui:List|Список]]) змінює позначку й на Numista.</li>
<li>Імпорт з вашої колекції Numista кладе предмети з позначкою обміну у вузол [[ui:For swap|На обмін]].</li>
<li>Повторний імпорт списку обміну uCoin питає, чи видалити й на Numista вивантажені примірники, яких більше немає у файлі.</li>
</ul>
<h2>Приватний коментар</h2>
<p>Програма записує коментар як атрибути <code>Код:значення</code> через <code>;</code>:</p>
<table>
<tr><th>Код</th><th>Значення</th></tr>
<tr><td><code>S</code></td><td>Обмін (uCoin)</td></tr>
<tr><td><code>C</code></td><td>Ваш коментар (завжди останній)</td></tr>
<tr><td><code>R</code></td><td>Індекс рідкісності 0–100 — додаєте самі на Numista</td></tr>
</table>
<h2>Індекс рідкісності</h2>
<p>Numista API не надає індекс рідкісності. Скопіюйте його зі сторінки типу на Numista у приватний коментар предмета
вашої колекції, наприклад <code>R:9;S:…;C:…</code> — або просто числом на початку: <code>9</code> чи <code>9;мій коментар</code> — потім [[ui:Read rarity index|Прочитати індекс рідкісності]].
Один запит читає всю колекцію, тож позначте багато монет і прочитайте їх разом.</p>
"""

# =====================================================================
T['numista-catalog', 'en'] = u"""
<p>For linked coins the program keeps data from the Numista catalogue:</p>
<ul>
<li><b>Mintage</b> of the issue — the [[ui:Mintage|Тираж]] column (<code>n/a</code> — Numista has no mintage);</li>
<li><b>Type details</b> — composition (the [[ui:Composition|Метал]] column), weight, size, shape, technique, ruler, series,
commemorated topic, years, mints, demonetization (coin details, right column);</li>
<li><b>Photos</b> of the type ([[page:photos|Photos]]).</li>
<li><b>Title</b> of the type, for example <i>Denarius - Crispina (CONCORDIA)</i>: in the coin details (row Numista); its addition to the
denomination — in the list. It is saved when the coin is linked; for coins linked earlier — [[ui:Update catalogue data|Оновити дані каталогу]].</li>
</ul>
<h2>Update catalogue data</h2>
<p>Check coins → [[ui:Update catalogue data|Оновити дані каталогу]]: loads what is missing. Cached answers are free,
so a repeated run usually needs 0 requests.</p>
<p>One coin: right-click → [[ui:Update catalogue data (no cache)|Оновити дані каталогу (без кешу)]] — requests the data again
(2 requests), for example when a mintage was added on Numista.</p>
<h2>Numista prices</h2>
<p>Numista estimates the price of an issue for each condition (G, VG, F, VF, XF, AU, UNC). The program can load these estimates:</p>
<ol>
<li>Turn them on: [[page:numista-connect|Numista settings]], tab [[ui:What to load from Numista|Що завантажувати з Numista]],
[[ui:Numista prices (estimate by condition)|Ціни Numista (оцінка за станом)]]; choose the currency (UAH, USD or EUR).</li>
<li>One coin: right-click → [[ui:Load Numista prices|Завантажити ціни Numista]]. Many: check coins →
[[ui:Numista prices...|Ціни Numista...]] — the confirmation shows how many requests are needed; afterwards the check marks
are removed from the coins that got prices (coins without an issue stay checked).</li>
<li>Or without a separate command: [[ui:Load together with type details|Завантажувати разом з характеристиками]] (or the third
choice in the auto-link confirmation).
Then auto-link (with details), [[ui:Link manually|Пов'язати вручну]], [[ui:Choose issue|Вибрати випуск]],
[[ui:Update catalogue data|Оновити дані каталогу]] and the import from your Numista collection load the price of the issue too
(+1 request per issue without a fresh price); the result window shows how many prices were loaded.</li>
</ol>
<ul>
<li>The column [[ui:Numista, UAH|Numista, UAH]] shows the estimate for the condition of your coin; empty — no estimate for this
condition (or the issue is not chosen). The coin details show the estimates of all conditions, your condition in [brackets], and the date.</li>
<li>1 request per issue; coins of one issue cost one request. Prices younger than the number of days in the settings (90 by default)
are not requested again; for one coin — only prices loaded today are skipped.</li>
<li>Only coins with a chosen issue get prices — [[ui:Choose issue|Вибрати випуск]].</li>
<li>Prices in another currency stay in the database: switching the currency back shows them again.</li>
</ul>
<h2>Auction sales</h2>
<p>Numista collects past sales of coins at auctions (the <i>Past sales</i> block on the type page). For a linked coin:
right-click → [[ui:Auction sales...|Продажі на аукціонах...]] (or click the [[ui:Numista prices|Ціни Numista]] row in the details).</p>
<ul>
<li>The list: date, auction house, auction and lot, condition, price in the sale currency and in the currency of the price settings
(converted by Numista at the historical rate; “—” — no rate), whether the buyer's premium is included. Double-click opens the lot.</li>
<li>[[ui:My issue|Мій випуск]] — sales of the coin's issue (year, mint); [[ui:Whole type|Увесь тип]] — of all years.
[[ui:Only my condition|Лише мій стан]] — sales in the condition of your coin.</li>
<li>Above the list: how many sales (and in the last 3 years) and the prices — from, to, median. Real sales are a good addition
to the Numista estimate; the price may or may not include the buyer's premium.</li>
<li>1 request (up to 500 sales; more — up to 3 requests, the newest 500 are shown). The answer is kept for 7 days;
[[ui:Refresh|Оновити]] asks Numista again. Sales are not saved in the collection; pictures of lots are not shown — open the lot.</li>
</ul>
"""
T['numista-catalog', 'uk'] = u"""
<p>Для пов'язаних монет програма зберігає дані з каталогу Numista:</p>
<ul>
<li><b>Тираж</b> випуску — колонка [[ui:Mintage|Тираж]] (<code>н/д</code> — у Numista тиражу немає);</li>
<li><b>Характеристики типу</b> — метал (колонка [[ui:Composition|Метал]]), вага, розмір, форма, техніка, правитель, серія,
пам'ятна тема, роки, монетні двори, демонетизація (подробиці, права колонка);</li>
<li><b>Фото</b> типу ([[page:photos|Фото]]).</li>
<li><b>Назва</b> типу, наприклад <i>Denarius - Crispina (CONCORDIA)</i>: у подробицях монети (рядок Numista); її доповнення до
номіналу — у списку. Зберігається під час зв'язку; для монет, пов'язаних раніше, — [[ui:Update catalogue data|Оновити дані каталогу]].</li>
</ul>
<h2>Оновити дані каталогу</h2>
<p>Позначте монети → [[ui:Update catalogue data|Оновити дані каталогу]]: завантажує те, чого бракує. Збережені відповіді безкоштовні,
тож повторний запуск зазвичай потребує 0 запитів.</p>
<p>Одна монета: праве клацання → [[ui:Update catalogue data (no cache)|Оновити дані каталогу (без кешу)]] — запитує дані знову
(2 запити), наприклад коли на Numista додали тираж.</p>
<h2>Ціни Numista</h2>
<p>Numista оцінює ціну випуску для кожного стану (G, VG, F, VF, XF, AU, UNC). Програма може завантажити ці оцінки:</p>
<ol>
<li>Увімкніть їх: [[page:numista-connect|налаштування Numista]], вкладка [[ui:What to load from Numista|Що завантажувати з Numista]],
[[ui:Numista prices (estimate by condition)|Ціни Numista (оцінка за станом)]]; виберіть валюту (UAH, USD або EUR).</li>
<li>Одна монета: праве клацання → [[ui:Load Numista prices|Завантажити ціни Numista]]. Багато: позначте монети →
[[ui:Numista prices...|Ціни Numista...]] — підтвердження показує, скільки потрібно запитів; після цього з монет, що отримали
ціни, позначки знімаються (монети без випуску залишаються позначеними).</li>
<li>Або без окремої команди: [[ui:Load together with type details|Завантажувати разом з характеристиками]] (або третій
варіант у підтвердженні автозв'язку).
Тоді автозв'язок (з характеристиками), [[ui:Link manually|Пов'язати вручну]], [[ui:Choose issue|Вибрати випуск]],
[[ui:Update catalogue data|Оновити дані каталогу]] та імпорт з вашої колекції Numista завантажують і ціну випуску
(+1 запит на випуск без свіжої ціни); вікно з підсумком показує, скільки цін завантажено.</li>
</ol>
<ul>
<li>Колонка [[ui:Numista, UAH|Numista, UAH]] показує оцінку для стану вашої монети; порожньо — для цього стану оцінки немає
(або випуск не вибрано). У подробицях монети — оцінки всіх станів, ваш стан у [дужках], і дата.</li>
<li>1 запит на випуск; монети одного випуску — один запит. Ціни, молодші за кількість днів у налаштуваннях (типово 90),
повторно не запитуються; для однієї монети пропускаються лише ціни, завантажені сьогодні.</li>
<li>Ціни отримують лише монети з вибраним випуском — [[ui:Choose issue|Вибрати випуск]].</li>
<li>Ціни в іншій валюті залишаються в базі: якщо повернути валюту, вони знову видні.</li>
</ul>
<h2>Продажі на аукціонах</h2>
<p>Numista збирає минулі продажі монет на аукціонах (блок <i>Past sales</i> на сторінці типу). Для пов'язаної монети:
праве клацання → [[ui:Auction sales...|Продажі на аукціонах...]] (або клацніть рядок [[ui:Numista prices|Ціни Numista]] у подробицях).</p>
<ul>
<li>Список: дата, аукціонний дім, аукціон і лот, стан, ціна у валюті продажу та у валюті налаштувань цін
(перерахунок Numista за історичним курсом; «—» — курсу немає), чи включена комісія покупця. Подвійне клацання відкриває лот.</li>
<li>[[ui:My issue|Мій випуск]] — продажі випуску монети (рік, двір); [[ui:Whole type|Увесь тип]] — усіх років.
[[ui:Only my condition|Лише мій стан]] — продажі у стані вашої монети.</li>
<li>Над списком: скільки продажів (і за останні 3 роки) та ціни — від, до, медіана. Реальні продажі — добре доповнення
до оцінки Numista; ціна може включати або не включати комісію покупця.</li>
<li>1 запит (до 500 продажів; більше — до 3 запитів, показуються 500 найновіших). Відповідь зберігається 7 днів;
[[ui:Refresh|Оновити]] запитує Numista знову. Продажі не зберігаються в колекції; фото лотів не показуються — відкрийте лот.</li>
</ul>
"""

# =====================================================================
T['faq', 'en'] = u"""
<h3>A coin is not found on Numista or the wrong types are offered</h3>
<p>All typical cases with solutions: [[page:numista-cases|How to link a coin — typical cases]].</p>
<p>Edit the search phrase in the type list and search again — [[page:numista-link|Numista: linking coins]].
Check the catalogue number in the coin card (KM#, Y#, C#). Coins with a uCoin number (UC#) are searched by phrase — fill in the subject.</p>
<h3>A coin is linked with the wrong type</h3>
<p>[[ui:Unlink from Numista|Відв'язати від Numista]] or [[ui:Link manually|Пов'язати вручну]] again —
[[page:numista-link|Numista: linking coins]], section “Wrong link”.</p>
<h3>The monthly request quota is almost used</h3>
<p>Work with checked coins (one request per run for upload and rarity),
choose [[ui:Only link|Лише зв'язати]] in auto-link and load the details later.
The counter and the quota are on the tab [[ui:Requests|Запити]] of [[page:numista-connect|Numista settings]].</p>
<h3>Import: no column 'Country' / the file is not in English</h3>
<p>The uCoin export was made in another language. Switch the uCoin site language to English, export the collection again
and import the new file — [[page:import|Import from uCoin]].</p>
<h3>“Unable to write … CoinsCollection.ini”</h3>
<p>The file is open in an editor that locks it. Close the editor and repeat the command.</p>
<h3>Photos from Numista were not loaded</h3>
<p>Check the internet connection and run [[ui:Update catalogue data|Оновити дані каталогу]] for the checked coins again.</p>
<h3>Backup and restore</h3>
<p>[[ui:File → Backup collection|Файл → Резервна копія колекції]] saves one <code>.zip</code> file with the database, all photos and the settings.
Keep it on another disk or in the cloud. The program reminds you if there was no backup for 30 days.</p>
<p>[[ui:File → Restore from backup|Файл → Відновити з копії]] replaces the collection and photos with the backup. The current data is kept
(<code>Db\\…before-restore-&lt;time&gt;.bak</code>, <code>Photos\\_before-restore-&lt;time&gt;\\</code>). Settings of this computer are not changed.</p>
<p>Besides, the program makes automatic copies of the database (<code>Db\\*.bak</code>) before every database upgrade and every import.</p>
<h3>Questions, suggestions, problems</h3>
<p>[[ui:Help → Report a problem|Довідка → Повідомити про проблему]] opens a letter to the author with the program version and
Windows already filled in — describe what happened and attach a screenshot. Or write to <code>progua@ukr.net</code>.
Questions to other users and the author — the support group in Telegram: <a href="https://t.me/CoinsCol">t.me/CoinsCol</a>.</p>
"""
T['faq', 'uk'] = u"""
<h3>Монета не знаходиться на Numista або пропонуються не ті типи</h3>
<p>Усі типові випадки з рішеннями: [[page:numista-cases|Як пов'язати монету — типові випадки]].</p>
<p>Змініть фразу пошуку у списку типів і шукайте знову — [[page:numista-link|Numista: зв'язок монет]].
Перевірте номер у каталозі в картці монети (KM#, Y#, C#). Монети з номером uCoin (UC#) шукаються за фразою — заповніть сюжет.</p>
<h3>Монету пов'язано з неправильним типом</h3>
<p>[[ui:Unlink from Numista|Відв'язати від Numista]] або ще раз [[ui:Link manually|Пов'язати вручну]] —
[[page:numista-link|Numista: зв'язок монет]], розділ «Помилковий зв'язок».</p>
<h3>Місячну квоту запитів майже вичерпано</h3>
<p>Працюйте з позначеними монетами (один запит на запуск для вивантаження та індексу рідкісності),
в автозв'язку виберіть [[ui:Only link|Лише зв'язати]] й завантажте характеристики пізніше.
Лічильник і квота — на вкладці [[ui:Requests|Запити]] [[page:numista-connect|налаштувань Numista]].</p>
<h3>Імпорт: немає колонки 'Country' / файл не англійською</h3>
<p>Експорт uCoin зроблено іншою мовою. Перемкніть мову сайту uCoin на English, знову експортуйте колекцію
й імпортуйте новий файл — [[page:import|Імпорт з uCoin]].</p>
<h3>«Unable to write … CoinsCollection.ini»</h3>
<p>Файл відкритий у редакторі, який його блокує. Закрийте редактор і повторіть команду.</p>
<h3>Фото з Numista не завантажилися</h3>
<p>Перевірте підключення до інтернету й ще раз запустіть [[ui:Update catalogue data|Оновити дані каталогу]] для позначених монет.</p>
<h3>Резервна копія та відновлення</h3>
<p>[[ui:File → Backup collection|Файл → Резервна копія колекції]] зберігає один файл <code>.zip</code> з базою, усіма фото та налаштуваннями.
Зберігайте його на іншому диску або в хмарі. Програма нагадує, якщо копії не було 30 днів.</p>
<p>[[ui:File → Restore from backup|Файл → Відновити з копії]] замінює колекцію й фото копією. Поточні дані зберігаються
(<code>Db\\…before-restore-&lt;час&gt;.bak</code>, <code>Photos\\_before-restore-&lt;час&gt;\\</code>). Налаштування цього комп'ютера не змінюються.</p>
<p>Крім того, програма робить автоматичні копії бази (<code>Db\\*.bak</code>) перед кожним оновленням бази та кожним імпортом.</p>
<h3>Питання, пропозиції, проблеми</h3>
<p>[[ui:Help → Report a problem|Довідка → Повідомити про проблему]] відкриває лист автору з уже заповненими версією програми
та Windows — опишіть, що сталося, і додайте знімок екрана. Або пишіть на <code>progua@ukr.net</code>.
Питання іншим користувачам і автору — група підтримки в Telegram: <a href="https://t.me/CoinsCol">t.me/CoinsCol</a>.</p>
"""

# =====================================================================
T['start', 'en'] = u"""
<p>Choose the line that describes you. Each way ends with the same result: your collection in the program, linked with
the Numista catalogue, with mintage, details and pictures.</p>
<h2>1. My collection is on uCoin</h2>
<ol>
<li>On the uCoin website switch the language to <b>English</b>, export your collection to Excel (<code>.xlsx</code>)
and import the file: [[page:import|Import from uCoin]].</li>
<li>That is enough to keep your collection: countries, years, conditions, prices, your photos.</li>
<li>Want mintage, details and catalogue pictures? Register on Numista and get a free API key:
[[page:numista-register|Numista: registration and API key]]. Then [[ui:Auto-link|Автозв'язок]] — [[page:numista-link|linking coins]].</li>
<li>Your uCoin collection changed? Export and import it again — Numista links and photos are kept.</li>
</ol>
<h2>2. My collection is on Numista (ancient, Roman, Celtic coins…)</h2>
<p>uCoin has no catalogue of ancient coins; Numista has. If you add your coins on Numista:</p>
<ol>
<li>[[page:numista-register|Register on Numista and get your API key]], enter it in
[[ui:Numista → Connect / Settings|Numista → Підключення / налаштування]].</li>
<li>[[ui:Numista → Import from my Numista collection|Numista → Імпорт з моєї колекції Numista]] — choose the issuer
(for example Roman Empire), check the items and import: [[page:import|Import]] (section <i>Import from your Numista collection</i>).</li>
<li>The coins come already linked, with catalogue pictures; year ranges (<code>164–180</code>) and BC years are kept.</li>
<li>Add your own photos in the [[page:coin-card|coin card]] — next to the catalogue pictures.</li>
</ol>
[[shot:11-numista-import.png|Import from your Numista collection: items of the chosen issuer.]]
<h2>Roman denarii (and other ancient coins) without uCoin</h2>
<p>You find or collect Roman denarii, and you have no uCoin account? This is way 2, step by step:</p>
<ol>
<li><b>Numista account and API key</b> — [[page:numista-register|Numista: registration and API key]] (about 5 minutes).</li>
<li><b>Add your denarii on the Numista website.</b> Find the type in the Numista catalogue (emperor, reverse legend),
press <i>Add to my collection</i>, choose the grade. You can upload your own photos of the coin there — the program takes them too.</li>
<li><b>Rarity index.</b> The type page on Numista shows its rarity index (0–100). Write it into the private comment
of your item: just the number, for example <code>97</code> (or <code>97;my note</code>).</li>
<li><b>Import into the program:</b> [[ui:Numista → Import from my Numista collection|Numista → Імпорт з моєї колекції Numista]],
issuer <i>Roman Empire</i>, check the items, [[ui:Import|Імпортувати]]. New denarii added on Numista later — import again,
only the new ones are offered.</li>
</ol>
<p>What you get in the program:</p>
<ul>
<li><b>Your photo next to the catalogue picture</b> in the [[page:coin-card|coin card]] — easy to compare a worn coin with
a good catalogue specimen; in the coin details the button <b>⇄</b> switches between them.</li>
<li><b>The rarest coins at the top:</b> click the [[ui:Rarity|Рідкість]] column header — the list is sorted by the rarity index.
Numista cannot sort a collection by rarity.</li>
<li>Emperors as periods in the tree on the left, year ranges (<code>164–180</code>), weight, size, references (RIC) in the details;
backup of the whole collection in one file.</li>
</ul>
<h2>3. Both: modern coins on uCoin, ancient on Numista</h2>
<ol>
<li>First import from uCoin (way 1).</li>
<li>Then import from your Numista collection (way 2). Coins that are in both are linked, not duplicated.</li>
<li>Later imports from uCoin keep the coins that came from Numista.</li>
</ol>
<h2>4. Neither uCoin nor Numista</h2>
<p>Add coins yourself: [[ui:Collection → Add|Колекція → Додати]], and for the next years of the same coin —
[[ui:Add from sample|Додати за зразком]] (Ctrl+Ins): only change the year. Periods and currencies are added to the
reference lists as you type them. Numista is still useful later: [[ui:Link manually|Пов'язати вручну]] finds the coin
in the catalogue and loads its details and pictures.</p>
<h2>Testing the program</h2>
<p>You help test a new version? Step by step: [[page:testing|What to check]]. Problems and ideas —
[[ui:Help → Report a problem|Довідка → Повідомити про проблему]] or the support group in Telegram
<a href="https://t.me/CoinsCol">t.me/CoinsCol</a>.</p>
"""
T['start', 'uk'] = u"""
<p>Виберіть рядок, що описує вас. Кожен шлях веде до одного результату: ваша колекція в програмі, пов'язана
з каталогом Numista, з тиражем, характеристиками й зображеннями.</p>
<h2>1. Моя колекція на uCoin</h2>
<ol>
<li>На сайті uCoin перемкніть мову на <b>English</b>, експортуйте колекцію в Excel (<code>.xlsx</code>)
та імпортуйте файл: [[page:import|Імпорт з uCoin]].</li>
<li>Цього досить, щоб вести облік: країни, роки, стан, ціни, ваші фото.</li>
<li>Потрібні тираж, характеристики й зображення з каталогу? Зареєструйтеся на Numista й отримайте безкоштовний ключ API:
[[page:numista-register|Numista: реєстрація та ключ API]]. Далі [[ui:Auto-link|Автозв'язок]] — [[page:numista-link|зв'язок монет]].</li>
<li>Колекція на uCoin змінилася? Експортуйте й імпортуйте її знову — зв'язки з Numista і фото зберігаються.</li>
</ol>
<h2>2. Моя колекція на Numista (античні, римські, кельтські монети…)</h2>
<p>На uCoin немає каталогу античних монет, на Numista є. Якщо ви додаєте свої монети на Numista:</p>
<ol>
<li>[[page:numista-register|Зареєструйтеся на Numista й отримайте ключ API]], введіть його в
[[ui:Numista → Connect / Settings|Numista → Підключення / налаштування]].</li>
<li>[[ui:Numista → Import from my Numista collection|Numista → Імпорт з моєї колекції Numista]] — виберіть емітента
(наприклад Roman Empire), позначте предмети й імпортуйте: [[page:import|Імпорт]] (розділ <i>Імпорт з вашої колекції Numista</i>).</li>
<li>Монети приходять уже пов'язаними, із зображеннями з каталогу; діапазони років (<code>164–180</code>) і роки до н. е. зберігаються.</li>
<li>Додайте власні фото в [[page:coin-card|картці монети]] — поруч із зображеннями з каталогу.</li>
</ol>
[[shot:11-numista-import.png|Імпорт з вашої колекції Numista: предмети вибраного емітента.]]
<h2>Римські денарії (та інші античні монети) без uCoin</h2>
<p>Ви знаходите чи збираєте римські денарії, а акаунта на uCoin немає? Це шлях 2, крок за кроком:</p>
<ol>
<li><b>Акаунт Numista і ключ API</b> — [[page:numista-register|Numista: реєстрація та ключ API]] (близько 5 хвилин).</li>
<li><b>Додайте свої денарії на сайті Numista.</b> Знайдіть тип у каталозі Numista (імператор, напис реверсу),
натисніть <i>Add to my collection</i>, виберіть стан. Там же можна завантажити власні фото монети — програма їх теж забере.</li>
<li><b>Індекс рідкісності.</b> На сторінці типу на Numista вказано його індекс рідкісності (0–100). Запишіть його в приватний
коментар свого примірника: просто число, наприклад <code>97</code> (або <code>97;моя примітка</code>).</li>
<li><b>Імпорт у програму:</b> [[ui:Numista → Import from my Numista collection|Numista → Імпорт з моєї колекції Numista]],
емітент <i>Roman Empire</i>, позначте предмети, [[ui:Import|Імпортувати]]. Нові денарії, додані на Numista пізніше, —
імпортуйте ще раз, пропонуються лише нові.</li>
</ol>
<p>Що ви отримуєте в програмі:</p>
<ul>
<li><b>Ваше фото поруч із зображенням з каталогу</b> в [[page:coin-card|картці монети]] — легко порівняти стерту монету
з гарним каталожним екземпляром; у подробицях монети кнопка <b>⇄</b> перемикає між ними.</li>
<li><b>Найрідкісніші монети — вгорі:</b> клацніть заголовок колонки [[ui:Rarity|Рідкість]] — список відсортується за індексом рідкісності.
На Numista відсортувати колекцію за рідкісністю неможливо.</li>
<li>Імператори як періоди в дереві ліворуч, діапазони років (<code>164–180</code>), вага, розмір, посилання на каталоги (RIC)
у подробицях; резервна копія всієї колекції одним файлом.</li>
</ul>
<h2>3. І там, і там: сучасні монети на uCoin, античні на Numista</h2>
<ol>
<li>Спершу імпорт з uCoin (шлях 1).</li>
<li>Потім імпорт з вашої колекції Numista (шлях 2). Монети, що є і там, і там, зв'язуються, а не дублюються.</li>
<li>Наступні імпорти з uCoin зберігають монети, що прийшли з Numista.</li>
</ol>
<h2>4. Ні uCoin, ні Numista</h2>
<p>Додавайте монети самі: [[ui:Collection → Add|Колекція → Додати]], а для наступних років тієї ж монети —
[[ui:Add from sample|Додати за зразком]] (Ctrl+Ins): лише змініть рік. Періоди й валюти додаються до довідників,
коли ви їх вводите. Numista знадобиться й потім: [[ui:Link manually|Пов'язати вручну]] знайде монету в каталозі
й завантажить її характеристики та зображення.</p>
<h2>Тестування програми</h2>
<p>Допомагаєте перевірити нову версію? Крок за кроком: [[page:testing|Що перевірити]]. Проблеми та ідеї —
[[ui:Help → Report a problem|Довідка → Повідомити про проблему]] або група підтримки в Telegram
<a href="https://t.me/CoinsCol">t.me/CoinsCol</a>.</p>
"""

# =====================================================================
T['testing', 'en'] = u"""
<p>Thank you for testing Coins Collection! Go through the parts that fit your collection — you do not need all of them.
After each step it says what you should see. Something different — [[ui:Help → Report a problem|Довідка → Повідомити про проблему]]
(the letter already contains the version and Windows; add a screenshot).</p>
<h2>1. Installation and first start</h2>
<ol>
<li>Run <code>CoinsCollection-Setup-…exe</code>; the installer is not signed — in the browser <i>Keep</i>, in SmartScreen
<i>More info → Run anyway</i>. <b>Expected:</b> installed without administrator rights.</li>
<li>Start the program. <b>Expected:</b> an empty collection, the interface language as chosen in the installer
([[ui:Settings → Language|Налаштування → Мова]] switches it).</li>
</ol>
<h2>2. Import from uCoin</h2>
<ol>
<li>On uCoin switch the site to English and export your collection to Excel ([[page:import|Import from uCoin]]).</li>
<li>[[ui:File → Import collection from uCoin (.xlsx)...|Файл → Імпорт колекції з uCoin (.xlsx)...]]. <b>Expected:</b> the number of rows and errors, then
the countries in the tree on the left, the coins in the list.</li>
<li>Try an export made in Russian or Ukrainian. <b>Expected:</b> a message that the file is not in English and how to fix it;
the collection is not changed.</li>
</ol>
<h2>3. Numista: key and linking</h2>
<ol>
<li>Get a free API key and enter it ([[page:numista-register|Numista: registration and API key]]),
[[ui:Check connection|Перевірити підключення]]. <b>Expected:</b> “Connected as Numista user …”.</li>
<li>Check 10–20 coins of one country → [[ui:Auto-link|Автозв'язок]]. <b>Expected:</b> most coins get a #Numista number,
the result window says how many are linked and how many need checking.</li>
<li>A coin that was not linked → right-click → [[ui:Link manually|Пов'язати вручну]]. <b>Expected:</b> the type list
with a search phrase; you can change the phrase, search again and link.</li>
</ol>
<h2>4. Your Numista collection (Roman denarii and other ancient coins)</h2>
<ol>
<li>[[ui:Numista → Import from my Numista collection|Numista → Імпорт з моєї колекції Numista]], choose the issuer
(for example Roman Empire). <b>Expected:</b> your items with years and grades; after the import — coins with catalogue pictures.</li>
<li>Write the rarity index into the private comment of an item on Numista, then
[[ui:Read rarity index|Прочитати індекс рідкісності]]. <b>Expected:</b> the number in the [[ui:Rarity|Рідкість]] column;
sorting by this column puts the rarest coins first.</li>
<li>Import your Numista collection when the coins are already in the program from uCoin. <b>Expected:</b> the column
[[ui:In program|У програмі]] shows <i>Link to …</i> for coins found in the program; for a <i>new coin</i> that is in fact
in the program — [[ui:Coin in the program...|Монета в програмі...]], choose it; no second coin is added.</li>
</ol>
<h2>5. Photos</h2>
<ol>
<li>Open a coin card (double-click) and drag your photos of the obverse and reverse into the right column.
<b>Expected:</b> your photos next to the catalogue pictures.</li>
<li>In the coin details press <b>⇄</b>. <b>Expected:</b> switching between your photo and the catalogue picture.</li>
</ol>
<h2>6. Numista prices</h2>
<ol>
<li>Numista settings → [[ui:What to load from Numista|Що завантажувати з Numista]] → [[ui:Numista prices (estimate by condition)|Ціни Numista (оцінка за станом)]].</li>
<li>A coin with a chosen issue → right-click → [[ui:Load Numista prices|Завантажити ціни Numista]].
<b>Expected:</b> the price for the condition of the coin in the column, all conditions in the details.</li>
<li>A linked coin → right-click → [[ui:Auction sales...|Продажі на аукціонах...]]. <b>Expected:</b> past auction sales
of the issue (or of the whole type) with prices in your currency, the summary “from — to, median”, links to the lots.</li>
</ol>
<h2>7. Backup</h2>
<ol>
<li>[[ui:File → Backup collection|Файл → Резервна копія колекції]]. <b>Expected:</b> one <code>.zip</code> file.</li>
<li>(On a test copy only.) [[ui:File → Restore from backup|Файл → Відновити з копії]]. <b>Expected:</b> the collection and photos as in the backup.</li>
</ol>
<h2>8. The coin list</h2>
<ol>
<li>Right-click a column header → [[ui:Columns|Стовпці]]: hide a column, turn on [[ui:Obverse|Аверс]] and [[ui:Reverse|Реверс]].
<b>Expected:</b> small photos of the coins in the list; [[ui:Row height|Висота рядків]] makes them larger.</li>
<li>Drag a column header to another place; change the window size, the width of the tree and of a column. Restart the program.
<b>Expected:</b> everything as you left it.</li>
</ol>
<h2>9. Swap and wish lists</h2>
<ol>
<li>On uCoin export your swap list (site in English) → [[ui:File → Import swap list from uCoin (.xlsx)...|Файл → Імпорт списку обміну з uCoin (.xlsx)...]].
<b>Expected:</b> the coins in [[ui:For swap|На обмін]], the collection unchanged; the column [[ui:Swap|Обмін]] shows how many you have for swap.</li>
<li>A linked coin for swap → right-click → [[ui:Upload to Numista|Вивантажити в Numista]]. <b>Expected:</b> on Numista it is in your swap list; in the program <b>1 ✓</b> in [[ui:Swap|Обмін]].</li>
<li>Export your wish list → [[ui:File → Import wish list from uCoin (.xlsx)...|Файл → Імпорт списку бажаних з uCoin (.xlsx)...]].
<b>Expected:</b> the coins in [[ui:Wish list|Бажані]] with year ranges; a wanted coin you already have is bold green.</li>
<li>Right-click a column header → [[ui:Alignment|Вирівнювання]]. <b>Expected:</b> the column is aligned as chosen, also after a restart.</li>
</ol>
<h2>10. Nested countries</h2>
<ol>
<li>In the country tree drag a country (for example <i>Prussia</i> from [[ui:Extinct states|Зниклі держави]]) onto another country (<i>Germany</i>).
<b>Expected:</b> it is shown inside <i>Germany</i>; the number of <i>Germany</i> includes its coins; [[ui:Extinct states|Зниклі держави]] has fewer.</li>
<li>Drag a country onto a continent, then back onto [[ui:Extinct states|Зниклі держави]] or [[ui:No continent|Без континенту]]. <b>Expected:</b> it moves each time.</li>
<li>Import your collection from uCoin again. <b>Expected:</b> the countries stay where you put them.</li>
</ol>
<h2>11. Photo columns</h2>
<ol>
<li>Right-click a column header → turn on [[ui:My obverse|Мій аверс]], [[ui:My reverse|Мій реверс]], [[ui:Numista obverse|Аверс Numista]], [[ui:Numista reverse|Реверс Numista]].
<b>Expected:</b> your photos in the first two (empty if you have none), catalogue pictures in the other two.</li>
<li>Double-click each photo. <b>Expected:</b> the viewer opens with that photo.</li>
</ol>
<h2>12. Numista catalogue</h2>
<ol>
<li>In the tree open [[ui:Numista catalogue|Каталог Numista]] → a continent → a country you collect, press [[ui:Load from Numista|Завантажити з Numista]].
<b>Expected:</b> 1 request per 100 types; for more than 100 types the program asks before loading the rest; your coins are marked
(✓ collection, ⇄ swap, ★ wish list).</li>
<li>[[ui:Only missing|Лише відсутні]], the category list (circulation, commemorative, non-circulating, patterns) and [[ui:By century|За століттями]].
<b>Expected:</b> the list and the totals in the status bar follow the filter.</li>
<li>[[ui:Thumbnails|Мініатюри]] on; scroll a long list quickly. <b>Expected:</b> pictures appear as they load, scrolling does not freeze.</li>
<li>Roman coins: [[ui:Extinct states|Зниклі держави]] → Rome → Roman Empire → a dynasty → an emperor; type in the search field
<i>Denarius + COS IIII</i>. <b>Expected:</b> only the types with both parts in the title.</li>
<li>Right-click a type → [[ui:Load type details from Numista|Завантажити характеристики з Numista]] (1 request).
<b>Expected:</b> composition, weight, size and the full pictures in the details.</li>
</ol>
<h2>13. Purchase price, mintage and metal</h2>
<ol>
<li>In the coin card enter [[ui:Purchase price|Ціна купівлі]] <i>85</i> and choose <i>USD</i>; turn on the column [[ui:Purchase price|Ціна купівлі]].
<b>Expected:</b> <i>85.00 USD</i> in the column, [[ui:Spent|Витрачено]] in the status bar — separately for each currency.</li>
<li>For a coin without Numista data choose [[ui:Metal|Метал]] from the list (<i>Billon</i>) and enter [[ui:Mintage|Тираж]].
<b>Expected:</b> the values in the columns and <i>(manual)</i> next to them in the details.</li>
<li>Clear both fields. <b>Expected:</b> the Numista values again (grey hint in the card).</li>
</ol>
<h2>What to send with a problem</h2>
<ul>
<li>What you did and what happened — step by step; a screenshot of the message.</li>
<li>For an import error — the export file (it contains only your collection).</li>
<li>For a Numista problem — the coin (country, denomination, year, number) and the #Numista you expected.</li>
</ul>
"""
T['testing', 'uk'] = u"""
<p>Дякуємо, що тестуєте Coins Collection! Пройдіть ті частини, які стосуються вашої колекції, — усі не обов'язково.
Після кожного кроку написано, що ви маєте побачити. Щось інакше — [[ui:Help → Report a problem|Довідка → Повідомити про проблему]]
(у листі вже є версія та Windows; додайте знімок екрана).</p>
<h2>1. Встановлення та перший запуск</h2>
<ol>
<li>Запустіть <code>CoinsCollection-Setup-…exe</code>; інсталятор без підпису — у браузері <i>Зберегти</i>, у SmartScreen
<i>Детальніше → Однаково запустити</i>. <b>Очікується:</b> встановлення без прав адміністратора.</li>
<li>Запустіть програму. <b>Очікується:</b> порожня колекція, мова інтерфейсу — як вибрано в інсталяторі
([[ui:Settings → Language|Налаштування → Мова]] перемикає її).</li>
</ol>
<h2>2. Імпорт з uCoin</h2>
<ol>
<li>На uCoin перемкніть сайт на English і експортуйте колекцію в Excel ([[page:import|Імпорт з uCoin]]).</li>
<li>[[ui:File → Import collection from uCoin (.xlsx)...|Файл → Імпорт колекції з uCoin (.xlsx)...]]. <b>Очікується:</b> кількість рядків і помилок, потім
країни в дереві ліворуч, монети в списку.</li>
<li>Спробуйте експорт російською чи українською. <b>Очікується:</b> повідомлення, що файл не англійською, і як це виправити;
колекцію не змінено.</li>
</ol>
<h2>3. Numista: ключ і зв'язок</h2>
<ol>
<li>Отримайте безкоштовний ключ API і введіть його ([[page:numista-register|Numista: реєстрація та ключ API]]),
[[ui:Check connection|Перевірити підключення]]. <b>Очікується:</b> «Підключено: користувач Numista …».</li>
<li>Позначте 10–20 монет однієї країни → [[ui:Auto-link|Автозв'язок]]. <b>Очікується:</b> більшість монет отримують номер #Numista,
у підсумку — скільки пов'язано і скільки потребують перевірки.</li>
<li>Монета, яка не пов'язалася → праве клацання → [[ui:Link manually|Пов'язати вручну]]. <b>Очікується:</b> список типів
із фразою пошуку; фразу можна змінити, шукати знову й пов'язати.</li>
</ol>
<h2>4. Ваша колекція на Numista (римські денарії та інші античні монети)</h2>
<ol>
<li>[[ui:Numista → Import from my Numista collection|Numista → Імпорт з моєї колекції Numista]], виберіть емітента
(наприклад Roman Empire). <b>Очікується:</b> ваші предмети з роками та станом; після імпорту — монети з зображеннями з каталогу.</li>
<li>Запишіть індекс рідкісності в приватний коментар предмета на Numista, потім
[[ui:Read rarity index|Прочитати індекс рідкісності]]. <b>Очікується:</b> число в колонці [[ui:Rarity|Рідкість]];
сортування за нею ставить найрідкісніші монети першими.</li>
<li>Імпортуйте колекцію Numista, коли монети вже є в програмі з uCoin. <b>Очікується:</b> у колонці
[[ui:In program|У програмі]] — <i>Пов'язати з …</i> для знайдених монет; якщо <i>нова монета</i> насправді є в програмі —
[[ui:Coin in the program...|Монета в програмі...]], виберіть її; другої монети не з'являється.</li>
</ol>
<h2>5. Фото</h2>
<ol>
<li>Відкрийте картку монети (подвійне клацання) і перетягніть свої фото аверсу й реверсу в праву колонку.
<b>Очікується:</b> ваші фото поруч із зображеннями з каталогу.</li>
<li>У подробицях монети натисніть <b>⇄</b>. <b>Очікується:</b> перемикання між вашим фото і зображенням з каталогу.</li>
</ol>
<h2>6. Ціни Numista</h2>
<ol>
<li>Налаштування Numista → [[ui:What to load from Numista|Що завантажувати з Numista]] → [[ui:Numista prices (estimate by condition)|Ціни Numista (оцінка за станом)]].</li>
<li>Монета з вибраним випуском → праве клацання → [[ui:Load Numista prices|Завантажити ціни Numista]].
<b>Очікується:</b> ціна для стану монети в колонці, усі стани — у подробицях.</li>
<li>Пов'язана монета → праве клацання → [[ui:Auction sales...|Продажі на аукціонах...]]. <b>Очікується:</b> минулі продажі
на аукціонах випуску (або всього типу) з цінами у вашій валюті, підсумок «від — до, медіана», посилання на лоти.</li>
</ol>
<h2>7. Резервна копія</h2>
<ol>
<li>[[ui:File → Backup collection|Файл → Резервна копія колекції]]. <b>Очікується:</b> один файл <code>.zip</code>.</li>
<li>(Лише на тестовій копії.) [[ui:File → Restore from backup|Файл → Відновити з копії]]. <b>Очікується:</b> колекція й фото — як у копії.</li>
</ol>
<h2>8. Список монет</h2>
<ol>
<li>Праве клацання по заголовку колонки → [[ui:Columns|Стовпці]]: сховайте колонку, увімкніть [[ui:Obverse|Аверс]] і [[ui:Reverse|Реверс]].
<b>Очікується:</b> мініатюри монет у списку; [[ui:Row height|Висота рядків]] робить їх більшими.</li>
<li>Перетягніть заголовок колонки на інше місце; змініть розмір вікна, ширину дерева й колонки. Перезапустіть програму.
<b>Очікується:</b> усе так, як ви залишили.</li>
</ol>
<h2>9. Списки обміну й бажаних</h2>
<ol>
<li>На uCoin експортуйте список обміну (сайт англійською) → [[ui:File → Import swap list from uCoin (.xlsx)...|Файл → Імпорт списку обміну з uCoin (.xlsx)...]].
<b>Очікується:</b> монети в [[ui:For swap|На обмін]], колекція без змін; колонка [[ui:Swap|Обмін]] показує, скільки у вас на обмін.</li>
<li>Пов'язана монета на обмін → праве клацання → [[ui:Upload to Numista|Вивантажити в Numista]]. <b>Очікується:</b> на Numista вона у вашому списку обміну; у програмі <b>1 ✓</b> в [[ui:Swap|Обмін]].</li>
<li>Експортуйте список бажаних → [[ui:File → Import wish list from uCoin (.xlsx)...|Файл → Імпорт списку бажаних з uCoin (.xlsx)...]].
<b>Очікується:</b> монети в [[ui:Wish list|Бажані]] з діапазонами років; бажана монета, яка вже є в колекції, — жирним зеленим.</li>
<li>Праве клацання по заголовку колонки → [[ui:Alignment|Вирівнювання]]. <b>Очікується:</b> колонка вирівняна, як вибрано, і після перезапуску.</li>
</ol>
<h2>10. Вкладені країни</h2>
<ol>
<li>У дереві країн перетягніть країну (наприклад, <i>Prussia</i> із [[ui:Extinct states|Зниклі держави]]) на іншу країну (<i>Germany</i>).
<b>Очікується:</b> вона показується всередині <i>Germany</i>; число в <i>Germany</i> враховує її монети; у [[ui:Extinct states|Зниклі держави]] менше.</li>
<li>Перетягніть країну на континент, потім назад на [[ui:Extinct states|Зниклі держави]] або [[ui:No continent|Без континенту]]. <b>Очікується:</b> щоразу переміщується.</li>
<li>Ще раз імпортуйте колекцію з uCoin. <b>Очікується:</b> країни лишаються там, куди ви їх поставили.</li>
</ol>
<h2>11. Колонки фото</h2>
<ol>
<li>Праве клацання по заголовку колонки → увімкніть [[ui:My obverse|Мій аверс]], [[ui:My reverse|Мій реверс]], [[ui:Numista obverse|Аверс Numista]], [[ui:Numista reverse|Реверс Numista]].
<b>Очікується:</b> у перших двох — ваші фото (порожньо, якщо їх немає), в інших двох — зображення з каталогу.</li>
<li>Двічі клацніть по кожному фото. <b>Очікується:</b> відкривається перегляд саме цього фото.</li>
</ol>
<h2>12. Каталог Numista</h2>
<ol>
<li>У дереві відкрийте [[ui:Numista catalogue|Каталог Numista]] → континент → країну, яку збираєте, натисніть [[ui:Load from Numista|Завантажити з Numista]].
<b>Очікується:</b> 1 запит на 100 типів; якщо типів більше 100, програма питає перед завантаженням решти; ваші монети позначено
(✓ колекція, ⇄ обмін, ★ бажані).</li>
<li>[[ui:Only missing|Лише відсутні]], список категорій (обігові, пам'ятні обігові, колекційні, пробні) і [[ui:By century|За століттями]].
<b>Очікується:</b> список і підсумки в рядку стану змінюються за фільтром.</li>
<li>Увімкніть [[ui:Thumbnails|Мініатюри]]; швидко прокрутіть довгий список. <b>Очікується:</b> картинки з'являються в міру завантаження, прокрутка не замирає.</li>
<li>Римські монети: [[ui:Extinct states|Зниклі держави]] → Rome → Roman Empire → династія → імператор; у полі пошуку введіть
<i>Denarius + COS IIII</i>. <b>Очікується:</b> лише типи, в назві яких є обидві частини.</li>
<li>Праве клацання по типу → [[ui:Load type details from Numista|Завантажити характеристики з Numista]] (1 запит).
<b>Очікується:</b> сплав, вага, розмір і повні фото в подробицях.</li>
</ol>
<h2>13. Ціна купівлі, тираж і метал</h2>
<ol>
<li>У картці монети введіть [[ui:Purchase price|Ціна купівлі]] <i>85</i> і виберіть <i>USD</i>; увімкніть колонку [[ui:Purchase price|Ціна купівлі]].
<b>Очікується:</b> <i>85,00 USD</i> у колонці, [[ui:Spent|Витрачено]] в рядку стану — окремо за кожною валютою.</li>
<li>Для монети без даних Numista виберіть [[ui:Metal|Метал]] зі списку (<i>Billon</i>) і впишіть [[ui:Mintage|Тираж]].
<b>Очікується:</b> значення в колонках і <i>(вручну)</i> поруч з ними в подробицях.</li>
<li>Очистіть обидва поля. <b>Очікується:</b> знову значення Numista (сіра підказка в картці).</li>
</ol>
<h2>Що надіслати разом із проблемою</h2>
<ul>
<li>Що ви робили і що сталося — по кроках; знімок екрана з повідомленням.</li>
<li>Для помилки імпорту — файл експорту (у ньому лише ваша колекція).</li>
<li>Для проблеми з Numista — монету (країна, номінал, рік, номер) і #Numista, який ви очікували.</li>
</ul>
"""

# =====================================================================
T['numista-register', 'en'] = u"""
<p>Numista is free. The program works with Numista through the official Numista API: each user has their own free key
(2000 requests per month — enough for a collection of several hundred coins). Registration takes about 5 minutes.</p>
<h2>1. Register on Numista</h2>
<ol>
<li>Open <a href="https://en.numista.com/">en.numista.com</a> and press <b>Sign up</b>.</li>
<li>Enter a user name, your e-mail and a password.</li>
<li>Confirm your e-mail: open the letter from Numista and follow the link.</li>
</ol>
[[shot:12-numista-signup.png|Numista: the registration form.]]
<h2>2. Get your API key</h2>
<ol>
<li>Signed in to Numista, open <a href="https://en.numista.com/api/api_key.php">en.numista.com/api/api_key.php</a>.</li>
<li>Fill in the short form. In the description of use you can write: <i>personal management of my coin collection
with the Coins Collection program</i>.</li>
<li>Copy the key that Numista gives you. Keep it private, like a password.</li>
</ol>
[[shot:13-numista-api-key.png|Numista: the API key page (the key is hidden on the picture).]]
<h2>3. Enter the key in the program</h2>
<ol>
<li>[[ui:Numista → Connect / Settings|Numista → Підключення / налаштування]], paste the key.</li>
<li>Press [[ui:Check connection|Перевірити підключення]]: the program checks the key and loads the lists of Numista
issuers and catalogues (once).</li>
</ol>
[[shot:05-numista-settings.png|Numista → Connect / Settings.]]
<p>Done. Next: [[page:start|Where to start]] — import your Numista collection or link your uCoin coins.
About requests and the monthly quota: [[page:numista-connect|Numista: connection and requests]].</p>
"""
T['numista-register', 'uk'] = u"""
<p>Numista безкоштовна. Програма працює з Numista через офіційний API Numista: кожен користувач має власний безкоштовний ключ
(2000 запитів на місяць — досить для колекції з кількох сотень монет). Реєстрація займає близько 5 хвилин.</p>
<h2>1. Зареєструйтеся на Numista</h2>
<ol>
<li>Відкрийте <a href="https://en.numista.com/">en.numista.com</a> і натисніть <b>Sign up</b> (сайт можна перемкнути на іншу мову внизу сторінки).</li>
<li>Введіть ім'я користувача, e-mail і пароль.</li>
<li>Підтвердіть e-mail: відкрийте лист від Numista й перейдіть за посиланням.</li>
</ol>
[[shot:12-numista-signup.png|Numista: форма реєстрації.]]
<h2>2. Отримайте ключ API</h2>
<ol>
<li>Увійшовши на Numista, відкрийте <a href="https://en.numista.com/api/api_key.php">en.numista.com/api/api_key.php</a>.</li>
<li>Заповніть коротку форму (англійською). В описі використання можна написати: <i>personal management of my coin collection
with the Coins Collection program</i>.</li>
<li>Скопіюйте ключ, який видасть Numista. Нікому його не показуйте — як пароль.</li>
</ol>
[[shot:13-numista-api-key.png|Numista: сторінка ключа API (ключ на зображенні закрито).]]
<h2>3. Введіть ключ у програмі</h2>
<ol>
<li>[[ui:Numista → Connect / Settings|Numista → Підключення / налаштування]], вставте ключ.</li>
<li>Натисніть [[ui:Check connection|Перевірити підключення]]: програма перевірить ключ і завантажить списки емітентів
і каталогів Numista (один раз).</li>
</ol>
[[shot:05-numista-settings.png|Numista → Підключення / налаштування.]]
<p>Готово. Далі: [[page:start|З чого почати]] — імпортуйте свою колекцію Numista або пов'яжіть монети з uCoin.
Про запити й місячну квоту: [[page:numista-connect|Numista: підключення та запити]].</p>
"""

# =====================================================================
T['numista-cases', 'en'] = u"""
<p>Find the case that looks like yours: what you see — what to do — where to read more.</p>
<h2>1. The coin has a KM#, Y# or C# number</h2>
<p><b>You see:</b> the number in the [[ui:Catalogue number|Номер у каталозі]] row of the details.<br>
<b>Do:</b> check the coins and press [[ui:Auto-link|Автозв'язок]]. Most such coins are linked at once — the program searches
by the number together with the year, so coins of the German Empire, Italian or Indian states are found too.<br>
<b>More:</b> [[page:numista-link|Numista: linking coins]].</p>
<h2>2. uCoin number (UC#), commemorative coin</h2>
<p><b>You see:</b> <code>UC# 428</code> instead of KM#. Numista does not know uCoin numbers.<br>
<b>Do:</b> auto-link searches by the phrase <i>country + year + subject</i>. Commemorative coins of one year differ only
by the subject — make sure the [[ui:Subject|Сюжет]] field is filled in the coin card.<br>
<b>More:</b> [[page:numista-link|Numista: linking coins]], section <i>Coins with a uCoin number</i>.</p>
<h2>3. Nothing is found</h2>
<p><b>You see:</b> auto-link counts the coin as <i>not found</i>; the type list is empty.<br>
<b>Why:</b> sometimes Numista keeps the catalogue number not at the type but at its issues (example: Russian Empire
2 kopecks <code>Y# 10</code> — on Numista it is one type <i>2 Kopecks — Alexander II / III / Nicholas II</i>), or names
differ (uCoin <i>kopeks</i>, Numista <i>Kopecks</i>).<br>
<b>Do:</b></p>
<ol>
<li>Find the coin on the Numista website: search by country and denomination, compare the pictures.</li>
<li>Copy the type title from its page (for example <code>2 Kopecks - Alexander II / III / Nicholas II</code>).</li>
<li>In the program: [[ui:Link manually|Пов'язати вручну]], paste the title into [[ui:Search phrase|Фраза пошуку]],
press [[ui:Search|Пошук]] and choose the type. The phrase is saved in the coin card.</li>
</ol>
[[shot:14-numista-type-page.png|Numista: the type title to copy.]]
[[shot:15-choose-type-phrase.png|The type list after searching by the copied title.]]
<h2>4. Many years of one coin</h2>
<p><b>You see:</b> the same coin of different years (1 kopiyka 2005, 2006…), all with the same number.<br>
<b>Do:</b> link one coin. The program offers to link the other years at once (if they fit the years of the type);
auto-link also takes the type from the linked coin — without new requests. Each coin gets the issue of its own year.<br>
<b>More:</b> [[page:numista-link|Numista: linking coins]], section <i>Coins of one number from different years</i>.</p>
[[shot:16-same-number-offer.png|After linking one coin: the offer to link the other years.]]
<h2>5. Historical state</h2>
<p><b>You see:</b> the coin is found only under another issuer (Poland 1766 → <i>Polish–Lithuanian Commonwealth</i>).<br>
<b>Do:</b> confirm the type in the list. The issuer is remembered for the period, the next coins of the period are found at once.<br>
<b>More:</b> [[page:numista-link|Numista: linking coins]], section <i>Historical states</i>.</p>
<h2>6. The issue is not identified</h2>
<p><b>You see:</b> #Numista is grey, no mintage. Numista has several issues for the year (different mints, Proof).<br>
<b>Do:</b> fill in the mint in [[ui:Variety|Різновид]] (for example <code>SPB</code>, <code>EM</code>) and link again, or
choose it yourself: [[ui:Choose issue|Вибрати випуск]].</p>
[[shot:17-choose-issue.png|Choosing the issue: year, mint, mintage, note.]]
<h2>7. Linked with the wrong type</h2>
<p><b>Do:</b> [[ui:Unlink from Numista|Відв'язати від Numista]] or simply [[ui:Link manually|Пов'язати вручну]] again.
If the coin is already uploaded to your Numista collection, the program asks whether to change the item there too.<br>
<b>More:</b> [[page:numista-link|Numista: linking coins]], section <i>Wrong link</i>.</p>
<h2>8. Ancient coins and coins that uCoin does not have</h2>
<p><b>Do:</b> add them on the Numista website to your collection, then
[[ui:Numista → Import from my Numista collection|Numista → Імпорт з моєї колекції Numista]].
See [[page:start|Where to start]], way 2.</p>
<h2>9. The number in uCoin differs from Numista (KM# 865 / 865a)</h2>
<p><b>You see:</b> auto-link reports <i>found type is of other years</i>; in [[ui:Link manually|Пов'язати вручну]] the only type found
has its years in red — for example France 5 centimes 1917 <code>KM# 865</code> finds a 1914 pattern (N# 147473).
On Numista the coin of 1917 has the number <code>KM# 865a</code>.<br>
<b>Do:</b> [[ui:Link manually|Пов'язати вручну]] → in the search phrase write the country, denomination, year and the Numista number:
<code>France 5 centimes 1917 KM# 865a</code> → [[ui:Search|Пошук]] → choose the type (N# 700) → [[ui:Link|Пов'язати]].
The phrase is saved with the coin. Not sure about the number — search the type on the Numista website first and copy the phrase that finds it.<br>
<b>More:</b> [[page:numista-link|Numista: linking coins]].</p>
"""
T['numista-cases', 'uk'] = u"""
<p>Знайдіть випадок, схожий на ваш: що ви бачите — що робити — де читати докладніше.</p>
<h2>1. У монети є номер KM#, Y# або C#</h2>
<p><b>Ви бачите:</b> номер у рядку [[ui:Catalogue number|Номер у каталозі]] у подробицях.<br>
<b>Що робити:</b> позначте монети й натисніть [[ui:Auto-link|Автозв'язок]]. Більшість таких монет зв'язуються одразу — програма шукає
за номером разом із роком, тож монети Німецької імперії, італійських чи індійських держав теж знаходяться.<br>
<b>Докладніше:</b> [[page:numista-link|Numista: зв'язок монет]].</p>
<h2>2. Номер uCoin (UC#), пам'ятна монета</h2>
<p><b>Ви бачите:</b> <code>UC# 428</code> замість KM#. Numista не знає номерів uCoin.<br>
<b>Що робити:</b> автозв'язок шукає за фразою <i>країна + рік + сюжет</i>. Пам'ятні монети одного року відрізняються лише
сюжетом — перевірте, що в картці монети заповнено [[ui:Subject|Сюжет]].<br>
<b>Докладніше:</b> [[page:numista-link|Numista: зв'язок монет]], розділ <i>Монети з номером uCoin</i>.</p>
<h2>3. Нічого не знайдено</h2>
<p><b>Ви бачите:</b> автозв'язок рахує монету як <i>не знайдено</i>; список типів порожній.<br>
<b>Чому:</b> іноді Numista зберігає номер у каталозі не в типу, а в його випусків (приклад: Російська імперія,
2 копійки <code>Y# 10</code> — на Numista це один тип <i>2 Kopecks — Alexander II / III / Nicholas II</i>), або назви
різняться (uCoin <i>kopeks</i>, Numista <i>Kopecks</i>).<br>
<b>Що робити:</b></p>
<ol>
<li>Знайдіть монету на сайті Numista: пошук за країною й номіналом, порівняйте зображення.</li>
<li>Скопіюйте назву типу з його сторінки (наприклад <code>2 Kopecks - Alexander II / III / Nicholas II</code>).</li>
<li>У програмі: [[ui:Link manually|Пов'язати вручну]], вставте назву у [[ui:Search phrase|Фраза пошуку]],
натисніть [[ui:Search|Пошук]] і виберіть тип. Фраза зберігається в картці монети.</li>
</ol>
[[shot:14-numista-type-page.png|Numista: назва типу, яку треба скопіювати.]]
[[shot:15-choose-type-phrase.png|Список типів після пошуку за скопійованою назвою.]]
<h2>4. Багато років однієї монети</h2>
<p><b>Ви бачите:</b> та сама монета різних років (1 копійка 2005, 2006…), усі з тим самим номером.<br>
<b>Що робити:</b> пов'яжіть одну монету. Програма одразу запропонує пов'язати інші роки (якщо вони входять у роки типу);
автозв'язок теж бере тип від пов'язаної монети — без нових запитів. Кожна монета отримує випуск свого року.<br>
<b>Докладніше:</b> [[page:numista-link|Numista: зв'язок монет]], розділ <i>Монети одного номера різних років</i>.</p>
[[shot:16-same-number-offer.png|Після зв'язку однієї монети: пропозиція пов'язати інші роки.]]
<h2>5. Історична держава</h2>
<p><b>Ви бачите:</b> монета знаходиться лише в іншого емітента (Poland 1766 → <i>Polish–Lithuanian Commonwealth</i>).<br>
<b>Що робити:</b> підтвердьте тип у списку. Емітента запам'ятовується для періоду, наступні монети періоду знаходяться одразу.<br>
<b>Докладніше:</b> [[page:numista-link|Numista: зв'язок монет]], розділ <i>Історичні держави</i>.</p>
<h2>6. Випуск не визначився</h2>
<p><b>Ви бачите:</b> #Numista сірим, тиражу немає. На Numista за рік кілька випусків (різні двори, Proof).<br>
<b>Що робити:</b> заповніть двір у полі [[ui:Variety|Різновид]] (наприклад <code>SPB</code>, <code>EM</code>) і пов'яжіть знову
або виберіть самі: [[ui:Choose issue|Вибрати випуск]].</p>
[[shot:17-choose-issue.png|Вибір випуску: рік, двір, тираж, примітка.]]
<h2>7. Пов'язано з неправильним типом</h2>
<p><b>Що робити:</b> [[ui:Unlink from Numista|Відв'язати від Numista]] або просто ще раз [[ui:Link manually|Пов'язати вручну]].
Якщо монету вже вивантажено у вашу колекцію Numista, програма запитає, чи змінити примірник і там.<br>
<b>Докладніше:</b> [[page:numista-link|Numista: зв'язок монет]], розділ <i>Помилковий зв'язок</i>.</p>
<h2>8. Античні монети та монети, яких немає на uCoin</h2>
<p><b>Що робити:</b> додайте їх на сайті Numista до своєї колекції, потім
[[ui:Numista → Import from my Numista collection|Numista → Імпорт з моєї колекції Numista]].
Див. [[page:start|З чого почати]], шлях 2.</p>
<h2>9. Номер в uCoin не збігається з Numista (KM# 865 / 865a)</h2>
<p><b>Ви бачите:</b> автозв'язок повідомляє <i>знайдено тип інших років</i>; у [[ui:Link manually|Пов'язати вручну]] єдиний знайдений тип
має роки червоним — наприклад France 5 centimes 1917 <code>KM# 865</code> знаходить пробну монету 1914 року (N# 147473).
На Numista монета 1917 року має номер <code>KM# 865a</code>.<br>
<b>Що робити:</b> [[ui:Link manually|Пов'язати вручну]] → у фразі пошуку напишіть країну, номінал, рік і номер Numista:
<code>France 5 centimes 1917 KM# 865a</code> → [[ui:Search|Пошук]] → виберіть тип (N# 700) → [[ui:Link|Пов'язати]].
Фраза зберігається в монети. Не впевнені в номері — спершу знайдіть тип на сайті Numista і скопіюйте фразу, яка його знаходить.<br>
<b>Докладніше:</b> [[page:numista-link|Numista: зв'язок монет]].</p>
"""

# =====================================================================
def render(page_id, lang, title):
    body = T[page_id, lang]
    titles = dict((p[0], (p[1] if lang == 'en' else p[2]).decode('utf-8')) for p in PAGES)

    def ui(m):
        en, uk = m.group(1), m.group(2)
        return u'<span class="ui">%s</span>' % (en if lang == 'en' else en + u'/' + uk)

    def shot(m):
        name, caption = m.group(1), m.group(2)
        return (u'<figure class="shot"><img src="../images/%s" alt="%s" '
                u'onerror="this.parentNode.className+=\' missing\'">'
                u'<div class="missing-frame">%s: images/%s</div>'
                u'<figcaption>%s</figcaption></figure>') % (name, caption, MISSING[lang], name, caption)

    def page(m):
        return u'<a href="%s.html">%s</a>' % (m.group(1), m.group(2))

    body = re.sub(u'\\[\\[ui:([^|\\]]+)\\|([^\\]]+)\\]\\]', ui, body)
    body = re.sub(u'\\[\\[shot:([^|\\]]+)\\|([^\\]]+)\\]\\]', shot, body)
    body = re.sub(u'\\[\\[page:([^|\\]]+)\\|([^\\]]+)\\]\\]', page, body)
    if u'[[toc]]' in body:
        toc = u'\n'.join(u'<li><a href="%s.html">%s</a></li>' % (p[0], titles[p[0]]) for p in PAGES if p[0] != 'index')
        body = body.replace(u'[[toc]]', toc)

    other = 'uk' if lang == 'en' else 'en'
    contents, other_name = NAV[lang]
    html = u"""<!doctype html>
<html lang="%(lang)s">
<head>
<meta charset="utf-8">
<meta name="viewport" content="width=device-width, initial-scale=1">
<title>%(title)s — %(app)s</title>
<link rel="stylesheet" href="../help.css">
</head>
<body>
<header>
<span class="app">%(app)s</span>
<nav><a href="index.html">%(contents)s</a><a href="../%(other)s/%(id)s.html">%(other_name)s</a></nav>
</header>
<main>
<h1>%(title)s</h1>
%(body)s
</main>
<footer>Coins Collection</footer>
</body>
</html>
""" % {'lang': lang, 'title': title, 'app': APP[lang], 'contents': contents, 'other': other,
       'id': page_id, 'other_name': other_name, 'body': body.strip()}
    return html

base = os.path.dirname(os.path.abspath(__file__))
for lang in LANGS:
    out = os.path.join(base, lang)
    if not os.path.isdir(out):
        os.makedirs(out)
    for page_id, title_en, title_uk in PAGES:
        title = title_en if lang == 'en' else title_uk
        html = render(page_id, lang, title.decode('utf-8') if isinstance(title, str) else title)
        f = open(os.path.join(out, page_id + '.html'), 'wb')
        f.write(html.encode('utf-8'))
        f.close()
print 'ok'
