"""Gera a variante P e o controle U só na pasta preparada a partir de R."""
from hashlib import sha256
from pathlib import Path

assert Path("revisao.txt").read_text().strip() == "8bd42225dbc4e53d01d1d0a74184fb55a8c34c50"


def adaptar(nome, digest, trocas):
    p = Path(nome)
    assert not p.is_symlink() and sha256(p.read_bytes()).hexdigest() == digest, nome
    dados = p.read_text()
    for antes, depois in trocas:
        assert dados.count(antes) == 1, (nome, antes)
        dados = dados.replace(antes, depois)
    p.write_text(dados)


adaptar("R/ParaleloDataSource.kt", "cdf8a2f4cfba3d25a4b629185ff4995b3cc19cdbcd864c5cbb9b32d1f8a37094", [
    ("private val experiment = 0", 'private val experiment = if (Observador.modo == "U") 1 else 0'),
    ("    private var sondaAte = 0L", """    private var sondaAte = 0L
    private var primeiraIsolada = false"""),
    ("            sondaAte = fimSonda", """            sondaAte = fimSonda
            primeiraIsolada = Observador.modo == "P" && pedido < 0 &&
                fimSonda - pos == PRIMEIRO.toLong() && pedacoAtual == PEDACO &&
                fim - fimSonda >= pedacoAtual.toLong()
            Observador.registrarSonda(pos, fimSonda, primeiraIsolada)"""),
    ("        while (pedidos.size < limite && proximoPedido < fim) {",
     """        // Vale para a antecipação, o fim da sonda e o consumo de um futuro pendente.
        val maximo = if (primeiraIsolada) minOf(limite, 1) else limite
        while (pedidos.size < maximo && proximoPedido < fim) {"""),
    ("            pos += n\n            if (sonda) {",
     """            pos += n
            // Registrar antes de encher(). Não usar o sinal para decidir a política.
            if (Observador.retorno && Observador.ate128Ns == 0L) Observador.recebeu(n)
            if (sonda) {"""),
    ("            b = try { f.get(60, TimeUnit.SECONDS) }",
     """            val espera = Observador.contato(pos, f.isDone)
            b = try { f.get(60, TimeUnit.SECONDS) }"""),
    ("            conferirCancelamento()\n            pedidos.remove(pos)",
     """                finally { espera.fim = System.nanoTime() }
            conferirCancelamento()
            pedidos.remove(pos)
            if (primeiraIsolada) {
                check(pos == sondaAte)
                primeiraIsolada = false
                Observador.liberou = System.nanoTime()
            }"""),
    ("        sondaAte = 0L\n", "        sondaAte = 0L\n        primeiraIsolada = false\n"),
])

adaptar("ExtracaoBloco.java", "606809916b5298452e6655a8a59825e21ce40d5211735bc6cad51a5859afba05", [
    ("5_000_000};", "5_000_000, 8_000_000};"),
    ("        public int videos, audios;", """        public int videos, audios;
        public long inicioIdealNs, gargaloNs, anteriorUs;
        public int ordemGargalo;"""),
    ("    public long inicio, primeira, bytes, termino, fechado, cursor = -1;",
     """    public long inicio, primeira, bytes, termino, fechado, cursor = -1;
    private long inicioIdealNs, gargaloNs, anteriorUs;
    private int ordemGargalo;"""),
    ("            pts = t;", """            // Pior déficit acumulado até agora sob consumo ideal a 1x.
            long antes = Math.max(0L, Math.min(audio.cobertura, video.cobertura));
            long necessario = agora - inicio - antes * 1000L;
            if (necessario > inicioIdealNs) {
                inicioIdealNs = necessario;
                gargaloNs = agora - inicio;
                anteriorUs = antes;
                ordemGargalo = amostras.size() + 1;
            }
            pts = t;"""),
    ("            m.alvo = alvo;", """            m.inicioIdealNs = inicioIdealNs;
            m.gargaloNs = gargaloNs;
            m.anteriorUs = anteriorUs;
            m.ordemGargalo = ordemGargalo;
            m.alvo = alvo;"""),
    ("    public long inicio, primeira, bytes, termino, fechado, cursor = -1;",
     """    public long inicio, primeira, bytes, termino, fechado, cursor = -1;
    public long retornoPrimeiro, retorno128, bytes128;"""),
    ("                    DataReader contador = (b, o, n) -> {",
     """                    boolean retorno = parte == 2;
                    long antes = bytes;
                    DataReader contador = (b, o, n) -> {"""),
    ("                            bytes += lidos;", """                            bytes += lidos;
                            if (retorno && retorno128 == 0L) {
                                if (retornoPrimeiro == 0L) retornoPrimeiro = System.nanoTime();
                                if (bytes - antes >= (128L << 10)) {
                                    retorno128 = System.nanoTime();
                                    bytes128 = bytes - antes;
                                }
                            }"""),
])
adaptar("referencia.py", "293f90fd51e1b291a215ce56437c1b1a2d385b073576b7821c1ae03ba87e90a2", [
    ("len(faixas[1]) > 144", "len(faixas[1]) > 216"),
    ("ordem[-1] > 6_000_000", "ordem[-1] > 9_000_000"),
    ("ordem[:300]", "ordem[:420]"),
    ("1/1,5/2,5/5s", "1/1,5/2,5/5/8s"),
    ("5_000_000)])", "5_000_000, 8_000_000)])"),
])

adaptar("ServidorBloco.kt", "659ddefeee8f690f3fd2de5997cf323de7cf586d68cecd9258612a72fe9076ff", [
    ("    var inicioCorpo = 0L", "    var inicioCorpo = 0L\n    var anterior = 0L"),
    ("class Link(val bytesPorSegundo: Long) {",
     """class Link(val bytesPorSegundo: Long, limitada: Boolean) {
    val individual = if (limitada) bytesPorSegundo / 4 else 0L"""),
    ("""    @Synchronized fun reservar(p: Pedido, n: Int): Long {
        val agora = System.nanoTime()
        val de = maxOf(fim, agora)
        if (inicio == 0L) inicio = de
        if (p.inicioCorpo == 0L) p.inicioCorpo = de
        val custo = (n * 1_000_000_000L + bytesPorSegundo - 1) / bytesPorSegundo
        fim = de + custo
        reservados += n.toLong()
        return fim
    }""",
     """    fun reservar(p: Pedido, n: Int, aguardar: (Long) -> Unit): Long {
        val custo = (n * 1_000_000_000L + bytesPorSegundo - 1) / bytesPorSegundo
        if (individual > 0L) {
            // Uma resposta tem apenas um escritor. Esperar a elegibilidade
            // individual sem reter o relógio global nem bloquear outros GETs.
            if (p.inicioCorpo == 0L) p.inicioCorpo = System.nanoTime()
            val duracao = (n * 1_000_000_000L + individual - 1) / individual
            aguardar(maxOf(p.inicioCorpo, p.anterior) + duracao - custo)
        }
        synchronized(this) {
            val de = maxOf(fim, System.nanoTime())
            if (inicio == 0L) inicio = de
            if (p.inicioCorpo == 0L) p.inicioCorpo = de
            fim = de + custo
            p.anterior = fim
            reservados += n.toLong()
            return fim
        }
    }"""),
    ("val link = Link(mib.toLong() * 1024 * 1024)",
     'val link = Link(mib.toLong() * 1024 * 1024, perfil == "limitada")'),
    ("link.reservar(p, tamanho)", "link.reservar(p, tamanho, ::aguardar)"),
    ("            p.enviados += tamanho", """            p.enviados += tamanho
            if (link.individual > 0L)
                check(p.enviados * 1_000_000_000L <= (enviado - p.inicioCorpo) * link.individual)"""),
])

adaptar("MedirBloco.kt", "03c8a7de0e3677170815f7bc25ef6ace0fab55bdc4b81e427ba5b4c0399d9d2f", [
    ("    var bloco = false", '    var modo = "N"\n    var liberou = 0L'),
    ("    var inicioSonda = -1L", """    var inicioSonda = -1L
    var retorno = false
    var primeiroNs = 0L
    var primeiroBytes = 0
    var ate32Ns = 0L
    var ate32Bytes = 0
    var ate128Ns = 0L
    var ate128Bytes = 0

    fun recebeu(n: Int) {
        val agora = System.nanoTime()
        ate128Bytes += n
        if (primeiroNs == 0L) {
            primeiroNs = agora
            primeiroBytes = n
        }
        if (ate32Ns == 0L && ate128Bytes >= 32 * 1024) {
            ate32Ns = agora
            ate32Bytes = ate128Bytes
        }
        if (ate128Bytes >= 128 * 1024) ate128Ns = agora
    }"""),
    ("        inicioSonda = -1L", """        inicioSonda = -1L
        retorno = false
        primeiroNs = 0L
        primeiroBytes = 0
        ate32Ns = 0L
        ate32Bytes = 0
        ate128Ns = 0L
        ate128Bytes = 0"""),
    (" { abertos++ }", """ {
        abertos++
        Observador.retorno = abertos == 3
    }"""),
    ("var dividir = false", "var prioridade = false"),
    ("        dividir = false", "        prioridade = false"),
    ("        dividir = ativa", "        prioridade = ativa"),
    ("Observador.dividir", "Observador.prioridade"),
    ("fun reiniciar(b: Boolean)", "fun reiniciar(b: String)"),
    ("        bloco = b", """        check(b in listOf("N", "P", "U"))
        modo = b
        liberou = 0L"""),
    ("perfil: String, b: Boolean", "perfil: String, b: String"),
    ('perfil, lado == "B"', "perfil, lado"),
    ("    check(Observador.inicioSonda == ex.cursor)",
     '    if (b != "U") check(Observador.inicioSonda == ex.cursor)'),
    ("ultimo - ex.inicio, it.enviados)", "ultimo - ex.inicio, it.enviados, maxOf(0L, it.inicioCorpo - ex.inicio))"),
    ("    check(esperas.isNotEmpty() && ex.marcos.isNotEmpty())",
     """    check((esperas.isEmpty() == (b == "U")) && ex.marcos.isNotEmpty())
    check(Observador.ate128Bytes.toLong() == ex.bytes128)
    check(Observador.primeiroNs <= ex.retornoPrimeiro && Observador.ate128Ns <= ex.retorno128)"""),
    ("}, esperas, lista,", '}, esperas.ifEmpty { "nenhum" }, lista,'),
    ("eventos.abertos, eventos.encerrados, eventos.bytes\n",
     """eventos.abertos, eventos.encerrados, eventos.bytes,
            if (Observador.liberou == 0L) 0L else Observador.liberou - ex.inicio, link.individual,
            m.inicioIdealNs, m.gargaloNs, m.anteriorUs, m.ordemGargalo,
            Observador.primeiroNs - ex.inicio, Observador.primeiroBytes,
            Observador.ate32Ns - ex.inicio, Observador.ate32Bytes,
            Observador.ate128Ns - ex.inicio, Observador.ate128Bytes,
            ex.retornoPrimeiro - ex.inicio, ex.retorno128 - ex.inicio
"""),
])
