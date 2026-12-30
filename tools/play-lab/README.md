# Laboratório local de início de vídeo

Rode a partir da raiz. Nenhum ensaio usa conta, provedor real ou telemetria do app.

## O que fica na árvore

- [`pares.py`](pares.py) compara os braços de uma bateria pareada, com perdas e ganhos. [`test_pares.py`](test_pares.py) testa o analisador. O [validador do Play](../play-qoe/README.md) usa os dois com `--quadro`.
- [`retomada-qualidade/`](retomada-qualidade/README.md) simula a volta de qualidade na retomada. `tests/play_volta_qualidade.sh` depende dessa pasta.
- [`grupo/`](grupo/README.md) compila e executa `tests/play_grupo_custo.c`, que mede a escolha do próximo episódio com muitas fontes do mesmo grupo.

```bash
python3 -B tools/play-lab/test_pares.py
bash tests/play_volta_qualidade.sh
bash tools/play-lab/grupo/executar.sh --contar
```

Os dois últimos exigem Linux com Bubblewrap.

## O que saiu

Os outros ensaios (faixas, MKV 4K, prioridade, promoção no Android, próximo episódio, reserva, segmentos, TPK, transporte e preparo no webOS) e as séries brutas ficaram na revisão [`eea5d48bc`](https://github.com/iqui27/nuvio-native-legacy/tree/eea5d48bca8baf68fa94004bad740aea2372e6c1/tools/play-lab). Para repetir um deles, extraia essa revisão.
