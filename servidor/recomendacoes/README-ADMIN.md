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
1. Na aba **Visão Geral**, filtre por período (`Hoje`, `7 dias`, `30 dias`, `Mês`), recurso, provedor e modelo.
2. Confira os **5 recursos separados**: `Busca do Farol`, `Assistente do Farol`, `Seleção de fontes`, `Escolha de legendas` e `Tradução`, além de latências `p50`/`p95`, taxa de cache, fallback e erros sanitizados.
3. No seletor superior, clique em **`staging`** (ou **`dev`**): o card de destaque **Farol · “Escolheu e assistiu por 10 min”** mostra o estado **Disponível (dados sintéticos)** com taxa `%`, volumes (`visitas_sucesso_10min / visitas_elegiveis`) e comparação visual `farol-v2.0` × `farol-v2.1` (+ delta em p.p.).
4. Troque para **`prod`**: o mesmo card exibe explicitamente **`Indisponível`** (nunca `0%` falso!) junto com a explicação da **lacuna** confirmando que a coleta automática segue desativada na TV e em produção.

### C. Custos & Orçamento (Confirmado, Estimado, Indisponível e Cache `$0`)
1. Selecione **`dev`** e abra **Custos & Orçamento**:
   - Veja a distinção explícita entre **Confirmado**, **Estimado** e **Parcial/Indisponível** (eventos sem tarifa vigente nunca viram `R$ 0,00` falso).
   - Confira o card **Economia de Cache** (`cache_hits` com `0` chamadas pagas e `R$ 0,00` marginal confirmado).
   - Observe o alerta **`Aviso (≥80%)`** nas barras de orçamento e teste salvar novos limites diário/mensal.
   - Cadastre uma nova tarifa vigente no formulário de **Tarifas e Vigência**.
2. Troque para **`prod`**: sem tarifa/uso real, os cards exibem **`Indisponível`** (jamais `R$ 0,00`).

### D. Configuração por Recurso, Invariantes & Cofre Write-Only
1. Abra **Configuração & Chaves**:
   - Confira o painel fixo somente-leitura das **Invariantes de Privacidade & Experiência da TV** (consentimento obrigatório, tradução desligada por padrão, escolha manual prevalece, reprodução nunca espera IA, zero coleta de conteúdo/PII).
   - Altere `timeout_ms` ou outro parâmetro de um dos 5 recursos e clique em **Salvar recurso**.
   - Na tabela do **Cofre de Segredos**, confira os 5 estados (`ativa`, `pendente`, `revogada`, `expirada`, `ausente`) exibindo apenas a máscara (`sk-...7a9f`).
   - Clique em **Rotacionar** em uma referência, cole um valor fictício claramente marcado como teste e confirme: o campo `password` é limpo imediatamente, a versão sobe (`v2 → v3`), apenas a máscara aparece e o valor bruto nunca sai do cofre cifrado.

### E. Auditoria Sanitizada
1. Abra **Auditoria** e filtre por ambiente ou ação.
2. Verifique que login, edição de orçamento, alteração de recurso e rotação/revogação de chaves aparecem em ordem cronológica com ator, timestamp pt-BR, alvo e diff sanitizado (com `[REDACTED]` garantindo que nenhum segredo bruto é gravado ou exibido).

---

## 3. Testes automatizados locais

```bash
# Suíte de backend (Onda 1)
node --test servidor/recomendacoes/teste-ia-admin.mjs

# Suíte E2E + Playwright + 6 capturas 1440x900 (Onda 2)
node servidor/recomendacoes/teste-painel-admin-ui.mjs
```

---

## 4. O que depende de configuração real antes de qualquer produção

Este pacote **não faz deploy** e **não altera** o algoritmo do Farol nem o aplicativo da TV. Antes de ativar em Cloudflare Workers / produção real, é necessário:

1. **Migração D1 real:** aplicar `servidor/recomendacoes/migracao-028-ia-admin.sql` no banco D1 do ambiente alvo (`wrangler d1 execute`).
2. **Segredos dedicados do painel (`wrangler secret put`):**
   - `ADMIN_API_TOKEN` — token exclusivo do painel (o Worker recusa `503` fail-closed se ausente ou se reutilizar `DIAG_TOKEN`/`LOGLINK_TOKEN`).
   - `ADMIN_COOKIE_SECRET` — segredo dedicado para assinatura HMAC-SHA256 do cookie `nuvio_admin_sess`.
   - `ADMIN_VIEWER_TOKEN` *(opcional)* — token somente-leitura.
3. **Chaves de provedores via Cloudflare Secrets (nunca no D1):** configurar os bindings correspondentes (`IA_PROD_OPENAI_KEY`, etc.) via `wrangler secret put` e apontar cada `ia_segredo_ref.binding_env` para o binding certo; em produção o `CloudflareEnvSecretAdapter` é somente-leitura por referência.
4. **Hospedagem segura da UI estática:** **NUNCA** adicionar `[assets]` ao `servidor/recomendacoes/wrangler.toml` (restrição do incidente `#135`). Em produção, a UI pode ser servida por Cloudflare Pages/Worker dedicado atrás de Cloudflare Access ou embutida em rota controlada do mesmo domínio, sempre preservando CSP estrita, `X-Frame-Options: DENY` e `Cache-Control: no-store`.
5. **Coleta real da métrica Farol 10 min:** permanece **desativada por padrão**. Só deverá exibir números reais em `prod` após aprovação explícita e implementação de pipeline de agregados anônimos sem nenhum `user_id`, `perfil_id`, `titulo_id` ou histórico individual.
