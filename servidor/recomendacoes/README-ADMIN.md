# Painel Administrativo de IA do Worker Nuvio (Modo Local & Guia de Operação)

Painel web restrito em **pt-BR** para observar telemetria, custos, orçamentos, configurações por recurso, cofre de chaves por referência, métrica do Farol (**“Escolheu e assistiu por 10 min”**) e auditoria sanitizada do worker `servidor/recomendacoes`.

> **Aviso importante:** o servidor local roda em **modo sintético**, **sem deploy**, **sem gasto real**, **sem chaves de produção** e **sem dependências npm externas** (100% Node 24 nativo com `node:http`, `node:sqlite`, `node:crypto` e `node:fs`).

---

## 1. Abrir em 1 comando

A partir da raiz do repositório (usando Node 24+):

```bash
node servidor/recomendacoes/admin-dev-server.mjs --seed-sintetico --port 8788
```

No servidor Oracle (onde o Node 24 está via `nvm`):

```bash
/home/ubuntu/.nvm/versions/node/v24.11.0/bin/node servidor/recomendacoes/admin-dev-server.mjs --seed-sintetico --port 8788
```

O comando:
1. Cria um banco SQLite em memória (`:memory:`) com `schema.sql` + `migracao-028-ia-admin.sql`.
2. Popula os ambientes `dev`, `staging` e `prod` com dados sintéticos determinísticos (`src/admin-seed.js`).
3. Inicializa um cofre cifrado **AES-256-GCM** efêmero (`0600`) sem nenhuma chave real.
4. Sobe o worker real (`src/index.js`) acoplado à UI estática em `http://127.0.0.1:8788/admin`.
5. Imprime no terminal um **Token Admin efêmero** (e um **Token Viewer** somente-leitura) válidos apenas para aquela sessão local.

Opções úteis:
- `--db /caminho/painel.sqlite` — persiste o banco SQLite em disco entre reinicializações.
- `--vault /caminho/cofre.enc.json` — persiste o cofre AES-256-GCM (use `ADMIN_VAULT_MASTER_KEY` no ambiente).
- `--sem-seed` — sobe com o banco vazio.
- `ADMIN_API_TOKEN=... ADMIN_VIEWER_TOKEN=...` — define tokens próprios em vez de gerar efêmeros.

---

## 2. Roteiro para testar cada cenário

### A. Acesso negado (`401` / `403` / `503`) e Login
1. Acesse `http://127.0.0.1:8788/admin` sem sessão: a API responde `401` e o painel exibe a tela de **Acesso Restrito**.
2. Tente entrar com um token inválido → erro `401` registrado na auditoria como `login_negado`.
3. Entre com o **Token Viewer** exibido no banner → consegue consultar todas as abas (`GET 200`), mas qualquer mutação (`PUT`/`POST`/`DELETE`) é bloqueada com **`403`** e sinalizada na interface como modo somente-leitura.
4. Clique em **Sair** e entre com o **Token Admin** → recebe cookie HMAC `HttpOnly; SameSite=Strict; Path=/admin` e libera todas as ações administrativas.

### B. Visão Geral + Farol “Escolheu e assistiu por 10 min”
1. O painel abre em **Prod**, na **Visão Geral**. Ambiente e aba ficam no endereço (`#prod/visao-geral`), então recarregar e o botão Voltar funcionam. Filtre por período (`Hoje`, `7 dias`, `30 dias`, `Mês`), recurso, provedor e modelo.
2. Confira os **7 recursos separados**: `Busca do Farol`, `Assistente do Farol`, `Cena da Home`, `Escolha guiada`, `Seleção de fontes`, `Escolha de legendas` e `Tradução`, com tempo de resposta (típico e 95%), cache, reserva e falhas.
3. Em **Dev**, a faixa **Precisa de você** lista orçamento, chave ausente, modelo sem tarifa e falhas, cada um com atalho para resolver. Sem pendência, a faixa avisa que está tudo certo.
4. Clique em **`Staging`** (ou **`Dev`**): o painel **Farol: escolheu e assistiu por 10 minutos** mostra a taxa `%`, volumes (`visitas_sucesso_10min / visitas_elegiveis`) e comparação visual `farol-v2.0` × `farol-v2.1` (+ delta em p.p.).
5. Troque para **`Prod`**: o mesmo painel exibe explicitamente **`Indisponível`** (nunca `0%` falso!) junto com a explicação da **lacuna** confirmando que a coleta automática segue desativada na TV e em produção.

### C. Custos e Orçamento (Confirmado, Estimado, Indisponível e cache sem custo)
1. Selecione **`dev`** e abra **Custos e Orçamento**:
   - Veja a distinção explícita entre **Confirmado**, **Estimado** e **Parcial/Indisponível** (eventos sem tarifa vigente nunca viram `R$ 0,00` falso).
   - Confira o cartão **Respostas do cache**: quantas chamadas foram atendidas sem cobrança e quanto isso é do total.
   - Observe o alerta **Aviso** (a partir de 80%) nas barras de orçamento e teste salvar novos limites diário/mensal.
   - Cadastre uma nova tarifa vigente em **Tarifas**, no botão **Nova tarifa**.
2. Troque para **`prod`**: sem tarifa/uso real, os cards exibem **`Indisponível`** (jamais `R$ 0,00`).

### D. Configuração e Chaves
1. Altere o limite de tempo de um recurso. A linha fica marcada, o botão **Salvar** dela acende e aparece **Desfazer**. Altere outra linha e salve só a primeira: a segunda continua como você deixou.
2. Com mudança pendente, troque de aba ou de ambiente: o painel pergunta antes de descartar.
3. Em **Prod**, desligue um recurso e salve: a confirmação diz o que para de funcionar.
4. Em **Chaves dos provedores**, use **Trocar** e cole um valor fictício: o campo é limpo, a versão sobe e só a máscara aparece (`sk-...7a9f`).
5. Use **Revogar**: a confirmação lista quais recursos param (chave principal) e quais só perdem a reserva. Revogar não tem volta.
6. Em **Proteções da TV**, confira as cinco regras fixas, só para leitura.

### E. TVs (app inteiro)
1. Abra **TVs**: o seletor de ambiente apaga, porque estas tabelas são do app inteiro e não separam Dev, Staging e Prod.
2. Confira quantas reproduções tocaram, a comparação com o período anterior, os formatos e modelos que mais falham, os problemas da triagem com a issue, os erros enviados, as versões em uso e as TVs que não abriram o app.
3. Em **Procurar um registro**, use um código da lista: aparecem tipo, data, versão e plataforma. O texto do registro nunca vem ao painel.
4. Em **Correções conhecidas**, cadastre uma: a prévia mostra o aviso que a TV vai exibir a quem enviar aquele erro. Em produção vale na hora.

### F. Uso do app (app inteiro)
1. Confira perfis ativos e novos, login recusado, uso de cada recurso, limites do servidor e serviços ligados. São só contagens: nenhum nome, conta, título ou voto individual.
2. Em **Enquetes**, publique uma: a prévia mostra o texto e avisa qual enquete deixa de aparecer. Encerrar guarda os votos e não tem volta.
3. Cada bloco lê sozinho. Tabela que ainda não existe no banco aparece como **Indisponível: falta aplicar uma migração**.

### G. Auditoria
1. Abra **Auditoria** e filtre por ambiente ou ação.
2. Entradas, orçamento, recursos e chaves aparecem em ordem, com quem fez, quando e o que mudou. Valor de chave aparece como **chave oculta** (no banco, `[REDACTED]`).

### H. Banco de dados fora do ar
Quando o D1 não responde, as leituras voltam `200` com `banco_indisponivel: true` e as gravações voltam `503 banco_indisponivel`. O painel mostra **Indisponível**, bloqueia a edição e oferece **Tentar de novo**. Nunca mostra zero, lista vazia ou valor padrão como se fosse real. O teste de ponta a ponta simula esse caso.

---

## 3. Testes automatizados locais

```bash
# Suíte de backend (Onda 1)
node --test servidor/recomendacoes/teste-ia-admin.mjs

# Abas TVs e Uso do app
node --test servidor/recomendacoes/teste-admin-operacao.mjs

# Suíte E2E + Playwright + 6 capturas 1440x900 (Onda 2); também varre 1440 a 390 px
node servidor/recomendacoes/teste-painel-admin-ui.mjs
```

---

## 4. Padrão visual

- Mesmas cores do Nuvio, em variáveis no topo de `admin-web/styles.css`. Fora dali, só preto de sombra e branco puro.
- Fonte Inter (400, 500 e 700), servida de `admin-web/fontes/` com a licença `OFL.txt`. Tamanhos: 12, 13, 15, 22 e 26 px.
- Marca real em `admin-web/marca.svg`.
- Laranja é só Produção. Verde, amarelo e vermelho são só estado, sempre com texto ao lado. Rosa é destaque: mudança não salva e série atual do gráfico.
- Foco do teclado sempre visível. Em coluna de até 1000 px, tabela larga vira ficha; nada corta até 390 px.
- Texto curto e simples, sem código interno. Dado não lido é **Indisponível**.
- Zero `innerHTML`, zero estilo inline, zero recurso externo (CSP estrita).

---

## 5. Produção

Dois Workers, publicados nesta ordem:

1. **`nuvio-recomendacoes`** (`servidor/recomendacoes`): a API `/admin/api/*`, o banco e os segredos. Publicar de `integracao/2.1` com `npx wrangler@4 deploy --keep-vars`.
2. **`nuvio-admin`** (`servidor/admin`): o site do painel, em https://nuvio-admin.henriquef29.workers.dev/admin. Publicar **só** por `tools/admin-publicar.sh`; use `--ensaio` para conferir sem publicar. Ele entrega os arquivos de `admin-web/` e repassa `/admin/api/*` à API, na mesma origem.

Se o painel ganhar rota nova, o site publicado antes da API mostra erro nas abas novas.

Regras:

- **Banco:** a migração 028 cria as tabelas do painel. As abas **TVs** e **Uso do app** leem as tabelas das migrações 003, 004, 005, 009 a 011, 015, 016, 018, 020 e 022 a 026.
- **Segredos (`wrangler secret put`, no `nuvio-recomendacoes`):** `ADMIN_API_TOKEN` é obrigatório e não pode repetir `DIAG_TOKEN` nem `LOGLINK_TOKEN` (sem isso, a API responde `503`). `ADMIN_COOKIE_SECRET` assina a sessão. `ADMIN_VIEWER_TOKEN` é opcional, só leitura.
- **Chaves de provedores:** só em Cloudflare Secrets, nunca no D1. Aponte cada `ia_segredo_ref.binding_env` para o segredo certo; em produção o cofre é somente leitura.
- **NUNCA** adicionar `[assets]` ao `servidor/recomendacoes/wrangler.toml` (incidente #135).
- **Login:** a página é pública e a API não limita tentativas. Use token longo e aleatório.
- **Coleta real da métrica Farol 10 min:** segue **desligada**. Só mostra número real em `prod` com aprovação explícita e agregados anônimos, sem `user_id`, `perfil_id`, `titulo_id` ou histórico individual.
