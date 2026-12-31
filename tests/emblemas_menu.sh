#!/bin/bash
# Nenhum submenu dos Ajustes pode pedir um emblema que nao existe.
set -eu
cd "$(dirname "$0")/.."
python3 tests/emblemas_menu.py
