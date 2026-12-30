# Resolução do Próximo automático

Passagem do episódio 1 para o 2 na mesma temporada. O ensaio registra a URL que chega a `video_tocar` e o arquivo solicitado ao resolvedor. A altura vem dos metadados sintéticos. O teste não decodifica vídeo nem mede o tempo até a primeira imagem.

## Ofertas

| Letra | Arquivo | Grupo e lançamento |
|---|---|---|
| A | E1 já assistido, 2160p ou 1080p | G, LAB |
| B | E2 em 1080p | G, LAB |
| C | E2 em 2160p | H, OUT |

Os três são MKV, WEB-DL HEVC SDR e EAC3 5.1 PT-BR. Cada arquivo tem hash e índice próprios e está disponível em cache. A instalação declarada na série principal é a mesma nos três, com identidade 71 e chave sintética `grupo-fixture`.

Cada série de 240 combina as 15 listas ordenadas sem repetição, as duas alturas de E1 e oito combinações de manual, recuperação por provedores e escolha anterior de E1 gravada por `fontepref_guardar`. O perfil 1 sempre tem a referência de E1 em memória por `fontepref_tocando`. A série `sem_id` repete as 240 retirando identidade e chave das três ofertas.

## Resultado observado

Com E1 em 2160p e B e C disponíveis no automático, são 24 casos ABC e oito BC, contando todas as permutações. A letra representa a entrega ao player em todos os casos daquela coluna.

| Revisão | ABC | BC | Sem identificação, ABC / BC |
|---|---|---|---|
| `aa40147a8` | A | B | A / B |
| `248038363` | C | B | C / B |
| `b4f5a3d97` | B | B | B / B |
| `faf9b5f72` | C | C | C / C |
| `875ebc599` e `f5375ecad` | C | C | B / B |

- Em `aa40147a8`, a presença de A levou o episódio anterior ao player em 176 de 240 casos. Em `248038363` o grupo ainda apontava para A e a verificação descartava E1. Na sequência, o automático escolhia C. Excluir A já no filtro de grupo em `b4f5a3d97` levou a B nos 24 casos ABC, perdendo o 4K anterior. Com apenas B e C, a seleção já era B.
- Em `faf9b5f72`, comparar `0 == 0` e duas chaves vazias tratava a ausência de identidade como confirmação da mesma instalação. As 32 promoções sem identificação desapareceram em `875ebc599`. Quando falta a identidade, o grupo conserva B em 1080p mesmo que a fonte de 2160p pareça equivalente. Os 32 casos com identidade comprovada entregam C com uma única consulta ao resolvedor.
- Na série principal da revisão final, o modo manual e a origem em 1080p conservam B sempre que disponível. Sem B, o manual mantém a lista de fontes. O automático pode abrir C como única opção correta. Se só há A, a lista abre sem tentar E1.

Os 752 controles nas revisões `b4f5a3d97` e `875ebc599` incluem 240 com prioridade 3, que preservam a ordem dos episódios válidos ou a lista no manual. Os demais 512 usam E1 em 2160p com B e C disponíveis. A edição Extended igual nos três passou a C nos 32 automáticos, mantendo B nos 32 manuais. Outros 448 mantiveram B nas duas revisões, com C em corte diferente nas duas direções, só em inglês, HDR10 em tela compatível, de outro provedor, com outra identidade ou outra chave.

## Reprodução

Em Linux com Bash, Bubblewrap, GCC, Python 3, pkg-config, SDL2, SDL2_image, SDL2_ttf, GLESv2 e zlib, combine o `src/` de cada revisão com esta pasta de testes, incluindo `conferir.py` e `resumo.csv`. A partir da raiz da cópia de teste, execute em diretório de trabalho privado.

```bash
lab=tools/play-lab/proximo-episodio/resolucao
rev=f5375ecad
umask 077
out=$(mktemp -d)
bash "$lab/rodar.sh" > "$out/rotas"
bash "$lab/rodar.sh" --sem-id > "$out/sem_id"
bash "$lab/rodar.sh" --extras > "$out/controles"
for s in rotas sem_id controles; do
    python3 -B "$lab/conferir.py" "$s" "$rev" "$out/$s"
done
grep '^ROTA 2160 ABC 0 1 0 ' "$out/rotas"
```

Cada linha de observação contém `ROTA` ou `EXTRA variante`, seguida de `origem ordem manual politica memoria grupo sondas primeira ultima video episodio altura folha`. Os campos `manual`, `politica` e `memoria` usam 0 ou 1. Grupo é o retorno de `fontepref_binge_tocando`, que já incorpora a proteção de 4K a partir de `875ebc599`. O traço indica ausência de seleção. O campo folha indica a lista de fontes aberta. Cada caso usa processo e pasta novos.

O código real passa por `abrirProximoEpisodio`, `app_atualizar`, seleção, política e player. O catálogo, a oferta dos add-ons, a sessão, os avisos, a consulta de introdução e legendas, a resolução bem-sucedida e o receptor de vídeo são locais. Todos os candidatos responderiam, inclusive o errado. Não há tráfego externo nem interação com aparelhos. O preparo assíncrono de outra lista e o desempenho do decodificador ficam fora desta prova.

## Conferência offline

O [resumo](resumo.csv) registra as 12 séries, com as contagens e o SHA256 das linhas `ROTA` ou `EXTRA` ordenadas em ASCII e terminadas em LF. `python3 -B "$lab/conferir.py"` reconstrói cada contrato por cenário e confere as 3.904 saídas contra o resumo. Com arquivo de saída, também exige todos os casos exatamente uma vez, as escolhas observadas, uma única resolução por vídeo ou zero na lista e o total informado.

A execução de referência usou Linux ARM64, GCC 15.2.0, SDL 2.32.10 e objetos de compilação reaproveitados nos módulos inalterados, em rede isolada com apenas loopback. As três saídas completas de `f5375ecad` foram idênticas byte a byte a `875ebc599`. O SHA256 de `rotas`, `sem_id` e `controles` concatenadas nessa ordem, com as linhas TOTAL, foi `a0e14b07ecfee07c07ccb7af524a19a7d0b9b6eb4f9970a674df58b6254391a9`. A bateria independente [de 276 casos e controle original](../README.md) também passou nas duas revisões com as mesmas 276 linhas.
