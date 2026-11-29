// OK SEGURADO E UM GESTO SO TAMBEM NO CAMPO NATIVO (Fluxo 00, Lote 1). O C
// (src/okgesto.h) engole o OK segurado ate o KEYUP. Mas o campo escondido do
// teclado da Samsung (Voz.cs, Texto.cs) confirma DIRETO no KeyEvent dele, sem
// passar pelo C: o mesmo OK que abriu o campo, ainda apertado, chegaria la como
// KEYDOWNs novos (a TV repete com Time diferente) e confirmaria o campo vazio.
//
// OkRetido acompanha o OK da JANELA (Program.Tecla: toda tecla de main, gl e
// aviso, antes de qualquer atalho). OkCampo, de cada campo nativo, lembra se
// um OK estava descendo quando o campo abriu; esse OK nao confirma ate o Up
// dele. O Up NAO e consumido aqui: segue para a janela e chega ao C como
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
using System.Threading;

namespace NuvioTpk
{
    static class OkRetido
    {
        // 0 = livre; 1 = um OK desceu na JANELA (o C ve o gesto e o filtra la);
        // 2 = o gesto foi TOMADO por um campo nativo na confirmacao direta.
        const int Livre = 0, NaJanela = 1, DoCampo = 2;
        static int estado;

        public static bool EhOk(string nome) => nome == "Return" || nome == "KP_Enter" || nome == "Select";

        // Program.Tecla, antes de tudo. true = engolir (nao segue para o C).
        public static bool Janela(string nome, bool desceu)
        {
            if (!EhOk(nome)) return false;
            if (!desceu) { Volatile.Write(ref estado, Livre); return false; }
            if (Volatile.Read(ref estado) == DoCampo) return true;
            Volatile.Write(ref estado, NaJanela);
            return false;
        }

        // Confirmacao direta no campo: o gesto e dele ate o KeyUp.
        public static void Tomar() => Volatile.Write(ref estado, DoCampo);

        // KeyUp real visto no campo, pausa ou janela escondida.
        public static void Soltar() => Volatile.Write(ref estado, Livre);

        public static bool Preso => Volatile.Read(ref estado) != Livre;
    }

    sealed class OkCampo
    {
        bool retido;

        // Na abertura do campo (fio principal do NUI, depois do foco ir para ele).
        public void Abriu() => retido = OkRetido.Preso;

        // true = o campo engole a tecla e NAO confirma. false = segue a regra do campo.
        public bool Engolir(string nome, bool desceu)
        {
            if (!OkRetido.EhOk(nome)) return false;
            // O KeyUp real termina o gesto aqui tambem, e segue para a janela/C.
            if (!desceu) { retido = false; OkRetido.Soltar(); return false; }
            return retido;
        }

        // Chamar ANTES de Terminar(true) pelo OK: o proximo campo pode abrir
        // dentro de Terminar, ainda com este OK apertado.
        public void Confirmou()
        {
            retido = true;
            OkRetido.Tomar();
        }
    }
}
