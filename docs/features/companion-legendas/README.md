# Companion e legendas no Nuvio 2.1

Esta integração reúne o app nativo, o Companion em `servidor/juntos` e as rotas de conta e tradução em `servidor/recomendacoes`. O desenho de referência está no Fluxo 12. O código deste lote não publica os serviços nem ativa o provedor de IA.

## Primeiro acesso

Na TV, a [primeira abertura da 2.1](../../fluxo00/estreia-21.md) oferece **Nuvio Companion** na revisão do perfil. A opção abre o convite para parear ou mostra os celulares já vinculados. **Agora não** devolve o foco à revisão. Quem segue direto para o Início pode abrir **Perfil e Stats › Celulares** quando quiser. A TV não repete o convite no Início.

Se o fluxo de estreia estiver desativado na TV, a oferta automática aguarda o PIN, o fechamento das outras telas e a consulta dos vínculos. Sem celular vinculado, aparece uma vez por instalação. Só a ação de parear pede um código. A interface de toque não apresenta o convite da TV.

1. Abra **Celulares** na TV. No celular, leia o QR ou digite os seis números. A câmera é opcional. O pedido e a confirmação usam o mesmo prazo de cinco minutos.
2. Confira o aparelho na TV e autorize. Na troca, o celular mantém a TV anterior até a nova confirmação. Se o código expirar ou a TV recusar, a pessoa pode tentar de novo.
3. O guia oferece a instalação compatível com o navegador. A pessoa pode continuar no navegador e reabrir **Como usar**. O ícone e a versão recortável fazem parte do manifesto. Um sistema que reteve o ícone antigo pode exigir reinstalação do atalho.

O PIN e o perfil infantil restringem o controle. Quando há uma identidade adulta válida para o Diário, o celular pode mostrar o Diário de seu dono. O perfil da criança nunca fornece esses registros. A votação trata voto, supervoto, desfazer, reconexão e encerramento da rodada.

## Duas legendas

Para uma segunda faixa manual, use **Legendas › Segunda legenda**. Para tradução, selecione uma legenda externa em inglês no formato SRT ou VTT. Abra **Traduzir para português** na TV. O app preserva uma segunda faixa manual já escolhida e pede que a pessoa a desligue antes de traduzir.

A autorização de IA do perfil e a permissão para enviar falas nesta sessão são independentes. Só a TV pode iniciar o envio. O app envia blocos de até 48 falas. Áudio e vídeo ficam na TV. O servidor pode reaproveitar traduções da conta por até 30 dias. Desativar a tradução preserva a original. A troca de identidade invalida trabalhos anteriores.

A prévia de um salto não dispara pedidos. Quando o salto é confirmado, o player reavalia a janela com o mesmo relógio e atraso da faixa original. O campo `segundaLegenda` expõe 0 sem segunda faixa ativa, 1 manual e 2 com cobertura da tradução na posição atual. A ausência desse campo identifica um cliente antigo. O celular não oferece ações incompatíveis.

## Limites e falhas

O recurso `traducao` nasce desligado. Para usá-lo, configure modelo e provedor no ambiente adequado e habilite o recurso no painel. A cota individual é de 40 pedidos novos e 240 mil caracteres por dia UTC. Há também limite global e limites por minuto. A duração de um filme não garante cobertura. A quantidade de falas e os saltos influem no consumo.

O cache é consultado antes do débito. O Worker responde a uma cota excedida com HTTP 429 e `Retry-After` em segundos. Para limites por minuto, considera a liberação conjunta de pedidos e tokens. A TV mantém a original e os trechos já traduzidos. Ao fim do prazo, libera **Tentar novamente** e aguarda uma ação. Falha ao reservar caracteres gera HTTP 503, sem bloquear o dia. Se o serviço estiver desligado, o player preserva a original.

## Ordem de ativação

1. Em um banco D1 existente, confira a migração 024 e aplique uma vez `servidor/recomendacoes/migracao-030-companion-pareamento.sql`. Em uma instalação nova, use a definição atual das tabelas em `schema.sql`. Não execute a 030 sobre colunas já criadas.
2. Atualize Juntos primeiro. Verifique o vínculo de serviço `JUNTOS` e o segredo compartilhado `SALA_SEGREDO` dos dois Workers. A revogação persiste em banco. Se o canal interno falhar, o encerramento imediato do socket pode atrasar.
3. Atualize Recomendações sem misturar as duas versões nas rotas de pareamento. O Worker antigo não reconhece códigos reservados. Para reverter, siga o procedimento no cabeçalho da 030 antes de voltar o Worker.
4. Distribua o app 2.1 após validar o contrato no ambiente de teste. Habilite a tradução apenas no ambiente escolhido. Verifique uma TV já pareada, uma instalação nova, uma recusa, um QR vencido e uma troca de perfil durante a tradução.

## Verificação local

Execute na raiz do projeto com Node que suporte `node:sqlite`, compilador C e dependências de desenvolvimento do Nuvio. Os testes de mídia requerem os utilitários de vídeo do projeto, incluindo FFmpeg e mkvmerge. Os testes de Workers usam dados sintéticos.

```sh
bash tests/companion21_app.sh
SANITIZE=1 bash tests/companion21_app.sh
bash tests/companion.sh
bash tests/farol_consent.sh
bash tests/ialegenda_player.sh
bash tests/ialegtrad.sh
bash tests/legendas_traducao_ui.sh
bash tests/legref.sh
bash tests/legsync.sh
(cd servidor/juntos && npm test)
node --test servidor/recomendacoes/teste-companion.mjs servidor/recomendacoes/teste-ia-operacoes.mjs servidor/recomendacoes/teste-ia-admin.mjs
```

No hardware, valide leitura do QR com a câmera do sistema, instalação em Safari e Chrome, retomada após suspensão, controle remoto e os dois canais de legenda em um vídeo longo. Confira também a atualização de uma TV 2.1 que já tenha vínculo e o retorno de um telefone instalado antes da troca de ícone.
