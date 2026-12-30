# Controle determinístico da fila de fontes

Ensaio sintético para separar uma resposta tardia, o consumo tardio pela interface e a finalização do worker. Base em `567e14c56fb97df2dd386e874c72812a51af1d90`. O programa mede a ordem dos eventos. Ele não mede milissegundos, abertura do player ou imagem visível.

O roteiro faz uma cópia descartável de `tests/stalker_scheduler.c`, renomeia seu ponto de entrada e adiciona barreiras a dois dublês. Inclui `src/app.c` intacto. O agendador, controle de geração e `pthread_join` são reais. A prioridade exercitada é a do agendador. A seleção de mídia é simulada pelo dublê que devolve o índice 7. Os casos usam semáforos e leituras atômicas, sem espera ativa. A leitura em sombra não processa o resultado.

## Como reproduzir

A partir da raiz da revisão, aponte `lab` para a pasta deste README em uma máquina Linux com Bubblewrap, Clang, Python 3 e os cabeçalhos e bibliotecas listados em `rodar.sh`. A máquina precisa permitir a criação de um namespace de rede e disponibilizar a CPU 4.

```bash
lab=tools/play-lab/tizen-tpk/fila
set -o pipefail
(cd "$lab" && sha256sum -c SHA256SUMS)
taskset -c 4 nice -n 19 bash "$lab/rodar.sh" | cmp - "$lab/resultados.csv"
SANITIZE=1 taskset -c 4 nice -n 19 bash "$lab/rodar.sh" | cmp - "$lab/resultados.csv"
```

O limite de dez segundos é para a execução do teste, com rede isolada e ambiente limpo. O binário e a cópia de trabalho são descartáveis. A execução comum e a execução com ASan e UBSan deram o mesmo CSV na VM Linux ARM64, com Clang 21.1.8. O teste não requer acesso a TV, serviços, contas, URLs ou dados pessoais.

## Interpretação dos marcos

| Marca | Significado |
| --- | --- |
| L, W | Entrada e saída da barreira do dublê da sonda, antes da seleção simulada. |
| P | Fim da barreira do dublê de saída de contexto, antes da publicação de DONE. |
| R | Consulta durante RUNNING deixa a tarefa intacta. A posição de R separa sonda e saída de contexto. |
| D, X | Início e última marca do destrutor TLS. D exige que DONE já esteja visível. |
| M | Leitura em sombra de DONE, sem consumir. |
| U | Oportunidade simulada sem consumo pela interface. |
| A, B | Entrada e saída do invólucro que executa o join real. Em destrutor, A libera a barreira de X. |
| C | A tarefa foi consumida e o índice 7 ficou disponível. |
| G, V | A geração mudou e o pedido antigo foi descartado, sem substituir o índice -2. |

Os seis casos verificam exatamente uma chamada à sonda e um join. Uma consulta posterior com a fila vazia verifica que nenhum trabalho é repetido. O caso do destrutor prova que DONE pode estar visível antes de X. A liberação ocorre na entrada do invólucro, portanto o teste não estabelece quanto tempo a chamada POSIX ficou bloqueada. As oportunidades U são simuladas e não reproduzem quadros reais. A prova não atribui a demora de uma tentativa específica do emulador a nenhuma das causas.

## Base verificada

| Caminho | SHA-256 |
| --- | --- |
| `src/app.c` | `12e85a480adb81ad5b56e0e80c1e12c01fc4d552e526325ba32c76bb44b3e1b5` |
| `tests/stalker_scheduler.c` | `e591541923af8216a894d707c86e6a99b817ea40df4c3133a1a4f138fcdfee4e` |
| Manifesto dos 391 arquivos de entrada na VM | `07453e1aafe4b3e68a330683a0ff50774168a87ddd98512f77566a53ee9a3ef2` |
