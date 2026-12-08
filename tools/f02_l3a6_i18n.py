#!/usr/bin/env python3
# Fluxo 02 Lotes 3-6: chaves novas do leitor de comentario/frase e do Page style.
import pathlib, re, sys
RAIZ = pathlib.Path("/home/ubuntu/nuvio-wt/swarm-f02-l3a6")
SRC = RAIZ / "src"
IDIOMAS = ("ro", "uk", "ru", "fr", "de", "es", "it", "nl", "pl", "tr", "ptpt", "sv",
           "da", "no", "cs", "sk", "sl", "hu", "lt", "bs", "sr", "bg", "el", "id",
           "vi", "ja", "zhcn", "zhtw", "ar")
COLS = ("en",) + IDIOMAS
def t(*v):
    assert len(v) == len(COLS), (len(v), v[0])
    return dict(zip(COLS, v))
NOVAS = {
  "Estilo de página": t("Page style",
    "Stil de pagină", "Стиль сторінки", "Стиль страницы", "Style de page", "Seitenstil",
    "Estilo de página", "Stile della pagina", "Paginastijl", "Styl strony", "Sayfa stili",
    "Estilo de página", "Sidstil", "Sidestil", "Sidestil", "Styl stránky",
    "Štýl stránky", "Slog strani", "Oldalstílus", "Puslapio stilius", "Stil stranice", "Stil stranice",
    "Стил на страницата", "Στυλ σελίδας", "Gaya halaman", "Kiểu trang", "ページスタイル", "页面样式", "頁面樣式",
    "نمط الصفحة"),
  "Órbita": t("Orbit",
    "Orbită", "Орбіта", "Орбита", "Orbite", "Orbit",
    "Órbita", "Orbita", "Orbit", "Orbita", "Yörünge",
    "Órbita", "Orbit", "Orbit", "Orbit", "Orbita",
    "Orbita", "Orbita", "Orbita", "Orbita", "Orbita", "Orbita",
    "Орбита", "Τροχιά", "Orbit", "Quỹ đạo", "オービット", "轨道", "軌道",
    "مدار"),
  "Comentário da comunidade": t("Community comment",
    "Comentariu al comunității", "Коментар спільноти", "Комментарий сообщества", "Commentaire de la communauté", "Community-Kommentar",
    "Comentario de la comunidad", "Commento della community", "Communityreactie", "Komentarz społeczności", "Topluluk yorumu",
    "Comentário da comunidade", "Communitykommentar", "Communitykommentar", "Fellesskapskommentar", "Komentář komunity",
    "Komentár komunity", "Komentar skupnosti", "Közösségi hozzászólás", "Bendruomenės komentaras", "Komentar zajednice", "Komentar zajednice",
    "Коментар на общността", "Σχόλιο κοινότητας", "Komentar komunitas", "Bình luận của cộng đồng", "コミュニティのコメント", "社区评论", "社群留言",
    "تعليق المجتمع"),
  "Frases memoráveis": t("Memorable quotes",
    "Replici memorabile", "Пам'ятні цитати", "Памятные цитаты", "Citations mémorables", "Denkwürdige Zitate",
    "Frases memorables", "Frasi memorabili", "Gedenkwaardige citaten", "Zapadające w pamięć cytaty", "Unutulmaz sözler",
    "Frases memoráveis", "Minnesvärda citat", "Mindeværdige citater", "Minneverdige sitater", "Nezapomenutelné citáty",
    "Nezabudnuteľné citáty", "Nepozabni citati", "Emlékezetes idézetek", "Įsimintinos citatos", "Nezaboravni citati", "Nezaboravni citati",
    "Незабравими цитати", "Αξέχαστα αποσπάσματα", "Kutipan berkesan", "Câu nói đáng nhớ", "印象的なセリフ", "难忘语录", "難忘語錄",
    "اقتباسات لا تُنسى"),
  "Revelar comentário": t("Reveal comment",
    "Dezvăluie comentariul", "Розкрити коментар", "Показать комментарий", "Révéler le commentaire", "Kommentar enthüllen",
    "Revelar comentario", "Rivela commento", "Reactie onthullen", "Odsłoń komentarz", "Yorumu göster",
    "Revelar comentário", "Visa kommentar", "Afslør kommentar", "Avslør kommentar", "Odhalit komentář",
    "Odhaliť komentár", "Razkrij komentar", "Hozzászólás felfedése", "Atskleisti komentarą", "Otkrij komentar", "Otkrij komentar",
    "Разкрий коментара", "Αποκάλυψη σχολίου", "Ungkap komentar", "Hiện bình luận", "コメントを表示", "显示评论", "顯示留言",
    "إظهار التعليق"),
  "Marcar como útil": t("Mark as helpful",
    "Marchează ca util", "Позначити як корисне", "Отметить как полезное", "Marquer comme utile", "Als hilfreich markieren",
    "Marcar como útil", "Segna come utile", "Markeren als nuttig", "Oznacz jako pomocne", "Yararlı olarak işaretle",
    "Marcar como útil", "Markera som hjälpsam", "Markér som nyttig", "Merk som nyttig", "Označit jako užitečné",
    "Označiť ako užitočné", "Označi kot koristno", "Megjelölés hasznosként", "Pažymėti kaip naudingą", "Označi kao korisno", "Označi kao korisno",
    "Маркирай като полезно", "Επισήμανση ως χρήσιμο", "Tandai sebagai membantu", "Đánh dấu là hữu ích", "役に立ったとマーク", "标记为有用", "標記為實用",
    "وضع علامة مفيد"),
  "Este comentário contém spoilers.": t("This comment contains spoilers.",
    "Acest comentariu conține spoilere.", "Цей коментар містить спойлери.", "Этот комментарий содержит спойлеры.", "Ce commentaire contient des spoilers.", "Dieser Kommentar enthält Spoiler.",
    "Este comentario contiene spoilers.", "Questo commento contiene spoiler.", "Deze reactie bevat spoilers.", "Ten komentarz zawiera spoilery.", "Bu yorum spoiler içeriyor.",
    "Este comentário contém spoilers.", "Den här kommentaren innehåller spoilers.", "Denne kommentar indeholder spoilers.", "Denne kommentaren inneholder spoilere.", "Tento komentář obsahuje spoilery.",
    "Tento komentár obsahuje spoilery.", "Ta komentar vsebuje spojlerje.", "Ez a hozzászólás spoilereket tartalmaz.", "Šiame komentare yra spoilerių.", "Ovaj komentar sadrži spojlere.", "Ovaj komentar sadrži spojlere.",
    "Този коментар съдържа спойлери.", "Αυτό το σχόλιο περιέχει spoilers.", "Komentar ini berisi spoiler.", "Bình luận này chứa spoiler.", "このコメントにはネタバレが含まれています。", "此评论包含剧透。", "此留言包含暴雷內容。",
    "هذا التعليق يحتوي على حرق للأحداث."),
  "Revele este comentário quando estiver pronto.": t("Reveal this comment when you're ready.",
    "Dezvăluie acest comentariu când ești pregătit.", "Розкрийте цей коментар, коли будете готові.", "Покажите этот комментарий, когда будете готовы.", "Révélez ce commentaire quand vous êtes prêt.", "Enthülle diesen Kommentar, wenn du bereit bist.",
    "Revela este comentario cuando estés listo.", "Rivela questo commento quando sei pronto.", "Onthul deze reactie wanneer je er klaar voor bent.", "Odsłoń ten komentarz, gdy będziesz gotowy.", "Hazır olduğunuzda bu yorumu gösterin.",
    "Revele este comentário quando estiver pronto.", "Visa kommentaren när du är redo.", "Afslør denne kommentar, når du er klar.", "Avslør denne kommentaren når du er klar.", "Tento komentář odhalte, až budete připraveni.",
    "Tento komentár odhaľte, keď budete pripravení.", "Ta komentar razkrijte, ko boste pripravljeni.", "Fedje fel ezt a hozzászólást, amikor kész van rá.", "Atskleiskite šį komentarą, kai būsite pasiruošę.", "Otkrijte ovaj komentar kada budete spremni.", "Otkrijte ovaj komentar kada budete spremni.",
    "Разкрийте този коментар, когато сте готови.", "Αποκαλύψτε αυτό το σχόλιο όταν είστε έτοιμοι.", "Ungkap komentar ini saat Anda siap.", "Hiện bình luận này khi bạn đã sẵn sàng.", "準備ができたらこのコメントを表示してください。", "准备好后再显示此评论。", "準備好後再顯示此留言。",
    "أظهر هذا التعليق عندما تكون مستعدًا."),
  "Spoilers · revelado": t("Spoilers · revealed",
    "Spoilere · dezvăluit", "Спойлери · розкрито", "Спойлеры · раскрыто", "Spoilers · révélé", "Spoiler · enthüllt",
    "Spoilers · revelado", "Spoiler · rivelato", "Spoilers · onthuld", "Spoilery · odsłonięte", "Spoiler · gösterildi",
    "Spoilers · revelado", "Spoilers · visade", "Spoilers · afsløret", "Spoilere · avslørt", "Spoilery · odhaleno",
    "Spoilery · odhalené", "Spojlerji · razkrito", "Spoilerek · felfedve", "Spoileriai · atskleista", "Spojleri · otkriveno", "Spojleri · otkriveno",
    "Спойлери · разкрито", "Spoilers · αποκαλύφθηκε", "Spoiler · diungkap", "Spoiler · đã hiện", "ネタバレ · 表示済み", "剧透 · 已显示", "暴雷 · 已顯示",
    "حرق · تم الكشف"),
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
