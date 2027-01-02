#!/bin/bash
# O cursor do Magic Remote durante e depois da oferta de desfazer a retomada.
#   bash tests/player_desfazer_ponteiro.sh
exec bash "$(dirname "$0")/player_capitulos_ponteiro.sh" tests/player_desfazer_ponteiro.c
