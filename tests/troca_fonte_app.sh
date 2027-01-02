#!/bin/bash
# Reutiliza o mesmo consumidor de app_atualizar e o grafo dos testes de orçamento.
set -eu
exec bash "$(dirname "$0")/fontesmortas_orcamento.sh" --troca-app
