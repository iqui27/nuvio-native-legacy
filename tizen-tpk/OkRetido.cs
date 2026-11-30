// OK SEGURADO E UM GESTO SO TAMBEM NO CAMPO NATIVO (Fluxo 00, Lote 1). O C
// (src/okgesto.h) engole o OK segurado ate o KEYUP. Mas o campo escondido do
// teclado da Samsung (Voz.cs, Texto.cs) confirma DIRETO no KeyEvent dele, sem
// passar pelo C: o mesmo OK que abriu o campo, ainda apertado, chegaria la como
// KEYDOWNs novos (a TV repete com Time diferente) e confirmaria o campo vazio.
//
// OkRetido acompanha o OK da JANELA (Program.Tecla: toda tecla de main, gl e
// aviso, antes de qualquer atalho). OkCampo, de cada campo nativo, pergunta a
// OkRetido se o OK que chega esta com a tecla ainda apertada; esse OK nao
// confirma ate o Up dele. O Up NAO e consumido aqui: segue para a janela e chega ao C como
// KEYUP (nv_tpk_tecla(nome, 0)), que solta o gesto la tambem. Pausa ou janela
// escondida (perda real de foco) soltam. Sem relogio, sem Tizen: testado em
// tests/okretido (dotnet).
//
// POSSE NA CONFIRMACAO DIRETA (revisao C, rodada 4): o OK que confirma o campo
// (e-mail) DIRETO no KeyEvent dele nunca passa pela janela nem pelo C. Ao
// confirmar, o campo TOMA o gesto (OkCampo.Confirmou -> OkRetido.Tomar): o
// campo seguinte (senha), aberto com o mesmo OK ainda apertado, nasce retido;
// e os KEYDOWNs desse gesto que cairem na janela (campo ja fechado) sao
// engolidos ANTES do C, que nunca viu o comeco do gesto (nao "aperta Entrar").
// Vale entre campos e janela ate o KeyUp real dele ou a perda real de foco.
//
// FONTE UNICA E POR TECLA FISICA (revisao C, rodada 5): Return, KP_Enter e
// Select sao teclas fisicas distintas (o C as ve como a mesma acao OK, com
// scancodes proprios: src/tpkteclas.c). O estado de cada uma mora SO aqui:
// janela e campos leem e escrevem a mesma tabela. O KeyUp de uma tecla solta
// so ela, venha pelo campo ou pela janela; pausa/janela escondida soltam todas.
// Nenhum campo guarda copia propria (que ficaria velha se o KeyUp fosse para a
// janela ou o app pausasse com a senha aberta).
using System.Collections.Generic;

namespace NuvioTpk
{
    static class OkRetido
    {
        // Por tecla fisica apertada: NaJanela = o C viu o KeyDown e filtra o gesto
        // la; DoCampo = um campo nativo confirmou direto com ela (o C nunca viu).
        const int NaJanela = 1, DoCampo = 2;
        static readonly object trava = new object();
        static readonly Dictionary<string, int> teclas = new Dictionary<string, int>();

        public static bool EhOk(string nome) => nome == "Return" || nome == "KP_Enter" || nome == "Select";

        // Program.Tecla, antes de tudo. true = engolir (nao segue para o C).
        public static bool Janela(string nome, bool desceu)
        {
            if (!EhOk(nome)) return false;
            lock (trava)
            {
                if (!desceu) { teclas.Remove(nome); return false; }
                if (teclas.TryGetValue(nome, out int e) && e == DoCampo) return true;
                teclas[nome] = NaJanela;
                return false;
            }
        }

        // Esta tecla fisica esta apertada (seja qual for o dono do gesto)?
        public static bool Apertada(string nome)
        {
            lock (trava) return teclas.ContainsKey(nome);
        }

        // Confirmacao direta no campo: o gesto desta tecla e do campo ate o KeyUp dela.
        public static void Tomar(string nome)
        {
            if (!EhOk(nome)) return;
            lock (trava) teclas[nome] = DoCampo;
        }

        // KeyUp real desta tecla (campo ou janela).
        public static void Soltar(string nome)
        {
            lock (trava) teclas.Remove(nome);
        }

        // Pausa ou janela escondida: perda real de foco solta todas.
        public static void Soltar()
        {
            lock (trava) teclas.Clear();
        }

        public static bool Preso { get { lock (trava) return teclas.Count > 0; } }
    }

    // O lado do campo nativo (Voz.cs, Texto.cs). Sem estado proprio: tudo em OkRetido.
    sealed class OkCampo
    {
        // true = o campo engole a tecla e NAO confirma. false = segue a regra do campo.
        public bool Engolir(string nome, bool desceu)
        {
            if (!OkRetido.EhOk(nome)) return false;
            // O KeyUp real termina o gesto desta tecla, e segue para a janela/C.
            if (!desceu) { OkRetido.Soltar(nome); return false; }
            return OkRetido.Apertada(nome);
        }

        // Chamar ANTES de Terminar(true) pelo OK `nome`: o proximo campo pode abrir
        // dentro de Terminar, ainda com esta tecla apertada.
        public void Confirmou(string nome) => OkRetido.Tomar(nome);
    }
}
