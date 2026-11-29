-- MIGRACAO 023 — Sincronia bidirecional do Diario (tombstones e revisao).
-- Rotas: src/diario.js (POST /v1/diario/lote, GET /v1/diario?desde=, DELETE).
--
-- SO ADITIVA E IDEMPOTENTE (IF NOT EXISTS).

CREATE TABLE IF NOT EXISTS diario_apagado (
  pessoa     TEXT NOT NULL,
  chave      TEXT NOT NULL,
  quando     INTEGER NOT NULL,
  atualizado INTEGER NOT NULL,
  PRIMARY KEY (pessoa, chave, quando)
);
CREATE INDEX IF NOT EXISTS diario_apagado_atualizado ON diario_apagado(pessoa, atualizado);

CREATE TABLE IF NOT EXISTS diario_rev (
  pessoa TEXT PRIMARY KEY,
  rev    INTEGER NOT NULL DEFAULT 0
);
