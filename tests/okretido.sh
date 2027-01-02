#!/bin/bash
# Ponte nativa do .tpk: o OK segurado nao confirma o campo do teclado da
# Samsung (tizen-tpk/OkRetido.cs). Ver tests/okretido/Teste.cs. Usa o dotnet
# local (o mesmo do tools/tpk.sh, em ~/.dotnet); sem ele, a imagem publica
# mcr.microsoft.com/dotnet/sdk:8.0 no Docker.
set -eu
cd "$(dirname "$0")/.."
export PATH="$HOME/.dotnet:$PATH" DOTNET_CLI_TELEMETRY_OPTOUT=1 DOTNET_NOLOGO=1
if ! command -v dotnet >/dev/null && [ -z "${NUVIO_SEM_DOCKER:-}" ] && command -v docker >/dev/null; then
  # Como root DENTRO do conteiner (o NuGet do SDK nao cria o mutex com outro
  # uid); o repo e montado so para leitura e tudo e escrito no /tmp dele.
  exec docker run --rm -v "$PWD":/work:ro -w /work -e NUVIO_SEM_DOCKER=1 \
    mcr.microsoft.com/dotnet/sdk:8.0 bash tests/okretido.sh
fi
tmp="$(mktemp -d "${TMPDIR:-/tmp}/nuvio-okretido-XXXXXX")"
trap 'rm -rf "$tmp"' EXIT
cp tests/okretido/OkRetidoTeste.csproj tests/okretido/Teste.cs tizen-tpk/OkRetido.cs "$tmp/"
dotnet run --project "$tmp/OkRetidoTeste.csproj" -c Release
