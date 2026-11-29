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
using System.Threading;

namespace NuvioTpk
{
    static class OkRetido
    {
        static int preso;   // 1 = um OK desceu na janela e o Up dele ainda nao veio

        public static bool EhOk(string nome) => nome == "Return" || nome == "KP_Enter" || nome == "Select";

        public static void Janela(string nome, bool desceu)
        {
            if (EhOk(nome)) Volatile.Write(ref preso, desceu ? 1 : 0);
        }

        public static void Soltar() => Volatile.Write(ref preso, 0);

        public static bool Preso => Volatile.Read(ref preso) != 0;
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
            if (!desceu) { retido = false; return false; }
            return retido;
        }
    }
}
