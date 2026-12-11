#!/usr/bin/env python3
# Fluxo 05 · Lote 1 (Guia em dock): insere as chaves novas em idioma_tab.h e
# nas 29 irmas, cada uma na posicao da ordem strcmp. Idempotente.
# Uso: python3 tools/fluxo05_lote1_i18n.py
import pathlib, re, sys

SRC = pathlib.Path(__file__).resolve().parent.parent / "src"
IDIOMAS = ("en", "ro", "uk", "ru", "fr", "de", "es", "it", "nl", "pl", "tr", "ptpt", "sv",
           "da", "no", "cs", "sk", "sl", "hu", "lt", "bs", "sr", "bg", "el", "id",
           "vi", "ja", "zhcn", "zhtw", "ar")

# Cada lista segue a ordem de IDIOMAS.
NOVAS = {
  " · A seguir · %s · %s": [
    " · Up next · %s · %s", " · Urmează · %s · %s", " · Далі · %s · %s", " · Далее · %s · %s", " · Ensuite · %s · %s",
    " · Als Nächstes · %s · %s", " · A continuación · %s · %s", " · A seguire · %s · %s", " · Hierna · %s · %s", " · Następnie · %s · %s",
    " · Sıradaki · %s · %s", " · A seguir · %s · %s", " · Härnäst · %s · %s", " · Næste · %s · %s", " · Neste · %s · %s",
    " · Následuje · %s · %s", " · Nasleduje · %s · %s", " · Sledi · %s · %s", " · Következik · %s · %s", " · Toliau · %s · %s",
    " · Slijedi · %s · %s", " · Sledi · %s · %s", " · Следва · %s · %s", " · Επόμενο · %s · %s", " · Berikutnya · %s · %s",
    " · Tiếp theo · %s · %s", " · 次は · %s · %s", " · 接下来 · %s · %s", " · 接下來 · %s · %s", " · التالي · %s · %s"],
  "%d agendadas · %d salvas": [
    "%d scheduled · %d saved", "%d programate · %d salvate", "%d заплановано · %d збережено", "%d запланировано · %d сохранено", "%d programmés · %d enregistrés",
    "%d geplant · %d gespeichert", "%d programadas · %d guardadas", "%d programmate · %d salvate", "%d gepland · %d opgeslagen", "%d zaplanowane · %d zapisane",
    "%d planlandı · %d kaydedildi", "%d agendadas · %d guardadas", "%d schemalagda · %d sparade", "%d planlagt · %d gemt", "%d planlagt · %d lagret",
    "%d naplánováno · %d uloženo", "%d naplánované · %d uložené", "%d načrtovanih · %d shranjenih", "%d ütemezve · %d mentve", "%d suplanuota · %d išsaugota",
    "%d zakazano · %d sačuvano", "%d zakazano · %d sačuvano", "%d насрочени · %d запазени", "%d προγραμματισμένες · %d αποθηκευμένες", "%d terjadwal · %d tersimpan",
    "%d đã lên lịch · %d đã lưu", "予約 %d 件 · 保存 %d 件", "已预约 %d · 已保存 %d", "已預約 %d · 已儲存 %d", "%d مجدولة · %d محفوظة"],
  "%s canal": [
    "%s channel", "%s canal", "%s канал", "%s канал", "%s chaîne",
    "%s Sender", "%s canal", "%s canale", "%s zender", "%s kanał",
    "%s kanal", "%s canal", "%s kanal", "%s kanal", "%s kanal",
    "%s kanál", "%s kanál", "%s kanal", "%s csatorna", "%s kanalas",
    "%s kanal", "%s kanal", "%s канал", "%s κανάλι", "%s saluran",
    "%s kênh", "%s チャンネル", "%s 个频道", "%s 個頻道", "%s قناة"],
  "%s canais": [
    "%s channels", "%s canale", "%s каналів", "%s каналов", "%s chaînes",
    "%s Sender", "%s canales", "%s canali", "%s zenders", "%s kanałów",
    "%s kanal", "%s canais", "%s kanaler", "%s kanaler", "%s kanaler",
    "%s kanálů", "%s kanálov", "%s kanalov", "%s csatorna", "%s kanalai",
    "%s kanala", "%s kanala", "%s канала", "%s κανάλια", "%s saluran",
    "%s kênh", "%s チャンネル", "%s 个频道", "%s 個頻道", "%s قنوات"],
  "%s canais · sincronizado há %ld min": [
    "%s channels · synced %ld min ago", "%s canale · sincronizat acum %ld min", "%s каналів · синхронізовано %ld хв тому", "%s каналов · синхронизировано %ld мин назад", "%s chaînes · synchronisé il y a %ld min",
    "%s Sender · vor %ld Min. synchronisiert", "%s canales · sincronizado hace %ld min", "%s canali · sincronizzato %ld min fa", "%s zenders · %ld min geleden gesynchroniseerd", "%s kanałów · zsynchronizowano %ld min temu",
    "%s kanal · %ld dk önce eşitlendi", "%s canais · sincronizado há %ld min", "%s kanaler · synkad för %ld min sedan", "%s kanaler · synkroniseret for %ld min siden", "%s kanaler · synkronisert for %ld min siden",
    "%s kanálů · synchronizováno před %ld min", "%s kanálov · synchronizované pred %ld min", "%s kanalov · sinhronizirano pred %ld min", "%s csatorna · %ld perce szinkronizálva", "%s kanalai · sinchronizuota prieš %ld min",
    "%s kanala · sinhronizirano prije %ld min", "%s kanala · sinhronizovano pre %ld min", "%s канала · синхронизирано преди %ld мин", "%s κανάλια · συγχρονίστηκε πριν %ld λεπ.", "%s saluran · disinkronkan %ld mnt lalu",
    "%s kênh · đồng bộ %ld phút trước", "%s チャンネル · %ld 分前に同期", "%s 个频道 · %ld 分钟前同步", "%s 個頻道 · %ld 分鐘前同步", "%s قنوات · مزامنة قبل %ld د"],
  "%s de %s com guia · %s": [
    "%s of %s with guide · %s", "%s din %s cu ghid · %s", "%s з %s з програмою · %s", "%s из %s с программой · %s", "%s sur %s avec guide · %s",
    "%s von %s mit Programm · %s", "%s de %s con guía · %s", "%s su %s con guida · %s", "%s van %s met gids · %s", "%s z %s z programem · %s",
    "%s / %s rehberli · %s", "%s de %s com guia · %s", "%s av %s med guide · %s", "%s af %s med guide · %s", "%s av %s med guide · %s",
    "%s z %s s programem · %s", "%s z %s s programom · %s", "%s od %s z vodnikom · %s", "%s / %s műsorral · %s", "%s iš %s su gidu · %s",
    "%s od %s s vodičem · %s", "%s od %s sa vodičem · %s", "%s от %s с програма · %s", "%s από %s με οδηγό · %s", "%s dari %s dengan panduan · %s",
    "%s/%s có lịch · %s", "%s / %s 件に番組表 · %s", "%s/%s 有节目单 · %s", "%s/%s 有節目表 · %s", "%s من %s مع دليل · %s"],
  "%s · %s – %s · ao vivo": [
    "%s · %s – %s · live", "%s · %s – %s · în direct", "%s · %s – %s · наживо", "%s · %s – %s · в эфире", "%s · %s – %s · en direct",
    "%s · %s – %s · live", "%s · %s – %s · en vivo", "%s · %s – %s · in diretta", "%s · %s – %s · live", "%s · %s – %s · na żywo",
    "%s · %s – %s · canlı", "%s · %s – %s · em direto", "%s · %s – %s · live", "%s · %s – %s · live", "%s · %s – %s · direkte",
    "%s · %s – %s · živě", "%s · %s – %s · naživo", "%s · %s – %s · v živo", "%s · %s – %s · élő", "%s · %s – %s · tiesiogiai",
    "%s · %s – %s · uživo", "%s · %s – %s · uživo", "%s · %s – %s · на живо", "%s · %s – %s · ζωντανά", "%s · %s – %s · langsung",
    "%s · %s – %s · trực tiếp", "%s · %s – %s · 放送中", "%s · %s – %s · 直播", "%s · %s – %s · 直播", "%s · %s – %s · مباشر"],
  "%s · até %s": [
    "%s · until %s", "%s · până la %s", "%s · до %s", "%s · до %s", "%s · jusqu'à %s",
    "%s · bis %s", "%s · hasta %s", "%s · fino alle %s", "%s · tot %s", "%s · do %s",
    "%s · %s'e kadar", "%s · até %s", "%s · till %s", "%s · til %s", "%s · til %s",
    "%s · do %s", "%s · do %s", "%s · do %s", "%s · %s-ig", "%s · iki %s",
    "%s · do %s", "%s · do %s", "%s · до %s", "%s · έως %s", "%s · sampai %s",
    "%s · đến %s", "%s · %s まで", "%s · 至 %s", "%s · 至 %s", "%s · حتى %s"],
  "%s · canal %d": [
    "%s · channel %d", "%s · canalul %d", "%s · канал %d", "%s · канал %d", "%s · chaîne %d",
    "%s · Sender %d", "%s · canal %d", "%s · canale %d", "%s · zender %d", "%s · kanał %d",
    "%s · kanal %d", "%s · canal %d", "%s · kanal %d", "%s · kanal %d", "%s · kanal %d",
    "%s · kanál %d", "%s · kanál %d", "%s · kanal %d", "%s · %d. csatorna", "%s · kanalas %d",
    "%s · kanal %d", "%s · kanal %d", "%s · канал %d", "%s · κανάλι %d", "%s · saluran %d",
    "%s · kênh %d", "%s · チャンネル %d", "%s · 频道 %d", "%s · 頻道 %d", "%s · القناة %d"],
  "%s · canal %d. Escolha de onde vem a programação deste canal.": [
    "%s · channel %d. Choose where this channel's schedule comes from.", "%s · canalul %d. Alege de unde vine programul acestui canal.", "%s · канал %d. Виберіть, звідки береться програма цього каналу.", "%s · канал %d. Выберите, откуда берётся программа этого канала.", "%s · chaîne %d. Choisissez d'où vient le programme de cette chaîne.",
    "%s · Sender %d. Wählen Sie, woher das Programm dieses Senders kommt.", "%s · canal %d. Elige de dónde viene la programación de este canal.", "%s · canale %d. Scegli da dove arriva la programmazione di questo canale.", "%s · zender %d. Kies waar de programmering van deze zender vandaan komt.", "%s · kanał %d. Wybierz, skąd pochodzi program tego kanału.",
    "%s · kanal %d. Bu kanalın yayın akışının nereden geleceğini seçin.", "%s · canal %d. Escolha de onde vem a programação deste canal.", "%s · kanal %d. Välj var kanalens tablå hämtas från.", "%s · kanal %d. Vælg, hvor kanalens program kommer fra.", "%s · kanal %d. Velg hvor kanalens program kommer fra.",
    "%s · kanál %d. Vyberte, odkud se bere program tohoto kanálu.", "%s · kanál %d. Vyberte, odkiaľ sa berie program tohto kanála.", "%s · kanal %d. Izberite, od kod prihaja spored tega kanala.", "%s · %d. csatorna. Válaszd ki, honnan jöjjön a csatorna műsora.", "%s · kanalas %d. Pasirinkite, iš kur imama šio kanalo programa.",
    "%s · kanal %d. Odaberite odakle dolazi raspored ovog kanala.", "%s · kanal %d. Izaberite odakle dolazi raspored ovog kanala.", "%s · канал %d. Изберете откъде идва програмата на този канал.", "%s · κανάλι %d. Επιλέξτε από πού έρχεται το πρόγραμμα αυτού του καναλιού.", "%s · saluran %d. Pilih asal jadwal saluran ini.",
    "%s · kênh %d. Chọn nguồn lịch phát của kênh này.", "%s · チャンネル %d。このチャンネルの番組表の取得元を選びます。", "%s · 频道 %d。选择该频道节目单的来源。", "%s · 頻道 %d。選擇此頻道節目表的來源。", "%s · القناة %d. اختر مصدر جدول هذه القناة."],
  "%s · trocar a fonte da programação": [
    "%s · change schedule source", "%s · schimbă sursa programului", "%s · змінити джерело програми", "%s · сменить источник программы", "%s · changer la source du programme",
    "%s · Programmquelle ändern", "%s · cambiar la fuente de la programación", "%s · cambia la fonte della programmazione", "%s · bron van programmering wijzigen", "%s · zmień źródło programu",
    "%s · yayın akışı kaynağını değiştir", "%s · mudar a fonte da programação", "%s · byt tablåkälla", "%s · skift programkilde", "%s · bytt programkilde",
    "%s · změnit zdroj programu", "%s · zmeniť zdroj programu", "%s · zamenjaj vir sporeda", "%s · műsorforrás módosítása", "%s · keisti programos šaltinį",
    "%s · promijeni izvor rasporeda", "%s · promeni izvor rasporeda", "%s · смяна на източника на програмата", "%s · αλλαγή πηγής προγράμματος", "%s · ganti sumber jadwal",
    "%s · đổi nguồn lịch phát", "%s · 番組表の取得元を変更", "%s · 更改节目单来源", "%s · 變更節目表來源", "%s · تغيير مصدر الجدول"],
  "%s – %s · começa em %ld min": [
    "%s – %s · starts in %ld min", "%s – %s · începe în %ld min", "%s – %s · почнеться за %ld хв", "%s – %s · начнётся через %ld мин", "%s – %s · commence dans %ld min",
    "%s – %s · beginnt in %ld Min.", "%s – %s · empieza en %ld min", "%s – %s · inizia tra %ld min", "%s – %s · begint over %ld min", "%s – %s · zaczyna się za %ld min",
    "%s – %s · %ld dk sonra başlıyor", "%s – %s · começa dentro de %ld min", "%s – %s · börjar om %ld min", "%s – %s · starter om %ld min", "%s – %s · starter om %ld min",
    "%s – %s · začíná za %ld min", "%s – %s · začína o %ld min", "%s – %s · začne se čez %ld min", "%s – %s · %ld perc múlva kezdődik", "%s – %s · prasideda po %ld min",
    "%s – %s · počinje za %ld min", "%s – %s · počinje za %ld min", "%s – %s · започва след %ld мин", "%s – %s · ξεκινά σε %ld λεπ.", "%s – %s · mulai dalam %ld mnt",
    "%s – %s · bắt đầu sau %ld phút", "%s – %s · あと %ld 分で開始", "%s – %s · %ld 分钟后开始", "%s – %s · %ld 分鐘後開始", "%s – %s · يبدأ بعد %ld د"],
  "2 horas antes": [
    "2 hours back", "Acum 2 ore", "2 години тому", "2 часа назад", "2 heures avant",
    "2 Stunden zurück", "2 horas atrás", "2 ore prima", "2 uur terug", "2 godziny wstecz",
    "2 saat geri", "2 horas antes", "2 timmar bakåt", "2 timer tilbage", "2 timer tilbake",
    "2 hodiny zpět", "2 hodiny späť", "2 uri nazaj", "2 órával korábban", "2 val. atgal",
    "2 sata unazad", "2 sata unazad", "2 часа назад", "2 ώρες πίσω", "2 jam sebelumnya",
    "2 giờ trước", "2 時間前まで", "前 2 小时", "前 2 小時", "قبل ساعتين"],
  "A seguir · %s": [
    "Up next · %s", "Urmează · %s", "Далі · %s", "Далее · %s", "Ensuite · %s",
    "Als Nächstes · %s", "A continuación · %s", "A seguire · %s", "Hierna · %s", "Następnie · %s",
    "Sıradaki · %s", "A seguir · %s", "Härnäst · %s", "Næste · %s", "Neste · %s",
    "Následuje · %s", "Nasleduje · %s", "Sledi · %s", "Következik · %s", "Toliau · %s",
    "Slijedi · %s", "Sledi · %s", "Следва · %s", "Επόμενο · %s", "Berikutnya · %s",
    "Tiếp theo · %s", "次は · %s", "接下来 · %s", "接下來 · %s", "التالي · %s"],
  "A seguir · %s · %s": [
    "Up next · %s · %s", "Urmează · %s · %s", "Далі · %s · %s", "Далее · %s · %s", "Ensuite · %s · %s",
    "Als Nächstes · %s · %s", "A continuación · %s · %s", "A seguire · %s · %s", "Hierna · %s · %s", "Następnie · %s · %s",
    "Sıradaki · %s · %s", "A seguir · %s · %s", "Härnäst · %s · %s", "Næste · %s · %s", "Neste · %s · %s",
    "Následuje · %s · %s", "Nasleduje · %s · %s", "Sledi · %s · %s", "Következik · %s · %s", "Toliau · %s · %s",
    "Slijedi · %s · %s", "Sledi · %s · %s", "Следва · %s · %s", "Επόμενο · %s · %s", "Berikutnya · %s · %s",
    "Tiếp theo · %s · %s", "次は · %s · %s", "接下来 · %s · %s", "接下來 · %s · %s", "التالي · %s · %s"],
  "Agora %s": [
    "Now %s", "Acum %s", "Зараз %s", "Сейчас %s", "Maintenant %s",
    "Jetzt %s", "Ahora %s", "Ora %s", "Nu %s", "Teraz %s",
    "Şimdi %s", "Agora %s", "Nu %s", "Nu %s", "Nå %s",
    "Teď %s", "Teraz %s", "Zdaj %s", "Most %s", "Dabar %s",
    "Sada %s", "Sada %s", "Сега %s", "Τώρα %s", "Sekarang %s",
    "Bây giờ %s", "現在 %s", "现在 %s", "現在 %s", "الآن %s"],
  "Até %s · faltam %ld min": [
    "Until %s · %ld min left", "Până la %s · mai sunt %ld min", "До %s · залишилось %ld хв", "До %s · осталось %ld мин", "Jusqu'à %s · %ld min restantes",
    "Bis %s · noch %ld Min.", "Hasta %s · quedan %ld min", "Fino alle %s · mancano %ld min", "Tot %s · nog %ld min", "Do %s · zostało %ld min",
    "%s'e kadar · %ld dk kaldı", "Até %s · faltam %ld min", "Till %s · %ld min kvar", "Til %s · %ld min tilbage", "Til %s · %ld min igjen",
    "Do %s · zbývá %ld min", "Do %s · zostáva %ld min", "Do %s · še %ld min", "%s-ig · még %ld perc", "Iki %s · liko %ld min",
    "Do %s · još %ld min", "Do %s · još %ld min", "До %s · остават %ld мин", "Έως %s · απομένουν %ld λεπ.", "Sampai %s · sisa %ld mnt",
    "Đến %s · còn %ld phút", "%s まで · 残り %ld 分", "至 %s · 剩余 %ld 分钟", "至 %s · 剩餘 %ld 分鐘", "حتى %s · متبقٍ %ld د"],
  "Baixa mostra o programa; alta, mais canais": [
    "Low shows the program; high, more channels", "Jos arată emisiunea; sus, mai multe canale", "Низька показує передачу; висока — більше каналів", "Низкая показывает передачу; высокая — больше каналов", "Basse montre le programme ; haute, plus de chaînes",
    "Niedrig zeigt die Sendung, hoch mehr Sender", "Baja muestra el programa; alta, más canales", "Bassa mostra il programma; alta, più canali", "Laag toont het programma; hoog, meer zenders", "Niska pokazuje program; wysoka — więcej kanałów",
    "Alçak programı, yüksek daha çok kanalı gösterir", "Baixa mostra o programa; alta, mais canais", "Låg visar programmet; hög, fler kanaler", "Lav viser programmet; høj, flere kanaler", "Lav viser programmet; høy, flere kanaler",
    "Nízká ukazuje pořad, vysoká více kanálů", "Nízka ukazuje reláciu, vysoká viac kanálov", "Nizka pokaže oddajo, visoka več kanalov", "Alacsony a műsort, magas több csatornát mutat", "Žemas rodo laidą, aukštas – daugiau kanalų",
    "Niska prikazuje emisiju, visoka više kanala", "Niska prikazuje emisiju, visoka više kanala", "Ниска показва предаването; висока — повече канали", "Χαμηλό δείχνει το πρόγραμμα· ψηλό, περισσότερα κανάλια", "Rendah menampilkan acara; tinggi, lebih banyak saluran",
    "Thấp hiện chương trình; cao, nhiều kênh hơn", "低は番組を、高はより多くのチャンネルを表示", "低显示节目，高显示更多频道", "低顯示節目，高顯示更多頻道", "المنخفض يعرض البرنامج، والمرتفع قنوات أكثر"],
  "Canal %d": [
    "Channel %d", "Canalul %d", "Канал %d", "Канал %d", "Chaîne %d",
    "Sender %d", "Canal %d", "Canale %d", "Zender %d", "Kanał %d",
    "Kanal %d", "Canal %d", "Kanal %d", "Kanal %d", "Kanal %d",
    "Kanál %d", "Kanál %d", "Kanal %d", "%d. csatorna", "Kanalas %d",
    "Kanal %d", "Kanal %d", "Канал %d", "Κανάλι %d", "Saluran %d",
    "Kênh %d", "チャンネル %d", "频道 %d", "頻道 %d", "القناة %d"],
  "Canal %d · %s · agora: %s": [
    "Channel %d · %s · now: %s", "Canalul %d · %s · acum: %s", "Канал %d · %s · зараз: %s", "Канал %d · %s · сейчас: %s", "Chaîne %d · %s · en cours : %s",
    "Sender %d · %s · jetzt: %s", "Canal %d · %s · ahora: %s", "Canale %d · %s · ora: %s", "Zender %d · %s · nu: %s", "Kanał %d · %s · teraz: %s",
    "Kanal %d · %s · şimdi: %s", "Canal %d · %s · agora: %s", "Kanal %d · %s · nu: %s", "Kanal %d · %s · nu: %s", "Kanal %d · %s · nå: %s",
    "Kanál %d · %s · teď: %s", "Kanál %d · %s · teraz: %s", "Kanal %d · %s · zdaj: %s", "%d. csatorna · %s · most: %s", "Kanalas %d · %s · dabar: %s",
    "Kanal %d · %s · sada: %s", "Kanal %d · %s · sada: %s", "Канал %d · %s · сега: %s", "Κανάλι %d · %s · τώρα: %s", "Saluran %d · %s · sekarang: %s",
    "Kênh %d · %s · đang phát: %s", "チャンネル %d · %s · 放送中: %s", "频道 %d · %s · 正在播出：%s", "頻道 %d · %s · 正在播出：%s", "القناة %d · %s · الآن: %s"],
  "Depois · %s · %s": [
    "Later · %s · %s", "Mai târziu · %s · %s", "Пізніше · %s · %s", "Позже · %s · %s", "Plus tard · %s · %s",
    "Später · %s · %s", "Más tarde · %s · %s", "Più tardi · %s · %s", "Later · %s · %s", "Później · %s · %s",
    "Sonra · %s · %s", "Depois · %s · %s", "Senare · %s · %s", "Senere · %s · %s", "Senere · %s · %s",
    "Později · %s · %s", "Neskôr · %s · %s", "Pozneje · %s · %s", "Később · %s · %s", "Vėliau · %s · %s",
    "Kasnije · %s · %s", "Kasnije · %s · %s", "По-късно · %s · %s", "Αργότερα · %s · %s", "Nanti · %s · %s",
    "Sau đó · %s · %s", "その後 · %s · %s", "稍后 · %s · %s", "稍後 · %s · %s", "لاحقًا · %s · %s"],
  "EPG aberto": [
    "Open EPG", "EPG deschis", "Відкритий EPG", "Открытый EPG", "EPG ouvert",
    "Offenes EPG", "EPG abierto", "EPG aperto", "Open EPG", "Otwarte EPG",
    "Açık EPG", "EPG aberto", "Öppen EPG", "Åben EPG", "Åpen EPG",
    "Otevřené EPG", "Otvorené EPG", "Odprti EPG", "Nyílt EPG", "Atviras EPG",
    "Otvoreni EPG", "Otvoreni EPG", "Отворен EPG", "Ανοιχτό EPG", "EPG terbuka",
    "EPG mở", "オープン EPG", "开放 EPG", "開放 EPG", "EPG مفتوح"],
  "Escolha manual": [
    "Manual choice", "Alegere manuală", "Ручний вибір", "Ручной выбор", "Choix manuel",
    "Manuelle Auswahl", "Elección manual", "Scelta manuale", "Handmatige keuze", "Wybór ręczny",
    "Elle seçim", "Escolha manual", "Manuellt val", "Manuelt valg", "Manuelt valg",
    "Ruční volba", "Ručná voľba", "Ročna izbira", "Kézi választás", "Rankinis pasirinkimas",
    "Ručni odabir", "Ručni izbor", "Ръчен избор", "Χειροκίνητη επιλογή", "Pilihan manual",
    "Chọn thủ công", "手動で選択", "手动选择", "手動選擇", "اختيار يدوي"],
  "Fixar um canal que você sempre assiste?": [
    "Pin a channel you keep watching?", "Fixezi un canal pe care îl urmărești des?", "Закріпити канал, який ви часто дивитесь?", "Закрепить канал, который вы часто смотрите?", "Épingler une chaîne que vous regardez souvent ?",
    "Einen oft gesehenen Sender anheften?", "¿Fijar un canal que ves a menudo?", "Fissare un canale che guardi spesso?", "Een zender vastzetten die je vaak kijkt?", "Przypiąć kanał, który często oglądasz?",
    "Sık izlediğin bir kanalı sabitle?", "Fixar um canal que vê sempre?", "Fäst en kanal du ofta tittar på?", "Fastgør en kanal, du ofte ser?", "Fest en kanal du ofte ser på?",
    "Připnout kanál, který často sledujete?", "Pripnúť kanál, ktorý často sledujete?", "Pripni kanal, ki ga pogosto gledaš?", "Kitűzöl egy gyakran nézett csatornát?", "Prisegti dažnai žiūrimą kanalą?",
    "Prikvačiti kanal koji često gledate?", "Zakačiti kanal koji često gledate?", "Да закачим ли канал, който гледате често?", "Καρφίτσωμα καναλιού που βλέπετε συχνά;", "Sematkan saluran yang sering Anda tonton?",
    "Ghim kênh bạn hay xem?", "よく見るチャンネルを固定しますか？", "固定你常看的频道？", "固定你常看的頻道？", "تثبيت قناة تشاهدها كثيرًا؟"],
  "Fonte atual": [
    "Current source", "Sursa actuală", "Поточне джерело", "Текущий источник", "Source actuelle",
    "Aktuelle Quelle", "Fuente actual", "Fonte attuale", "Huidige bron", "Bieżące źródło",
    "Geçerli kaynak", "Fonte atual", "Aktuell källa", "Aktuel kilde", "Gjeldende kilde",
    "Aktuální zdroj", "Aktuálny zdroj", "Trenutni vir", "Jelenlegi forrás", "Dabartinis šaltinis",
    "Trenutni izvor", "Trenutni izvor", "Текущ източник", "Τρέχουσα πηγή", "Sumber saat ini",
    "Nguồn hiện tại", "現在の取得元", "当前来源", "目前來源", "المصدر الحالي"],
  "Ligar %s": [
    "Turn on %s", "Pornește %s", "Увімкнути %s", "Включить %s", "Activer %s",
    "%s einschalten", "Activar %s", "Attiva %s", "%s aanzetten", "Włącz %s",
    "%s'i aç", "Ligar %s", "Slå på %s", "Slå %s til", "Slå på %s",
    "Zapnout %s", "Zapnúť %s", "Vklopi %s", "%s bekapcsolása", "Įjungti %s",
    "Uključi %s", "Uključi %s", "Включи %s", "Ενεργοποίηση %s", "Aktifkan %s",
    "Bật %s", "%s をオン", "开启 %s", "開啟 %s", "تشغيل %s"],
  "M3U, Xtream e XMLTV": [
    "M3U, Xtream and XMLTV", "M3U, Xtream și XMLTV", "M3U, Xtream і XMLTV", "M3U, Xtream и XMLTV", "M3U, Xtream et XMLTV",
    "M3U, Xtream und XMLTV", "M3U, Xtream y XMLTV", "M3U, Xtream e XMLTV", "M3U, Xtream en XMLTV", "M3U, Xtream i XMLTV",
    "M3U, Xtream ve XMLTV", "M3U, Xtream e XMLTV", "M3U, Xtream och XMLTV", "M3U, Xtream og XMLTV", "M3U, Xtream og XMLTV",
    "M3U, Xtream a XMLTV", "M3U, Xtream a XMLTV", "M3U, Xtream in XMLTV", "M3U, Xtream és XMLTV", "M3U, Xtream ir XMLTV",
    "M3U, Xtream i XMLTV", "M3U, Xtream i XMLTV", "M3U, Xtream и XMLTV", "M3U, Xtream και XMLTV", "M3U, Xtream, dan XMLTV",
    "M3U, Xtream và XMLTV", "M3U、Xtream、XMLTV に対応", "M3U、Xtream 和 XMLTV", "M3U、Xtream 和 XMLTV", "M3U وXtream وXMLTV"],
  "Mais": [
    "More", "Mai mult", "Більше", "Ещё", "Plus",
    "Mehr", "Más", "Altro", "Meer", "Więcej",
    "Diğer", "Mais", "Mer", "Mere", "Mer",
    "Další", "Ďalšie", "Več", "Továbbiak", "Daugiau",
    "Više", "Više", "Още", "Περισσότερα", "Lainnya",
    "Thêm", "その他", "更多", "更多", "المزيد"],
  "Mais opções da grade": [
    "More grid options", "Mai multe opțiuni pentru grilă", "Більше параметрів сітки", "Другие параметры сетки", "Plus d'options de grille",
    "Weitere Rasteroptionen", "Más opciones de la cuadrícula", "Altre opzioni della griglia", "Meer rasteropties", "Więcej opcji siatki",
    "Diğer kılavuz seçenekleri", "Mais opções da grelha", "Fler rutnätsalternativ", "Flere gitterindstillinger", "Flere rutenettvalg",
    "Další možnosti mřížky", "Ďalšie možnosti mriežky", "Več možnosti mreže", "További rácsbeállítások", "Daugiau tinklelio parinkčių",
    "Više opcija mreže", "Više opcija mreže", "Още настройки на мрежата", "Περισσότερες επιλογές πλέγματος", "Opsi kisi lainnya",
    "Thêm tùy chọn lưới", "番組表のその他の設定", "更多网格选项", "更多格線選項", "مزيد من خيارات الشبكة"],
  "Mostrando a grade salva": [
    "Showing the saved grid", "Se afișează grila salvată", "Показано збережену сітку", "Показана сохранённая сетка", "Grille enregistrée affichée",
    "Gespeichertes Raster wird angezeigt", "Mostrando la cuadrícula guardada", "Griglia salvata in uso", "Opgeslagen raster getoond", "Wyświetlana zapisana siatka",
    "Kaydedilmiş kılavuz gösteriliyor", "A mostrar a grelha guardada", "Visar sparat rutnät", "Viser gemt gitter", "Viser lagret rutenett",
    "Zobrazena uložená mřížka", "Zobrazuje sa uložená mriežka", "Prikazana je shranjena mreža", "A mentett rács látható", "Rodomas išsaugotas tinklelis",
    "Prikazuje se sačuvana mreža", "Prikazuje se sačuvana mreža", "Показва се запазената мрежа", "Εμφανίζεται το αποθηκευμένο πλέγμα", "Menampilkan kisi tersimpan",
    "Đang hiện lưới đã lưu", "保存済みの番組表を表示中", "正在显示已保存的网格", "正在顯示已儲存的格線", "تعرض الشبكة المحفوظة"],
  "Mostrando a grade salva às %s": [
    "Showing the grid saved at %s", "Se afișează grila salvată la %s", "Показано сітку, збережену о %s", "Показана сетка, сохранённая в %s", "Grille enregistrée à %s affichée",
    "Raster von %s wird angezeigt", "Mostrando la cuadrícula guardada a las %s", "Griglia salvata alle %s in uso", "Raster van %s getoond", "Wyświetlana siatka zapisana o %s",
    "%s'de kaydedilen kılavuz gösteriliyor", "A mostrar a grelha guardada às %s", "Visar rutnät sparat %s", "Viser gitter gemt kl. %s", "Viser rutenett lagret kl. %s",
    "Zobrazena mřížka uložená v %s", "Zobrazuje sa mriežka uložená o %s", "Prikazana je mreža, shranjena ob %s", "A(z) %s-kor mentett rács látható", "Rodomas %s išsaugotas tinklelis",
    "Prikazuje se mreža sačuvana u %s", "Prikazuje se mreža sačuvana u %s", "Показва се мрежата, запазена в %s", "Εμφανίζεται το πλέγμα που αποθηκεύτηκε στις %s", "Menampilkan kisi tersimpan pukul %s",
    "Đang hiện lưới lưu lúc %s", "%s に保存した番組表を表示中", "正在显示 %s 保存的网格", "正在顯示 %s 儲存的格線", "تعرض الشبكة المحفوظة عند %s"],
  "O Guia monta a grade a partir de uma lista M3U, de uma conta Xtream ou de um XMLTV.": [
    "The Guide builds its grid from an M3U list, an Xtream account or an XMLTV.", "Ghidul își construiește grila dintr-o listă M3U, un cont Xtream sau un XMLTV.", "Гід будує сітку зі списку M3U, облікового запису Xtream або XMLTV.", "Гид строит сетку из списка M3U, аккаунта Xtream или XMLTV.", "Le Guide construit sa grille à partir d'une liste M3U, d'un compte Xtream ou d'un XMLTV.",
    "Der Guide baut sein Raster aus einer M3U-Liste, einem Xtream-Konto oder einem XMLTV.", "La Guía arma la cuadrícula a partir de una lista M3U, una cuenta Xtream o un XMLTV.", "La Guida costruisce la griglia da una lista M3U, un account Xtream o un XMLTV.", "De Gids bouwt het raster uit een M3U-lijst, een Xtream-account of een XMLTV.", "Przewodnik buduje siatkę z listy M3U, konta Xtream lub pliku XMLTV.",
    "Rehber, kılavuzu bir M3U listesinden, Xtream hesabından veya XMLTV'den oluşturur.", "O Guia monta a grelha a partir de uma lista M3U, de uma conta Xtream ou de um XMLTV.", "Guiden bygger rutnätet från en M3U-lista, ett Xtream-konto eller en XMLTV.", "Guiden bygger gitteret ud fra en M3U-liste, en Xtream-konto eller en XMLTV.", "Guiden bygger rutenettet fra en M3U-liste, en Xtream-konto eller en XMLTV.",
    "Průvodce sestaví mřížku ze seznamu M3U, účtu Xtream nebo XMLTV.", "Sprievodca zostaví mriežku zo zoznamu M3U, účtu Xtream alebo XMLTV.", "Vodnik zgradi mrežo iz seznama M3U, računa Xtream ali XMLTV.", "A Műsorújság M3U-listából, Xtream-fiókból vagy XMLTV-ből építi fel a rácsot.", "Gidas tinklelį sudaro iš M3U sąrašo, Xtream paskyros arba XMLTV.",
    "Vodič gradi mrežu iz M3U liste, Xtream računa ili XMLTV-a.", "Vodič pravi mrežu iz M3U liste, Xtream naloga ili XMLTV-a.", "Ръководството изгражда мрежата от M3U списък, акаунт Xtream или XMLTV.", "Ο Οδηγός φτιάχνει το πλέγμα από λίστα M3U, λογαριασμό Xtream ή XMLTV.", "Panduan menyusun kisi dari daftar M3U, akun Xtream, atau XMLTV.",
    "Hướng dẫn dựng lưới từ danh sách M3U, tài khoản Xtream hoặc XMLTV.", "ガイドは M3U リスト、Xtream アカウント、XMLTV から番組表を作ります。", "指南会根据 M3U 列表、Xtream 账户或 XMLTV 生成网格。", "指南會根據 M3U 清單、Xtream 帳戶或 XMLTV 產生格線。", "ينشئ الدليل الشبكة من قائمة M3U أو حساب Xtream أو XMLTV."],
  "O canal fica sem programação": [
    "The channel shows no schedule", "Canalul rămâne fără program", "Канал залишиться без програми", "Канал останется без программы", "La chaîne reste sans programme",
    "Der Sender zeigt kein Programm", "El canal queda sin programación", "Il canale resta senza programmazione", "De zender toont geen programma", "Kanał zostanie bez programu",
    "Kanalda yayın akışı gösterilmez", "O canal fica sem programação", "Kanalen visar ingen tablå", "Kanalen viser intet program", "Kanalen viser ikke program",
    "Kanál zůstane bez programu", "Kanál zostane bez programu", "Kanal ostane brez sporeda", "A csatorna műsor nélkül marad", "Kanalas liks be programos",
    "Kanal ostaje bez rasporeda", "Kanal ostaje bez rasporeda", "Каналът остава без програма", "Το κανάλι μένει χωρίς πρόγραμμα", "Saluran tanpa jadwal",
    "Kênh không có lịch phát", "このチャンネルは番組表なしになります", "该频道将不显示节目", "此頻道將不顯示節目", "تبقى القناة بلا جدول"],
  "Opções do Guia": [
    "Guide options", "Opțiunile ghidului", "Параметри гіда", "Параметры гида", "Options du guide",
    "Guide-Optionen", "Opciones de la guía", "Opzioni della guida", "Gidsopties", "Opcje przewodnika",
    "Rehber seçenekleri", "Opções do Guia", "Guidealternativ", "Guideindstillinger", "Guidevalg",
    "Možnosti průvodce", "Možnosti sprievodcu", "Možnosti vodnika", "Műsorújság beállításai", "Gido parinktys",
    "Opcije vodiča", "Opcije vodiča", "Опции на ръководството", "Επιλογές οδηγού", "Opsi panduan",
    "Tùy chọn hướng dẫn", "ガイドの設定", "指南选项", "指南選項", "خيارات الدليل"],
  "Programas": [
    "Programs", "Emisiuni", "Передачі", "Передачи", "Programmes",
    "Sendungen", "Programas", "Programmi", "Programma's", "Programy",
    "Programlar", "Programas", "Program", "Programmer", "Programmer",
    "Pořady", "Relácie", "Oddaje", "Műsorok", "Laidos",
    "Emisije", "Emisije", "Предавания", "Προγράμματα", "Acara",
    "Chương trình", "番組", "节目", "節目", "البرامج"],
  "Provedor %d%% · Público %d%% · Manual %d%%": [
    "Provider %d%% · Public %d%% · Manual %d%%", "Furnizor %d%% · Public %d%% · Manual %d%%", "Провайдер %d%% · Публічний %d%% · Ручний %d%%", "Провайдер %d%% · Публичный %d%% · Ручной %d%%", "Fournisseur %d%% · Public %d%% · Manuel %d%%",
    "Anbieter %d%% · Öffentlich %d%% · Manuell %d%%", "Proveedor %d%% · Público %d%% · Manual %d%%", "Provider %d%% · Pubblico %d%% · Manuale %d%%", "Aanbieder %d%% · Openbaar %d%% · Handmatig %d%%", "Dostawca %d%% · Publiczny %d%% · Ręczny %d%%",
    "Sağlayıcı %d%% · Açık %d%% · Elle %d%%", "Fornecedor %d%% · Público %d%% · Manual %d%%", "Leverantör %d%% · Offentlig %d%% · Manuell %d%%", "Udbyder %d%% · Offentlig %d%% · Manuel %d%%", "Leverandør %d%% · Offentlig %d%% · Manuell %d%%",
    "Poskytovatel %d%% · Veřejné %d%% · Ruční %d%%", "Poskytovateľ %d%% · Verejné %d%% · Ručné %d%%", "Ponudnik %d%% · Javni %d%% · Ročni %d%%", "Szolgáltató %d%% · Nyilvános %d%% · Kézi %d%%", "Teikėjas %d%% · Viešas %d%% · Rankinis %d%%",
    "Pružatelj %d%% · Javni %d%% · Ručni %d%%", "Provajder %d%% · Javni %d%% · Ručni %d%%", "Доставчик %d%% · Публичен %d%% · Ръчен %d%%", "Πάροχος %d%% · Δημόσιο %d%% · Χειροκίνητο %d%%", "Penyedia %d%% · Publik %d%% · Manual %d%%",
    "Nhà cung cấp %d%% · Công khai %d%% · Thủ công %d%%", "プロバイダー %d%% · 公開 %d%% · 手動 %d%%", "提供商 %d%% · 公共 %d%% · 手动 %d%%", "供應商 %d%% · 公開 %d%% · 手動 %d%%", "المزوّد %d%% · عام %d%% · يدوي %d%%"],
  "Prévia, vidro, controle parental e diagnóstico": [
    "Preview, glass, parental controls and diagnostics", "Previzualizare, sticlă, control parental și diagnostic", "Попередній перегляд, скло, батьківський контроль і діагностика", "Превью, стекло, родительский контроль и диагностика", "Aperçu, verre, contrôle parental et diagnostic",
    "Vorschau, Glas, Jugendschutz und Diagnose", "Vista previa, cristal, control parental y diagnóstico", "Anteprima, vetro, controllo parentale e diagnostica", "Voorbeeld, glas, ouderlijk toezicht en diagnose", "Podgląd, szkło, kontrola rodzicielska i diagnostyka",
    "Önizleme, cam, ebeveyn denetimi ve tanılama", "Pré-visualização, vidro, controlo parental e diagnóstico", "Förhandsvisning, glas, föräldrakontroll och diagnostik", "Forhåndsvisning, glas, forældrekontrol og diagnose", "Forhåndsvisning, glass, foreldrekontroll og diagnostikk",
    "Náhled, sklo, rodičovská kontrola a diagnostika", "Náhľad, sklo, rodičovská kontrola a diagnostika", "Predogled, steklo, starševski nadzor in diagnostika", "Előnézet, üveg, szülői felügyelet és diagnosztika", "Peržiūra, stiklas, tėvų kontrolė ir diagnostika",
    "Pregled, staklo, roditeljski nadzor i dijagnostika", "Pregled, staklo, roditeljska kontrola i dijagnostika", "Преглед, стъкло, родителски контрол и диагностика", "Προεπισκόπηση, γυαλί, γονικός έλεγχος και διαγνωστικά", "Pratinjau, kaca, kontrol orang tua, dan diagnostik",
    "Xem trước, kính, kiểm soát của phụ huynh và chẩn đoán", "プレビュー、ガラス、ペアレンタルコントロール、診断", "预览、玻璃、家长控制和诊断", "預覽、玻璃、家長控制和診斷", "المعاينة والزجاج والرقابة الأبوية والتشخيص"],
  "Público (guia)": [
    "Public", "Public", "Публічний", "Публичный", "Public",
    "Öffentlich", "Público", "Pubblico", "Openbaar", "Publiczny",
    "Açık", "Público", "Offentlig", "Offentlig", "Offentlig",
    "Veřejné", "Verejné", "Javni", "Nyilvános", "Viešas",
    "Javni", "Javni", "Публичен", "Δημόσιο", "Publik",
    "Công khai", "公開", "公共", "公開", "عام"],
  "Renomeie, oculte e reordene canais": [
    "Rename, hide and reorder channels", "Redenumește, ascunde și reordonează canalele", "Перейменовуйте, приховуйте й упорядковуйте канали", "Переименовывайте, скрывайте и упорядочивайте каналы", "Renommez, masquez et réorganisez les chaînes",
    "Sender umbenennen, ausblenden und sortieren", "Cambia el nombre, oculta y reordena canales", "Rinomina, nascondi e riordina i canali", "Zenders hernoemen, verbergen en herschikken", "Zmieniaj nazwy, ukrywaj i porządkuj kanały",
    "Kanalları yeniden adlandır, gizle ve sırala", "Mude o nome, oculte e reordene canais", "Byt namn på, dölj och sortera kanaler", "Omdøb, skjul og omarranger kanaler", "Gi nytt navn, skjul og omorganiser kanaler",
    "Přejmenujte, skryjte a seřaďte kanály", "Premenujte, skryte a zoraďte kanály", "Preimenujte, skrijte in preuredite kanale", "Csatornák átnevezése, elrejtése és átrendezése", "Pervadinkite, slėpkite ir rikiuokite kanalus",
    "Preimenujte, sakrijte i preuredite kanale", "Preimenujte, sakrijte i preuredite kanale", "Преименувайте, скривайте и пренареждайте канали", "Μετονομασία, απόκρυψη και αναδιάταξη καναλιών", "Ganti nama, sembunyikan, dan urutkan saluran",
    "Đổi tên, ẩn và sắp xếp kênh", "チャンネルの名前変更、非表示、並べ替え", "重命名、隐藏和重新排序频道", "重新命名、隱藏和重新排序頻道", "أعد تسمية القنوات وأخفها ورتبها"],
  "Rever · %s": [
    "Catch-up · %s", "Reluare · %s", "Перегляд · %s", "Повтор · %s", "Replay · %s",
    "Zurückschauen · %s", "Ver de nuevo · %s", "Rivedi · %s", "Terugkijken · %s", "Powtórka · %s",
    "Tekrar izle · %s", "Rever · %s", "Se igen · %s", "Se igen · %s", "Se igjen · %s",
    "Zpětně · %s", "Spätne · %s", "Za nazaj · %s", "Visszanézés · %s", "Žiūrėti vėl · %s",
    "Ponovno · %s", "Ponovo · %s", "Повторно · %s", "Ξανά · %s", "Tonton ulang · %s",
    "Xem lại · %s", "見逃し · %s", "回看 · %s", "回看 · %s", "إعادة المشاهدة · %s"],
  "Salva": [
    "Saved", "Salvată", "Збережено", "Сохранено", "Enregistrée",
    "Gespeichert", "Guardada", "Salvata", "Opgeslagen", "Zapisana",
    "Kayıtlı", "Guardada", "Sparad", "Gemt", "Lagret",
    "Uloženo", "Uložené", "Shranjeno", "Mentve", "Išsaugota",
    "Sačuvano", "Sačuvano", "Запазена", "Αποθηκευμένη", "Tersimpan",
    "Đã lưu", "保存済み", "已保存", "已儲存", "محفوظة"],
  "Todos os canais": [
    "All channels", "Toate canalele", "Усі канали", "Все каналы", "Toutes les chaînes",
    "Alle Sender", "Todos los canales", "Tutti i canali", "Alle zenders", "Wszystkie kanały",
    "Tüm kanallar", "Todos os canais", "Alla kanaler", "Alle kanaler", "Alle kanaler",
    "Všechny kanály", "Všetky kanály", "Vsi kanali", "Összes csatorna", "Visi kanalai",
    "Svi kanali", "Svi kanali", "Всички канали", "Όλα τα κανάλια", "Semua saluran",
    "Tất cả kênh", "すべてのチャンネル", "所有频道", "所有頻道", "كل القنوات"],
  "Usar o celular": [
    "Use phone", "Folosește telefonul", "Через телефон", "С телефона", "Utiliser le téléphone",
    "Handy nutzen", "Usar el móvil", "Usa il telefono", "Telefoon gebruiken", "Użyj telefonu",
    "Telefonu kullan", "Usar o telemóvel", "Använd telefonen", "Brug telefonen", "Bruk telefonen",
    "Použít telefon", "Použiť telefón", "Uporabi telefon", "Telefon használata", "Naudoti telefoną",
    "Koristi telefon", "Koristi telefon", "Чрез телефона", "Χρήση κινητού", "Gunakan ponsel",
    "Dùng điện thoại", "スマホを使う", "使用手机", "使用手機", "استخدم الهاتف"],
  "Você abriu %s %d vezes nesta semana": [
    "You opened %s %d times this week", "Ai deschis %s de %d ori săptămâna aceasta", "Ви відкрили %s %d разів цього тижня", "Вы открывали %s %d раз на этой неделе", "Vous avez ouvert %s %d fois cette semaine",
    "Sie haben %s diese Woche %d-mal geöffnet", "Abriste %s %d veces esta semana", "Hai aperto %s %d volte questa settimana", "Je hebt %s deze week %d keer geopend", "Otworzyłeś %s %d razy w tym tygodniu",
    "%s kanalını bu hafta %d kez açtın", "Abriu %s %d vezes esta semana", "Du öppnade %s %d gånger den här veckan", "Du åbnede %s %d gange i denne uge", "Du åpnet %s %d ganger denne uken",
    "%s jste tento týden otevřeli %dkrát", "%s ste tento týždeň otvorili %d-krát", "%s ste ta teden odprli %d-krat", "A(z) %s csatornát %d alkalommal nyitottad meg a héten", "%s šią savaitę atidarėte %d kartus",
    "Otvorili ste %s %d puta ove sedmice", "Otvorili ste %s %d puta ove nedelje", "Отворихте %s %d пъти тази седмица", "Ανοίξατε το %s %d φορές αυτή την εβδομάδα", "Anda membuka %s %d kali minggu ini",
    "Bạn đã mở %s %d lần tuần này", "今週 %s を %d 回開きました", "本周你打开了 %s %d 次", "本週你開啟了 %s %d 次", "فتحت %s %d مرات هذا الأسبوع"],
  "Volta para o Provedor": [
    "Goes back to the Provider", "Revine la furnizor", "Повертає до провайдера", "Возвращает к провайдеру", "Revient au fournisseur",
    "Zurück zum Anbieter", "Vuelve al proveedor", "Torna al provider", "Terug naar de aanbieder", "Wraca do dostawcy",
    "Sağlayıcıya geri döner", "Volta ao fornecedor", "Går tillbaka till leverantören", "Går tilbage til udbyderen", "Går tilbake til leverandøren",
    "Vrátí se k poskytovateli", "Vráti sa k poskytovateľovi", "Vrne se k ponudniku", "Visszaáll a szolgáltatóra", "Grįžta prie teikėjo",
    "Vraća se na pružatelja", "Vraća se na provajdera", "Връща към доставчика", "Επιστρέφει στον πάροχο", "Kembali ke penyedia",
    "Quay lại nhà cung cấp", "プロバイダーに戻す", "恢复为提供商", "恢復為供應商", "يعود إلى المزوّد"],
  "Voz": [
    "Voice", "Voce", "Голос", "Голос", "Voix",
    "Sprache", "Voz", "Voce", "Spraak", "Głos",
    "Ses", "Voz", "Röst", "Stemme", "Stemme",
    "Hlas", "Hlas", "Glas", "Hang", "Balsas",
    "Glas", "Glas", "Глас", "Φωνή", "Suara",
    "Giọng nói", "音声", "语音", "語音", "الصوت"],
  "XMLTV": ["XMLTV"] * 30,
  "Ao vivo · faltam %ld min": [
    "Live · %ld min left", "În direct · mai sunt %ld min", "Наживо · залишилось %ld хв", "В эфире · осталось %ld мин", "En direct · %ld min restantes",
    "Live · noch %ld Min.", "En vivo · quedan %ld min", "In diretta · mancano %ld min", "Live · nog %ld min", "Na żywo · zostało %ld min",
    "Canlı · %ld dk kaldı", "Em direto · faltam %ld min", "Live · %ld min kvar", "Live · %ld min tilbage", "Direkte · %ld min igjen",
    "Živě · zbývá %ld min", "Naživo · zostáva %ld min", "V živo · še %ld min", "Élő · még %ld perc", "Tiesiogiai · liko %ld min",
    "Uživo · još %ld min", "Uživo · još %ld min", "На живо · остават %ld мин", "Ζωντανά · απομένουν %ld λεπ.", "Langsung · sisa %ld mnt",
    "Trực tiếp · còn %ld phút", "放送中 · 残り %ld 分", "直播 · 剩余 %ld 分钟", "直播 · 剩餘 %ld 分鐘", "مباشر · متبقٍ %ld د"],
  "Rever (guia)": ["Catch-up", "Reluare", "Перегляд", "Повтор", "Replay", "Zurückschauen", "Ver de nuevo", "Rivedi", "Terugkijken", "Powtórka", "Tekrar izle", "Rever", "Se igen", "Se igen", "Se igjen", "Zpětně", "Spätne", "Za nazaj", "Visszanézés", "Žiūrėti vėl", "Ponovno", "Ponovo", "Повторно", "Ξανά", "Tonton ulang", "Xem lại", "見逃し", "回看", "回看", "إعادة المشاهدة"],
  "Filmes e séries (guia)": ["Movies & shows", "Filme și seriale", "Фільми та серіали", "Фильмы и сериалы", "Films et séries", "Filme und Serien", "Películas y series", "Film e serie TV", "Films en series", "Filmy i seriale", "Filmler ve diziler", "Filmes e séries", "Filmer och serier", "Film og serier", "Filmer og serier", "Filmy a seriály", "Filmy a seriály", "Filmi in serije", "Filmek és sorozatok", "Filmai ir serialai", "Filmovi i serije", "Filmovi i serije", "Филми и сериали", "Ταινίες και σειρές", "Film dan serial", "Phim lẻ và phim bộ", "映画とシリーズ", "电影和剧集", "電影和劇集", "الأفلام والمسلسلات"],
  "Canais e programas (guia)": ["Channels and programs", "Canale și emisiuni", "Канали та передачі", "Каналы и передачи", "Chaînes et programmes", "Sender und Sendungen", "Canales y programas", "Canali e programmi", "Zenders en programma's", "Kanały i programy", "Kanallar ve programlar", "Canais e programas", "Kanaler och program", "Kanaler og programmer", "Kanaler og programmer", "Kanály a pořady", "Kanály a relácie", "Kanali in oddaje", "Csatornák és műsorok", "Kanalai ir laidos", "Kanali i emisije", "Kanali i emisije", "Канали и предавания", "Κανάλια και προγράμματα", "Saluran dan acara", "Kênh và chương trình", "チャンネルと番組", "频道和节目", "頻道和節目", "القنوات والبرامج"],
  "1 dia": ["1 day", "1 zi", "1 день", "1 день", "1 jour", "1 Tag", "1 día", "1 giorno", "1 dag", "1 dzień", "1 gün", "1 dia", "1 dag", "1 dag", "1 dag", "1 den", "1 deň", "1 dan", "1 nap", "1 diena", "1 dan", "1 dan", "1 ден", "1 ημέρα", "1 hari", "1 ngày", "1日", "1天", "1天", "يوم واحد"],
  "3 dias": ["3 days", "3 zile", "3 дні", "3 дня", "3 jours", "3 Tage", "3 días", "3 giorni", "3 dagen", "3 dni", "3 gün", "3 dias", "3 dagar", "3 dage", "3 dager", "3 dny", "3 dni", "3 dni", "3 nap", "3 dienos", "3 dana", "3 dana", "3 дни", "3 ημέρες", "3 hari", "3 ngày", "3日", "3天", "3天", "3 أيام"],
  "%s · %d%% de correspondência": ["%s · %d%% match", "%s · potrivire %d%%", "%s · збіг %d%%", "%s · совпадение %d%%", "%s · correspondance %d %%", "%s · %d %% Übereinstimmung", "%s · coincidencia del %d%%", "%s · corrispondenza %d%%", "%s · %d%% overeenkomst", "%s · zgodność %d%%", "%s · %%%d eşleşme", "%s · %d%% de correspondência", "%s · %d %% matchning", "%s · %d %% match", "%s · %d %% treff", "%s · shoda %d %%", "%s · zhoda %d %%", "%s · ujemanje %d %%", "%s · %d%%-os egyezés", "%s · atitikimas %d %%", "%s · podudarnost %d%%", "%s · podudarnost %d%%", "%s · съвпадение %d%%", "%s · αντιστοιχία %d%%", "%s · cocok %d%%", "%s · khớp %d%%", "%s · 一致度 %d%%", "%s · 匹配度 %d%%", "%s · 符合度 %d%%", "%s · تطابق %d%%"],
  # G-15 · Saúde do EPG (3 origens).
  "%s canal vinculado · lista salva": [
    "%s linked channel · saved list", "%s canal asociat · listă salvată", "%s прив’язаний канал · збережений список", "%s привязанный канал · сохранённый список", "%s chaîne associée · liste enregistrée",
    "%s verknüpfter Sender · gespeicherte Liste", "%s canal vinculado · lista guardada", "%s canale associato · elenco salvato", "%s gekoppelde zender · opgeslagen lijst", "%s powiązany kanał · zapisana lista",
    "%s eşlenen kanal · kayıtlı liste", "%s canal associado · lista guardada", "%s länkad kanal · sparad lista", "%s tilknyttet kanal · gemt liste", "%s tilknyttet kanal · lagret liste",
    "%s propojený kanál · uložený seznam", "%s prepojený kanál · uložený zoznam", "%s povezan kanal · shranjen seznam", "%s társított csatorna · mentett lista", "%s susietas kanalas · išsaugotas sąrašas",
    "%s povezani kanal · sačuvana lista", "%s povezani kanal · sačuvana lista", "%s свързан канал · запазен списък", "%s συνδεδεμένο κανάλι · αποθηκευμένη λίστα", "%s saluran tertaut · daftar tersimpan",
    "%s kênh đã liên kết · danh sách đã lưu", "%s チャンネル紐付け済み · 保存済みリスト", "已关联 %s 个频道 · 已保存的列表", "已連結 %s 個頻道 · 已儲存的清單", "%s قناة مرتبطة · قائمة محفوظة"],
  "%s canais vinculados · lista salva": [
    "%s linked channels · saved list", "%s canale asociate · listă salvată", "Прив’язано каналів: %s · збережений список", "Привязано каналов: %s · сохранённый список", "%s chaînes associées · liste enregistrée",
    "%s verknüpfte Sender · gespeicherte Liste", "%s canales vinculados · lista guardada", "%s canali associati · elenco salvato", "%s gekoppelde zenders · opgeslagen lijst", "Powiązane kanały: %s · zapisana lista",
    "%s eşlenen kanal · kayıtlı liste", "%s canais associados · lista guardada", "%s länkade kanaler · sparad lista", "%s tilknyttede kanaler · gemt liste", "%s tilknyttede kanaler · lagret liste",
    "Propojené kanály: %s · uložený seznam", "Prepojené kanály: %s · uložený zoznam", "Povezani kanali: %s · shranjen seznam", "%s társított csatorna · mentett lista", "Susieti kanalai: %s · išsaugotas sąrašas",
    "Povezani kanali: %s · sačuvana lista", "Povezani kanali: %s · sačuvana lista", "%s свързани канала · запазен списък", "%s συνδεδεμένα κανάλια · αποθηκευμένη λίστα", "%s saluran tertaut · daftar tersimpan",
    "%s kênh đã liên kết · danh sách đã lưu", "%s チャンネル紐付け済み · 保存済みリスト", "已关联 %s 个频道 · 已保存的列表", "已連結 %s 個頻道 · 已儲存的清單", "القنوات المرتبطة: %s · قائمة محفوظة"],
  "%s de %s canais com guia · %s": [
    "%s of %s channels with guide · %s", "%s din %s canale cu ghid · %s", "%s з %s каналів із програмою · %s", "%s из %s каналов с программой · %s", "%s sur %s chaînes avec guide · %s",
    "%s von %s Sendern mit Programm · %s", "%s de %s canales con guía · %s", "%s di %s canali con guida · %s", "%s van %s zenders met gids · %s", "%s z %s kanałów z programem · %s",
    "%s/%s kanalda rehber var · %s", "%s de %s canais com guia · %s", "%s av %s kanaler med guide · %s", "%s af %s kanaler med guide · %s", "%s av %s kanaler med guide · %s",
    "%s z %s kanálů s programem · %s", "%s z %s kanálov s programom · %s", "%s od %s kanalov z vodnikom · %s", "%s / %s csatornához van műsor · %s", "%s iš %s kanalų su programa · %s",
    "%s od %s kanala s vodičem · %s", "%s od %s kanala sa vodičem · %s", "%s от %s канала с програма · %s", "%s από %s κανάλια με οδηγό · %s", "%s dari %s saluran dengan panduan · %s",
    "%s/%s kênh có lịch phát sóng · %s", "番組表あり %s / %s チャンネル · %s", "%s / %s 个频道有节目单 · %s", "%s / %s 個頻道有節目表 · %s", "%s من %s قناة بها دليل · %s"],
  "EPG público (iptv-org)": [
    "Public EPG (iptv-org)", "EPG public (iptv-org)", "Публічний EPG (iptv-org)", "Публичный EPG (iptv-org)", "EPG public (iptv-org)",
    "Öffentlicher EPG (iptv-org)", "EPG público (iptv-org)", "EPG pubblico (iptv-org)", "Openbare EPG (iptv-org)", "Publiczne EPG (iptv-org)",
    "Genel EPG (iptv-org)", "EPG público (iptv-org)", "Offentlig EPG (iptv-org)", "Offentlig EPG (iptv-org)", "Offentlig EPG (iptv-org)",
    "Veřejné EPG (iptv-org)", "Verejné EPG (iptv-org)", "Javni EPG (iptv-org)", "Nyilvános EPG (iptv-org)", "Viešas EPG (iptv-org)",
    "Javni EPG (iptv-org)", "Javni EPG (iptv-org)", "Публичен EPG (iptv-org)", "Δημόσιο EPG (iptv-org)", "EPG publik (iptv-org)",
    "EPG công khai (iptv-org)", "公開 EPG (iptv-org)", "公共 EPG (iptv-org)", "公開 EPG (iptv-org)", "دليل EPG عام (iptv-org)"],
  # F05 L1 · cópia da folha Opções alinhada à jI4gr (dono, 10/12); tradução no merge.
  "Altura do guia": ["Dock height", "Înălțimea dock-ului", "Висота доку", "Высота дока", "Hauteur du dock", "Dock-Höhe", "Altura del dock", "Altezza del dock", "Dockhoogte", "Wysokość docka", "Dock yüksekliği", "Altura da dock", "Dockhöjd", "Dockhøjde", "Dockhøyde", "Výška docku", "Výška docku", "Višina doka", "Dokk magassága", "Doko aukštis", "Visina docka", "Visina docka", "Височина на дока", "Ύψος dock", "Tinggi dock", "Chiều cao dock", "ドックの高さ", "停靠栏高度", "停靠列高度", "ارتفاع الشريط"],
  # F05 L1 · cópia da folha Opções alinhada à jI4gr (dono, 10/12); tradução no merge.
  "Período": ["Range", "Interval", "Діапазон", "Диапазон", "Période", "Zeitraum", "Alcance", "Intervallo", "Bereik", "Zakres", "Aralık", "Alcance", "Omfång", "Rækkevidde", "Rekkevidde", "Rozsah", "Rozsah", "Obseg", "Tartomány", "Laikotarpis", "Raspon", "Opseg", "Обхват", "Εύρος", "Rentang", "Phạm vi", "表示期間", "范围", "範圍", "النطاق"],
  "faltam %ld min": [
    "%ld min left", "Mai sunt %ld min", "Залишилося %ld хв", "Осталось %ld мин", "Encore %ld min",
    "Noch %ld Min.", "Quedan %ld min", "Mancano %ld min", "Nog %ld min", "Zostało %ld min",
    "%ld dk kaldı", "Faltam %ld min", "%ld min kvar", "%ld min tilbage", "%ld min igjen",
    "Zbývá %ld min", "Zostáva %ld min", "Še %ld min", "Még %ld perc", "Liko %ld min",
    "Još %ld min", "Još %ld min", "Остават %ld мин", "Απομένουν %ld λεπ.", "Sisa %ld mnt",
    "Còn %ld phút", "残り %ld 分", "剩余 %ld 分钟", "剩餘 %ld 分鐘", "متبقٍ %ld د"],
  # F05 L1 · cópia da folha Opções alinhada à jI4gr (dono, 10/12); tradução no merge.
  "Programação exibida": ["Schedule shown", "Program afișat", "Показана програма", "Показанная программа", "Programme affiché", "Angezeigtes Programm", "Programación mostrada", "Programmazione mostrata", "Getoond programma", "Wyświetlany program", "Gösterilen yayın akışı", "Programação mostrada", "Visad tablå", "Vist program", "Vist program", "Zobrazený program", "Zobrazený program", "Prikazan spored", "Megjelenített műsor", "Rodoma programa", "Prikazani raspored", "Prikazani raspored", "Показана програма", "Πρόγραμμα που εμφανίζεται", "Jadwal yang ditampilkan", "Lịch phát hiển thị", "表示する番組表", "显示的节目单", "顯示的節目表", "الجدول المعروض"],
  # F05 L1 · cópia da folha Opções alinhada à jI4gr (dono, 10/12); tradução no merge.
  "Todos os %s": ["All %s", "Toate %s", "Усі %s", "Все %s", "Tous %s", "Alle %s", "Todos %s", "Tutti %s", "Alle %s", "Wszystkie %s", "Tümü %s", "Todos %s", "Alla %s", "Alle %s", "Alle %s", "Vše %s", "Všetky %s", "Vsi %s", "Mind %s", "Visi %s", "Svi %s", "Svi %s", "Всички %s", "Όλα %s", "Semua %s", "Tất cả %s", "すべて %s", "全部 %s", "全部 %s", "الكل %s"],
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
