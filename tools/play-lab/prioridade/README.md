# Escolha antecipada com recuperação

Com o produto em `ab9c35b66`, o Play antecipou 4.064 das 24.192 combinações da matriz. Em todas as liberações, tanto a decisão direta quanto a classificação reaproveitada da ficha escolheram o mesmo add-on, índice, serviço e endereço da coleta completa. Em 20.128 combinações a decisão foi adiada. As combinações sintéticas incluem estados que se repetem quando uma regra não se aplica. A frequência de antecipação em produção e o tempo até a imagem exigem medições próprias.

## Reprodução offline

A partir da raiz, com Bash, compilador C, pthreads e cabeçalhos SDL2. No Linux, a descoberta de SDL2 usa `pkg-config`. Na VM ARM64, GCC 15.2.0 e SDL 2.32.10 produziram o mesmo [resumo](resumo.csv) com e sem os sanitizadores. Os totais contam cada configuração uma vez.

```sh
bash tests/play_prioridade_matriz.sh
SANITIZE=1 bash tests/play_prioridade_matriz.sh
```

O executável aborta em caso de divergência. Nas linhas `PRIO politica`, depois do nome, a saída traz combinações, liberações, esperas, fontes com hash e URLs diretas. Cada lote publicado em `streams.c` mantém o índice físico e a ordem de instalação. Depois de conferir as duas decisões parciais, o teste recria os lotes com o mesmo conteúdo, na mesma ordem e com os mesmos serviços disponíveis. A política completa parte de uma sessão nova, sem marcas da verificação parcial.

## Cobertura

- Seis ordens para três add-ons e dois momentos de decisão, depois da primeira e da segunda resposta.
- Oito distribuições de hash e URL. Sete cenários cobrem o grupo padrão, grupo de menor prioridade, exclusão, 1080p abaixo do objetivo, teto configurado de 1080p, cache pendente e dois arquivos do mesmo add-on.
- Três usos da ordem do usuário e dois modos de seleção, melhor ou primeira. As seis políticas combinam recuperação por add-on, por serviço ou ambas, ordem invertida, disponibilidade de serviços e limites de 1, 3 ou 10 tentativas.
- Controles separados exigem espera por prioridade maior ou igual, segundo lote da origem, plugin ainda sem aba, memória, escolha manual e troca de perfil. Também verificam a invalidação do preparo entre perfis e a liberação de URL quando nenhum serviço é elegível.
- Três falhas dirigidas consomem uma tentativa e aguardam o fechamento. Com cota de um link por serviço, o segundo serviço recebe o primeiro arquivo. Com duas vagas por serviço e uma por add-on, vence o próximo add-on. Com duas vagas em ambos, vence o outro arquivo do mesmo hash.

## Limites da prova

`app.c`, `streams.c`, `fonteauto.c`, `fontefiltro.c` e `fontefalha.c` executam a decisão, a fila, a verificação e as cotas. O teste controla o relógio, as respostas dos add-ons, a sessão do perfil e os resultados de classificação das regras. No empate simulado A e C têm a mesma posição atrás de B. Os resolvedores de hash e HTTP vêm de `tests/fontefalha_worker.c`. A execução é local e dispensa acesso à rede. A comparação de rota cobre provedores estáveis e a primeira tentativa bem-sucedida. Os testes de falha exercitam as transições separadamente.
