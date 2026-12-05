#!/usr/bin/env python3
# Fluxo 06 · Lote 1: insere as chaves novas da Biblioteca (colunas da tabela,
# Colecoes sem Trakt) em idioma_tab.h e nas 29 irmas, na ordem strcmp.
# Uso: python3 tools/f06_lote1_i18n.py
import pathlib, re, sys
RAIZ = pathlib.Path(__file__).resolve().parent.parent
SRC = RAIZ / "src"
IDIOMAS = ("ro", "uk", "ru", "fr", "de", "es", "it", "nl", "pl", "tr", "ptpt", "sv",
           "da", "no", "cs", "sk", "sl", "hu", "lt", "bs", "sr", "bg", "el", "id",
           "vi", "ja", "zhcn", "zhtw", "ar")
COLS = ("en",) + IDIOMAS
def t(*v):
    assert len(v) == len(COLS), v
    return dict(zip(COLS, v))
NOVAS = {
  "Disponibilidade": t("Availability",
    "Disponibilitate", "Доступність", "Доступность", "Disponibilité", "Verfügbarkeit",
    "Disponibilidad", "Disponibilità", "Beschikbaarheid", "Dostępność", "Kullanılabilirlik",
    "Disponibilidade", "Tillgänglighet", "Tilgængelighed", "Tilgjengelighet", "Dostupnost",
    "Dostupnosť", "Razpoložljivost", "Elérhetőség", "Prieinamumas", "Dostupnost", "Dostupnost",
    "Наличност", "Διαθεσιμότητα", "Ketersediaan", "Khả dụng", "配信状況", "可用性", "可用性",
    "التوفر"),
  "Assistido em": t("Watched on",
    "Vizionat pe", "Переглянуто", "Просмотрено", "Regardé le", "Gesehen am",
    "Visto el", "Visto il", "Bekeken op", "Obejrzano", "İzlenme tarihi",
    "Visto em", "Sedd", "Set den", "Sett", "Zhlédnuto",
    "Pozreté", "Ogledano", "Megtekintve", "Žiūrėta", "Gledano", "Gledano",
    "Гледано на", "Προβλήθηκε στις", "Ditonton pada", "Đã xem vào", "視聴日", "观看日期", "觀看日期",
    "شوهد في"),
  "Não começado": t("Not started",
    "Neînceput", "Не розпочато", "Не начато", "Pas commencé", "Nicht begonnen",
    "Sin empezar", "Non iniziato", "Niet begonnen", "Nie rozpoczęto", "Başlanmadı",
    "Não iniciado", "Inte påbörjad", "Ikke startet", "Ikke startet", "Nezahájeno",
    "Nezačaté", "Ni začeto", "Nincs elkezdve", "Nepradėta", "Nije započeto", "Nije započeto",
    "Не е започнато", "Δεν ξεκίνησε", "Belum dimulai", "Chưa bắt đầu", "未開始", "未开始", "尚未開始",
    "لم يبدأ"),
  "As coleções aparecem quando sua conta do Trakt está conectada.": t(
    "Collections appear when your Trakt account is connected.",
    "Colecțiile apar când contul Trakt este conectat.",
    "Колекції з'являться, коли ваш обліковий запис Trakt буде підключено.",
    "Коллекции появятся, когда ваш аккаунт Trakt будет подключён.",
    "Les collections apparaissent lorsque votre compte Trakt est connecté.",
    "Sammlungen erscheinen, sobald dein Trakt-Konto verbunden ist.",
    "Las colecciones aparecen cuando tu cuenta de Trakt está conectada.",
    "Le raccolte compaiono quando il tuo account Trakt è collegato.",
    "Collecties verschijnen zodra je Trakt-account is gekoppeld.",
    "Kolekcje pojawią się po połączeniu konta Trakt.",
    "Koleksiyonlar Trakt hesabınız bağlandığında görünür.",
    "As coleções aparecem quando a sua conta Trakt estiver ligada.",
    "Samlingar visas när ditt Trakt-konto är anslutet.",
    "Samlinger vises, når din Trakt-konto er forbundet.",
    "Samlinger vises når Trakt-kontoen din er koblet til.",
    "Kolekce se zobrazí po připojení účtu Trakt.",
    "Kolekcie sa zobrazia po pripojení účtu Trakt.",
    "Zbirke se prikažejo, ko je vaš račun Trakt povezan.",
    "A gyűjtemények a Trakt-fiók csatlakoztatása után jelennek meg.",
    "Kolekcijos atsiras, kai prijungsite Trakt paskyrą.",
    "Kolekcije se pojavljuju kada je vaš Trakt račun povezan.",
    "Kolekcije se pojavljuju kada je vaš Trakt nalog povezan.",
    "Колекциите се появяват, когато профилът ви в Trakt е свързан.",
    "Οι συλλογές εμφανίζονται όταν συνδεθεί ο λογαριασμός σας στο Trakt.",
    "Koleksi muncul saat akun Trakt Anda terhubung.",
    "Bộ sưu tập sẽ xuất hiện khi tài khoản Trakt của bạn được kết nối.",
    "Trakt アカウントを接続するとコレクションが表示されます。",
    "连接 Trakt 帐户后，收藏会显示在这里。",
    "連結 Trakt 帳戶後，收藏會顯示在這裡。",
    "تظهر المجموعات عند ربط حساب Trakt الخاص بك."),
  "Conectar Trakt": t("Connect Trakt",
    "Conectează Trakt", "Підключити Trakt", "Подключить Trakt", "Connecter Trakt", "Trakt verbinden",
    "Conectar Trakt", "Collega Trakt", "Trakt koppelen", "Połącz Trakt", "Trakt'ı bağla",
    "Ligar Trakt", "Anslut Trakt", "Forbind Trakt", "Koble til Trakt", "Připojit Trakt",
    "Pripojiť Trakt", "Poveži Trakt", "Trakt csatlakoztatása", "Prijungti Trakt", "Poveži Trakt", "Poveži Trakt",
    "Свържи Trakt", "Σύνδεση Trakt", "Hubungkan Trakt", "Kết nối Trakt", "Trakt を接続", "连接 Trakt", "連結 Trakt",
    "ربط Trakt"),
  "Nada na conta TorBox": t("Nothing in your TorBox account",
    "Nimic în contul TorBox", "У обліковому записі TorBox нічого немає", "В аккаунте TorBox ничего нет",
    "Rien dans le compte TorBox", "Nichts im TorBox-Konto", "Nada en la cuenta de TorBox",
    "Niente nell'account TorBox", "Niets in je TorBox-account", "Brak zawartości na koncie TorBox",
    "TorBox hesabında bir şey yok", "Nada na conta TorBox", "Inget i TorBox-kontot",
    "Intet på TorBox-kontoen", "Ingenting på TorBox-kontoen", "Na účtu TorBox nic není",
    "Na účte TorBox nič nie je", "V računu TorBox ni ničesar", "A TorBox-fiókban nincs semmi",
    "TorBox paskyroje nieko nėra", "Ništa na TorBox računu", "Ništa na TorBox nalogu",
    "Няма нищо в профила в TorBox", "Τίποτα στον λογαριασμό TorBox", "Tidak ada apa pun di akun TorBox",
    "Không có gì trong tài khoản TorBox", "TorBox アカウントには何もありません", "TorBox 帐户中没有内容",
    "TorBox 帳戶中沒有內容", "لا شيء في حساب TorBox"),
  "Envie torrents ou usenet para a sua conta.": t("Send torrents or usenet to your account.",
    "Trimite torrente sau usenet în contul tău.", "Надішліть торенти або usenet до свого облікового запису.",
    "Отправьте торренты или usenet в свой аккаунт.", "Envoyez des torrents ou du usenet sur votre compte.",
    "Sende Torrents oder Usenet an dein Konto.", "Envía torrents o usenet a tu cuenta.",
    "Invia torrent o usenet al tuo account.", "Stuur torrents of usenet naar je account.",
    "Wyślij torrenty lub usenet na swoje konto.", "Hesabınıza torrent veya usenet gönderin.",
    "Envie torrents ou usenet para a sua conta.", "Skicka torrents eller usenet till ditt konto.",
    "Send torrents eller usenet til din konto.", "Send torrenter eller usenet til kontoen din.",
    "Pošlete torrenty nebo usenet do svého účtu.", "Pošlite torrenty alebo usenet do svojho účtu.",
    "Pošljite torrente ali usenet v svoj račun.", "Küldj torrentet vagy usenetet a fiókodba.",
    "Siųskite torrentus arba usenet į savo paskyrą.", "Pošaljite torrente ili usenet na svoj račun.",
    "Pošaljite torente ili usenet na svoj nalog.", "Изпратете торенти или usenet в профила си.",
    "Στείλτε torrent ή usenet στον λογαριασμό σας.", "Kirim torrent atau usenet ke akun Anda.",
    "Gửi torrent hoặc usenet vào tài khoản của bạn.", "トレントまたは usenet をアカウントに送信してください。",
    "将种子或 usenet 发送到你的帐户。", "將種子或 usenet 傳送到你的帳戶。", "أرسل التورنت أو usenet إلى حسابك."),
}
LINHA_TAB = '  {{ "{k}", "{v}" }},\n'
LINHA_IRMA = '  T("{k}", "{v}"),\n'
def esc(s):
    return s.replace("\\", "\\\\").replace('"', '\\"')
PAT = re.compile(r'^\s*(?:\{\s*|T\(\s*)"((?:[^"\\]|\\.)*)"')
def inserir(caminho, chave, valor, irma):
    linhas = caminho.read_text(encoding="utf-8").splitlines(keepends=True)
    nova = (LINHA_IRMA if irma else LINHA_TAB).format(k=esc(chave), v=esc(valor))
    alvo = chave.encode("utf-8")
    pos = None
    for i, ln in enumerate(linhas):
        m = PAT.match(ln)
        if not m:
            continue
        k = m.group(1).encode("utf-8").decode("unicode_escape").encode("latin-1")
        if k == alvo:
            print(f"  ja existe: {chave!r} em {caminho.name}")
            return
        if k > alvo:
            pos = i
            break
    if pos is None:
        sys.exit(f"ERRO: sem ponto de insercao para {chave!r} em {caminho.name}")
    linhas.insert(pos, nova)
    caminho.write_text("".join(linhas), encoding="utf-8")
for chave, trads in NOVAS.items():
    inserir(SRC / "idioma_tab.h", chave, trads["en"], False)
    for cod in IDIOMAS:
        inserir(SRC / f"idioma_{cod}.h", chave, trads[cod], True)
    print(f"inserida: {chave!r}")
print("ok")
