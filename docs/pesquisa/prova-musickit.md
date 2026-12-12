# Prova técnica: Apple Music (MusicKit) na trilha do Nuvio

**Data:** 04/12/2026
**Escopo:** viabilidade e protótipo Worker. Não é lote de produção.

## Resultado

A prova confirma o caminho servidor + celular para catálogo, prévia, salvar álbum e handoff de credencial. Não confirma reprodução integral dentro do Nuvio em nenhuma TV.

- **Catálogo:** `GET /v1/catalog/{storefront}/search` e `GET /v1/catalog/{storefront}/albums/{id}?include=tracks` funcionam com developer token ES256.
- **Prévia:** cada faixa pode trazer `attributes.previews[0].url`; o Nuvio usa URL HTTPS e limite de 30 s.
- **Biblioteca:** `POST /v1/me/library?ids[albums]=<id>` funciona com developer token + `Music-User-Token`; resposta esperada é `202` sem corpo.
- **Protótipo neste branch:** `POST /musica/v1/auth` cria uma sessão de 10 min vinculada ao segredo da TV. A página `/m/` carrega MusicKit JS, chama `authorize()` e salva o álbum. A entrega única do token exige o segredo da TV e o Durable Object `MUSICA_PAIR`. Sem o objeto, o álbum ainda pode ser salvo e o token é descartado.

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
3. O Worker gera um ID público aleatório. Guarda o estado `pending` por **10 minutos** no Durable Object `MUSICA_PAIR` ou em KV com `handoff:false`. Armazena apenas o SHA-256 do segredo e devolve o ID público.
4. A TV mantém o segredo em memória e mostra o QR para `/m/#auth=<id>&...`. O segredo e seu hash ficam fora do QR, de URLs, respostas e logs.
5. Celular abre `/m/`, busca catálogo e carrega MusicKit JS.
6. Página busca developer token em `GET /musica/v1/auth/<id>?config=1` e chama `MusicKit.getInstance().authorize()`.
7. Página envia Music User Token ao Worker por `POST /musica/v1/auth/<id>`. Se o corpo trouxer `albumId`, ele deve coincidir exatamente com o `albumId` registrado na criação da sessão (se omitido, usa-se o da sessão); divergência responde `400` sem salvar nem mutar estado.
8. O Worker chama `POST /v1/me/library` sem registrar o token. Com `MUSICA_PAIR`, guarda o token temporariamente no armazenamento transacional privado do objeto. Sem ele, descarta o token e atualiza o estado em KV, preservando o hash.
9. A TV consulta `GET /musica/v1/auth/<id>` até `authorized`. A consulta de estado, a configuração e o envio pelo celular usam apenas o ID público e nunca devolvem o Music User Token.
10. A TV chama `GET /musica/v1/auth/<id>?consume=1` com o segredo no cabeçalho `x-nuvio-pair-secret`, protegido por limite de taxa por IP (`limitar`, `429` ao exceder). Segredo ausente, inválido, incorreto ou enviado só na URL resulta em `403`, assim como uma sessão antiga sem hash. A recusa preserva o token. O `MUSICA_PAIR` compara os hashes em tempo constante na mesma transação que entrega o token uma única vez e marca `delivered`. Sem o objeto, a entrega permanece desabilitada (`409`).

**Validade:** developer token deste protótipo dura 12 h e é renovado no Worker. A Apple aceita developer tokens com validade limitada; não embutir chave `.p8` no app. Music User Token é credencial do usuário e pode expirar ou ser revogado; tratá-lo como opaco, não assumir renovação silenciosa. Se a API responder `401/403`, apagar sessão e pedir novo QR. A sessão de pareamento vence em 10 min, independente do token Apple.

**Dependência do handoff:** a entrega de credencial exige o Durable Object SQLite `MUSICA_PAIR`, porque o KV não oferece consumo atômico nem durabilidade transacional. Sem o binding/migração, o protótipo entra no modo seguro: salva o álbum, descarta o Music User Token e responde `handoff:false`. Respostas `/musica/v1/auth*` levam `cache-control: no-store`; o token nunca vai para URL, log, QR, KV ou conta. Ele fica no máximo 10 min no armazenamento privado do objeto — cifrado em repouso pela Cloudflare — é apagado no consume e a linha inteira expira pelo alarme/leitura vencida (falhas de `setAlarm` desfazem a sessão criada e respondem `503`; falhas de limpeza no `alarm()` rejeitam explicitamente sem vazar segredos para permitir retry do runtime). Se esse armazenamento faltar ou falhar, não há fallback que entregue credencial.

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
- Music User Token deve trafegar apenas HTTPS, sem URL, log, QR, KV ou conta. No modo com handoff ele fica somente no armazenamento transacional privado do Durable Object até consume/expiração; após `delivered`, só o estado não sensível permanece até o TTL.

## Código e teste da prova

- Worker: `servidor/recomendacoes/src/musica.js`
- Roteamento: `servidor/recomendacoes/src/index.js`
- Teste: `servidor/recomendacoes/teste-musica.mjs`
- Comando: `node servidor/recomendacoes/teste-musica.mjs`
- Cobertura: JWT ES256, storefront/cache, fallback, criação de sessão, configuração MusicKit, `POST /v1/me/library`, vínculo estrito ao `albumId` da sessão (`400` em divergência sem salvar nem mutar estado), falha explícita de `setAlarm`/limpeza no `MusicaPair` sem vazamento, limite de taxa por IP em `consume=1` (`429`), recusa de consumo sem o segredo correto, ausência de vazamento em respostas públicas e logs, consumo único sob concorrência, durabilidade do estado `delivered` sem reter token, `no-store` nas respostas sensíveis e modo seguro sem `MUSICA_PAIR`.

Resultado em 04/12/2026: todos os checks do teste passaram. Revalidação local em 07/12/2026, ainda sem conta Apple real, deploy, instalação em TV ou reprodução integral: invariantes de `no-store`, consume único sob concorrência, submit único, expiração e modo seguro sem `MUSICA_PAIR` passaram com dados fictícios. Em `wrangler dev --local` 4.171.1 com `--persist-to`, o estado sintético sobreviveu a reinícios do runtime: `pending` continuou `pending`; após seed local fictício de `authorized`, dois consumes concorrentes produziram uma entrega e um `credencial ja entregue`; após novo reinício, o consume continuou `409` e o armazenamento local tinha `delivered` com token vazio.

## Plano de lotes

1. **Identidade e Worker:** Wikidata/MusicBrainz por id; remover Deezer/iTunes como preview; manter cache e rate limits; adicionar testes de termos, 401/403, expiração e concorrência.
2. **QR e celular:** gerar sessão na TV, polling e estados de erro; página MusicKit JS; salvar álbum; i18n e consentimento explícito; confirmar deploy da migração `MUSICA_PAIR` antes de habilitar handoff.
3. **Android TV:** avaliar MusicKit for Android oficial, licença, minSdk, entitlement, DRM e integração JNI. Gate: prova em aparelho autorizado. Sem gate verde, manter prévia/QR.
4. **LG/Tizen:** validar apenas handoff/app oficial. Não implementar playback dentro da webview sem prova documentada de EME/DRM, entitlement e termos Apple.
5. **TVs e fallback:** testar abertura do app Apple Music por modelo/região com agentes `teste-android-tv`, `teste-lg-webos` e `teste-tizen`; nunca usar conta Apple real do dono sem autorização específica.
6. **Produção:** revisão de segurança, retenção zero de Music User Token após uso, observabilidade sem token, marca/termos e PR separado.

## Decisão ainda necessária

Escolher se “Salvar álbum” no celular deve também devolver Music User Token à TV para futuras ações, ou se o Worker deve apenas salvar o álbum e descartar o token. A opção mais segura é descartar após `POST /v1/me/library`; handoff só existe se a TV realmente precisar de biblioteca futura.
