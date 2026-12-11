-- MIGRACAO 025 — Jornadas & Conquistas + Resenhas de amigos (Onda 4).
-- Rotas: src/resenha.js, src/conquista.js (GET /v1/conquistas), src/social.js.
--
-- SO ADITIVA E IDEMPOTENTE (IF NOT EXISTS).
--
-- Da raiz:
--   npx wrangler@4 d1 execute nuvio-recomendacoes --remote \
--     --config servidor/recomendacoes/wrangler.toml \
--     --file servidor/recomendacoes/migracao-025-jornadas-social.sql

CREATE TABLE IF NOT EXISTS resenha (
  pessoa     TEXT NOT NULL,
  imdb       TEXT NOT NULL,
  midia      TEXT NOT NULL DEFAULT 'movie',
  nota10     INTEGER NOT NULL DEFAULT 0,
  tags       INTEGER NOT NULL DEFAULT 0,
  texto      TEXT NOT NULL DEFAULT '',
  spoiler    INTEGER NOT NULL DEFAULT 0,
  visivel    INTEGER NOT NULL DEFAULT 1,
  criado     INTEGER NOT NULL,
  atualizado INTEGER NOT NULL,
  PRIMARY KEY (pessoa, imdb)
);
CREATE INDEX IF NOT EXISTS resenha_imdb_vis ON resenha(imdb, visivel, atualizado DESC);
CREATE INDEX IF NOT EXISTS resenha_pessoa_vis ON resenha(pessoa, visivel, atualizado DESC);

CREATE TABLE IF NOT EXISTS titulo_meta (
  imdb       TEXT PRIMARY KEY,
  ano        INTEGER NOT NULL DEFAULT 0,
  paises     TEXT NOT NULL DEFAULT '',
  idiomas    TEXT NOT NULL DEFAULT '',
  generos    TEXT NOT NULL DEFAULT '',
  atualizado INTEGER NOT NULL
);
