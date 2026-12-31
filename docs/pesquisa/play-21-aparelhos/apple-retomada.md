# Apple · confirmação do ponto salvo após recusa

A versão de referência `4dfdf63fb` pode indicar que o quadro está pronto quando o primeiro salto foi recusado e a camada ainda mostra o início. Na candidata, o indicador permanece em zero enquanto a posição pedida estiver sem confirmação. A velocidade e a pausa continuam sob controle do player.

## Verificação

O mesmo teste de `tests/video_apple_start.m` foi aplicado às duas versões do backend no macOS, em diretório temporário privado. O teste de contrato usa um substituto de AVPlayer para provocar recusa, atraso e troca de sessão. A reprodução local adicional usa o AVPlayer real com um arquivo sintético H.264 sem áudio, de sete segundos, a 24 fps, numa camada fora da tela.

| Cenário | Referência | Candidata |
|---|---|---|
| Contrato dos auxiliares | Passou | Passou |
| Teste de abertura com a recusa simulada | Falhou na linha 180 após a recusa inicial | Passou |
| Abertura e recarga pausada com AVPlayer local | Não executada nesta comparação | Passou |

Na referência, o teste parou na asserção `!video_apple_quadro_pronto() && !playerLayer.hidden`. Na candidata, o marcador aguarda conclusão bem-sucedida com posição válida a até um segundo do alvo. O teste considera a reprodução contínua após recusa, a pausa do diálogo, o retorno explícito ao início, um callback da sessão anterior e uma abertura de duração indefinida. A mídia sintética real exercita abertura, recarga pausada em 3,25 s e continuação. Só o teste simulado força a recusa.

Para repetir no macOS com as dependências do projeto, rode `APPLE_SMOKE=1 bash tests/video_apple_contract.sh`. A verificação não mede tempo até a imagem visível, não comprova entrega no painel e não abrange dispositivos iOS ou tvOS. A seleção de fontes ficou fora do teste.

## Identificação dos arquivos

| Arquivo | SHA-256 |
|---|---|
| `src/video_apple.m` de referência | `afe8d04c028f67026def89c7b128fc339ffaeab639b93807451deeaa66d6c5db` |
| `src/video_apple.m` da candidata | `c914446f34407d3e9d3347167e5b694dcc450b8f18b4aa6e085203ebc6bbb006` |
| `tests/video_apple_start.m` em ambas | `be38cb0e4d36cae7a7aed7c34211a5ad02ef32bc7d7e5151640412a2ec50b77a` |
