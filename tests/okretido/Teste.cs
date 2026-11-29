// PONTE NATIVA DO .tpk: o OK segurado nao confirma o campo do teclado da
// Samsung (tizen-tpk/OkRetido.cs, compilado aqui como esta no pacote). Campo e
// Janela reproduzem a ORDEM do codigo do host: Voz.cs/Texto.cs (campo.KeyEvent:
// OkCampo.Engolir ANTES da confirmacao direta; true = consumido) e
// Program.Tecla (OkRetido.Janela antes de tudo; o que chega la vai ao C por
// nv_tpk_tecla(nome, desceu)). O diario registra o que o campo confirmou e o
// que o C recebeu, e o teste compara o diario inteiro.
using System;
using System.Collections.Generic;
using NuvioTpk;

static class Teste
{
    static readonly List<string> diario = new List<string>();
    static bool aberto;
    static OkCampo ok = new OkCampo();
    static int falhas;

    // Program.Tecla
    static void Janela(string nome, bool desceu)
    {
        OkRetido.Janela(nome, desceu);
        diario.Add("C:" + nome + (desceu ? "+" : "-"));
    }
    // A tecla com o campo em foco: o campo primeiro; o que ele nao consome sobe a janela.
    static void Tecla(string nome, bool desceu)
    {
        if (aberto && CampoKeyEvent(nome, desceu)) return;
        Janela(nome, desceu);
    }
    // Voz.cs/Texto.cs, campo.KeyEvent
    static bool CampoKeyEvent(string nome, bool desceu)
    {
        if (ok.Engolir(nome, desceu)) return true;
        if (!desceu) return false;
        if (OkRetido.EhOk(nome)) { diario.Add("campo:confirma"); aberto = false; return true; }
        return false;
    }
    static void Abrir() { aberto = true; ok.Abriu(); diario.Add("campo:abre"); }
    static void Zerar() { diario.Clear(); aberto = false; ok = new OkCampo(); OkRetido.Soltar(); }
    static void Conf(bool c, string o) { Console.WriteLine((c ? "  ok: " : "  FALHA: ") + o); if (!c) falhas++; }
    static string D() => string.Join(";", diario);

    static int Main()
    {
        Console.WriteLine("-- OK que abriu o campo, segurado");
        Zerar();
        Tecla("Return", true);            // no Login: o C abre o campo (nv_tpk_tecla)
        Abrir();
        for (int i = 0; i < 60; i++) Tecla("Return", true);   // a TV repete com repeat 0
        Conf(D() == "C:Return+;campo:abre", "60 KEYDOWNs no campo nao confirmam e nao chegam ao C");
        Tecla("Return", false);
        Conf(D() == "C:Return+;campo:abre;C:Return-", "o Up segue para a janela e chega ao C (KEYUP)");
        Tecla("Return", true);
        Conf(D() == "C:Return+;campo:abre;C:Return-;campo:confirma", "o OK seguinte confirma o campo");

        Console.WriteLine("-- Select/KP_Enter tambem sao OK");
        Zerar();
        Tecla("Select", true); Abrir();
        Tecla("KP_Enter", true); Tecla("Select", true);
        Conf(D() == "C:Select+;campo:abre", "Select segurado e KP_Enter no meio nao confirmam");
        Tecla("Select", false); Tecla("KP_Enter", true);
        Conf(D() == "C:Select+;campo:abre;C:Select-;campo:confirma", "solto, KP_Enter confirma");

        Console.WriteLine("-- campo aberto sem OK apertado");
        Zerar();
        Tecla("Return", true); Tecla("Return", false);
        Abrir();
        Tecla("Return", true);
        Conf(D() == "C:Return+;C:Return-;campo:abre;campo:confirma", "o primeiro OK confirma na hora");

        Console.WriteLine("-- perda real de foco (pausa, janela escondida)");
        Zerar();
        Tecla("Return", true);
        OkRetido.Soltar();
        Abrir();
        Tecla("Return", true);
        Conf(D() == "C:Return+;campo:abre;campo:confirma", "a pausa solta: o OK confirma");

        Console.WriteLine("-- outras teclas");
        Zerar();
        Tecla("Return", true); Abrir();
        Tecla("Down", true); Tecla("Down", false);
        Conf(D() == "C:Return+;campo:abre;C:Down+;C:Down-", "setas nao sao engolidas pelo OK retido");
        Tecla("Return", true);
        Conf(!D().Contains("campo:confirma"), "o OK ainda retido depois das setas");

        Console.WriteLine(falhas == 0 ? "okretido: ok" : "okretido: FALHOU");
        return falhas == 0 ? 0 : 1;
    }
}
