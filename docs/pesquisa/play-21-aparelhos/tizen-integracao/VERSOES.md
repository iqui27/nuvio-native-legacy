# Versões fixadas antes da coleta

O [protocolo](PROTOCOLO.md), SHA-256 `5e6c6301a2f21a5a475a80b460290aa5d216ae727b6bc2a7b00721d88650336d`, estabelece a ordem, os critérios e como tratar a incerteza. A revisão integrada foi definida após o controle de atraso em versão anterior e antes de qualquer par de imagem.

| Braço | Revisão integral | Identidade exclusiva no emulador |
|---|---|---|
| R | `9d62925c33b8b8335dfb533dbd4762cd8f972c5f` | `NuvioGR126.Nuvio` |
| I | `109b50a74123491bd91ed7ccf4dde1e9703acdff` | `NuvioGI126.Nuvio` |

Ambos os braços abrem uma ficha de laboratório em processo novo. Só os pacotes de teste incluem as sondas e a mídia. A instrumentação preserva a regra de escolha e o limite de 700 ms. No braço R, o campo `antes_ms` tem a própria duração do gesto usada pela referência. No braço I, a sonda guarda esse valor imediatamente antes de `tpkteclas_duracao_ok`. O registro de `duracao_ms` ocorre após essa chamada e antes de decidir entre Play e Fontes. É possível conferir os dois valores e a ação de fato solicitada pela ficha.

O controle de gesto no braço I tem sua própria tabela e é executado depois dos 32 cliques de imagem. Contém três réplicas de cada combinação de 86 ou 1.100 ms, com e sem a pausa de 950 ms depois de armar o botão Assistir. O estado com pausa usa o mesmo perfil sintético E. A bateria de imagem inteira usa o estado sem pausa.
