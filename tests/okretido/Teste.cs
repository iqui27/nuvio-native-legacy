// PONTE NATIVA DO .tpk: o OK segurado nao confirma o campo do teclado da
// Samsung (tizen-tpk/OkRetido.cs, compilado aqui como esta no pacote). Campo e
// Janela reproduzem a ORDEM do codigo do host: Voz.cs/Texto.cs (campo.KeyEvent:
// OkCampo.Engolir ANTES da confirmacao direta; true = consumido) e
// Program.Tecla (OkRetido.Janela antes de tudo; o que chega la vai ao C por
// nv_tpk_tecla(nome, desceu)). O diario registra o que o campo confirmou e o
// que o C recebeu, e o teste compara o diario inteiro.
//
// Rodada 4: e-mail -> senha -> Entrar. A confirmacao DIRETA do e-mail (OK no
// campo) abre a senha DENTRO de Terminar(true), com o mesmo OK apertado (como
// o C faz: confirmar o e-mail abre o campo da senha; confirmar a senha poe o
// foco em Entrar, e o OK seguinte que chega ao C entra).
//
// Rodada 5: retencao POR TECLA FISICA e FONTE UNICA (OkRetido) para campo e
// janela: o KeyUp de KP_Enter/Select nao solta o Return retido; o KeyUp do
// Return entregue a JANELA com a senha aberta, ou a pausa com a senha aberta,
// liberam o proximo OK no campo.
using System;
using System.Collections.Generic;
using NuvioTpk;

static class Teste
{
    static readonly List<string> diario = new List<string>();
    static bool aberto;
    static OkCampo ok = new OkCampo();
    static int falhas;
    // Login no C: 0 = sem formulario; 1 = campo do e-mail; 2 = senha; 3 = foco em Entrar.
    static int form;

    // Program.Tecla: OkRetido.Janela antes de tudo; true = nao vai ao C.
    static void Janela(string nome, bool desceu)
    {
        if (OkRetido.Janela(nome, desceu)) return;
        diario.Add("C:" + nome + (desceu ? "+" : "-"));
        if (form == 3 && desceu && OkRetido.EhOk(nome)) { diario.Add("C:entrar"); form = 0; }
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
        if (OkRetido.EhOk(nome)) { ok.Confirmou(nome); diario.Add("campo:confirma"); aberto = false; Terminar(); return true; }
        return false;
    }
    // Terminar(true) -> C: o e-mail confirmado abre a senha na hora; a senha poe o foco em Entrar.
    static void Terminar()
    {
        if (form == 1) { form = 2; Abrir(); }
        else if (form == 2) form = 3;
    }
    static void Abrir() { aberto = true; diario.Add("campo:abre"); }
    static void Zerar() { diario.Clear(); aberto = false; ok = new OkCampo(); OkRetido.Soltar(); form = 0; }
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
        Tecla("Select", true); Tecla("Select", true);
        Conf(D() == "C:Select+;campo:abre", "Select segurado nao confirma");
        Tecla("Select", false); Tecla("Select", true);
        Conf(D() == "C:Select+;campo:abre;C:Select-;campo:confirma", "solto, o Select seguinte confirma");
        Zerar();
        Tecla("Select", true); Abrir();
        Tecla("KP_Enter", true);
        Conf(D() == "C:Select+;campo:abre;campo:confirma", "KP_Enter com o Select retido e outra tecla fisica: confirma");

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

        Console.WriteLine("-- e-mail -> senha -> Entrar (confirmacao direta toma o gesto)");
        Zerar();
        form = 1;
        Tecla("Return", true); Abrir(); Tecla("Return", false);       // gesto 1 abriu o e-mail
        Tecla("Return", true);                                       // gesto 2: confirma o e-mail...
        Conf(D() == "C:Return+;campo:abre;C:Return-;campo:confirma;campo:abre" && form == 2,
             "o OK seguinte confirma o e-mail e a senha abre com ele apertado");
        for (int i = 0; i < 60; i++) Tecla("Return", true);
        Conf(D() == "C:Return+;campo:abre;C:Return-;campo:confirma;campo:abre",
             "o mesmo OK segurado nao confirma a senha nem chega ao C");
        Tecla("Return", false);
        Conf(D().EndsWith("campo:abre;C:Return-") && !OkRetido.Preso, "o KeyUp real solta (e chega ao C)");
        Tecla("Return", true);                                       // gesto 3: confirma a senha
        Conf(form == 3 && D().EndsWith("C:Return-;campo:confirma"), "o OK seguinte confirma a senha (foco em Entrar)");
        for (int i = 0; i < 60; i++) Tecla("Return", true);           // campo fechado: cai na janela
        Conf(!D().Contains("C:entrar") && D().EndsWith("campo:confirma"),
             "esse OK segurado, ja fora do campo, e engolido antes do C: nao aperta Entrar");
        Tecla("Return", false);
        Tecla("Select", true);                                       // gesto 4
        Conf(D().EndsWith("campo:confirma;C:Return-;C:Select+;C:entrar"), "depois do KeyUp, o OK seguinte entra");
        Tecla("Select", false);

        Console.WriteLine("-- gesto tomado pelo campo: so a perda real de foco solta sem KeyUp");
        Zerar();
        form = 2; Abrir();
        Tecla("Return", true);                                       // confirma a senha direto
        Tecla("Return", true);
        Conf(D() == "campo:abre;campo:confirma", "sem KeyUp: preso");
        OkRetido.Soltar();                                           // OnPause / janela escondida
        Tecla("Return", true);
        Conf(D() == "campo:abre;campo:confirma;C:Return+;C:entrar", "a pausa solta: o OK seguinte chega ao C");

        Console.WriteLine("-- OK segurado fora do fluxo (sem campo) chega inteiro ao C");
        Zerar();
        for (int i = 0; i < 5; i++) Tecla("Return", true);
        Tecla("Return", false);
        Conf(D() == "C:Return+;C:Return+;C:Return+;C:Return+;C:Return+;C:Return-", "os holds das outras telas ficam com o C");

        foreach (string alias in new[] { "KP_Enter", "Select" })
        {
            Console.WriteLine("-- Return retido (tomado pela senha) + " + alias + " apertado e solto");
            Zerar();
            form = 2; Abrir();
            Tecla("Return", true);                                   // confirma a senha direto: Return e do campo
            Conf(form == 3 && D() == "campo:abre;campo:confirma", "Return confirma a senha (foco em Entrar)");
            Tecla(alias, true);                                      // tecla fisica nova: entra (aperto legitimo)
            Conf(D() == "campo:abre;campo:confirma;C:" + alias + "+;C:entrar", alias + " e um aperto novo e chega ao C");
            Tecla(alias, false);
            form = 3;                                                // Entrar de novo em foco: so um Return vazado entraria
            for (int i = 0; i < 30; i++) Tecla("Return", true);
            Conf(D() == "campo:abre;campo:confirma;C:" + alias + "+;C:entrar;C:" + alias + "-" && OkRetido.Apertada("Return"),
                 "o KeyUp do " + alias + " nao solta o Return: a repeticao do Return nao chega ao C nem entra");
            Tecla("Return", false);
            Tecla("Return", true);
            Conf(D().EndsWith("C:" + alias + "-;C:Return-;C:Return+;C:entrar"),
                 "solto o Return original, o primeiro Return seguinte entra");
            Tecla("Return", false);
        }

        Console.WriteLine("-- Return retido no campo + KP_Enter no campo: posse separada");
        Zerar();
        form = 1;
        Tecla("Return", true); Abrir(); Tecla("Return", false);
        Tecla("Return", true);                                       // confirma o e-mail; senha abre com Return apertado
        Tecla("KP_Enter", true);                                     // aperto novo: confirma a senha
        Tecla("KP_Enter", false);
        Conf(form == 3 && D().EndsWith("campo:confirma;campo:abre;campo:confirma;C:KP_Enter-"),
             "KP_Enter confirma a senha como aperto novo");
        for (int i = 0; i < 30; i++) Tecla("Return", true);
        Conf(!D().Contains("C:entrar") && OkRetido.Apertada("Return"), "o Return segue retido depois do KP_Enter solto");
        Tecla("Return", false);
        Tecla("Return", true);
        Conf(D().EndsWith("C:Return-;C:Return+;C:entrar"), "solto o Return, o seguinte entra");

        Console.WriteLine("-- fonte unica: KeyUp do Return entregue a JANELA com a senha aberta");
        Zerar();
        form = 1;
        Tecla("Return", true); Abrir(); Tecla("Return", false);
        Tecla("Return", true);                                       // confirma o e-mail; senha abre retida
        Conf(form == 2 && aberto && OkRetido.Apertada("Return"), "senha aberta com o Return retido");
        Janela("Return", false);                                     // o Up vai para a janela, nao para o campo
        Conf(!OkRetido.Apertada("Return"), "a janela soltou o Return na fonte unica");
        Tecla("Return", true);
        Conf(form == 3 && D().EndsWith("C:Return-;campo:confirma"), "o primeiro OK novo confirma a senha");

        Console.WriteLine("-- fonte unica: pausa/retorno com a senha aberta");
        Zerar();
        form = 1;
        Tecla("Return", true); Abrir(); Tecla("Return", false);
        Tecla("Return", true);                                       // senha abre retida
        Tecla("Return", true);
        Conf(form == 2 && D().EndsWith("campo:confirma;campo:abre"), "retido: a repeticao nao confirma a senha");
        OkRetido.Soltar();                                           // OnPause / VisibilityChanged(false)
        Tecla("Return", true);                                       // de volta: OK novo
        Conf(form == 3 && D().EndsWith("campo:abre;campo:confirma"), "depois da pausa o primeiro OK confirma a senha");

        Console.WriteLine(falhas == 0 ? "okretido: ok" : "okretido: FALHOU");
        return falhas == 0 ? 0 : 1;
    }
}
