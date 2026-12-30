# Status do lançamento Nuvio 2.1
> **Canto/B3 · 2026-12-28** — Correção sobre #1485 em `devin/1798498394-canto-b3`, commit `511fd5a01` (base `fa3b31347`). Host Linux GLES2 1920×1080, FROM a 40% com trilhos de 760 e 420 px, sem sobreposição nas capturas corrigidas de 350, 400 e 550 ms. Passou `tests/abrecine.sh`. O harness `tests/player_loading.sh` falha ao compilar também na base. Pendentes revisão visual e FPS em TV real.

Atualizado em **2026-12-30 08:10 UTC**. Este arquivo é o ponto público de retomada: quem continuar o trabalho, em qualquer conta Devin/Claude, começa por aqui e **atualiza este arquivo na mesma branch/PR antes de parar**.

## Regras de continuidade — não negociáveis

1. Trabalhar sempre sobre `origin/integracao/2.1`; nunca modificar `master`; nunca force-push em `integracao/2.1`.
2. Antes de começar: `git fetch origin`, conferir este arquivo, `git log -n 20 --oneline origin/integracao/2.1` e as PRs abertas.
3. Não fazer merge sem autorização explícita do Henrique/Bob. Quando mergear for autorizado, preservar merge commit; não usar squash nem rebase se isso apagar SHAs de revisão.
4. Não deixar trabalho só na VM. Antes de pausar/trocar de conta: commitar, dar push na branch, abrir/atualizar PR e registrar aqui branch, SHA, validação e pendência.
5. Quem retomar trabalho de outra conta não deve presumir nada por relatório verbal: conferir branch/SHA no GitHub. Se uma sessão foi suspensa, tratar trabalho não publicado como indisponível até ela voltar.
6. Mudança visual/foco/input/animação/shader exige capturas externas 1920×1080 e revisão visual; movimento/boot shader também exige FPS em TV real. Host, emulador, ASan/UBSan e compile_matrix não são validação física.
7. Samsung WGT está permanentemente descontinuado. Samsung suportada é `.tpk` nativo (`NV_TPK`/`NV_TPK40`). Não manter nem exigir testes de WGT.
8. Não commitar segredos, tokens, credenciais, keystores, `local.properties`, `.claude/agents/`, screenshots temporários ou logs com dados pessoais.
9. Gate portátil em Linux:
   ```sh
   TMPDIR=/tmp python3 -I tools/run-gates.py --repo . --layer portable --base origin/integracao/2.1
   ```
   Testes extras entram com **um único** `--lote-tests` seguido de todos os scripts; repetir a flag faz só o último rodar.
10. Não fechar issue sem evidência e autorização. Quando houver evidência, comentar SHA/teste exato; não usar `Closes #` se a validação física ainda faltar.

## Estado verificado em 2026-12-30 08:10 UTC

- `origin/integracao/2.1`: **`1c6b044bc`**. Entraram depois do estado anterior [#1575](https://github.com/iqui27/nuvio-native-legacy/pull/1575), [#1576](https://github.com/iqui27/nuvio-native-legacy/pull/1576), [#1577](https://github.com/iqui27/nuvio-native-legacy/pull/1577), [#1578](https://github.com/iqui27/nuvio-native-legacy/pull/1578), [#1580](https://github.com/iqui27/nuvio-native-legacy/pull/1580), [#1583](https://github.com/iqui27/nuvio-native-legacy/pull/1583) (base multiplataforma), [#1594](https://github.com/iqui27/nuvio-native-legacy/pull/1594), [#1595](https://github.com/iqui27/nuvio-native-legacy/pull/1595), [#1596](https://github.com/iqui27/nuvio-native-legacy/pull/1596), [#1568](https://github.com/iqui27/nuvio-native-legacy/pull/1568) (TalkBack TCL físico PASS), [#1571](https://github.com/iqui27/nuvio-native-legacy/pull/1571), [#1598](https://github.com/iqui27/nuvio-native-legacy/pull/1598) (reordenação validada na TCL), [#1601](https://github.com/iqui27/nuvio-native-legacy/pull/1601) (TCL física PASS), [#1604](https://github.com/iqui27/nuvio-native-legacy/pull/1604) (TCL física PASS; fecha #1307), [#1606](https://github.com/iqui27/nuvio-native-legacy/pull/1606), [#1607](https://github.com/iqui27/nuvio-native-legacy/pull/1607), [#1608](https://github.com/iqui27/nuvio-native-legacy/pull/1608), [#1609](https://github.com/iqui27/nuvio-native-legacy/pull/1609), [#1610](https://github.com/iqui27/nuvio-native-legacy/pull/1610), [#1612](https://github.com/iqui27/nuvio-native-legacy/pull/1612), [#1611](https://github.com/iqui27/nuvio-native-legacy/pull/1611) (com correção da janela inicial 180 s do planejador), [#1615](https://github.com/iqui27/nuvio-native-legacy/pull/1615) (inconsistência capa 0 min × Progresso — bug pré-existente provado em base) e [#1614](https://github.com/iqui27/nuvio-native-legacy/pull/1614) (captura de embutida por id/idioma/sessão/geração, fatia de #1538). #1599 fechada como duplicata da #1598. #1585 fechada por vazar detalhes operacionais internos.
- **A/B físico TCL da [#1582](https://github.com/iqui27/nuvio-native-legacy/pull/1582) inocentou a PR**: base `devin/1798622000-ab-base` e candidata ficaram idênticas (27,5 FPS Flow→Progresso, 36 FPS Flow→Avaliações; ~18 FPS em Progresso no Showcase). A queda de FPS em Progresso é **regressão pré-existente da integração**, investigada em paralelo pela sessão API `31c81436dc5a47b5b20b336a5661401b`.
- **Validação física em andamento na TCL** pela T3: branch combinada `devin/1798628000-val-restante4`, HEAD `b655801d17e8692ea3275dbd5fe8bc9ad33d6a7f` = integração `1c6b044bc` + heads atualizados das PRs abertas [#1569](https://github.com/iqui27/nuvio-native-legacy/pull/1569) (`e6d0598af`), [#1572](https://github.com/iqui27/nuvio-native-legacy/pull/1572) (`f62fa60fa`), [#1579](https://github.com/iqui27/nuvio-native-legacy/pull/1579) (`dc669dc1c`), [#1582](https://github.com/iqui27/nuvio-native-legacy/pull/1582) (`88169e8e4`), [#1600](https://github.com/iqui27/nuvio-native-legacy/pull/1600) (`adb2784e8`), [#1603](https://github.com/iqui27/nuvio-native-legacy/pull/1603) (`8315acbdb`) e [#1605](https://github.com/iqui27/nuvio-native-legacy/pull/1605) (`1704117a2`). Merge limpo, portable strict 34/34, `intro_contrib`/`player_contrib`/`localizar_destaque` PASS. A val3 antiga (`5c0792e9b`) está obsoleta e não deve ser usada. Restrições TCL: APK release ARMv7 assinado, `install -r` após KEYCODE_HOME, nunca uninstall/pm clear/debug, sem criar/excluir perfis, sem downvote real no AniSkip.
- PRs abertas na 2.1 além da val4: [#1540](https://github.com/iqui27/nuvio-native-legacy/pull/1540) (retrabalhada em `c5eaae230`, portable 34/34 — aguarda novo A/B físico na LG C9, que segue fora da rede), [#1597](https://github.com/iqui27/nuvio-native-legacy/pull/1597) (corrida residual cancelamento+seek+reconexão corrigida em `0e67a9e1e`, 91/91 servidor + 34/34 gates; reteste independente na sessão API `1b3cb0948fa54be79d6412c6e3aa58e7`; depende de deploy coordenado do servidor), [#1602](https://github.com/iqui27/nuvio-native-legacy/pull/1602) (bloqueada sem Samsung física), [#1613](https://github.com/iqui27/nuvio-native-legacy/pull/1613) (RTL busca — validação visual/RTL pendente), [#1616](https://github.com/iqui27/nuvio-native-legacy/pull/1616) (TPK40 HEVC experimental — Samsung), [#1617](https://github.com/iqui27/nuvio-native-legacy/pull/1617) (#1340 interface 115% TPK — CI 3/3, aguarda visual/S90C). Multiplataforma #1584/#1586–#1592 segue congelada por decisão de Bob até depois da 2.1.
- Issues: **24 abertas** (eram 54 no início da reta). Todas as restantes são trabalho real: features aprovadas em implementação (#1538, #845, #850, #1287, #797, #720, #304, #1340, #494, #764, #342, #1286, #260, #695), bugs Samsung/codec dependentes de aparelho físico (#1403, #315, #736) e itens de release/backend (#1428, #1387, #1424, #1420, #354, #961).
- Frentes paralelas ativas: workflow orquestrador `0aeca791dae64864b4aed16a50fcb83b` (tracker 85 issues: 61 fechadas, 24 abertas); Greeting `1bbb4d5cf4284ab3acf36d6f150fdcd2` agora na análise/implementação de #764 (USB write-ahead cache); sessões API Fusion concluídas cobrindo progresso zero, playback #1572/#1603, catálogo #1569/#1579/#1600, revisão #1605, #1538, #1340 e Samsung/codecs — várias correções objetivas já incorporadas nos heads da val4.
- Backend de produção continua bloqueado sem credencial Cloudflare; nenhuma escrita em D1/Workers foi feita. Artefatos de release: preparar somente, não publicar até ordem explícita de Bob.

## Histórico — estado verificado em 2026-12-30 00:58 UTC


- `origin/integracao/2.1`: **`379043d6d`**. Entraram depois do estado anterior [#1506](https://github.com/iqui27/nuvio-native-legacy/pull/1506), [#1508](https://github.com/iqui27/nuvio-native-legacy/pull/1508), [#1543](https://github.com/iqui27/nuvio-native-legacy/pull/1543), [#1547](https://github.com/iqui27/nuvio-native-legacy/pull/1547), [#1552](https://github.com/iqui27/nuvio-native-legacy/pull/1552), [#1566](https://github.com/iqui27/nuvio-native-legacy/pull/1566), [#1567](https://github.com/iqui27/nuvio-native-legacy/pull/1567), [#1570](https://github.com/iqui27/nuvio-native-legacy/pull/1570) e [#1574](https://github.com/iqui27/nuvio-native-legacy/pull/1574). O freeze temporário de `src/player.c`, `src/app.c`, `src/main.c`, `src/home.c`, `src/idioma*` e tabelas i18n terminou.
- Validação física LG C9 concluída para a pilha principal. R5 passou perfil/configuração, QR/resgate, cancelamento, Dock funcional, deep link T2E5, Página Corrida, Avatar Studio, player/legenda inglesa e tradução IA 200/503/429; falhou só a confirmação Companion porque o laboratório não emitia `parear_pendente`. R6, depois da correção do fixture, passou confirmação na TV, recusa explícita, reemissão, aceite, reconexão após reiniciar o app, revogação e restauração original. Recomendação física cumprida: #1506/#1508/#1543/#1547/#1552 mergeadas.
- PRs abertas agora: [#1540](https://github.com/iqui27/nuvio-native-legacy/pull/1540), [#1568](https://github.com/iqui27/nuvio-native-legacy/pull/1568), [#1569](https://github.com/iqui27/nuvio-native-legacy/pull/1569), [#1571](https://github.com/iqui27/nuvio-native-legacy/pull/1571) e [#1572](https://github.com/iqui27/nuvio-native-legacy/pull/1572). #1540 passou visual/funcional, mas teve 9 janks na abertura; o T3 está fazendo A/B baseline `9c39ba819` × candidato `46a5526c0` antes de merge. #1568 aguarda validação visual/TalkBack física. #1569 tem CI vermelha. #1571/#1572 formam stack VOD e exigem validação física antes de merge.
- Pré-merge local da integração atual + #1506/#1508/#1540 passou limpo, com `tools/idiomas.py` 18.123×30 e portable/módulos `PASS=44 WARN=0 SKIP=0 FAIL=0`, incluindo Companion, legendas, deep link, esmaecer e Avatar. Isso foi evidência host, não substituto da validação física já citada.
- Issues: **56 abertas** na contagem de 00:56 UTC; #1339 foi fechada com evidência física, mas a nova #1581 entrou. Fechadas nesta reta com evidência/decisão: #1330, #1000, #1510, #765 e #1339. #1510/#765 foram fechadas porque o relato primário era Samsung `.wgt`, plataforma descontinuada; Samsung suportada é `.tpk` nativo. #1212/#1337 seguem candidatas fortes por evidência host, mas ainda não foram fechadas sem decisão explícita.
- Backend de produção autorizado por Bob continua bloqueado antes de qualquer escrita: não há `CLOUDFLARE_API_TOKEN`/Wrangler autenticado na VM nem no `oracle-vps`. Nenhuma migração D1/deploy de produção foi feita. Artefatos de release: preparar somente; não publicar até ordem explícita.
- Decisões de produto registradas por Bob continuam: fazer/analisar #494, #845, #850, #1287, #797, #720, #304, #1307, #1340, #1393, #1427 e #1538; #1420/#354 logo depois da 2.1; #260 adiado. #1566 e #1567 já entraram como primeiras fatias seguras de #494/#845; #1574 já ligou a confirmação do diálogo à identidade AniSkip exibida; #1568 é a primeira fatia de #850 aguardando validação.
- Workflow/tracker externo continua na sessão API `0aeca791dae64864b4aed16a50fcb83b`; Greeting segue triagem fina das issues. O laboratório isolado `linav` foi estendido até ~22:05 BRT para o A/B da Dock; não usar bases Pinggy antigas expiradas.

## Histórico — estado verificado em 2026-12-29 13:45 UTC

- `origin/integracao/2.1`: **`1180b29a4`**. Gate portátil Linux nesta árvore: `PASS=34 WARN=0 SKIP=0 FAIL=0` (`/tmp/gates-1180.log` na sessão `765676b070be46189f11eae9fd045407`). Deploy/publicação de serviços continua separado e pendente.
- Mergeadas nesta reta final além da fila anterior: [#1450](https://github.com/iqui27/nuvio-native-legacy/pull/1450), [#1475](https://github.com/iqui27/nuvio-native-legacy/pull/1475), [#1529](https://github.com/iqui27/nuvio-native-legacy/pull/1529), [#1531](https://github.com/iqui27/nuvio-native-legacy/pull/1531), [#1532](https://github.com/iqui27/nuvio-native-legacy/pull/1532), [#1533](https://github.com/iqui27/nuvio-native-legacy/pull/1533), [#1534](https://github.com/iqui27/nuvio-native-legacy/pull/1534), [#1535](https://github.com/iqui27/nuvio-native-legacy/pull/1535), [#1454](https://github.com/iqui27/nuvio-native-legacy/pull/1454) e [#1429](https://github.com/iqui27/nuvio-native-legacy/pull/1429). #1454 teve validação física C9 de controle, FPS, fontes, retomada e saída; #1429 teve comparação base × candidata na C9 com vidro ativo, reproduzindo painéis `srgb(0,0,0)` na base e vidro visível na candidata.
- Workflow da API para zerar issues: 13 das 80 originais estavam fechadas e 67 abertas no último rollup; 32 dependiam de TV física e 8 de decisão de produto. Tracker externo: sessão `0aeca791dae64864b4aed16a50fcb83b`, workflow `wfr-b21c8df121624d6da89e58733e722833` e retomada `wfr-3d2ec4778e304825bf71957298c5b1cb`.
- PRs abertas agora: [#1470](https://github.com/iqui27/nuvio-native-legacy/pull/1470) em conciliação contra a integração atual pela sessão externa `aed38ab8c2e74ee0b3dc2eaad721962a`; [#1453](https://github.com/iqui27/nuvio-native-legacy/pull/1453) aguarda a #1470 para descarte como substituída; [#1506](https://github.com/iqui27/nuvio-native-legacy/pull/1506)/[#1508](https://github.com/iqui27/nuvio-native-legacy/pull/1508) seguem seguradas até ambiente backend isolado, validação C9 e decisão explícita sobre produção; [#1484](https://github.com/iqui27/nuvio-native-legacy/pull/1484) está substituída exceto pela fatia de performance da Dock em extração pela Greeting; [#1483](https://github.com/iqui27/nuvio-native-legacy/pull/1483) está obsoleta como PR única e resta dividir Fluxo00/Estreia/Novidades/Ritmo/Aurora.
- Não repetir como regressão das PRs já mergeadas: `tests/ajustes_tri_blades.sh` falha igualmente na base por `Forma dos cartões: Pôsteres`; `nav21` tinha 13 invariantes falhando no head integrado `304b815c8` segundo a validação macOS externa. Esses dois problemas são dívida objetiva da integração e precisam de correção própria.
- A C9 foi usada para validações físicas com injeção por `/tmp/nuvio-key`; os ajustes temporários de vidro/efeitos usados na comparação da #1429 foram restaurados (`ajustes.txt` e `ajustes-p1.txt`).

## Histórico — estado verificado em 2026-12-29 01:20 UTC

- `origin/integracao/2.1`: **`60e9eea1d`** — head publicado depois dos merges das PRs [#1489](https://github.com/iqui27/nuvio-native-legacy/pull/1489), [#1491](https://github.com/iqui27/nuvio-native-legacy/pull/1491), [#1496](https://github.com/iqui27/nuvio-native-legacy/pull/1496), [#1501](https://github.com/iqui27/nuvio-native-legacy/pull/1501), [#1498](https://github.com/iqui27/nuvio-native-legacy/pull/1498), [#1503](https://github.com/iqui27/nuvio-native-legacy/pull/1503), [#1504](https://github.com/iqui27/nuvio-native-legacy/pull/1504) e [#1505](https://github.com/iqui27/nuvio-native-legacy/pull/1505). Validação local da árvore `5f146fe75ceb` antes da #1496: `PASS=34 WARN=0 SKIP=0 FAIL=0`; a própria #1496 passou portable/CI 3/3 e `tests/ios_m3_i18n.sh` com 16.820 entradas × 30 idiomas. Deploy de produção dos serviços continua separado e pendente.
- A fila de bugs desta sessão foi mergeada em 2026-12-28: #1430–#1439, #1447, #1456, #1457, #1459, #1460, #1461, #1462, #1463, #1464, #1466, #1467, #1465, #1468, #1469 e #1473; a documentação anterior entrou pela #1471/#1472. Nada disso foi squash/rebaseado; os merge commits foram preservados. As PRs externas/originais #1426, #1441, #1444 e #1425 foram fechadas como substituídas pelas PRs carregadas/corrigidas.
- A triagem fina das **80 issues abertas** foi concluída nesta data. Cópia versionada: [`docs/issues/triagem-80-issues-2026-12-27.md`](issues/triagem-80-issues-2026-12-27.md).
- Resultado da triagem: 2 candidatas fortes a fechar, 20 provavelmente corrigidas mas dependentes de validação, 18 ainda abertas, 21 parcialmente abertas, 8 features ausentes, 9 suporte/decisão de produto e 2 duplicadas/associadas. Complexidade: 11 P, 41 M, 28 G.
- Bob esclareceu que a 2.1 foi publicada por engano antes de finalizar; por isso a release pública estava incompleta e só tinha parte dos artefatos Samsung. Completar/republicar os pacotes continua pendência operacional.
- Retomada em 2026-12-27: o fallback Tizen da #1436 foi ampliado em `957b869a6`, preservando o ABI legado e cobrindo recusa, callback tardio, saída de Cinema B e som no fallback; a CI ficou `3/3` verde. A #1330 foi reimplementada e publicada na [#1447](https://github.com/iqui27/nuvio-native-legacy/pull/1447), head `22c9641f6`, também com CI `3/3` verde. A causa exata da recusa Gemini ainda depende de confirmação com uma resposta de erro sanitizada do reporter; a issue não foi fechada.

### Tailnet Android 16 KB — 2026-12-28

- Linux em `5f146fe75`, Go 1.27.5 e NDK 27.2.12479018. Antes da #1480 o RELRO arm64 terminava em `0x14b5000` e falhava. Com a #1480 termina em `0x14b8000`. APKs debug completo e Lite arm64 passaram com 7/7 bibliotecas de 64 bits alinhadas. Lite armv7 contém a biblioteca de 32 bits. Os três passaram no zipalign. Em `acbe8fad0`, branch `devin/1798499160-android-kotlin-release`, correção `77ba89ada` para o log gerado pelo daemon Kotlin que fazia `--check-tree` falhar após build bem-sucedido.
- Na máquina de assinatura, com Go e SDK configurados, executar `bash tools/tailnet/build.sh android` e `bash tools/release-android.sh` com o mesmo cache (`NUVIO_TAILNET`, padrão `~/.cache/nuvio-tailnet`). Conferir `lib/<abi>/libnuviotail.so` nas duas ABIs do completo e na ABI de cada Lite. Sem ela o build avisa e o menu Fora de casa some. Pendentes configuração de servidor, motor P2P do completo, assinatura oficial, conferência dos APKs finais e validação física em aparelho de 16 KB.

### Prontidão do Worker de recomendações — 2026-12-28

- Base `72639a730`, branch `devin/1798497263-worker-e2e-linux`, testes `dd2dbf89b` e `dd8892059`. Node 24.22.3 com os registros de `vtregenvio` e Playwright local passou 286/286. As cinco suítes HTTP com D1 local passaram 292 verificações, incluindo a ordenação da comunidade com datas distintas. A rota do Oscar devolveu 78 filmes internacionais distintos e Forrest Gump na trilha de melhor filme.
- #1468, #1473 e #1482 entram juntas no Worker `nuvio-recomendacoes`. O diff de servidor de `03b7aa9c0^..72639a730` dispensa novas migrações e bindings. Em `servidor/recomendacoes`, `npx wrangler@4.177.0 deploy --dry-run --keep-vars` passou pelo guard. Publicação pendente. Antes de publicar, conferir versão ativa e ponto de rollback, diferenças desde essa versão, D1, KVs, serviços, Durable Objects, variáveis e configuração de IA da conta. Seguir [publicação da API](../servidor/recomendacoes/README-ADMIN.md) com `--keep-vars`. Conferir saúde, trilhas e assistente autenticado com e sem `?pecas=1`. Validação física T3 continua pendente.

### Rodada de divisão da #1483 — 2026-12-29 00:15 UTC

- [#1504](https://github.com/iqui27/nuvio-native-legacy/pull/1504) entrou na integração como a primeira fatia server-only da [#1483](https://github.com/iqui27/nuvio-native-legacy/pull/1483), preservando a autoria de Henrique Rocha no commit original. Escopo: contratos 030/Workers de pareamento Companion, reserva de código até confirmação na TV, troca de aparelho sem derrubar a sessão anterior, Diário separado do perfil infantil e estado da segunda faixa/tradução no Companion. Validação local antes do merge: 79/79 testes de `servidor/recomendacoes` nos arquivos diretamente afetados, 87/87 em `servidor/juntos`, dry-run `wrangler --keep-vars` dos dois Workers e CI 3/3. Integração resultante: `fad0d566c`.
- O merge da #1504 **não** aplicou migração nem publicou Worker. A operação de produção continua pendente e deve seguir a ordem documentada na PR: aplicar `migracao-030-companion-pareamento.sql` uma vez no D1 legado, publicar Juntos, publicar Recomendações com `--keep-vars`, verificar pareamento/Companion e só então distribuir app dependente.
- As capturas host da [#1470](https://github.com/iqui27/nuvio-native-legacy/pull/1470) foram geradas no head `df86eaa53` e postadas na PR: 113 PNGs 1920×1080 com `SHA256SUMS.txt` verificado, divididos em cinco contatos temáticos. Limitação registrada: a VM não tinha parte dos assets/logos reais, então há placeholders/iniciais; continua faltando revisão visual humana, FPS/TV física, macOS, Windows/libmpv e provedor real.
- A #1483 avançou para `ba43c11a0`: `e03b93bd8` firmou `ritmo21_shot` em máquina ocupada/virada de minuto e a [#1507](https://github.com/iqui27/nuvio-native-legacy/pull/1507) corrigiu o `-Werror=format-truncation` de `estreia21_regra` no GCC. Validação real no head final da branch: `bash tests/ritmo21_shot.sh /tmp/ritmo-ba43` passou completo (`ritmo21_shot ok`, `farol_shot: tudo ok`) e `bash tests/estreia21_regra.sh` passou no Linux/GCC. TV/FPS/som/QR e deploy continuam pendentes.
- Plano concreto de divisão restante da #1483: (1) contratos 030/Workers — **feito na #1504**; (2) Companion no app — **extraído na #1506**; (3) segunda legenda manual + tradução IA — **extraído na #1508**; (4) persistência/contas/perfil + Avatar Studio; (5) Fluxo 00/estreia/migração; (6) Novidades/passeio; (7) Aurora/mural/gfx por último. Cada fatia deve preservar autoria, subir em PR separada, repetir os harnesses específicos e não mergear fatias visuais sem capturas e aprovação visual/FPS quando aplicável.

### Divisão Companion/legendas da #1483 — 2026-12-29 00:45 UTC

- A fatia intermediária `devin/1798500678-companion-legendas-app` foi substituída por uma pilha semântica de duas drafts, preservando autoria de Henrique Rocha nos quatro commits. **Nada foi mergeado** e não houve deploy/migration D1.
- [#1506](https://github.com/iqui27/nuvio-native-legacy/pull/1506), `devin/1798503857-companion-app @ fade6099b`: Companion no app — convite, pareamento/controle, Ajustes, celular, teclado e seleção remota das faixas principais; 55 arquivos, +2160/-462, 5 chaves/tabela. CI 3/3. Validação independente nesta sessão: `tools/idiomas.py` ok, `tests/companion21_app.sh` PASS e `tests/companion.sh` PASS. A arte original `companion-512.png` foi restaurada; a conversão BMP foi descartada porque `deploy/app/art` já usa PNGs.
- [#1508](https://github.com/iqui27/nuvio-native-legacy/pull/1508), `devin/1798504462-legendas-ia-player @ 565bec059` empilhada sobre #1506: segunda legenda manual, tradução IA, consentimentos, player/UI e 26 chaves/tabela; diff incremental de 88 arquivos, +4193/-558. CI 3/3 e portable relatado `PASS=40 WARN=0 SKIP=0 FAIL=0` com `companion21_app`, `companion`, `legendas_traducao_ui`, `ialegenda_player`, `farol_consent` e `ialegtrad`. Validação independente nesta sessão: `tools/idiomas.py` 16851×30 ok, `companion21_app` PASS e `ialegtrad` PASS.
- A branch preliminar `devin/1798503987-legendas-duplas-ia` ficou **descartada para integração** (pré-restauração do PNG e sem PR); não usar nem rebasear a partir dela.
- As únicas diferenças intencionais da pilha final frente à intermediária são partes que não pertencem a Companion/legendas: três arquivos do rótulo `FONTE_TEXTO` “Do add-on completo”, `tests/ajustes_unificar.c` sobre armazenamento e o stub de telemetria de `tests/login418_rede.c`. Elas ficam para as fatias próprias; `login418` passou sem o stub.
- Evidência visual host: 15 capturas 1920×1080 incorporadas nas PRs (8 convite/pareamento, 5 player/seletor, 2 consentimento geral Sense). Bob respondeu **“aprovado”** em 2026-12-29 01:16 UTC depois de ser questionado explicitamente sobre os dois heads; `VEREDITO OK` visual foi registrado na #1506 para `fade6099b` e na #1508 para `565bec059`. Continua bloqueado antes de merge: capturas antes/depois e estados adicionais de teclado/pareamento/envio de falas/falha/cota podem ajudar, mas o bloqueio obrigatório agora é macOS, FPS/TV real, QR físico, controle pareado, vídeo longo/saltos e troca de perfil. Se um head mudar, o veredito daquele head deixa de valer.
- Ordem recomendada depois dos gates: #1506 → #1508 → #1470. A cruza #1470 em 32 arquivos e combina limpo; a pilha cruza 34 e conflita nas 31 tabelas entre as chaves “A tradução…” e “A transmissão oficial é de %s.”. Quem entrar depois precisa rebase semântico preservando as três chaves ordenadas, revisão dos hunks automáticos de `app/player` e revalidação.

### Rodada Fusion/API — 2026-12-28 22:55 UTC

- Bob pediu para acelerar com a API da outra conta. Foram abertas sessões Fusion diretas para #1470, #1453, #1429, #1454, release, servidor, #1483, #1484, #1485, #1488, revalidação da #1475, correção da #1485, tailnet Android 16 KB, baseline iOS e extração da #1484. Resultados publicados estão nas PRs citadas abaixo; sessões ainda ativas não devem ser tratadas como evidência até reportarem.
- [#1489](https://github.com/iqui27/nuvio-native-legacy/pull/1489) entrou na integração: o fluxo de release não exige mais WGT/libass WASM e confere 2 IPKs, 3 APKs, 4 TPKs nativos e 2 bibliotecas de atualização. Não houve publicação, assinatura ou deploy; build completo e T3 continuam pendentes.
- [#1491](https://github.com/iqui27/nuvio-native-legacy/pull/1491) entrou na integração: testes/status do Worker e do cliente E2E agora rodam em Linux/Node 24; a validação relatada foi 286/286, 292/292 HTTP D1 local, portable 34/34 e CI 3/3. O deploy real do Worker continua dependendo de operador Cloudflare autenticado.
- Na branch da [#1470](https://github.com/iqui27/nuvio-native-legacy/pull/1470), entraram [#1490](https://github.com/iqui27/nuvio-native-legacy/pull/1490) (Turbo HLS preserva referências e cai para reprodução direta ao exceder capacidade), [#1495](https://github.com/iqui27/nuvio-native-legacy/pull/1495)+[#1488](https://github.com/iqui27/nuvio-native-legacy/pull/1488) (traduções da TV ao vivo e siglas da classificação) e [#1494](https://github.com/iqui27/nuvio-native-legacy/pull/1494) (choque de gravações conta simultaneidade real). Revisão host profunda do head `dee447a85591`: merge limpo com `integracao/2.1` `5f146fe75ceb`, build Linux OK, portable `35 PASS / 1 WARN diff-hex-audit`, CI 2/2 e nenhum bloqueador funcional reproduzido restante. As duas falhas extras do Guia eram contratos de harness desatualizados e foram corrigidas pela [#1502](https://github.com/iqui27/nuvio-native-legacy/pull/1502), mergeada na branch da #1470 em `df86eaa53`: T6 passou a esperar a cápsula em `REL_TOPO` (`35`; 31 é o destino final da folha) e o contrato de fill passou a aceitar `> .95` porque as folhas novas têm uma única camada de tela cheia. F05 completo passou e o contrato de painel isolado passou com diferença visual máxima de 1 nível nas 12 combinações. Capturas/revisão visual, Windows/libmpv, provedor real, macOS, FPS e TV física continuam bloqueando.
- [#1492](https://github.com/iqui27/nuvio-native-legacy/pull/1492) entrou na branch da [#1475](https://github.com/iqui27/nuvio-native-legacy/pull/1475): 170 chaves Sense/séries/pessoas completadas nas 31 tabelas; gate relatado `PASS=36 FAIL=0`, `tools/idiomas.py` ok e 0 achado novo nos arquivos tocados. Head da branch: `b33798775613`. A revalidação completa encontrou 26 chaves inglesas restantes; a correção #1500 já entrou na branch. Não mergear em `sense/bloco1-parar-de-errar` antes de decidir a ordem, porque isso invalida o `VEREDITO OK` da #1445.
- [#1493](https://github.com/iqui27/nuvio-native-legacy/pull/1493) entrou na branch da [#1454](https://github.com/iqui27/nuvio-native-legacy/pull/1454), corrigindo apenas o link/stubs do teste Linux `fontesmortas_orcamento`. A #1454 continua draft/bloqueada por paridade visual e TV física.
- Vereditos de análise sem merge: [#1429](https://github.com/iqui27/nuvio-native-legacy/pull/1429) continua draft bloqueada por LG C9/capturas/aprovação visual; [#1484](https://github.com/iqui27/nuvio-native-legacy/pull/1484) não tem commit isolado inconteste e deve ser extraída em fatias pequenas; [#1485](https://github.com/iqui27/nuvio-native-legacy/pull/1485) deve ser segurada porque a curva do player atravessa texto/trilho no host GLES2. A correção desse bloqueador foi publicada na PR empilhada [#1497](https://github.com/iqui27/nuvio-native-legacy/pull/1497), head `fbdb835f8`: capturas GLES2 1920×1080 em 350/400/550/900 ms mostram a linha encolhendo com o logo e o texto lateral entrando depois; portable relatado 30/30 e CI 2/2. Por mexer em movimento visual, #1497/#1485 continuam sem merge até revisão visual, macOS e FPS/TV real.
- [#1453](https://github.com/iqui27/nuvio-native-legacy/pull/1453) foi confirmada como integralmente contida na branch da #1470 (`0` commits exclusivos). Manter aberta até a #1470 integrar e então fechar como substituída se ainda existir; não rebasear nem criar PR independente.
- [#1496](https://github.com/iqui27/nuvio-native-legacy/pull/1496) entrou na integração em `acbe8fad0`: o teste iOS M3 não consulta mais uma baseline anterior ao catalão e valida as 30 tabelas atuais. Continuam pendentes macOS/Xcode, simulador, dispositivo, canal Apple, assinatura/provisionamento e archive/exportação.
- [#1501](https://github.com/iqui27/nuvio-native-legacy/pull/1501) entrou na integração em `88ea90603`: `.gitignore` Android cobre somente logs gerados `/.kotlin/errors/errors-*.log`, evitando falso bloqueio de `--check-tree` depois de build bem-sucedido. A validação Linux da tailnet 16 KB já reproduziu o RELRO antigo/alinhado e os 3 APKs debug zipalinhados; assinatura oficial, configuração Supabase/`TV_LOGIN_WEB_BASE_URL`, motor P2P e aparelho 16 KB continuam pendentes.
- Revisão host da [#1483](https://github.com/iqui27/nuvio-native-legacy/pull/1483): **segurar e dividir** por contratos 030/Workers, Companion, legendas manual/IA, persistência/Studio e Aurora por último. Portable 34/34, Juntos 87/87, Recomendações 91/91 e vários harnesses passaram; naquela revisão `ritmo21_shot` abortava em Mesa e `estreia21_regra` falhava com GCC `-Werror`, bloqueios resolvidos depois conforme a seção de divisão acima. Há 190 PNG de evidência; TV/FPS/som/QR e publicação continuam pendentes. A ordem operacional de servidor é D1 legado 024→030 uma vez, depois Juntos → Recomendações → app; nenhuma migration/deploy foi feita.
- Revalidação da [#1475](https://github.com/iqui27/nuvio-native-legacy/pull/1475) depois da #1492: portable 34/34, idiomas ok, varredura sem novos achados e `sense_peca`/`sense_acao` PASS inclusive ASan/UBSan, mas restam 26 chaves inglesas misturadas (`There are dois films.`, etc.). A correção [#1500](https://github.com/iqui27/nuvio-native-legacy/pull/1500) foi mergeada na branch da #1475 (`02c584cf9`), zerando o fallback PT em `IDIOMA_EN` nos casos reproduzidos. Continua obrigatório preservar a #1445 no SHA visualmente aprovado até TV real/merge autorizado; depois a #1475 deve ser redirecionada para `integracao/2.1` e passar por capturas/aprovação visual/voz/OK/TV/FPS. Smoke UI host da #1492/#1475 no commit `4b18e255c` passou em Home PT, detalhe/elenco, painel Sense com fallback offline, troca ao vivo PT/EN/RU, cirílico sem tofu/mojibake, busca por teclado e agenda/lembretes, sem crash/U+FFFD. Isso **não** validou TMDB/Sense online porque faltavam `TMDB_API_KEY`, Supabase e `TV_LOGIN_WEB_BASE_URL`; metadados do catálogo offline ficaram parcialmente no idioma original. Observação não conclusiva para investigação separada: possível corrida assíncrona na busca SDL (`fa`) durante carregamento, sem comparação com base.
- A primeira fatia da [#1484](https://github.com/iqui27/nuvio-native-legacy/pull/1484) foi publicada na [#1499](https://github.com/iqui27/nuvio-native-legacy/pull/1499): apenas `PV_CARD_FOCO`, com autoria de Henrique preservada, portable/CI verdes, recorte ASan/UBSan 8/8 e capturas GLES. Como é shader/visual/performance, não mergear sem revisão visual e FPS/TV real.
- A segunda fatia da #1484 isola a sombra sob a arte opaca da Home e do Hero em `devin/1798511918-sombra-cartao`, código `35546201f` sobre `f26a6f4e5`, extraído de `5fbe2943c` com autoria preservada. Portable 34/34, recorte ASan/UBSan 8/8. Em GLES 1920×1080, o cartão de 512×288 reduziu a área de sombra de 225.600 para 102.720 pixels, com diferença máxima de um nível por canal. A simulação com #1499 passou nos casos de foco e sombra. Base e fatia reproduzem 13 falhas em pausa/empurra e os mesmos símbolos ausentes no link de `farol_dica`. Pendente medir FPS em TV real durante navegação e conferir fades e trailer no cartão.

### Rodada de integração externa — 2026-12-28 tarde UTC

- [#1462](https://github.com/iqui27/nuvio-native-legacy/pull/1462) entrou antes desta rodada em `507735d52` com diagnóstico Gemini sanitizado/especifico; #1330 continua aberta até confirmação do reporter.
- [#1464](https://github.com/iqui27/nuvio-native-legacy/pull/1464) foi mergeada em `bf1897632`: webOS passa a abrir título pelos parâmetros de launch, recusa link truncado acima de `DL_URL_MAX` e extrai somente `contentTarget`/`url` da raiz do JSON. A externa [#1426](https://github.com/iqui27/nuvio-native-legacy/pull/1426) foi fechada como substituída. [#1339](https://github.com/iqui27/nuvio-native-legacy/issues/1339) continua aberta porque falta validação física em LG/webOS.
- [#1466](https://github.com/iqui27/nuvio-native-legacy/pull/1466) foi mergeada em `31b928fdf`: sincroniza Continue Watching/Next Up entre cópias duplicadas, preserva fallback OOM e não perde timestamp local por arredondamento. A externa [#1441](https://github.com/iqui27/nuvio-native-legacy/pull/1441) foi fechada como substituída.
- [#1467](https://github.com/iqui27/nuvio-native-legacy/pull/1467) foi mergeada em `608beea41`: preserva o nome do episódio Simkl quando o cartão Trakt vence a deduplicação, somente para a mesma temporada+episódio. Gate final da árvore mergeada: `PASS=41 WARN=0 SKIP=0 FAIL=0` (a falha Linux de `detalheanime.sh` era link SDL do harness e foi verificada separadamente com compilação compatível). A externa [#1444](https://github.com/iqui27/nuvio-native-legacy/pull/1444) foi fechada como substituída.
- [#1465](https://github.com/iqui27/nuvio-native-legacy/pull/1465) foi mergeada em `8a2e61ea2` depois da decisão explícita do Bob: aceitar que uma temporada com IDs distintos movida de “Em pausa” para “Quero assistir” pode esperar a consulta diária. Gate final da árvore mergeada: `PASS=43 WARN=0 SKIP=0 FAIL=0`. A externa [#1425](https://github.com/iqui27/nuvio-native-legacy/pull/1425) foi fechada como substituída.
- [#1289](https://github.com/iqui27/nuvio-native-legacy/issues/1289) e [#1304](https://github.com/iqui27/nuvio-native-legacy/issues/1304) foram fechadas com evidência comentada: a primeira tem regressão `#1289` em `tests/faixasmkv_casar.c` para `der`→`de` somente no player Samsung; a segunda tem regressão F11 de filme com OSD fechado sem ilha/relógio (`a73c25765`). #1304 continua dependendo de reabertura se persistir na TV física.
- A correção de servidor que estava embutida na [#1445](https://github.com/iqui27/nuvio-native-legacy/pull/1445) foi separada na [#1468](https://github.com/iqui27/nuvio-native-legacy/pull/1468), preservando autoria. #1468 passou `PASS=34 WARN=0 SKIP=0 FAIL=0` no gate portátil e 9/9 em `teste-farol-assistente.mjs` com Node v24.24.0; CI/Review ficaram 3/3 verdes e ela foi mergeada em `03b7aa9c0`. Deploy de produção continua pendente e separado.
- [#1469](https://github.com/iqui27/nuvio-native-legacy/pull/1469) foi mergeada em `a6297bf0e` preservando o commit externo `3a3026cee` de `gabrigois`: catálogos com manifest `showInHome:false` não viram fileiras da Home nem ocupam vaga, mas continuam registrados para coleções e busca. O merge com `6ac06b229` foi limpo; a correção test-only `a6297bf0e` reparou o harness `colfileiras` para dependências introduzidas pela integração. Resultado da validação: toda a camada portable passou e `lote-colfileiras`/`lote-colfileiras_sync` passaram; `lote-colfileiras_home` falha igualmente na base por referências novas de curadoria e `lote-colfileiras_equiv` produz o mesmo hash de falha na base e na PR, portanto não é regressão desta mudança. CI Portable/GitGuardian da PR estava verde.

### Rodada de preparação visual — 2026-12-28 17:50 UTC

- [#1473](https://github.com/iqui27/nuvio-native-legacy/pull/1473) foi aberta como split server-only da [#1450](https://github.com/iqui27/nuvio-native-legacy/pull/1450), preservando autoria de Henrique no commit `6fcbbbfe6`: a trilha internacional do Oscar no worker vai de 71 para 78 filmes e corrige o título de Forrest Gump. Validação: `node --check` e `teste-conquista.mjs` com Node v24.24.0 passaram; CI/Review/GitGuardian ficaram verdes. O merge foi fast-forward para `6fcbbbfe6`; deploy de produção continua separado e pendente.
- [#1440](https://github.com/iqui27/nuvio-native-legacy/pull/1440) foi destravada e empurrada em `cc9114e62`: os 62 blocos de conflito das 31 tabelas i18n foram unidos em ordem posicional e a reestruturação nova de Ajustes foi preservada. Gate `PASS=34 WARN=0 SKIP=0 FAIL=0`; `tests/ajustes_ux_dados.sh` e `tests/ajustes_tri.sh` passaram; CI Portable/GitGuardian verde. Capturas 1920×1080 do novo ajuste estão anexadas na PR. Revisão visual aprovada pelo Bob em 2026-12-28 18:13 UTC; falta confirmação em TV.
- [#1450](https://github.com/iqui27/nuvio-native-legacy/pull/1450) foi destravada e empurrada em `4dc05fb1c`: o conflito de `src/app.c` uniu OK segurado do Perfil com a seta dos modais; os conflitos i18n foram unidos; a parte de servidor foi removida deste PR porque entrou antes pela #1473. Gate `PASS=34 WARN=0 SKIP=0 FAIL=0`; `f07_contrato_integracao` passou 8/8 em S0/S1 com gcc e `jornadatexto`, `trilhas`, `diarioui` e `trava` passaram; CI Portable/GitGuardian verde. Capturas antes × depois 1920×1080 do Perfil e das jornadas foram anexadas na PR. Revisão visual aprovada pelo Bob em 2026-12-28 18:13 UTC; continua bloqueada por FPS/fluidez em TV real.
- Em worktree descartável, #1445, #1452, #1451 e #1448 foram mergeadas nesta ordem sobre a integração sem conflitos textuais. Nessa árvore combinada, a camada portable passou e os módulos `farol_escolha`, `sense_acao`, `aio_wave4_test`, `hub_aiostreams_lote1`, `hub_aiostreams_contratos`, `juntos_rejoin` e `juntos_ux_i18n` passaram; `plateia_shot` exige `PLATEIA_ART`/diretório de saída e foi executado separadamente com `PLATEIA_ART=/tmp/plateia-art`, terminando com `plateia: 0 falha(s)` e 131 PNGs. Isso valida a combinação técnica; a aprovação visual externa foi registrada depois, mas essa combinação **não** substitui FPS/TV física.

### VEREDITO OK — aprovação visual registrada em 2026-12-28 18:13 UTC

Bob respondeu na sessão Devin `765676b070be46189f11eae9fd045407`: **“Aprovo visualmente as 6 PRs”**. A aprovação foi registrada como `VEREDITO OK` em comentário em cada PR, com o head exato coberto. Ela vale como revisão visual das capturas naqueles heads; **não** cobre validação física de TV/FPS/QR e não vale se o head mudar.

| PR | Head visualmente aprovado | Bloqueio restante antes de merge |
|---|---|---|
| [#1440](https://github.com/iqui27/nuvio-native-legacy/pull/1440) | `cc9114e62` | Confirmação visual em TV real; não há camada sensível a FPS/movimento/boot shader. |
| [#1445](https://github.com/iqui27/nuvio-native-legacy/pull/1445) | `da7eb26eb` | Conferência em TV real. |
| [#1448](https://github.com/iqui27/nuvio-native-legacy/pull/1448) | `b09d1ad9b` | Navegação com controle remoto, leitura do QR à distância e fluidez das transições na LG C9 e na TCL. |
| [#1450](https://github.com/iqui27/nuvio-native-legacy/pull/1450) | `4dc05fb1c` | Medição de fluidez/FPS na LG C9 e na TCL. |
| [#1451](https://github.com/iqui27/nuvio-native-legacy/pull/1451) | `eee1d1022` | Validação em TV física. |
| [#1452](https://github.com/iqui27/nuvio-native-legacy/pull/1452) | `aef3ba652` | Checks físicos na LG C9 e leitura do QR à distância. |

### Rodada Claude/Devin — 2026-12-28 21:45 UTC

- [#1479](https://github.com/iqui27/nuvio-native-legacy/pull/1479) entrou em `b5ca81544`: os cartões do carrossel voltam a seguir o id/tipo do título quando o catálogo reordena; falta observação em TV.
- [#1480](https://github.com/iqui27/nuvio-native-legacy/pull/1480) entrou em `3d84630e0`: RELRO da `libnuviotail.so` Android 64 bits fecha em 16 KB; quem gerar release precisa recriar a biblioteca com `bash tools/tailnet/build.sh android`.
- [#1481](https://github.com/iqui27/nuvio-native-legacy/pull/1481) entrou em `005b73bf0`: o player extra do Multiview é liberado no looper correto com timeout de 200 ms. A PR traz evidência física na TCL/Android TV 14: antes crash em 2/2 saídas; depois 2/2 saídas sem crash. Android phone/tablet continua pendente.
- [#1482](https://github.com/iqui27/nuvio-native-legacy/pull/1482) entrou em `9741ab7a2` como split server-only da [#1475](https://github.com/iqui27/nuvio-native-legacy/pull/1475), preservando autoria de Henrique: `?pecas=1` faz a IA devolver só a pergunta estruturada de séries/pessoas e ficha não aceita data/elenco/nota inventados pela IA. Validação: Node v24 `teste-farol-assistente.mjs` 11/11 e portable `PASS=34 WARN=0 SKIP=0 FAIL=0`; CI/Review/GitGuardian verdes. Deploy de produção continua pendente.
- [#1478](https://github.com/iqui27/nuvio-native-legacy/pull/1478) foi mergeada dentro da branch da [#1470](https://github.com/iqui27/nuvio-native-legacy/pull/1470), não diretamente na integração. Verificação por ancestralidade: a head da [#1453](https://github.com/iqui27/nuvio-native-legacy/pull/1453), `b6445464e`, já está contida em `feat/tv-ao-vivo-windows`. A #1453 continua aberta no GitHub; não fechei porque a #1470 ainda não entrou.
- `git merge-tree` contra `9741ab7a2` mostra merge limpo, sem conflitos, para as 6 PRs visuais aprovadas #1440/#1445/#1448/#1450/#1451/#1452. Isso não substitui validação física; apenas remove o risco atual de rebase/conflito.
- [#1470](https://github.com/iqui27/nuvio-native-legacy/pull/1470): os incidentes GitGuardian `44107367`/`44300828` foram classificados como falsos positivos e fechados pela API com autorização explícita do Bob; o check run `148839657` ficou `skipped`. Isso destrava compliance, mas não altera as pendências de captura, revisão visual e validação física.
- [#1475](https://github.com/iqui27/nuvio-native-legacy/pull/1475) está aberta como PR empilhada em `sense/bloco1-parar-de-errar`. Validação host do head `87350f97d`: servidor 11/11, `tools/idiomas.py` ok, `tests/sense_peca.sh` e `tests/sense_acao.sh` PASS; portable contra a branch-mãe `PASS=33 FAIL=1`, único FAIL `varredura-i18n` com 172 achados novos. `filmografia`/`filmo_pessoa` não rodam neste Linux por dependerem de `/Volumes` do Mac. Ela tem UI/movimento e não deve entrar na branch da #1445 antes de decisão, porque mudaria o head `da7eb26eb` e invalidaria o `VEREDITO OK` já registrado.

## Troca automática de VOD em revisão — 30/12/2026

- [#1572](https://github.com/iqui27/nuvio-native-legacy/pull/1572), `codex/21-vod-troca-sem-perda`, correção `c6842d9b2` sobre a matriz da [#1571](https://github.com/iqui27/nuvio-native-legacy/pull/1571). A matriz entrou em `integracao/2.1` em `9d62925c3`. A revisão `56d166706` inclui a base `1c6b044bc`. As rodadas R5 e R6 e a prova de vídeo na C9 cobriram revisões anteriores.
- Nos 48 casos sintéticos do Mac, 18 permitiram prazo curto. Onze mantiveram a qualidade, cinco foram bloqueados por resolução e dois por edição. Os 22 prazos normais e oito pesados seguiram o fluxo habitual. O teste com worker real confirmou uma entrega para a fonte equivalente e nenhuma para a inferior ou a lista substituída.
- Atualização sobre `5829a987d` em `1835b762c`. O teste de reprodução com ASan e UBSan reproduziu o fluxo de dois pedidos no mesmo quadro. A recuperação do título anterior não entrega URL nem erro ao novo pedido. A renovação válida continua abrindo o arquivo uma vez. O teste da folha F11 em `3bfaa5f95` também confirma que “Mostrar todas” mantém o filtro automático.
- O teste Android `i613` passou em `051268bb4` com e sem ASan e UBSan, incluindo os 6.048 casos de renovação.
- Em `eea6ea7f4`, a troca comum e a política por add-on conservam a sessão e a lista do pedido. Se a sessão vencer, a espera termina sem entregar a fonte antiga nem reabrir a seleção. Um pedido mais novo continua. O player ativo recebe um único aviso, inclusive no PiP. Depois de sair não há aviso. O teste de `8cf54c47c` cobre a volta do PiP.
- Em `9e8dae723`, a entrega revalida a sessão após registrar a escolha. O teste interrompe a sessão durante o registro, aos 15 e 30 segundos, e verifica que o índice original fica selecionado. Nenhuma URL, configuração de vídeo ou cabeçalho da resposta vencida chega ao player. O teste de avanço automático em `ff403c882` também cobre o caso sem candidata.
- Na revisão `56d166706`, duas rodadas de 13 entradas e 60 repetições de expiração passaram em ARMv7 emulado. Os dois binários de teste passaram na verificação de ABI webOS. A revisão ainda precisa do roteiro abaixo na C9, incluindo o tempo de quadro com a política por add-on.

### Roteiro de validação da dupla na LG C9

1. Usar o mesmo título de teste, rede, perfil e ordem das fontes nas duas versões. Registrar a revisão, a resolução, a edição, o Dolby Vision, o tempo ao primeiro quadro e a fonte aberta. Omitir URLs e credenciais.
2. Comparar uma alternativa equivalente com uma inferior. Passados 15 s sem sinal, só a equivalente pode entrar no prazo curto. Repetir com dados chegando e com arquivo pesado, respeitando os prazos de 30 s e 60 s.
3. Fazer a primeira alternativa falhar na sonda e deixar apenas uma opção inferior. Conferir uma única abertura da escolha manual, sem entregar a URL inferior. Repetir com edição divergente.
4. Abrir B enquanto A aguarda recuperação. Confirmar que nenhuma resposta de A altera B. Sem trocar de título, verificar que a renovação válida abre o mesmo arquivo uma vez.
5. Medir os tempos de quadro com 64 e 65 fontes na política por add-on. Acima do limite, confirmar o prazo normal e a disponibilidade de toda a fila.
6. Em uma conta de teste, simular a expiração da sessão durante a troca. Sem abrir outro título, conferir o encerramento da espera com um único aviso. Repetir com outro título já solicitado, em PiP e depois de sair. Nenhum retorno antigo deve alterar o novo pedido.

## PRs da fila de bugs desta sessão

Bob autorizou o merge da fila quando os checks restantes ficassem verdes. Em 2026-12-28, as PRs #1430–#1439, #1447, #1456, #1457, #1459, #1460, #1461 e #1463 foram mergeadas em `integracao/2.1`, uma por vez e com merge commit preservado. A PR externa [#1449](https://github.com/iqui27/nuvio-native-legacy/pull/1449) (redesenho grande da Ilha/cápsula do relógio) já tinha entrado antes dessa rodada em `b55db19bb`; ela não foi validada por esta sessão, mas alterou a geometria usada pelo harness F11.

| PR(s) | Merge commit | Estado depois do merge |
|---|---:|---|
| [#1430](https://github.com/iqui27/nuvio-native-legacy/pull/1430)–[#1439](https://github.com/iqui27/nuvio-native-legacy/pull/1439) | `a6c696035` … `1e9df0bd6` | Todas mergeadas. As pendências físicas/visuais continuam: #1305, #1336, #1338, #1316, #1334/#1436, #1337, #1306 e #1284 precisam de captura/revisão visual ou TV física conforme o bloco de pendências. |
| [#1447](https://github.com/iqui27/nuvio-native-legacy/pull/1447) | `b5ed38938` | Mergeada. #1330 continua aberta até confirmação sanitizada do reporter. |
| [#1456](https://github.com/iqui27/nuvio-native-legacy/pull/1456) | `c954d82ae` | Mergeada. #751 continua aberta até validação Samsung/Tizen física e confirmação do reporter. |
| [#1457](https://github.com/iqui27/nuvio-native-legacy/pull/1457) | `d69bec007` | Mergeada. Validar em webOS/Android físico que seek longo para trás não dispara recuperação indevida. |
| [#1459](https://github.com/iqui27/nuvio-native-legacy/pull/1459) | `04c8002a5` | Mergeada. Somente harnesses ASS/`ass_peso`. |
| [#1460](https://github.com/iqui27/nuvio-native-legacy/pull/1460) | `d89159505` | Mergeada. Confirmar na QN90B/log `QZK9MA` se a rota real usa remux HEVC para TS. |
| [#1461](https://github.com/iqui27/nuvio-native-legacy/pull/1461) | `0ab1d480a` | Mergeada. Validar despedida/segundo plano em Samsung física; não resolve todos os encerramentos sem despedida. |
| [#1463](https://github.com/iqui27/nuvio-native-legacy/pull/1463) | `6be6b526b` | Mergeada. Correção test-only do harness F11 para acompanhar a medida única `REL_TOPO`/`REL_H` da cápsula introduzida pela #1449; CI/Review 3/3 verdes. |
| [#1426](https://github.com/iqui27/nuvio-native-legacy/pull/1426) → [#1464](https://github.com/iqui27/nuvio-native-legacy/pull/1464) | `bf1897632` | Original fechada como substituída; implementação mergeada pela #1464. #1339 continua aberta até validação física webOS. |

### Validação combinada anterior à retomada

Em worktree local descartável, as branches `pr-1430`, `pr-1431`, `pr-1432`, `pr-1433`, `pr-1434`, `pr-1435`, `pr-1437`, `pr-1426`, `pr-1436`, `pr-1438` e `pr-1439` foram mergeadas nesta ordem, **sem conflitos textuais**. Naquele ensaio local, nada disso ainda tinha sido publicado em `integracao/2.1`; o merge real autorizado aconteceu depois, em 2026-12-28.

Resultado combinado em Linux:

- camada portable: 34/34 passaram;
- testes de módulo passaram: `player_legenda_pausa`, `busca_horizontal`, `synccolecoes`, `f11_lote1_core`, `deeplink`, `dobra`, `legendasui`, `legendasui_425`, `guia_grande`, `trailer-lang-native`, `trailerio`;
- total: **44 PASS, 0 WARN, 1 FAIL**;
- o FAIL foi apenas `tests/ajustes_trailer_fonte.sh` no Linux porque esse script já era macOS-only (`-framework OpenGL`); não é regressão da integração. O teste equivalente da PR #1436 já havia passado no host e a PR está verde.

Não houve validação em TV física nem camada macOS naquela validação combinada.

### Validação desta retomada — 2026-12-27

- **#1436** — branch `devin/1798381877-1334-trailer`, commit `957b869a6`. Gates:
  `TMPDIR=/tmp python3 -I tools/run-gates.py --repo . --layer portable --base origin/integracao/2.1 --lote-tests tests/trailer-lang-native.sh tests/trailer-fonte.sh tests/trailer-yt.sh`
  — `PASS=36 WARN=0 SKIP=0 FAIL=0`; CI `3/3` verde e PR mergeável sem conflitos. Regressões cobrem ABI v1/v2, recusa sem relançar YouTube, callback tardio após fechar Cinema B e áudio explícito no fallback. Pendentes: macOS, captura/revisão visual, build .NET Tizen e canário Samsung.
- **#1447 / #1330** — branch `devin/1798417322-1330-gemini-diagnostics`, commit `22c9641f6`. Gate:
  `TMPDIR=/tmp python3 -I tools/run-gates.py --repo . --layer portable --base origin/integracao/2.1 --lote-tests tests/perdi.sh`
  — `PASS=34 WARN=0 SKIP=0 FAIL=0`; `TMPDIR=/tmp bash tests/perdi.sh` passou (`perdi ok`, `perdifio ok`); `python3 -I tools/idiomas.py` validou 16.788 entradas × 30 idiomas; varredura i18n sem novos achados nos arquivos tocados; CI `3/3` (Portable i18n/Token/C, GitGuardian e Devin Review) verde.
- **#722** — no host da branch `devin/1798381877-1334-trailer` (`957b869a6`, base `7a14eaccc`), o gate
  `TMPDIR=/tmp python3 -I tools/run-gates.py --repo . --layer portable --base origin/integracao/2.1 --lote-tests tests/source_audio_language.sh tests/fv_fon722_spanish.sh`
  passou `PASS=35 WARN=0 SKIP=0 FAIL=0`, incluindo as duas suítes. A primeira tentativa foi bloqueada pela ausência de SDL2_image/SDL2_ttf de desenvolvimento; após instalá-los, o reteste passou. A issue permanece aberta, sem mudança de código: falta repetir Mobland S02E01 com Torrentio na LG OLED55B8PLA/webOS 4.x e comparar a fonte exibida com a faixa espanhola reproduzida.
- A #1447 altera apenas a mensagem de erro (sem layout, foco, movimento ou shader); não houve captura visual nesta retomada. Nenhuma issue foi fechada e, naquele momento da retomada, nenhum PR tinha sido mergeado.

### Validação adicional — 2026-12-28

- **#1304 / #1435** — reteste no commit `ba6970d60` do PR [#1435](https://github.com/iqui27/nuvio-native-legacy/pull/1435):
  `TMPDIR=/tmp python3 -I tools/run-gates.py --repo . --layer portable --strict-hex --base origin/integracao/2.1 --lote-tests tests/f11_lote1_core.sh`
  — `PASS=34 WARN=0 SKIP=0 FAIL=0`; `f11_lote1_core` concluiu com PASS. A CI do PR está `3/3`, sem conflito nem threads de review abertas. O teste host confirma o harness, não o comportamento na Samsung física. Em 2026-12-28 a issue foi fechada com essa evidência; reabrir se persistir no aparelho físico.


### Validação combinada da fila — 2026-12-28

Em `/tmp/pr-integration-test` (worktree local descartável, não publicado), as PRs #1430, #1431, #1432, #1433, #1434, #1435, #1436, #1437, #1438, #1439, #1447, #1456, #1457, #1459 (`5f934dbe1`), #1460 e #1461 (`a92a60f59`) foram mergeadas sem conflitos textuais sobre `origin/integracao/2.1` `348f108bd`. O head local final foi `8a670c086`; naquele ensaio local nada disso ainda tinha sido publicado nem mergeado em `integracao/2.1`.

Comando portátil com um único `--lote-tests` cobrindo os módulos das PRs (`player_legenda_pausa`, `busca_horizontal`, `synccolecoes`, `f11_lote1_core`, `dobra`, `legendasui`, `legendasui_425`, `guia_grande`, `trailer-lang-native`, `trailerio`, `perdi`, `ass_arabe_sem_glifo`, `player_vod_parado`, `ass_matriz`, `ass_salto772`, `fallback_ativo`, `ass_peso`, `dts_tpk_hevc`, `dts_tpk_legacy_gate`, `dts-qcap`, `hevc_annexb` e `tpkdesp`):

`NV_LIBASS_PKGCONFIG=/tmp/libass017/lib/pkgconfig NV_LIBASS_LIBRARY_PATH=/tmp/libass017/lib PKG_CONFIG_PATH=/tmp/libass017/lib/pkgconfig LD_LIBRARY_PATH=/tmp/libass017/lib TMPDIR=/tmp python3 -I tools/run-gates.py --repo . --layer portable --base origin/integracao/2.1 --lote-tests ...`

Resultado final: **`PASS=55 WARN=0 SKIP=0 FAIL=0`**. A falha intermitente anterior de `ass_peso` era do harness dependente da velocidade do host e foi corrigida na #1459 antes desta execução. Não houve validação física nem camada macOS.

### Validação final da árvore mergeada — 2026-12-28

Depois dos merges, a árvore do head da [#1463](https://github.com/iqui27/nuvio-native-legacy/pull/1463) (`85174b7cb`) é idêntica à árvore final de `origin/integracao/2.1` no merge `6be6b526b` (mesmo tree hash `052c576bb`). Ou seja, o gate abaixo exercita exatamente o conteúdo final mergeado; os achados diferenciais já tinham sido cobertos na simulação de integração e nas CIs das PRs.

Comando portátil com um único `--lote-tests` cobrindo os módulos das PRs (`player_legenda_pausa`, `busca_horizontal`, `synccolecoes`, `f11_lote1_core`, `dobra`, `legendasui`, `legendasui_425`, `guia_grande`, `trailer-lang-native`, `trailerio`, `perdi`, `ass_arabe_sem_glifo`, `player_vod_parado`, `ass_matriz`, `ass_salto772`, `fallback_ativo`, `ass_peso`, `dts_tpk_hevc`, `dts_tpk_legacy_gate`, `dts-qcap`, `hevc_annexb` e `tpkdesp`):

`NV_LIBASS_PKGCONFIG=/tmp/libass017/lib/pkgconfig NV_LIBASS_LIBRARY_PATH=/tmp/libass017/lib PKG_CONFIG_PATH=/tmp/libass017/lib/pkgconfig LD_LIBRARY_PATH=/tmp/libass017/lib TMPDIR=/tmp python3 -I tools/run-gates.py --repo . --layer portable --base origin/integracao/2.1 --lote-tests ...`

Resultado final da árvore mergeada: **`PASS=56 WARN=0 SKIP=0 FAIL=0`**. A única falha vista na simulação anterior era o harness F11 com coordenadas antigas da cápsula; a #1463 corrigiu isso e `lote-f11_lote1_core` passou. Não houve validação física nem camada macOS.

### Atualização #751/#1456 — 2026-12-28

- Branch `devin/751-arabe-ass-cobertura`, head `8be8a926f`, PR [#1456](https://github.com/iqui27/nuvio-native-legacy/pull/1456). Base verificada: `c60626645`.
- Correção principal `1f77dd7ec`: se uma fonte com alef passa no probe barato mas falta outro glifo árabe, o aviso do libass marca a família como ruim, reprocessa as linhas com Noto Naskh e reenfileira o mesmo instante para não exibir primeiro um quadro quebrado. Fontes baixadas tardiamente no Tizen também reprocessam a trilha.
- Achados iniciais do Devin Review corrigidos em commits separados: `39c323b3f` permite novo reparo quando outra família parcial falha em cena posterior; `50521d6d5` reconsidera a família após nova varredura de bytes de fonte, cobrindo substituição de parcial por completa. `8be8a926f` amplia a regressão para duas fontes parciais em eventos separados.
- Comando: `NV_LIBASS_PKGCONFIG=/tmp/libass017/lib/pkgconfig NV_LIBASS_LIBRARY_PATH=/tmp/libass017/lib TMPDIR=/tmp python3 -I tools/run-gates.py --repo . --layer portable --base origin/integracao/2.1 --lote-tests tests/ass_arabe_sem_glifo.sh` — `PASS=34 WARN=0 SKIP=0 FAIL=0`; `tests/ass_arabe_sem_glifo.sh` também passou isoladamente com libass 0.17.5 sem fontconfig e ASan/UBSan.
- CI do head `8be8a926f` terminou `3/3` verde: Portable i18n/Token/C Gates, GitGuardian e Devin Review. A nova revisão abriu um achado sobre nomes bilíngues, rejeitado na triagem porque a comparação exige nome bruto idêntico ou chave ASCII normalizada inteira, nunca apenas prefixo. Naquela validação ainda não havia merge, validação física Samsung/Tizen, captura externa nem confirmação do reporter; #751 continua aberta mesmo depois do merge.


### Atualização #1428/#1457 — 2026-12-28

- Branch `devin/vodparado-seek-retorno`, head `c1d4cb085`, PR [#1457](https://github.com/iqui27/nuvio-native-legacy/pull/1457). Base verificada: `c60626645`.
- Achado da triagem de logs tratado: fora do Tizen, uma queda de posição maior que 0,5 s não reiniciava o watchdog. Depois de seek longo para trás, a reprodução podia estar avançando e ainda assim emitir `FE_PARADO`/`[player] VOD parado`, alimentando o auto-heal como travamento.
- Regressão `tests/player_vod_parado.sh`: sem a correção falha com 3 linhas após o seek para trás; com a correção passa. O harness também foi reparado para compilar declarando o evento do Farol.
- Comando: `TMPDIR=/tmp python3 -I tools/run-gates.py --repo . --layer portable --base origin/integracao/2.1 --lote-tests tests/player_vod_parado.sh` — `PASS=34 WARN=0 SKIP=0 FAIL=0`; CI do PR terminou `3/3` verde. Naquela validação ainda não havia merge nem validação física; #1428 segue aberta porque os demais padrões de log não foram resolvidos por esta PR.

### Atualização #1459/#1461 — 2026-12-28

- **#1459** — branch `devin/testes-ass-links`, head `5f934dbe1`, PR [#1459](https://github.com/iqui27/nuvio-native-legacy/pull/1459). Além dos links de `ass_matriz`, `ass_salto772` e `fallback_ativo`, o commit `5f934dbe1` estabiliza `ass_peso`: a etapa pesada passa a usar a saída 4K real do app (layout 1080p ×2). Em 1080p o teste dependia de a placa ultrapassar 45 ms na máquina específica; o mesmo código passava ou falhava em host rápido. Depois da correção, `tests/ass_peso.sh` passou 5/5 isolado, sempre com divisor máximo 2, e o gate da PR passou `PASS=37 WARN=0 SKIP=0 FAIL=0`.
- **#1461** — branch `devin/tpkdesp-janela-escondida`, head `a92a60f59`, PR [#1461](https://github.com/iqui27/nuvio-native-legacy/pull/1461). `tpkdesp` agora reconhece `host note main-window visible=False/True` da janela principal, cobrindo firmware que esconde a janela sem `OnPause` ou perde a linha `[janela]` na fila. O achado do Review era real: o replay `[etapa-anterior]` podia gravar `oculto` na sessão nova e mascarar uma queda em primeiro plano. O commit `a92a60f59` ancora a classificação no prefixo `[etapa] host note ` da sessão atual e adiciona regressão; `tests/tpkdesp.sh` passa. GL escondido sozinho continua fora da regra porque não prova segundo plano.

### Atualização #1403/#1460 — 2026-12-28

- Em TPK 6+, o remux HEVC para TS confundia o tamanho da primeira NAL de 256–511 bytes em hvcC de quatro bytes com o início Annex B `00 00 01`. A condição já existia na v2.0.8 e na v2.1.0. A causa do relato com TorBox continua em aberto.
- Servidor TPK com bibliotecas FFmpeg 7.1.5 e MKV HEVC+DTS sintético a 24 fps. Nos primeiros dois segmentos HLS, 77 dos 96 pacotes tinham o prefixo ambíguo. Antes, 12 + 6 quadros decodificados com erros. Depois, 48 + 48 idênticos ao original em `framemd5`.
- `TMPDIR=/tmp python3 -I tools/run-gates.py --repo . --layer portable --base origin/integracao/2.1 --lote-tests tests/dts_tpk_hevc.sh tests/dts_tpk_legacy_gate.sh tests/dts-qcap.sh tests/hevc_annexb.sh` — `PASS=37 WARN=0 SKIP=0 FAIL=0`. Regressão passou também com ASan/UBSan. `tests/dts_tpk_servidor.sh` passou com CLI 7.0.2, pulando a comparação histórica com `f4c5f25` ausente. A CLI 4.4.2 reproduziu na base e na PR duas falhas de playlist H.264 e áudio doador.
- Próxima evidência na QN90B física — consultar `QZK9MA` e comparar um filme afetado e um controle. Verificar `[dts-tpk] sessao ... fonte`, codecs, modo de entrega, primeiro quadro e buffering. Se houver HEVC convertido para TS, contar por segmento os pacotes hvcC de quatro bytes cuja primeira NAL mede 256–511 bytes e repetir o mesmo arquivo, faixa e ponto com e sem a PR. Se o player abriu a mídia diretamente, investigar a resposta Range da CDN e os eventos do player nativo. O gate macOS também segue pendente.

### Cartão em foco da #1484 — 2026-12-28

- `devin/1798498466-pv-card-foco`, código `629df75b1` sobre `5f146fe75`. Extração parcial de `5fbe2943c` com autoria original, limitada a `PV_CARD_FOCO` e seu teste. A amostragem mantém `NV_NIT` da integração.
- Linux portable 34/34. O recorte de cartões em GLES com ASan/UBSan passou 8/8. Nas capturas sintéticas 1920×1080 sem dithering, 32 pixels RGB mudaram em até 1 nível por canal. A suíte completa `gfx_programas_enxutos.sh` reproduziu as mesmas 13 falhas de pausa e empurra da base com o stub de `ajustes_player_foco`.
- Pendente de revisão visual e navegação com medição de FPS em TV física. A sombra do cartão é a próxima fatia separada.

## Outras PRs abertas fora da fila executada aqui

**Matriz de troca de fontes, 29/12/2026.** [#1571](https://github.com/iqui27/nuvio-native-legacy/pull/1571), `codex/21-vod-matriz-48`, código `251be802f` sobre `2741c9e3f`. `tests/troca_fonte.sh` reproduziu no Mac, também com ASan e UBSan, oito perdas de resolução em 32 prazos curtos entre 48 casos sintéticos. Três ocorreram sem falha na primeira sonda. Integrar antes de #1572, que substitui essa caracterização pela regra de segurança.

Estado revalidado em 2026-12-28 22:20 UTC. As PRs externas pequenas de bug que podiam ser validadas em host já foram carregadas/corrigidas e mergeadas (#1464, #1466, #1467, #1465); a externa #1469 também entrou após validação host. O restante é visual, draft, feature de fluxo, dependente de hardware ou bloqueado por compliance; não deve ser mergeado automaticamente.

| PR | Branch/estado observado | Estado para continuidade |
|---|---|---|
| [#1445](https://github.com/iqui27/nuvio-native-legacy/pull/1445) | `sense/bloco1-parar-de-errar` | Head `da7eb26eb`. Os 3 achados do Devin Review foram corrigidos, as threads foram respondidas/resolvidas e a parte de servidor ficou só na #1468. Gate local `PASS=37 WARN=0 SKIP=0 FAIL=0`; GitHub Portable/GitGuardian verdes; capturas externas antes/depois 1920×1080 dos 4 estados vazios da Dock estão anexadas. Revisão visual aprovada pelo Bob; falta conferência em TV real. |
| [#1468](https://github.com/iqui27/nuvio-native-legacy/pull/1468) | `devin/1798470174-sense-servidor-palavra` | Mergeada em `03b7aa9c0`; deploy de produção do serviço continua pendente e separado. |
| [#1440](https://github.com/iqui27/nuvio-native-legacy/pull/1440) | `feat/ajuste-cartoes` | Head `cc9114e62`, mergeável. Gate/CI verdes e capturas 1920×1080 anexadas; revisão visual aprovada pelo Bob. Falta confirmação em TV. |
| [#1448](https://github.com/iqui27/nuvio-native-legacy/pull/1448) | `feat/plateia-tv` | Head `b09d1ad9b`, mergeável. Gate `PASS=44 FAIL=0`, CI verde e 131 capturas pós-merge; combinação técnica com #1445/#1451/#1452 passou. Revisão visual aprovada pelo Bob; faltam checks físicos de controle/QR/fluidez na LG C9 e TCL. |
| [#1450](https://github.com/iqui27/nuvio-native-legacy/pull/1450) | `fix/perfil-movimento-estudo` | Head `4dc05fb1c`, mergeável, sem diff de servidor depois da #1473. Gate/CI verdes, testes de módulo passaram e capturas antes × depois estão anexadas. Revisão visual aprovada pelo Bob; falta FPS/fluidez em TV real. |
| [#1451](https://github.com/iqui27/nuvio-native-legacy/pull/1451) | `fix/home-hero-acetinado-paginacao` | Head `eee1d1022`, mergeável. Merge limpo validado com `PASS=36 FAIL=0`; capturas estão na PR e a revisão visual foi aprovada pelo Bob. Falta validação em TV física. |
| [#1452](https://github.com/iqui27/nuvio-native-legacy/pull/1452) | `fix/hub-aiostreams-campos` | Head `aef3ba652`. Merge limpo com a integração `6ac06b229`; falhas objetivas Linux de compilação/link foram corrigidas na própria branch. Gate local `PASS=42 WARN=0 SKIP=0 FAIL=0`; GitHub Portable/GitGuardian verdes; capturas antes/depois 1920×1080 estão incorporadas no corpo da PR. Revisão visual aprovada pelo Bob; continuam bloqueando os checks físicos LG C9/QR descritos na PR. A medição TCL FPS citada no corpo é anterior ao merge com a integração. |
| [#1475](https://github.com/iqui27/nuvio-native-legacy/pull/1475) | `sense/series-e-pessoas` → `sense/bloco1-parar-de-errar` | Aberta/empilhada. Servidor já foi separado e mergeado pela #1482. A #1492 completou as 170 chaves i18n e a #1500 completou as 26 chaves inglesas restantes na branch `sense/series-e-pessoas` (`02c584cf9`). Não mergear na branch da #1445 antes de TV real/ordem decidida, porque isso invalida o VEREDITO atual da #1445. |
| [#1481](https://github.com/iqui27/nuvio-native-legacy/pull/1481) | `fix/multiview-voltar-crash` | Mergeada em `005b73bf0`; evidência TCL/Android TV 14 na própria PR. Falta apenas cobertura Android phone/tablet se se quiser fechar a borda de produto. |
| [#1482](https://github.com/iqui27/nuvio-native-legacy/pull/1482) | `devin/1798491200-sense-pecas-servidor` | Mergeada em `9741ab7a2`; deploy de produção do serviço continua pendente e separado. |
| [#1453](https://github.com/iqui27/nuvio-native-legacy/pull/1453) | `lote/fluxo05-1s-guia-recovery` | Head `b6445464e` já está contida na branch da #1470 depois da #1478. Não fechar/mergear separadamente sem decidir o destino da #1470; validação visual/i18n da tela final continua pendente. |
| [#1454](https://github.com/iqui27/nuvio-native-legacy/pull/1454) | `lote/fluxo11-08-player-revela` | Draft de fluxo/player; não mexer enquanto draft/fluxo ativo. |
| [#1429](https://github.com/iqui27/nuvio-native-legacy/pull/1429) | `fix/vidro-preto` | Draft visual/GPU; exige validação na LG C9. |
| [#1470](https://github.com/iqui27/nuvio-native-legacy/pull/1470) | `feat/tv-ao-vivo-windows` | Head atual `df86eaa53` depois dos merges #1490/#1495/#1488/#1494/#1502; Portable verde no head anterior `dee447a85591` e as duas falhas extras do Guia foram classificadas/corrigidas como harness pela #1502. Compliance destravado por falsos positivos autorizados. Capturas host postadas no head `df86eaa53`; faltam revisão visual humana, macOS, FPS e validações físicas. |

## Sessões auxiliares suspensas na pausa por cota de 2026-12-27

O Workspace ficou sem cota (`out_of_quota`) e as quatro sessões auxiliares desta frente foram suspensas. A cota voltou nesta retomada; o que não foi publicado continua indisponível até a sessão original ser recuperada.

| Sessão auxiliar | Último estado público | O que retomar quando a cota voltar |
|---|---|---|
| `7b6cbedd248b4c5fb8423b9a63882bfc` — pausa/navegação/legendas | PRs #1430, #1431 e #1438 publicadas e atualizadas | Nada essencial preso conhecido. Conferir se a sessão tem trabalho local extra antes de reaproveitar. |
| `69618c43117a4ecfa5f1d78ea65c0a58` — Sense/texto/#1330 | PRs #1432 e #1437 publicadas. A sessão não foi recuperada nesta retomada. | A correção foi reimplementada e publicada na [#1447](https://github.com/iqui27/nuvio-native-legacy/pull/1447), `22c9641f6`; CI `3/3` verde e causa real ainda precisa de confirmação sanitizada. |
| `f46e42c1c939432fa4199f496a8970e4` — Astra trailer #1334 | PR #1436 atualizada até `957b869a6` | ABI v1/v2 e regressões de fallback publicados. Faltam macOS, visual 1920×1080, build .NET Tizen e canário em Samsung física. |
| `e909ae9b8a714465a535b948ca131e0f` — Astra guia #1284 | PR #1439 publicada em `fa6262693` | Nada essencial preso conhecido. Validar com fonte original/Tizen físico. |
| `2a986c959e204871915b1c40539e48fb` — Astra Samsung #1403 | PR #1460 publicada em `3d6c3d7c6` | Sessão concluída; nada preso. Confirmar rota real na QN90B/log `QZK9MA` ou teste físico. |

## Pendências objetivas por bloco

- **Diagnóstico de fontes VOD em 30/12/2026.** `codex/21-play-evidencia-vod`, código `6ab32726a` sobre `9d62925c3`. A lista principal de fontes, os avisos do provedor e a validade da consulta orientam a mensagem. O teste com o parser real passou em 68 verificações, com 12 casos só de observação. Conferir em TV a recarga pela folha, uma resposta 429 e a troca de perfil durante a busca.
- **Testes de host, 29/12/2026.** [#1570](https://github.com/iqui27/nuvio-native-legacy/pull/1570), `codex/21-sete-testes-portateis`, código `508ffe51c` sobre `2741c9e3f`. Passaram no Mac `inicio_rapido`, `ondever_lookup`, `usbsonda`, `companion`, `sense_sofa`, `mdblist_sync`, `xtepg` e o controle `xtepg_bounded`. Após a atualização para `97f37a812`, os oito testes e `companion21_app` passaram. O #1506 já cobre a correção do Companion. O arquivo `tests/companion.c` ficou idêntico ao da integração, com os testes de privacidade, arte ausente e animações reduzidas.

- TV ao vivo, revisão de [#1488](https://github.com/iqui27/nuvio-native-legacy/pull/1488) (`335b0776a`) sobre #1470. Correção empilhada em `devin/1798497699-siglas-classificacao`, commit `80a1e4364`. O teste de classificação via i18n encontrou quatro idiomas com colunas repetidas antes e zero depois. Varredura idêntica à base e testes de idioma e esportes passaram. Pendentes revisão nativa das siglas, capturas 1920×1080 e TV física.

### Próximas ações imediatas

1. **Validação física/visual da fila mergeada:** executar as capturas externas 1920×1080 e os testes em Samsung/webOS/Android listados abaixo. O merge não substitui essa validação e nenhuma issue deve ser fechada sem evidência.
2. **#1330/#1447:** pedir ao reporter uma resposta de erro sanitizada se a mensagem ainda não identificar a causa. Não fechar a issue sem confirmação.
3. **#751/#1456:** validar glifos árabes ASS em Samsung/Tizen física e obter confirmação do reporter.
4. **#1403/#1460:** confirmar na QN90B/log `QZK9MA` se a rota real usa remux HEVC para TS antes de atribuir o relato à correção.
5. **#1428/#1457/#1461:** validar seek longo para trás em webOS/Android e despedida/segundo plano em Samsung; os demais padrões de logs continuam abertos.
6. **#1284/#1439:** validar com a fonte original o caso específico de 24/2.028 canais.
7. **#1334/#1436:** concluir gate macOS, captura/revisão visual, build .NET Tizen e canário Samsung.
8. **Validação física/T3:** usar [`docs/HANDOFF-T3-VALIDACAO-FISICA.md`](HANDOFF-T3-VALIDACAO-FISICA.md). A avaliação visual do Bob foi concluída em 2026-12-28 18:13 UTC para #1440 (`cc9114e62`), #1445 (`da7eb26eb`), #1448 (`b09d1ad9b`), #1450 (`4dc05fb1c`), #1451 (`eee1d1022`) e #1452 (`aef3ba652`). Nenhuma dessas 6 foi mergeada ainda; o próximo agente deve primeiro cumprir os checks físicos/TV listados no handoff e revalidar gates/CI se algum head mudar.
9. **#1452:** manter os checks físicos LG C9/QR descritos na PR; a medição TCL FPS citada é anterior ao merge.
10. **PRs visuais/drafts restantes:** #1429, #1454, #1470, #1475, #1483, #1484 e #1485 não foram validadas para merge na integração; não mergear sem capturas/revisão visual, FPS/validação em TV real quando aplicável e conclusão das revisões Fusion em andamento. O bloqueio i18n da #1475 foi resolvido na branch pela #1492, mas a validação completa e a ordem contra a #1445 continuam pendentes. A #1453 já está contida na branch da #1470.
11. As sessões auxiliares antigas não foram recuperadas; considerar apenas o trabalho publicado e retomar qualquer item restante a partir deste documento.

### Validação física/visual pendente

- Capturas externas 1920×1080 e revisão visual para #1305, #1336, #1338, #1316, #1337, #1306 e qualquer PR visual da outra conta.
- Samsung Tizen física: #1305, #1306, #1316, #1334/#1436 (fallback), #1337, #1284, #1378, #751/#1456 (glifos árabes ASS), #1403/#1460 (HEVC remuxado) e #1428/#1461 (despedida/segundo plano).
- **Android TV, espera pelo primeiro quadro em 30/12/2026.** `codex/21-android-prazo-sem-quadro`, código `133bd9dd3` sobre `9d62925c3`. O início guarda o contador de 32 bits sem alterar o bit baixo. O primeiro quadro ainda libera a imagem de imediato. O limite de 3 s vale para o caso sem quadro. Passaram os testes JNI com o evento de pausa do Kotlin e o vínculo de `libmain.so` para ARM64 e ARMv7. Falta conferir a abertura, a pausa e a troca de título no aparelho.
- Android TV física: #1288 (teclado/ciclo de alfabetos; host passou, falta aparelho) e #1457 (seek para trás/VOD parado).
- LG/webOS física: #979, #1339/deeplink, #1429, fluxos de player/legendas e #1457 (seek para trás/VOD parado).
- macOS: camada `--layer all` não rodou; também pendente para #1436. #1447 foi validada apenas na camada portable Linux.

### Release/publicação 2.1

- Auditoria Linux de 2026-12-28 sobre `72639a730`, branch `devin/1798497212-release21-tpk`, correção `b08f3e582`. A release integrada passa a conferir 2 IPKs, 3 APKs, 4 TPKs e 2 bibliotecas de atualização, além dos 2 JSON Homebrew. Desktop e iOS têm fluxos separados. PASS em `python3 tests/release.py`, `bash tests/release_apk_abis.sh`, `bash tests/webos_abi.sh` e `bash tests/atualizacao_tpk.sh`.
- [v2.1.0](https://github.com/iqui27/nuvio-native-legacy/releases/tag/v2.1.0) aponta para `645b92313`. Os seis binários Samsung públicos conferem com `SHA256SUMS-samsung` e as bibliotecas internas correspondem aos anexos. Os TPKs 6+ públicos estão sem `libnuvio_engine.so`. O endpoint latest de `repo.json` respondeu 404. Definir SHA e versão antes de reconstruir (o atualizador exige versão superior), conferir motor P2P e recriar a lib Android da #1480. Pendentes os pacotes da integração, assinatura/distribuição e validação física T3.

- iOS em `5f146fe75` (2026-12-28), branch `devin/1798498401-ios-idiomas`, correção `ab586e0ef`. O teste M3 buscava `idioma_ca.h` em `00fd00ba5`, anterior à inclusão do catalão em `6c1d95325`. A tabela já integra `src/idioma.c`. Em Linux, `bash tests/ios_m3_i18n.sh` passou nas três chaves M2 e na validação integral (16.820 entradas × 30 idiomas). Sintaxe de `idioma.c` com macros iOS, plist e cópia de 2.231 arquivos de arte/fontes conferidos.
- `bash tools/ios.sh --build` visa o simulador arm64 (iOS 26.0 por padrão). `--xcode` gera o projeto com assinatura desativada em `ios/CMakeLists.txt`. Pendentes em macOS: build, simulador e validação em dispositivo físico. Para distribuir, definir canal Apple, confirmar equipe e bundle ID, configurar assinatura e provisionamento para dispositivo e validar archive/exportação.
- A release 2.1 foi publicada cedo por engano. Completar ou corrigir artefatos webOS, Android, Windows, macOS e Samsung; decidir assinatura/distribuição iOS.
- Evidências da triagem: VIDAA `https://nuvio-tv.henriquef29.workers.dev/tv/versao.txt` retornou `2.0.0`; `releases/latest/download/repo.json` retornou 404.
- Não iniciar release/publicação sem autorização explícita.

### Bugs que dependem de dados externos

- #648 e #1402 precisam de logs/backend privado ou conta reproduzível. Esta sessão não tinha secrets disponíveis. #1403 já tem um defeito HEVC reproduzido e corrigido na #1460, mas a rota exata da QN90B ainda depende do log `QZK9MA` ou de validação física.
- #1330/#1447 melhora a distinção entre chave inválida e acesso negado, mas não confirma a causa exata; ainda precisa de resposta real/sanitizada do Gemini ou revalidação pelo reporter.
- #1284 tem correção de cache/grupo publicada, mas a foto específica de 24/2.028 canais exige a fonte original.

### Produto/features, não correção direta

- #797: botões/ações do Hero não estão implementados no estado atual; a implementação inicial foi revertida.
- #1308: “ranking numerado” antigo com números grandes laterais ainda não existe; hoje há apenas `1 TOP 10` sob o pôster.
- #1340: opções de escala estão escondidas e `ajustes_tamanho_ui()` está forçado para `1.0`; é decisão de produto/UX, não simples bug.
- #1306 já tem decisão implementada e mergeada na #1438: “Só meus idiomas” filtra também “Todas as legendas”; “Todos” preserva lista completa.
- #1334 tem fallback implementado e mergeado na #1436 (`957b869a6`); faltam validação macOS, visual e em Samsung física antes de considerar a correção plenamente verificada.

### Não investigar como regressão da 2.1

- #1000, #765 e #1341 são casos WGT-only; WGT está descontinuado.
- #1335 não reproduziu falha no fluxo atual `integracao/2.1`; o seletor adaptativo do Sense mudou. Só retomar se houver reprodução em Tizen físico.

## Revisão host do Turbo da #1470 — 2026-12-28

- A revisão de `64fe8c500` contra `72639a730` passou no portátil (33 PASS, 1 WARN de hex). Com 97 segmentos, o Turbo anunciava o primeiro após descartá-lo. O nono mapa HLS trocava o destino dos índices publicados.
- Correção isolada em `devin/1798497267-turbo-hls-limits`, commit `769fecd0e`, para `feat/tv-ao-vivo-windows`. O teste `bash tests/liveturbo.sh` passou no Linux, inclusive com ASan/UBSan no binário de teste. Conferir reprodução direta nos limites com provedor real. A #1470 continua pendente de revisão visual e validação física.

## Infraestrutura de teste físico registrada no snapshot antigo

Estas informações foram copiadas do snapshot de 2026-12-02 e **precisam ser revalidadas antes de uso**:

- Fila física: VPS/T3, thread `https://app.t3.codes/threads/8f8a29c1-f408-458e-954e-c83fed90e2d3/3205530e-7a8f-44a7-a61a-80751a64d6f6`. Log de resultados: `lotes/REPORTE-POKE.log` na VPS.
- LG C9 (`192.168.1.32`, `.ipk`): baseline `ec5fcdf15`, MD5 `010cd1c393eafdde00c5a659d9676996`.
- TCL Android TV (`192.168.1.34`, APK release): baseline `int5f2e-release/Nuvio-2.1.0-android.apk`, versão 2.1.0/20100.
- A fila restaura a baseline depois de cada rodada. Relatórios e capturas ficam em `/Volumes/PlayportWork/nuvio-21/`.
- Samsung: não há TV física na rede. Teste real depende de tester externo.

## Revisão host do DVR da #1470 — 2026-12-28

- D-19 em `64fe8c500` acusava choque com duas conexões e programas consecutivos. Correção `37ad479c2` em `devin/1798497612-dvr-choque-simultaneo` para `feat/tv-ao-vivo-windows`. O teste de regressão em `bash tests/dvrregra.sh` falhou antes e passou depois com ASan/UBSan. Pendente repetir o agendamento e o choque com provedor real em TV.

## Checklist obrigatório ao trocar de conta/agente

Antes de encerrar qualquer sessão, preencher aqui ou na PR correspondente:

- branch e SHA final publicados;
- PR aberta/atualizada;
- comando exato de gates e resultado;
- testes dirigidos e resultado;
- capturas ou ausência delas;
- validação física feita ou pendente;
- decisões do usuário aplicadas;
- trabalho local não publicado, se houver;
- próximo passo objetivo.

Se este arquivo e o chat divergirem, o Git/PR publicado vence; depois corrija este arquivo.
