#!/usr/bin/env python3
# Fluxo 05 · Lote 6 (VOD + Companion): insere as chaves novas em idioma_tab.h e
# nas 29 irmas, cada uma na posicao da ordem strcmp. Idempotente.
# Uso: python3 tools/fluxo05_lote6_i18n.py
import pathlib, re, sys

SRC = pathlib.Path(__file__).resolve().parent.parent / "src"
IDIOMAS = ("en", "ro", "uk", "ru", "fr", "de", "es", "it", "nl", "pl", "tr", "ptpt", "sv",
           "da", "no", "cs", "sk", "sl", "hu", "lt", "bs", "sr", "bg", "el", "id",
           "vi", "ja", "zhcn", "zhtw", "ar")

# Cada lista segue a ordem de IDIOMAS.
# Cada lista segue a ordem de IDIOMAS.
def L(s): return [s] * len(IDIOMAS)
CAT = ["Catalog", "Catalog", "Каталог", "Каталог", "Catalogue", "Katalog", "Catálogo", "Catalogo", "Catalogus", "Katalog",
       "Katalog", "Catálogo", "Katalog", "Katalog", "Katalog", "Katalog", "Katalóg", "Katalog", "Katalógus", "Katalogas",
       "Katalog", "Katalog", "Каталог", "Κατάλογος", "Katalog", "Danh mục", "カタログ", "目录", "目錄", "الكتالوج"]
PERFIL_KIDS = ["Kids profile", "Profil copii", "Дитячий профіль", "Детский профиль", "Profil enfant", "Kinderprofil", "Perfil infantil", "Profilo bambini", "Kidsprofiel", "Profil dziecka",
       "Çocuk profili", "Perfil Crianças", "Barnprofil", "Børneprofil", "Barneprofil", "Dětský profil", "Detský profil", "Otroški profil", "Gyerekprofil", "Vaiko profilis",
       "Dječiji profil", "Dečiji profil", "Детски профил", "Παιδικό προφίλ", "Profil anak", "Hồ sơ trẻ em", "キッズプロフィール", "儿童个人资料", "兒童個人檔案", "ملف الأطفال"]
NOVAS = {
  "%d canais ocultos": [
    "%d channels hidden", "%d canale ascunse", "%d каналів приховано", "%d каналов скрыто", "%d chaînes masquées",
    "%d Sender ausgeblendet", "%d canales ocultos", "%d canali nascosti", "%d zenders verborgen", "%d kanałów ukrytych",
    "%d kanal gizlendi", "%d canais ocultos", "%d kanaler dolda", "%d kanaler skjult", "%d kanaler skjult",
    "%d kanálů skryto", "%d kanálov skrytých", "%d kanalov skritih", "%d csatorna elrejtve", "%d kanalai paslėpti",
    "%d kanala sakriveno", "%d kanala sakriveno", "%d канала скрити", "%d κανάλια κρυφά", "%d saluran disembunyikan",
    "Đã ẩn %d kênh", "%d チャンネルを非表示", "已隐藏 %d 个频道", "已隱藏 %d 個頻道", "%d قنوات مخفية"],
  "%d canais renomeados": [
    "%d channels renamed", "%d canale redenumite", "%d каналів перейменовано", "%d каналов переименовано", "%d chaînes renommées",
    "%d Sender umbenannt", "%d canales renombrados", "%d canali rinominati", "%d zenders hernoemd", "Zmieniono nazwy %d kanałów",
    "%d kanal yeniden adlandırıldı", "%d canais renomeados", "%d kanaler bytte namn", "%d kanaler omdøbt", "%d kanaler omdøpt",
    "%d kanálů přejmenováno", "%d kanálov premenovaných", "%d kanalov preimenovanih", "%d csatorna átnevezve", "%d kanalai pervadinti",
    "%d kanala preimenovano", "%d kanala preimenovano", "%d канала преименувани", "%d κανάλια μετονομάστηκαν", "%d saluran diganti namanya",
    "Đã đổi tên %d kênh", "%d チャンネルの名前を変更", "已重命名 %d 个频道", "已重新命名 %d 個頻道", "تمت إعادة تسمية %d قنوات"],
  "%dh %02dm": [
    "%dh %02dm", "%dh %02dm", "%d год %02d хв", "%d ч %02d мин", "%d h %02d min",
    "%d Std. %02d Min.", "%d h %02d min", "%d h %02d min", "%d u %02d min", "%d godz. %02d min",
    "%d sa %02d dk", "%dh %02dm", "%d tim %02d min", "%d t %02d min", "%d t %02d min",
    "%d h %02d min", "%d h %02d min", "%d h %02d min", "%d ó %02d p", "%d val. %02d min.",
    "%d h %02d min", "%d h %02d min", "%d ч %02d мин", "%d ώ %02d λ", "%d j %02d m",
    "%d giờ %02d phút", "%d時間%02d分", "%d小时%02d分", "%d小時%02d分", "%d س %02d د"],
  "%s renomeado": [
    "%s renamed", "%s redenumit", "%s перейменовано", "%s переименован", "%s renommée",
    "%s umbenannt", "%s renombrado", "%s rinominato", "%s hernoemd", "Zmieniono nazwę: %s",
    "%s yeniden adlandırıldı", "%s renomeado", "%s har bytt namn", "%s omdøbt", "%s omdøpt",
    "%s přejmenován", "%s premenovaný", "%s preimenovan", "%s átnevezve", "%s pervadintas",
    "%s preimenovan", "%s preimenovan", "%s е преименуван", "%s μετονομάστηκε", "%s diganti namanya",
    "Đã đổi tên %s", "%s の名前を変更", "已重命名 %s", "已重新命名 %s", "تمت إعادة تسمية %s"],
  "%s · carregando": [
    "%s · loading", "%s · se încarcă", "%s · завантаження", "%s · загрузка", "%s · chargement",
    "%s · wird geladen", "%s · cargando", "%s · caricamento", "%s · laden", "%s · wczytywanie",
    "%s · yükleniyor", "%s · a carregar", "%s · läser in", "%s · indlæser", "%s · laster inn",
    "%s · načítání", "%s · načítava sa", "%s · nalaganje", "%s · betöltés", "%s · įkeliama",
    "%s · učitavanje", "%s · učitavanje", "%s · зареждане", "%s · φόρτωση", "%s · memuat",
    "%s · đang tải", "%s · 読み込み中", "%s · 加载中", "%s · 載入中", "%s · جارٍ التحميل"],
  "0 títulos": [
    "0 titles", "0 titluri", "0 назв", "0 названий", "0 titre",
    "0 Titel", "0 títulos", "0 titoli", "0 titels", "0 tytułów",
    "0 başlık", "0 títulos", "0 titlar", "0 titler", "0 titler",
    "0 titulů", "0 titulov", "0 naslovov", "0 cím", "0 pavadinimų",
    "0 naslova", "0 naslova", "0 заглавия", "0 τίτλοι", "0 judul",
    "0 tựa", "0 作品", "0 部作品", "0 部作品", "0 عناوين"],
  "1 canal oculto": [
    "1 channel hidden", "1 canal ascuns", "1 канал приховано", "1 канал скрыт", "1 chaîne masquée",
    "1 Sender ausgeblendet", "1 canal oculto", "1 canale nascosto", "1 zender verborgen", "1 kanał ukryty",
    "1 kanal gizlendi", "1 canal oculto", "1 kanal dold", "1 kanal skjult", "1 kanal skjult",
    "1 kanál skryt", "1 kanál skrytý", "1 kanal skrit", "1 csatorna elrejtve", "1 kanalas paslėptas",
    "1 kanal sakriven", "1 kanal sakriven", "1 канал скрит", "1 κανάλι κρυφό", "1 saluran disembunyikan",
    "Đã ẩn 1 kênh", "1 チャンネルを非表示", "已隐藏 1 个频道", "已隱藏 1 個頻道", "قناة واحدة مخفية"],
  "A reprodução engasgou %d vezes em %d minutos": [
    "Playback stuttered %d times in %d minutes", "Redarea s-a blocat de %d ori în %d minute", "Відтворення зависало %d разів за %d хв", "Воспроизведение прерывалось %d раз за %d мин", "La lecture a saccadé %d fois en %d minutes",
    "Die Wiedergabe hat %d-mal in %d Minuten gestockt", "La reproducción se trabó %d veces en %d minutos", "La riproduzione si è bloccata %d volte in %d minuti", "Het afspelen haperde %d keer in %d minuten", "Odtwarzanie zacięło się %d razy w %d min",
    "Oynatma %d kez takıldı, %d dakika içinde", "A reprodução encravou %d vezes em %d minutos", "Uppspelningen hackade %d gånger på %d minuter", "Afspilningen hakkede %d gange på %d minutter", "Avspillingen hakket %d ganger på %d minutter",
    "Přehrávání se zaseklo %dkrát za %d minut", "Prehrávanie sa zaseklo %d-krát za %d minút", "Predvajanje se je zataknilo %d-krat v %d minutah", "A lejátszás %d alkalommal akadt el, %d perc alatt", "Atkūrimas strigo %d kartus per %d min.",
    "Reprodukcija je zapela %d puta za %d minuta", "Reprodukcija je zapela %d puta za %d minuta", "Възпроизвеждането засече %d пъти за %d минути", "Η αναπαραγωγή κόλλησε %d φορές σε %d λεπτά", "Pemutaran tersendat %d kali dalam %d menit",
    "Phát lại bị giật %d lần trong %d phút", "再生が %d 回途切れました (%d 分間)", "播放卡顿 %d 次 (%d 分钟内)", "播放卡頓 %d 次 (%d 分鐘內)", "تقطّع التشغيل %d مرات خلال %d دقيقة"],
  "Aberto no celular de %s": [
    "Opened on %s's phone", "Deschis pe telefonul lui %s", "Відкрито на телефоні %s", "Открыто на телефоне %s", "Ouvert sur le téléphone de %s",
    "Auf dem Handy von %s geöffnet", "Abierto en el móvil de %s", "Aperto sul telefono di %s", "Geopend op de telefoon van %s", "Otwarto na telefonie: %s",
    "%s adlı kişinin telefonunda açıldı", "Aberto no telemóvel de %s", "Öppnad i telefonen för %s", "Åbnet på telefonen hos %s", "Åpnet på telefonen til %s",
    "Otevřeno v telefonu: %s", "Otvorené v telefóne: %s", "Odprto na telefonu: %s", "Megnyitva %s telefonján", "Atidaryta %s telefone",
    "Otvoreno na telefonu: %s", "Otvoreno na telefonu: %s", "Отворено на телефона на %s", "Άνοιξε στο κινητό: %s", "Dibuka di ponsel %s",
    "Đã mở trên điện thoại của %s", "%s さんのスマホで開きました", "已在 %s 的手机上打开", "已在 %s 的手機上開啟", "فُتح على هاتف %s"],
  "Abra a notificação no celular para continuar.": [
    "Open the notification on your phone to continue.", "Deschide notificarea pe telefon pentru a continua.", "Відкрийте сповіщення на телефоні, щоб продовжити.", "Откройте уведомление на телефоне, чтобы продолжить.", "Ouvrez la notification sur le téléphone pour continuer.",
    "Öffne die Benachrichtigung auf dem Handy, um fortzufahren.", "Abre la notificación en el móvil para continuar.", "Apri la notifica sul telefono per continuare.", "Open de melding op je telefoon om verder te gaan.", "Otwórz powiadomienie na telefonie, aby kontynuować.",
    "Devam etmek için telefondaki bildirimi açın.", "Abra a notificação no telemóvel para continuar.", "Öppna aviseringen i telefonen för att fortsätta.", "Åbn notifikationen på telefonen for at fortsætte.", "Åpne varselet på telefonen for å fortsette.",
    "Pokračujte otevřením oznámení v telefonu.", "Pokračujte otvorením upozornenia v telefóne.", "Za nadaljevanje odprite obvestilo na telefonu.", "A folytatáshoz nyisd meg az értesítést a telefonon.", "Norėdami tęsti, atidarykite pranešimą telefone.",
    "Otvorite obavještenje na telefonu da nastavite.", "Otvorite obaveštenje na telefonu da nastavite.", "Отворете известието на телефона, за да продължите.", "Ανοίξτε την ειδοποίηση στο κινητό για να συνεχίσετε.", "Buka notifikasi di ponsel untuk melanjutkan.",
    "Mở thông báo trên điện thoại để tiếp tục.", "続けるにはスマホの通知を開いてください。", "请在手机上打开通知以继续。", "請在手機上開啟通知以繼續。", "افتح الإشعار على الهاتف للمتابعة."],
  "Aponte a câmera do celular": [
    "Point your phone's camera", "Îndreaptă camera telefonului", "Наведіть камеру телефона", "Наведите камеру телефона", "Pointez l'appareil photo du téléphone",
    "Richte die Handykamera aus", "Apunta la cámara del móvil", "Inquadra con la fotocamera del telefono", "Richt de camera van je telefoon", "Skieruj aparat telefonu",
    "Telefonun kamerasını tutun", "Aponte a câmara do telemóvel", "Rikta telefonens kamera", "Peg telefonens kamera", "Pek med telefonkameraet",
    "Namiřte fotoaparát telefonu", "Namierte fotoaparát telefónu", "Usmerite kamero telefona", "Irányítsd ide a telefon kameráját", "Nukreipkite telefono kamerą",
    "Usmjerite kameru telefona", "Usmerite kameru telefona", "Насочете камерата на телефона", "Στρέψτε την κάμερα του κινητού", "Arahkan kamera ponsel",
    "Hướng camera điện thoại vào đây", "スマホのカメラを向けてください", "用手机相机扫描", "用手機相機掃描", "وجّه كاميرا الهاتف"],
  "Assistir agora": [
    "Watch now", "Vizionează acum", "Дивитися зараз", "Смотреть сейчас", "Regarder maintenant",
    "Jetzt ansehen", "Ver ahora", "Guarda ora", "Nu kijken", "Oglądaj teraz",
    "Şimdi izle", "Ver agora", "Titta nu", "Se nu", "Se nå",
    "Sledovat nyní", "Pozerať teraz", "Glej zdaj", "Megnézem most", "Žiūrėti dabar",
    "Gledaj sada", "Gledaj sada", "Гледай сега", "Δείτε τώρα", "Tonton sekarang",
    "Xem ngay", "今すぐ見る", "立即观看", "立即觀看", "شاهد الآن"],
  "Bloqueado pelo controle parental deste perfil. Abrir o título pede o PIN.": [
    "Blocked by this profile's parental controls. Opening the title asks for the PIN.", "Blocat de controlul parental al acestui profil. Deschiderea titlului cere PIN-ul.", "Заблоковано батьківським контролем цього профілю. Щоб відкрити, потрібен PIN.", "Заблокировано родительским контролем этого профиля. Для открытия нужен PIN.", "Bloqué par le contrôle parental de ce profil. L'ouverture du titre demande le code PIN.",
    "Durch die Kindersicherung dieses Profils gesperrt. Zum Öffnen wird die PIN benötigt.", "Bloqueado por el control parental de este perfil. Abrir el título pide el PIN.", "Bloccato dal controllo genitori di questo profilo. Per aprire il titolo serve il PIN.", "Geblokkeerd door ouderlijk toezicht van dit profiel. Openen vraagt om de pincode.", "Zablokowane przez kontrolę rodzicielską tego profilu. Otwarcie wymaga kodu PIN.",
    "Bu profilin ebeveyn denetimi tarafından engellendi. Açmak için PIN gerekir.", "Bloqueado pelo controlo parental deste perfil. Abrir o título pede o PIN.", "Blockerad av profilens föräldrakontroll. Titeln kräver PIN för att öppnas.", "Blokeret af profilens forældrekontrol. Titlen kræver PIN for at åbne.", "Blokkert av profilens foreldrekontroll. Tittelen krever PIN for å åpnes.",
    "Zablokováno rodičovskou kontrolou tohoto profilu. Otevření vyžaduje PIN.", "Zablokované rodičovskou kontrolou tohto profilu. Otvorenie vyžaduje PIN.", "Blokirano s starševskim nadzorom tega profila. Odpiranje zahteva PIN.", "A profil szülői felügyelete letiltotta. A megnyitáshoz PIN kell.", "Užblokuota šio profilio tėvų kontrolės. Atidarant reikia PIN.",
    "Blokirano roditeljskim nadzorom ovog profila. Za otvaranje treba PIN.", "Blokirano roditeljskim nadzorom ovog profila. Za otvaranje je potreban PIN.", "Блокирано от родителския контрол на този профил. За отваряне е нужен ПИН.", "Αποκλείστηκε από τον γονικό έλεγχο αυτού του προφίλ. Το άνοιγμα ζητά PIN.", "Diblokir oleh kontrol orang tua profil ini. Membuka judul meminta PIN.",
    "Bị chặn bởi kiểm soát của phụ huynh trên hồ sơ này. Mở nội dung cần mã PIN.", "このプロフィールのペアレンタルコントロールでブロックされています。開くには PIN が必要です。", "已被此个人资料的家长控制屏蔽。打开需要 PIN。", "已被此個人檔案的家長監護封鎖。開啟需要 PIN。", "محظور بالرقابة الأبوية لهذا الملف الشخصي. يتطلب الفتح رمز PIN."],
  "Busca · Sem resultado": [
    "Search · No results", "Căutare · Niciun rezultat", "Пошук · Нічого не знайдено", "Поиск · Ничего не найдено", "Recherche · Aucun résultat",
    "Suche · Keine Ergebnisse", "Búsqueda · Sin resultados", "Ricerca · Nessun risultato", "Zoeken · Geen resultaten", "Wyszukiwanie · Brak wyników",
    "Arama · Sonuç yok", "Pesquisa · Sem resultados", "Sök · Inga resultat", "Søgning · Ingen resultater", "Søk · Ingen resultater",
    "Hledání · Žádné výsledky", "Hľadanie · Žiadne výsledky", "Iskanje · Ni rezultatov", "Keresés · Nincs találat", "Paieška · Rezultatų nėra",
    "Pretraga · Nema rezultata", "Pretraga · Nema rezultata", "Търсене · Няма резултати", "Αναζήτηση · Κανένα αποτέλεσμα", "Cari · Tidak ada hasil",
    "Tìm kiếm · Không có kết quả", "検索 · 結果なし", "搜索 · 无结果", "搜尋 · 無結果", "البحث · لا نتائج"],
  "Buscando a temporada no seu provedor.": [
    "Fetching the season from your provider.", "Se caută sezonul la furnizorul tău.", "Отримуємо сезон від вашого провайдера.", "Получаем сезон у вашего провайдера.", "Récupération de la saison chez votre fournisseur.",
    "Staffel wird von deinem Anbieter geladen.", "Buscando la temporada en tu proveedor.", "Recupero della stagione dal tuo provider.", "Seizoen wordt opgehaald bij je provider.", "Pobieranie sezonu od dostawcy.",
    "Sezon sağlayıcınızdan alınıyor.", "A obter a temporada do seu fornecedor.", "Hämtar säsongen från din leverantör.", "Henter sæsonen fra din udbyder.", "Henter sesongen fra leverandøren din.",
    "Načítání série od poskytovatele.", "Načítava sa séria od poskytovateľa.", "Pridobivanje sezone od ponudnika.", "Az évad lekérése a szolgáltatótól.", "Sezonas gaunamas iš teikėjo.",
    "Preuzimanje sezone od provajdera.", "Preuzimanje sezone od provajdera.", "Зареждане на сезона от доставчика.", "Λήψη της σεζόν από τον πάροχό σας.", "Mengambil musim dari penyedia Anda.",
    "Đang lấy mùa phim từ nhà cung cấp.", "プロバイダーからシーズンを取得しています。", "正在从提供商获取本季。", "正在從供應商取得本季。", "جارٍ جلب الموسم من مزوّدك."],
  "Catálogo VOD": [
    "VOD catalog", "Catalog VOD", "Каталог VOD", "Каталог VOD", "Catalogue VOD",
    "VOD-Katalog", "Catálogo VOD", "Catalogo VOD", "VOD-catalogus", "Katalog VOD",
    "VOD kataloğu", "Catálogo VOD", "VOD-katalog", "VOD-katalog", "VOD-katalog",
    "Katalog VOD", "Katalóg VOD", "Katalog VOD", "VOD-katalógus", "VOD katalogas",
    "VOD katalog", "VOD katalog", "VOD каталог", "Κατάλογος VOD", "Katalog VOD",
    "Danh mục VOD", "VOD カタログ", "VOD 目录", "VOD 目錄", "كتالوج VOD"],
  "Confira as mudanças feitas pelo celular antes de aplicar.": [
    "Review the changes made on the phone before applying.", "Verifică modificările făcute pe telefon înainte de a le aplica.", "Перегляньте зміни з телефона перед застосуванням.", "Проверьте изменения с телефона перед применением.", "Vérifiez les changements faits sur le téléphone avant de les appliquer.",
    "Prüfe die Änderungen vom Handy, bevor du sie übernimmst.", "Revisa los cambios hechos en el móvil antes de aplicarlos.", "Controlla le modifiche fatte dal telefono prima di applicarle.", "Controleer de wijzigingen van de telefoon voordat je ze toepast.", "Sprawdź zmiany z telefonu przed zastosowaniem.",
    "Uygulamadan önce telefondan yapılan değişiklikleri kontrol edin.", "Confira as alterações feitas no telemóvel antes de aplicar.", "Granska ändringarna från telefonen innan du tillämpar dem.", "Gennemse ændringerne fra telefonen, før du anvender dem.", "Se over endringene fra telefonen før du tar dem i bruk.",
    "Před použitím zkontrolujte změny z telefonu.", "Pred použitím skontrolujte zmeny z telefónu.", "Pred uporabo preglejte spremembe s telefona.", "Alkalmazás előtt nézd át a telefonon tett módosításokat.", "Prieš taikydami peržiūrėkite telefone atliktus pakeitimus.",
    "Pregledajte promjene s telefona prije primjene.", "Pregledajte promene sa telefona pre primene.", "Прегледайте промените от телефона, преди да ги приложите.", "Ελέγξτε τις αλλαγές από το κινητό πριν τις εφαρμόσετε.", "Tinjau perubahan dari ponsel sebelum menerapkannya.",
    "Xem lại thay đổi từ điện thoại trước khi áp dụng.", "適用する前にスマホでの変更を確認してください。", "应用前请检查在手机上所做的更改。", "套用前請檢查在手機上所做的變更。", "راجع التغييرات التي أُجريت على الهاتف قبل التطبيق."],
  "Descartar": [
    "Discard", "Renunță", "Скасувати", "Отменить", "Ignorer",
    "Verwerfen", "Descartar", "Scarta", "Verwerpen", "Odrzuć",
    "Vazgeç", "Descartar", "Kassera", "Kassér", "Forkast",
    "Zahodit", "Zahodiť", "Zavrzi", "Elvetés", "Atmesti",
    "Odbaci", "Odbaci", "Отхвърли", "Απόρριψη", "Buang",
    "Hủy bỏ", "破棄", "放弃", "捨棄", "تجاهل"],
  "Digitar PIN para abrir": [
    "Enter PIN to open", "Introdu PIN-ul pentru a deschide", "Введіть PIN, щоб відкрити", "Введите PIN, чтобы открыть", "Saisir le code PIN pour ouvrir",
    "PIN zum Öffnen eingeben", "Introducir PIN para abrir", "Inserisci il PIN per aprire", "Pincode invoeren om te openen", "Wpisz PIN, aby otworzyć",
    "Açmak için PIN girin", "Introduzir PIN para abrir", "Ange PIN för att öppna", "Indtast PIN for at åbne", "Skriv inn PIN for å åpne",
    "Zadejte PIN pro otevření", "Zadajte PIN na otvorenie", "Vnesite PIN za odpiranje", "PIN megadása a megnyitáshoz", "Įveskite PIN, kad atidarytumėte",
    "Unesite PIN za otvaranje", "Unesite PIN za otvaranje", "Въведете ПИН, за да отворите", "Εισαγάγετε PIN για άνοιγμα", "Masukkan PIN untuk membuka",
    "Nhập PIN để mở", "PIN を入力して開く", "输入 PIN 以打开", "輸入 PIN 以開啟", "أدخل رمز PIN للفتح"],
  "E%d": L("E%d"),
  "Elenco e participações": [
    "Cast & guest stars", "Distribuție și invitați", "Акторський склад і гості", "Актёры и приглашённые звёзды", "Distribution et invités",
    "Besetzung und Gaststars", "Reparto y estrellas invitadas", "Cast e guest star", "Cast en gastrollen", "Obsada i goście",
    "Oyuncular ve konuklar", "Elenco e participações", "Rollista och gästroller", "Medvirkende og gæster", "Rolleliste og gjester",
    "Obsazení a hosté", "Obsadenie a hostia", "Igralska zasedba in gostje", "Szereplők és vendégek", "Aktoriai ir svečiai",
    "Glumci i gosti", "Glumci i gosti", "Актьори и гости", "Ηθοποιοί και καλεσμένοι", "Pemeran & bintang tamu",
    "Diễn viên & khách mời", "キャストとゲスト", "演员与客串", "演員與客串", "طاقم التمثيل والضيوف"],
  "Esta temporada ainda não tem episódios": [
    "This season has no episodes yet", "Acest sezon nu are încă episoade", "У цьому сезоні ще немає епізодів", "В этом сезоне пока нет эпизодов", "Cette saison n'a pas encore d'épisodes",
    "Diese Staffel hat noch keine Folgen", "Esta temporada aún no tiene episodios", "Questa stagione non ha ancora episodi", "Dit seizoen heeft nog geen afleveringen", "Ten sezon nie ma jeszcze odcinków",
    "Bu sezonda henüz bölüm yok", "Esta temporada ainda não tem episódios", "Den här säsongen har inga avsnitt än", "Denne sæson har ingen afsnit endnu", "Denne sesongen har ingen episoder ennå",
    "Tato série zatím nemá epizody", "Táto séria zatiaľ nemá epizódy", "Ta sezona še nima epizod", "Ebben az évadban még nincs epizód", "Šiame sezone dar nėra serijų",
    "Ova sezona još nema epizoda", "Ova sezona još nema epizoda", "Този сезон още няма епизоди", "Αυτή η σεζόν δεν έχει ακόμη επεισόδια", "Musim ini belum memiliki episode",
    "Mùa này chưa có tập nào", "このシーズンにはまだエピソードがありません", "本季暂无剧集", "本季尚無劇集", "لا توجد حلقات في هذا الموسم بعد"],
  "Filtrado": [
    "Filtered", "Filtrat", "Відфільтровано", "Отфильтровано", "Filtré",
    "Gefiltert", "Filtrado", "Filtrato", "Gefilterd", "Filtrowane",
    "Filtrelendi", "Filtrado", "Filtrerat", "Filtreret", "Filtrert",
    "Filtrováno", "Filtrované", "Filtrirano", "Szűrve", "Filtruota",
    "Filtrirano", "Filtrirano", "Филтрирано", "Φιλτραρισμένο", "Difilter",
    "Đã lọc", "フィルター済み", "已筛选", "已篩選", "مُصفّى"],
  "Fonte ativa · VOD": [
    "Active source · VOD", "Sursă activă · VOD", "Активне джерело · VOD", "Активный источник · VOD", "Source active · VOD",
    "Aktive Quelle · VOD", "Fuente activa · VOD", "Fonte attiva · VOD", "Actieve bron · VOD", "Aktywne źródło · VOD",
    "Etkin kaynak · VOD", "Fonte ativa · VOD", "Aktiv källa · VOD", "Aktiv kilde · VOD", "Aktiv kilde · VOD",
    "Aktivní zdroj · VOD", "Aktívny zdroj · VOD", "Aktivni vir · VOD", "Aktív forrás · VOD", "Aktyvus šaltinis · VOD",
    "Aktivni izvor · VOD", "Aktivni izvor · VOD", "Активен източник · VOD", "Ενεργή πηγή · VOD", "Sumber aktif · VOD",
    "Nguồn đang dùng · VOD", "使用中のソース · VOD", "当前来源 · VOD", "目前來源 · VOD", "المصدر النشط · VOD"],
  "Kids": [
    "Kids", "Copii", "Діти", "Дети", "Enfants",
    "Kinder", "Infantil", "Bambini", "Kids", "Dzieci",
    "Çocuk", "Crianças", "Barn", "Børn", "Barn",
    "Děti", "Deti", "Otroci", "Gyerekek", "Vaikams",
    "Djeca", "Deca", "Деца", "Παιδιά", "Anak",
    "Trẻ em", "キッズ", "儿童", "兒童", "الأطفال"],
  "L": L("L"),
  "Nada liberado para este perfil": [
    "Nothing allowed for this profile", "Nimic permis pentru acest profil", "Для цього профілю нічого не дозволено", "Для этого профиля ничего не разрешено", "Rien d'autorisé pour ce profil",
    "Für dieses Profil ist nichts freigegeben", "Nada permitido para este perfil", "Niente consentito per questo profilo", "Niets toegestaan voor dit profiel", "Nic nie jest dozwolone dla tego profilu",
    "Bu profil için izin verilen içerik yok", "Nada permitido para este perfil", "Inget tillåtet för den här profilen", "Intet tilladt for denne profil", "Ingenting tillatt for denne profilen",
    "Pro tento profil není nic povoleno", "Pre tento profil nie je nič povolené", "Za ta profil ni nič dovoljeno", "Ennél a profilnál semmi sincs engedélyezve", "Šiam profiliui nieko neleista",
    "Ništa nije dozvoljeno za ovaj profil", "Ništa nije dozvoljeno za ovaj profil", "Нищо не е разрешено за този профил", "Τίποτα δεν επιτρέπεται για αυτό το προφίλ", "Tidak ada yang diizinkan untuk profil ini",
    "Chưa có nội dung nào được cho phép cho hồ sơ này", "このプロフィールで許可された作品はありません", "此个人资料没有允许的内容", "此個人檔案沒有允許的內容", "لا شيء مسموح لهذا الملف الشخصي"],
  "Não foi possível atualizar o catálogo.": [
    "Couldn't update the catalog.", "Catalogul nu a putut fi actualizat.", "Не вдалося оновити каталог.", "Не удалось обновить каталог.", "Impossible de mettre à jour le catalogue.",
    "Katalog konnte nicht aktualisiert werden.", "No se pudo actualizar el catálogo.", "Impossibile aggiornare il catalogo.", "Kan de catalogus niet bijwerken.", "Nie udało się zaktualizować katalogu.",
    "Katalog güncellenemedi.", "Não foi possível atualizar o catálogo.", "Det gick inte att uppdatera katalogen.", "Kataloget kunne ikke opdateres.", "Kunne ikke oppdatere katalogen.",
    "Katalog se nepodařilo aktualizovat.", "Katalóg sa nepodarilo aktualizovať.", "Kataloga ni bilo mogoče posodobiti.", "Nem sikerült frissíteni a katalógust.", "Nepavyko atnaujinti katalogo.",
    "Katalog nije moguće ažurirati.", "Katalog nije moguće ažurirati.", "Каталогът не можа да се обнови.", "Δεν ήταν δυνατή η ενημέρωση του καταλόγου.", "Tidak dapat memperbarui katalog.",
    "Không thể cập nhật danh mục.", "カタログを更新できませんでした。", "无法更新目录。", "無法更新目錄。", "تعذّر تحديث الكتالوج."],
  "Não foi possível carregar os episódios": [
    "Couldn't load the episodes", "Episoadele nu au putut fi încărcate", "Не вдалося завантажити епізоди", "Не удалось загрузить эпизоды", "Impossible de charger les épisodes",
    "Folgen konnten nicht geladen werden", "No se pudieron cargar los episodios", "Impossibile caricare gli episodi", "Kan de afleveringen niet laden", "Nie udało się wczytać odcinków",
    "Bölümler yüklenemedi", "Não foi possível carregar os episódios", "Det gick inte att läsa in avsnitten", "Afsnittene kunne ikke indlæses", "Kunne ikke laste inn episodene",
    "Epizody se nepodařilo načíst", "Epizódy sa nepodarilo načítať", "Epizod ni bilo mogoče naložiti", "Nem sikerült betölteni az epizódokat", "Nepavyko įkelti serijų",
    "Epizode nije moguće učitati", "Epizode nije moguće učitati", "Епизодите не можаха да се заредят", "Δεν ήταν δυνατή η φόρτωση των επεισοδίων", "Tidak dapat memuat episode",
    "Không thể tải các tập", "エピソードを読み込めませんでした", "无法加载剧集", "無法載入劇集", "تعذّر تحميل الحلقات"],
  "O celular de %s não abriu a página. Leia o QR.": [
    "%s's phone didn't open the page. Scan the QR.", "Telefonul lui %s nu a deschis pagina. Scanează codul QR.", "Телефон %s не відкрив сторінку. Скануйте QR.", "Телефон %s не открыл страницу. Отсканируйте QR.", "Le téléphone de %s n'a pas ouvert la page. Scannez le QR.",
    "Das Handy von %s hat die Seite nicht geöffnet. Scanne den QR-Code.", "El móvil de %s no abrió la página. Escanea el QR.", "Il telefono di %s non ha aperto la pagina. Scansiona il QR.", "De telefoon van %s opende de pagina niet. Scan de QR-code.", "Telefon (%s) nie otworzył strony. Zeskanuj kod QR.",
    "%s adlı kişinin telefonu sayfayı açmadı. QR kodu okutun.", "O telemóvel de %s não abriu a página. Leia o QR.", "Telefonen för %s öppnade inte sidan. Skanna QR-koden.", "Telefonen hos %s åbnede ikke siden. Scan QR-koden.", "Telefonen til %s åpnet ikke siden. Skann QR-koden.",
    "Telefon (%s) stránku neotevřel. Naskenujte QR kód.", "Telefón (%s) stránku neotvoril. Naskenujte QR kód.", "Telefon (%s) ni odprl strani. Skenirajte kodo QR.", "%s telefonja nem nyitotta meg az oldalt. Olvasd be a QR-kódot.", "%s telefonas neatidarė puslapio. Nuskaitykite QR kodą.",
    "Telefon (%s) nije otvorio stranicu. Skenirajte QR kod.", "Telefon (%s) nije otvorio stranicu. Skenirajte QR kod.", "Телефонът на %s не отвори страницата. Сканирайте QR кода.", "Το κινητό (%s) δεν άνοιξε τη σελίδα. Σαρώστε το QR.", "Ponsel %s tidak membuka halaman. Pindai QR.",
    "Điện thoại của %s không mở trang. Hãy quét mã QR.", "%s さんのスマホでページが開きませんでした。QR を読み取ってください。", "%s 的手机未打开页面。请扫描二维码。", "%s 的手機未開啟頁面。請掃描 QR 碼。", "لم يفتح هاتف %s الصفحة. امسح رمز QR."],
  "O celular não abriu a página. Leia o QR.": [
    "The phone didn't open the page. Scan the QR.", "Telefonul nu a deschis pagina. Scanează codul QR.", "Телефон не відкрив сторінку. Скануйте QR.", "Телефон не открыл страницу. Отсканируйте QR.", "Le téléphone n'a pas ouvert la page. Scannez le QR.",
    "Das Handy hat die Seite nicht geöffnet. Scanne den QR-Code.", "El móvil no abrió la página. Escanea el QR.", "Il telefono non ha aperto la pagina. Scansiona il QR.", "De telefoon opende de pagina niet. Scan de QR-code.", "Telefon nie otworzył strony. Zeskanuj kod QR.",
    "Telefon sayfayı açmadı. QR kodu okutun.", "O telemóvel não abriu a página. Leia o QR.", "Telefonen öppnade inte sidan. Skanna QR-koden.", "Telefonen åbnede ikke siden. Scan QR-koden.", "Telefonen åpnet ikke siden. Skann QR-koden.",
    "Telefon stránku neotevřel. Naskenujte QR kód.", "Telefón stránku neotvoril. Naskenujte QR kód.", "Telefon ni odprl strani. Skenirajte kodo QR.", "A telefon nem nyitotta meg az oldalt. Olvasd be a QR-kódot.", "Telefonas neatidarė puslapio. Nuskaitykite QR kodą.",
    "Telefon nije otvorio stranicu. Skenirajte QR kod.", "Telefon nije otvorio stranicu. Skenirajte QR kod.", "Телефонът не отвори страницата. Сканирайте QR кода.", "Το κινητό δεν άνοιξε τη σελίδα. Σαρώστε το QR.", "Ponsel tidak membuka halaman. Pindai QR.",
    "Điện thoại không mở trang. Hãy quét mã QR.", "スマホでページが開きませんでした。QR を読み取ってください。", "手机未打开页面。请扫描二维码。", "手機未開啟頁面。請掃描 QR 碼。", "لم يفتح الهاتف الصفحة. امسح رمز QR."],
  "O código venceu. Gere um novo.": [
    "The code expired. Generate a new one.", "Codul a expirat. Generează unul nou.", "Код протерміновано. Створіть новий.", "Срок действия кода истёк. Создайте новый.", "Le code a expiré. Générez-en un nouveau.",
    "Der Code ist abgelaufen. Erzeuge einen neuen.", "El código caducó. Genera uno nuevo.", "Il codice è scaduto. Generane uno nuovo.", "De code is verlopen. Maak een nieuwe.", "Kod wygasł. Wygeneruj nowy.",
    "Kodun süresi doldu. Yeni bir kod oluşturun.", "O código expirou. Gere um novo.", "Koden har gått ut. Skapa en ny.", "Koden er udløbet. Opret en ny.", "Koden er utløpt. Lag en ny.",
    "Platnost kódu vypršela. Vygenerujte nový.", "Platnosť kódu vypršala. Vygenerujte nový.", "Koda je potekla. Ustvarite novo.", "A kód lejárt. Hozz létre újat.", "Kodo galiojimas baigėsi. Sukurkite naują.",
    "Kod je istekao. Generišite novi.", "Kod je istekao. Generišite novi.", "Кодът изтече. Генерирайте нов.", "Ο κωδικός έληξε. Δημιουργήστε νέο.", "Kode kedaluwarsa. Buat yang baru.",
    "Mã đã hết hạn. Hãy tạo mã mới.", "コードの有効期限が切れました。新しいコードを生成してください。", "代码已过期。请生成新代码。", "代碼已過期。請產生新代碼。", "انتهت صلاحية الرمز. أنشئ رمزًا جديدًا."],
  "Ordem alterada": [
    "Order changed", "Ordine modificată", "Порядок змінено", "Порядок изменён", "Ordre modifié",
    "Reihenfolge geändert", "Orden cambiado", "Ordine modificato", "Volgorde gewijzigd", "Zmieniono kolejność",
    "Sıra değiştirildi", "Ordem alterada", "Ordning ändrad", "Rækkefølge ændret", "Rekkefølge endret",
    "Pořadí změněno", "Poradie zmenené", "Vrstni red spremenjen", "Sorrend módosítva", "Tvarka pakeista",
    "Redoslijed promijenjen", "Redosled promenjen", "Редът е променен", "Η σειρά άλλαξε", "Urutan diubah",
    "Đã đổi thứ tự", "順番を変更", "顺序已更改", "順序已變更", "تم تغيير الترتيب"],
  "PEDE PIN": [
    "PIN REQUIRED", "NECESITĂ PIN", "ПОТРІБЕН PIN", "НУЖЕН PIN", "CODE PIN REQUIS",
    "PIN ERFORDERLICH", "PIDE PIN", "RICHIEDE PIN", "PINCODE VEREIST", "WYMAGA PIN",
    "PIN GEREKLİ", "PEDE PIN", "KRÄVER PIN", "KRÆVER PIN", "KREVER PIN",
    "VYŽADUJE PIN", "VYŽADUJE PIN", "ZAHTEVA PIN", "PIN SZÜKSÉGES", "REIKIA PIN",
    "TRAŽI PIN", "TRAŽI PIN", "ИЗИСКВА ПИН", "ΑΠΑΙΤΕΙ PIN", "PERLU PIN",
    "CẦN PIN", "PIN が必要", "需要 PIN", "需要 PIN", "يتطلب PIN"],
  "Perfil Kids": PERFIL_KIDS,
  "Perfil Kids · Catálogo": [p + " · " + c for p, c in zip(PERFIL_KIDS, CAT)],
  "Peça a um responsável para liberar títulos no Controle parental.": [
    "Ask a parent or guardian to allow titles in Parental controls.", "Roagă un părinte să permită titluri din Controlul parental.", "Попросіть дорослого дозволити назви в Батьківському контролі.", "Попросите взрослого разрешить названия в Родительском контроле.", "Demandez à un adulte d'autoriser des titres dans le Contrôle parental.",
    "Bitte einen Erwachsenen, in der Kindersicherung Titel freizugeben.", "Pide a un adulto que permita títulos en el Control parental.", "Chiedi a un adulto di consentire titoli nel Controllo genitori.", "Vraag een ouder om titels toe te staan in Ouderlijk toezicht.", "Poproś opiekuna o zezwolenie na tytuły w Kontroli rodzicielskiej.",
    "Bir yetişkinden Ebeveyn denetiminde içeriklere izin vermesini isteyin.", "Peça a um adulto para permitir títulos no Controlo parental.", "Be en vuxen att tillåta titlar i Föräldrakontroll.", "Bed en voksen om at tillade titler i Forældrekontrol.", "Be en voksen om å tillate titler i Foreldrekontroll.",
    "Požádejte dospělého o povolení titulů v Rodičovské kontrole.", "Požiadajte dospelého o povolenie titulov v Rodičovskej kontrole.", "Prosite odraslega, naj dovoli naslove v Starševskem nadzoru.", "Kérj meg egy felnőttet, hogy engedélyezzen címeket a Szülői felügyeletben.", "Paprašykite suaugusiojo leisti pavadinimus Tėvų kontrolėje.",
    "Zamolite odraslu osobu da dozvoli naslove u Roditeljskom nadzoru.", "Zamolite odraslu osobu da dozvoli naslove u Roditeljskom nadzoru.", "Помолете възрастен да разреши заглавия в Родителски контрол.", "Ζητήστε από έναν γονέα να επιτρέψει τίτλους στον Γονικό έλεγχο.", "Minta orang tua untuk mengizinkan judul di Kontrol orang tua.",
    "Hãy nhờ phụ huynh cho phép nội dung trong Kiểm soát của phụ huynh.", "保護者に、ペアレンタルコントロールで作品を許可してもらってください。", "请让家长在家长控制中允许内容。", "請家長在家長監護中允許內容。", "اطلب من أحد الوالدين السماح بالعناوين في الرقابة الأبوية."],
  "Renomeie, oculte e reordene canais no celular. As mudanças voltam para a TV para você revisar.": [
    "Rename, hide and reorder channels on your phone. The changes come back to the TV for you to review.", "Redenumește, ascunde și reordonează canalele pe telefon. Modificările revin pe TV pentru verificare.", "Перейменовуйте, приховуйте та впорядковуйте канали на телефоні. Зміни повернуться на ТВ для перевірки.", "Переименовывайте, скрывайте и упорядочивайте каналы на телефоне. Изменения вернутся на ТВ для проверки.", "Renommez, masquez et réorganisez les chaînes sur le téléphone. Les changements reviennent sur la TV pour que vous les vérifiiez.",
    "Benenne Sender auf dem Handy um, blende sie aus und sortiere sie neu. Die Änderungen kommen zur Prüfung zurück auf den Fernseher.", "Renombra, oculta y reordena canales en el móvil. Los cambios vuelven a la TV para que los revises.", "Rinomina, nascondi e riordina i canali sul telefono. Le modifiche tornano sulla TV per la revisione.", "Hernoem, verberg en orden zenders op je telefoon. De wijzigingen komen terug naar de tv om te controleren.", "Zmieniaj nazwy, ukrywaj i porządkuj kanały na telefonie. Zmiany wrócą na TV do sprawdzenia.",
    "Kanalları telefonda yeniden adlandırın, gizleyin ve sıralayın. Değişiklikler incelemeniz için TV'ye döner.", "Renomeie, oculte e reordene canais no telemóvel. As alterações voltam à TV para as rever.", "Byt namn på, dölj och ordna om kanaler i telefonen. Ändringarna kommer tillbaka till tv:n för granskning.", "Omdøb, skjul og omarranger kanaler på telefonen. Ændringerne kommer tilbage til tv'et, så du kan gennemse dem.", "Gi nytt navn, skjul og endre rekkefølgen på kanaler på telefonen. Endringene kommer tilbake til TV-en så du kan se over dem.",
    "Přejmenujte, skryjte a přeuspořádejte kanály v telefonu. Změny se vrátí do TV ke kontrole.", "Premenujte, skryte a preusporiadajte kanály v telefóne. Zmeny sa vrátia do TV na kontrolu.", "Na telefonu preimenujte, skrijte in prerazporedite kanale. Spremembe se vrnejo na TV v pregled.", "Nevezd át, rejtsd el és rendezd át a csatornákat a telefonon. A módosítások ellenőrzésre visszakerülnek a TV-re.", "Telefone pervadinkite, paslėpkite ir pertvarkykite kanalus. Pakeitimai grįš į TV peržiūrai.",
    "Preimenujte, sakrijte i preuredite kanale na telefonu. Promjene se vraćaju na TV na pregled.", "Preimenujte, sakrijte i preuredite kanale na telefonu. Promene se vraćaju na TV na pregled.", "Преименувайте, скривайте и пренареждайте каналите на телефона. Промените се връщат на телевизора за преглед.", "Μετονομάστε, κρύψτε και αναδιατάξτε κανάλια στο κινητό. Οι αλλαγές επιστρέφουν στην TV για έλεγχο.", "Ganti nama, sembunyikan, dan urutkan ulang saluran di ponsel. Perubahan kembali ke TV untuk Anda tinjau.",
    "Đổi tên, ẩn và sắp xếp lại kênh trên điện thoại. Thay đổi sẽ quay về TV để bạn xem lại.", "スマホでチャンネルの名前変更、非表示、並べ替えができます。変更は確認のためテレビに戻ります。", "在手机上重命名、隐藏和重新排序频道。更改会返回电视供你检查。", "在手機上重新命名、隱藏和重新排序頻道。變更會回到電視供你檢查。", "أعد تسمية القنوات وأخفها وأعد ترتيبها على الهاتف. تعود التغييرات إلى التلفاز لمراجعتها."],
  "Revisar alterações": [
    "Review changes", "Verifică modificările", "Переглянути зміни", "Проверить изменения", "Vérifier les changements",
    "Änderungen prüfen", "Revisar cambios", "Rivedi le modifiche", "Wijzigingen bekijken", "Przejrzyj zmiany",
    "Değişiklikleri incele", "Rever alterações", "Granska ändringar", "Gennemse ændringer", "Se over endringer",
    "Zkontrolovat změny", "Skontrolovať zmeny", "Preglej spremembe", "Módosítások áttekintése", "Peržiūrėti pakeitimus",
    "Pregledaj promjene", "Pregledaj promene", "Преглед на промените", "Έλεγχος αλλαγών", "Tinjau perubahan",
    "Xem lại thay đổi", "変更を確認", "检查更改", "檢查變更", "مراجعة التغييرات"],
  "SDR": L("SDR"),
  "Temporada %d · Episódios": [
    "Season %d · Episodes", "Sezonul %d · Episoade", "Сезон %d · Епізоди", "Сезон %d · Эпизоды", "Saison %d · Épisodes",
    "Staffel %d · Folgen", "Temporada %d · Episodios", "Stagione %d · Episodi", "Seizoen %d · Afleveringen", "Sezon %d · Odcinki",
    "Sezon %d · Bölümler", "Temporada %d · Episódios", "Säsong %d · Avsnitt", "Sæson %d · Afsnit", "Sesong %d · Episoder",
    "Série %d · Epizody", "Séria %d · Epizódy", "Sezona %d · Epizode", "%d. évad · Epizódok", "%d sezonas · Serijos",
    "Sezona %d · Epizode", "Sezona %d · Epizode", "Сезон %d · Епизоди", "Σεζόν %d · Επεισόδια", "Musim %d · Episode",
    "Mùa %d · Các tập", "シーズン %d · エピソード", "第 %d 季 · 剧集", "第 %d 季 · 劇集", "الموسم %d · الحلقات"],
  "Tente outro nome ou limpe a busca.": [
    "Try another name or clear the search.", "Încearcă alt nume sau șterge căutarea.", "Спробуйте іншу назву або очистьте пошук.", "Попробуйте другое название или очистите поиск.", "Essayez un autre nom ou effacez la recherche.",
    "Versuche einen anderen Namen oder lösche die Suche.", "Prueba otro nombre o borra la búsqueda.", "Prova un altro nome o cancella la ricerca.", "Probeer een andere naam of wis de zoekopdracht.", "Spróbuj innej nazwy lub wyczyść wyszukiwanie.",
    "Başka bir ad deneyin veya aramayı temizleyin.", "Experimente outro nome ou limpe a pesquisa.", "Prova ett annat namn eller rensa sökningen.", "Prøv et andet navn, eller ryd søgningen.", "Prøv et annet navn eller tøm søket.",
    "Zkuste jiný název nebo vymažte hledání.", "Skúste iný názov alebo vymažte hľadanie.", "Poskusite z drugim imenom ali počistite iskanje.", "Próbálj másik nevet, vagy töröld a keresést.", "Pabandykite kitą pavadinimą arba išvalykite paiešką.",
    "Pokušajte drugi naziv ili očistite pretragu.", "Pokušajte drugi naziv ili očistite pretragu.", "Опитайте друго име или изчистете търсенето.", "Δοκιμάστε άλλο όνομα ή καθαρίστε την αναζήτηση.", "Coba nama lain atau hapus pencarian.",
    "Thử tên khác hoặc xóa tìm kiếm.", "別の名前を試すか、検索をクリアしてください。", "试试其他名称或清除搜索。", "試試其他名稱或清除搜尋。", "جرّب اسمًا آخر أو امسح البحث."],
  "Todas as categorias (%s)": [
    "All categories (%s)", "Toate categoriile (%s)", "Усі категорії (%s)", "Все категории (%s)", "Toutes les catégories (%s)",
    "Alle Kategorien (%s)", "Todas las categorías (%s)", "Tutte le categorie (%s)", "Alle categorieën (%s)", "Wszystkie kategorie (%s)",
    "Tüm kategoriler (%s)", "Todas as categorias (%s)", "Alla kategorier (%s)", "Alle kategorier (%s)", "Alle kategorier (%s)",
    "Všechny kategorie (%s)", "Všetky kategórie (%s)", "Vse kategorije (%s)", "Minden kategória (%s)", "Visos kategorijos (%s)",
    "Sve kategorije (%s)", "Sve kategorije (%s)", "Всички категории (%s)", "Όλες οι κατηγορίες (%s)", "Semua kategori (%s)",
    "Tất cả danh mục (%s)", "すべてのカテゴリ (%s)", "所有类别 (%s)", "所有類別 (%s)", "كل الفئات (%s)"],
  "Verifique a conexão e tente de novo.": [
    "Check the connection and try again.", "Verifică conexiunea și încearcă din nou.", "Перевірте з'єднання та спробуйте ще раз.", "Проверьте подключение и попробуйте снова.", "Vérifiez la connexion et réessayez.",
    "Prüfe die Verbindung und versuche es erneut.", "Comprueba la conexión e inténtalo de nuevo.", "Controlla la connessione e riprova.", "Controleer de verbinding en probeer het opnieuw.", "Sprawdź połączenie i spróbuj ponownie.",
    "Bağlantıyı kontrol edip yeniden deneyin.", "Verifique a ligação e tente de novo.", "Kontrollera anslutningen och försök igen.", "Tjek forbindelsen, og prøv igen.", "Sjekk tilkoblingen og prøv igjen.",
    "Zkontrolujte připojení a zkuste to znovu.", "Skontrolujte pripojenie a skúste to znova.", "Preverite povezavo in poskusite znova.", "Ellenőrizd a kapcsolatot, és próbáld újra.", "Patikrinkite ryšį ir bandykite dar kartą.",
    "Provjerite vezu i pokušajte ponovo.", "Proverite vezu i pokušajte ponovo.", "Проверете връзката и опитайте отново.", "Ελέγξτε τη σύνδεση και δοκιμάστε ξανά.", "Periksa koneksi lalu coba lagi.",
    "Kiểm tra kết nối và thử lại.", "接続を確認してもう一度お試しください。", "请检查连接后重试。", "請檢查連線後重試。", "تحقق من الاتصال وحاول مرة أخرى."],
  "faltam %dh": [
    "%dh left", "mai sunt %dh", "залишилось %d год", "осталось %d ч", "%d h restantes",
    "noch %d Std.", "quedan %d h", "mancano %d h", "nog %d u", "zostało %d godz.",
    "%d sa kaldı", "faltam %dh", "%d tim kvar", "%d t tilbage", "%d t igjen",
    "zbývá %d h", "zostáva %d h", "še %d h", "még %d ó", "liko %d val.",
    "preostalo %d h", "preostalo %d h", "остават %d ч", "απομένουν %d ώ", "sisa %d j",
    "còn %d giờ", "残り %d時間", "剩余 %d小时", "剩餘 %d小時", "متبقٍ %d س"],
  "faltam %dh %d min": [
    "%dh %dmin left", "mai sunt %dh %d min", "залишилось %d год %d хв", "осталось %d ч %d мин", "%d h %d min restantes",
    "noch %d Std. %d Min.", "quedan %d h %d min", "mancano %d h %d min", "nog %d u %d min", "zostało %d godz. %d min",
    "%d sa %d dk kaldı", "faltam %dh %d min", "%d tim %d min kvar", "%d t %d min tilbage", "%d t %d min igjen",
    "zbývá %d h %d min", "zostáva %d h %d min", "še %d h %d min", "még %d ó %d p", "liko %d val. %d min.",
    "preostalo %d h %d min", "preostalo %d h %d min", "остават %d ч %d мин", "απομένουν %d ώ %d λ", "sisa %d j %d mnt",
    "còn %d giờ %d phút", "残り %d時間%d分", "剩余 %d小时%d分", "剩餘 %d小時%d分", "متبقٍ %d س %d د"],
}
def esc(s):
    return s.replace("\\", "\\\\").replace('"', '\\"')

PAT = re.compile(r'^\s*(?:\{\s*|T\(\s*)"((?:[^"\\]|\\.)*)"')

def inserir(caminho, chave, valor, irma):
    linhas = caminho.read_text(encoding="utf-8").splitlines(keepends=True)
    nova = ('  T("%s", "%s"),\n' if irma else '  { "%s", "%s" },\n') % (esc(chave), esc(valor))
    alvo = chave.encode("utf-8")   # a ordem da tabela e a do strcmp: bytes
    for i, ln in enumerate(linhas):
        m = PAT.match(ln)
        if not m:
            continue
        k = m.group(1).replace('\\"', '"').replace("\\\\", "\\").encode("utf-8")
        if k == alvo:
            return
        if k > alvo:
            linhas.insert(i, nova)
            caminho.write_text("".join(linhas), encoding="utf-8")
            return
    sys.exit("sem ponto de insercao para %r em %s" % (chave, caminho.name))

for chave, trads in NOVAS.items():
    assert len(trads) == len(IDIOMAS), chave
    for cod, valor in zip(IDIOMAS, trads):
        if cod == "en":
            inserir(SRC / "idioma_tab.h", chave, valor, False)
        else:
            inserir(SRC / ("idioma_%s.h" % cod), chave, valor, True)
print("ok: %d chaves" % len(NOVAS))
