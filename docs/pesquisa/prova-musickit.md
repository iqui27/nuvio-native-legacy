# Prova técnica: Apple Music (MusicKit) na trilha do Nuvio

**Data:** 04/12/2026
**Escopo:** viabilidade e protótipo Worker. Não é lote de produção.

## Resultado

A prova confirma o caminho servidor + celular para catálogo, prévia e salvar álbum na biblioteca com descarte imediato da credencial. Não confirma reprodução integral dentro do Nuvio em nenhuma TV.

- **Catálogo:** `GET /v1/catalog/{storefront}/search` e `GET /v1/catalog/{storefront}/albums/{id}?include=tracks` funcionam com developer token ES256.
- **Prévia:** cada faixa pode trazer `attributes.previews[0].url`; o Nuvio usa URL HTTPS e limite de 30 s.
- **Biblioteca:** `POST /v1/me/library?ids[albums]=<id>` funciona com developer token + `Music-User-Token`; resposta esperada é `202` sem corpo.
- **Protótipo neste branch (decisão: descartar após salvar):** `POST /musica/v1/auth` cria uma sessão de 10 min vinculada ao segredo da TV (sempre com `handoff:false`). A página `/m/` carrega MusicKit JS, chama `authorize()` e envia o token para salvar o álbum. O Worker usa o `Music-User-Token` apenas em memória para a única chamada `POST /v1/me/library` e o descarta imediatamente — sem persistência em Durable Object nem KV e sem repasse à TV (`?consume=1` responde `409` incondicionalmente, independente de configuração ou binding).

## Matriz

| Plataforma | Prévia Apple | Faixa completa no Nuvio | Salvar álbum |
|---|---|---|---|
| Android TV | **Sim**, pipeline HTTPS já existente | **Prova não feita.** MusicKit for Android é o único SDK nativo relevante; depende de SDK/licença, assinatura, integração JNI/Media3 e regras Apple. Não prometer até validar SDK, DRM, entitlement e dispositivo real. Fallback: QR ou abrir serviço compatível; Android TV não tem app Apple Music confirmado neste estudo. | **Sim via QR + MusicKit JS no celular.** Não há device flow Apple para TV. |
| LG webOS | **Sim**, pipeline HTTPS existente | **Não** no C nativo. MusicKit JS pode autenticar em navegador, mas playback numa webview/app webOS exige validar EME/DRM e suporte Apple; FairPlay/Widevine não está provado para este app. Fallback: prévia, ou abrir app Apple Music instalado quando disponível. | **Sim via QR + celular.** |
| Samsung Tizen | **Sim**, pipeline HTTPS existente | **Não** no C/WASM/Tizen nativo. MusicKit JS em TV exigiria validar EME/DRM, navegador e política Apple; FairPlay/Widevine não está provado. Fallback: prévia, ou abrir Apple Music instalado quando disponível. | **Sim via QR + celular.** |

A coluna “Sim” de prévia significa URL de catálogo, não direito de tocar faixa completa. A disponibilidade do app Apple Music e deep link de álbum varia por modelo, região e versão de TV; testar separadamente.

## Fluxo de login sem teclado

1. TV resolve álbum no Worker e obtém `album.appleId`.
2. A TV gera um segredo novo por sessão com um gerador criptográfico (por exemplo, 32 bytes em base64url sem padding). Envia `{albumId, secret}` em JSON por HTTPS para `POST /musica/v1/auth`. O Worker exige de 32 a 128 caracteres de `[A-Za-z0-9._~-]` e responde `400` se o segredo faltar ou for inválido.
3. O Worker gera um ID público aleatório. Guarda o estado `pending` por **10 minutos** no Durable Object `MUSICA_PAIR` (serializando transições) ou em KV (`MUS`), sempre com `handoff:false`. Armazena apenas o SHA-256 do segredo e devolve o ID público.
4. A TV mantém o segredo em memória e mostra o QR para `/m/#auth=<id>&...`. O segredo e seu hash ficam fora do QR, de URLs, respostas e logs.
5. Celular abre `/m/`, busca catálogo e carrega MusicKit JS.
6. Página busca developer token em `GET /musica/v1/auth/<id>?config=1` e chama `MusicKit.getInstance().authorize()`.
7. Página envia Music User Token ao Worker por `POST /musica/v1/auth/<id>`. Se o corpo trouxer `albumId`, ele deve coincidir exatamente com o `albumId` registrado na criação da sessão (se omitido, usa-se o da sessão); divergência responde `400` sem salvar nem mutar estado.
8. O Worker chama `POST /v1/me/library` usando o `Music-User-Token` apenas em memória, sem registrá-lo nem persistí-lo, e o descarta imediatamente após a chamada. Atualiza somente o estado não sensível (`authorized`, `handoff:false`, preservando `secretHash`) no `MUSICA_PAIR` ou em KV (`MUS`) e responde `{ estado: "authorized", salvo: true, handoff: false }`.
9. A TV consulta `GET /musica/v1/auth/<id>` até `authorized` (`salvo: true`, `handoff: false`). A consulta de estado, a configuração e o envio pelo celular usam apenas o ID público e nunca devolvem o Music User Token.
10. Se um cliente chamar `GET /musica/v1/auth/<id>?consume=1`, o Worker aplica limite de taxa por IP (`limitar`, `429` ao exceder ou `503` fail-closed se o limiter falhar), exige o segredo no cabeçalho `x-nuvio-pair-secret` (`403` para ausente, inválido, incorreto, enviado só na URL ou sessão antiga sem hash) e, mesmo com segredo válido e `MUSICA_PAIR` configurado, responde incondicionalmente `409` (`{ erro: "entrega de credencial desabilitada", handoff: false }`, `cache-control: no-store`) — nunca devolvendo `Music-User-Token`.

**Validade:** developer token deste protótipo dura 12 h e é renovado no Worker. A Apple aceita developer tokens com validade limitada; não embutir chave `.p8` no app. Music User Token é credencial do usuário, usada uma única vez em memória para `POST /v1/me/library` e descartada em seguida. Se a API responder `401/403`, o Worker retorna `502` sem marcar a sessão como concluída para permitir novo fluxo. A sessão de pareamento vence em 10 min, independente do token Apple.

**Persistência, erros e fallback:** respostas `/musica/v1/auth*` levam `cache-control: no-store`; o `Music-User-Token` nunca vai para URL, log, QR, Durable Object, KV ou conta, independente de configuração ou binding. No `MUSICA_PAIR`, `beginSubmit` serializa o envio único e `finishSubmit` descarta qualquer campo `musicUserToken` recebido; `op === "consume"` responde `409` incondicionalmente. Na criação da sessão, falhas de `setAlarm` (ou ausência de `setAlarm`/`delete`) acionam remoção compensatória da sessão gravada e fazem o DO responder `503`; em `alarm()`, falhas de `storage.delete("session")` rejeitam explicitamente com erro sanitizado (sem vazar segredos) para permitir retry do runtime. Se a criação no DO falhar: sem binding KV (`MUS`), `POST /musica/v1/auth` retorna `503`; com `MUS` ligado, o Worker faz fallback para KV gerando um **novo ID aleatório** distinto do ID tentado no DO, garantindo que uma eventual sessão órfã no DO (por falha simultânea de `setAlarm` e rollback) nunca sombreie a sessão criada em KV.

**Defesa em profundidade (`limitar` em `?consume=1`):** `GET /musica/v1/auth/<id>?consume=1` aplica cota por IP (`cf-connecting-ip`, chave `musica-auth-consume:<ip>`, 20 req / 600 s via `limitar`, fail-closed `503` em indisponibilidade do D1) antes da validação do segredo e de qualquer chamada ao DO/KV. Como todo freio por IP, tem limites conhecidos: usuários atrás de CGNAT/NAT corporativo compartilham a mesma cota, enquanto rotação de prefixo/endereço IPv6 ou tráfego distribuído pode espalhar requisições por IPs diferentes. Por isso, o `limitar` atua apenas como freio de borda complementar — a segurança principal continua ancorada no segredo criptográfico de 256 bits (comparado em tempo constante via SHA-256), na política de zero persistência do `Music-User-Token` e na desabilitação incondicional (`409`) da entrega de credencial.

## Busca do álbum

1. Usar título canônico e ano do Cinemeta.
2. Futuro lote de identidade: consultar Wikidata P406 e relações MusicBrainz por IMDb.
3. Se existir id Apple no Wikidata (P2281) ou MusicBrainz, consultar diretamente o catálogo Apple.
4. Só então usar busca textual `title + soundtrack`, conferindo tipo, temporada e ano.
5. Guardar `appleId`, URL do álbum, capa e previews no KV por 30 dias. Guardar falta confirmada por 7 dias; não cachear indisponibilidade.

MusicBrainz e Wikidata continuam fontes de identidade. Não são fonte de preview.

## Prévias, marca e termos

- Remover Deezer e iTunes Search como fontes de preview na decisão de produto. O código atual ainda mantém fallback legado; o próximo lote deve substituir essa cadeia por Apple Music catalog + MusicKit, com fallback explícito de “sem prévia” quando Apple não responder.
- Exibir selo/link **“Ouvir no Apple Music”** junto da prévia e apontar para `album.url`/`collectionViewUrl`.
- Manter atribuição e marca Apple Music conforme Apple Media Services Marketing Guidelines; não sugerir que Nuvio é Apple nem copiar player/experiência Apple.
- Prévias do catálogo/iTunes têm uso promocional e não autorizam distribuição, sincronização com vídeo, download ou reprodução contínua.
- Não enviar `.p8`, Team ID privado ou developer token persistente ao app. `APPLE_MUSIC_P8` fica somente como secret do Worker.
- Music User Token deve trafegar apenas HTTPS, sem URL, log, QR, Durable Object, KV ou conta. Ele permanece somente em memória durante a chamada `POST /v1/me/library` e é descartado imediatamente após salvar, com `handoff:false` incondicional.

## Código e teste da prova

- Worker: `servidor/recomendacoes/src/musica.js`
- Roteamento: `servidor/recomendacoes/src/index.js`
- Teste: `servidor/recomendacoes/teste-musica.mjs`
- Comando: `node servidor/recomendacoes/teste-musica.mjs`
- Cobertura: JWT ES256, storefront/cache, fallback, criação de sessão (`handoff:false`), configuração MusicKit, `POST /v1/me/library`, vínculo estrito ao `albumId` da sessão (`400` em divergência sem salvar nem mutar estado), envio único concorrente (`beginSubmit`), descarte imediato do `Music-User-Token` (prova direta de zero persistência no armazenamento do DO e do KV e zero retorno em polling/`?consume=1`, inclusive sob `MUSICA_PAIR` configurado e envio direto a `MusicaPair.fetch`), falha explícita de `setAlarm`/limpeza no `MusicaPair` sem vazamento, fallback para KV com novo ID sem sombreamento quando `setAlarm` + rollback falham no DO, ligação real de `limitar` via `worker.fetch` (`src/index.js`) em `GET /musica/v1/auth/<id>?consume=1` (`429`/`503` fail-closed), recusa `403` sem segredo válido, `no-store` e ausência de vazamento em respostas e logs.

Validação offline (dados fictícios, sem conta/chave Apple real, sem deploy Wrangler, sem instalação em TV e sem reprodução integral): todos os checks de `teste-musica.mjs` e os gates portáteis passaram após a adoção de **Descartar após salvar**. A prova real com conta/chave Apple fica explicitamente para antes de ativar o recurso em produção.

## Plano de lotes

1. **Identidade e Worker:** Wikidata/MusicBrainz por id; remover Deezer/iTunes como preview; manter cache e rate limits; adicionar testes de termos, 401/403, expiração e concorrência.
2. **QR e celular:** gerar sessão na TV, polling de confirmação (`authorized` / `salvo:true`, sem handoff) e estados de erro; página MusicKit JS; salvar álbum com descarte imediato do token; i18n e consentimento explícito; prova real com chave/conta Apple antes de ativar.
3. **Android TV:** avaliar MusicKit for Android oficial, licença, minSdk, entitlement, DRM e integração JNI. Gate: prova em aparelho autorizado. Sem gate verde, manter prévia/QR.
4. **LG/Tizen:** validar apenas abertura/app oficial. Não implementar playback dentro da webview sem prova documentada de EME/DRM, entitlement e termos Apple.
5. **TVs e fallback:** testar abertura do app Apple Music por modelo/região com agentes `teste-android-tv`, `teste-lg-webos` e `teste-tizen`; nunca usar conta Apple real do dono sem autorização específica.
6. **Produção:** revisão de segurança, retenção zero de Music User Token após uso, observabilidade sem token, marca/termos e PR separado.

## Decisão registrada

Decisão do dono (Henrique, 12/12/2026): **Descartar após salvar** — o Worker apenas salva o álbum via `POST /v1/me/library` e descarta imediatamente o `Music-User-Token`, sem persistência em Durable Object/KV e sem handoff à TV (`handoff:false`, `?consume=1` -> `409`). O protótipo entra com validação offline (dados fictícios); a validação real com conta/chave Apple fica para antes da ativação, sem deploy neste PR.
