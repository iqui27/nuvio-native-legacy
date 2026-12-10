-- MIGRACAO 026 — Escolher em Grupo (Onda 5) + campo `amei` em resenhas.
-- Rotas: src/grupo.js, src/companion.js.
--
-- SO ADITIVA E IDEMPOTENTE para a tabela nova (IF NOT EXISTS).
-- O ALTER TABLE no fim acrescenta `amei` em bancos existentes com a 025;
-- em bancos criados pelo schema.sql atual, o erro "duplicate column name"
-- indica que a coluna ja existe.
--
-- Da raiz:
--   npx wrangler@4 d1 execute nuvio-recomendacoes --remote \
--     --config servidor/recomendacoes/wrangler.toml \
--     --file servidor/recomendacoes/migracao-026-grupo.sql

CREATE TABLE IF NOT EXISTS grupo_rodada (
  id            TEXT PRIMARY KEY,
  codigo        TEXT NOT NULL,
  anfitriao     TEXT NOT NULL,
  conta         TEXT NOT NULL,
  filtros_json  TEXT NOT NULL DEFAULT '{}',
  pilha_json    TEXT NOT NULL DEFAULT '[]',
  estado        TEXT NOT NULL DEFAULT 'montando',
  vencedor_imdb TEXT NOT NULL DEFAULT '',
  criado        INTEGER NOT NULL,
  expira        INTEGER NOT NULL
);
CREATE INDEX IF NOT EXISTS grupo_rodada_codigo ON grupo_rodada(codigo);
CREATE INDEX IF NOT EXISTS grupo_rodada_expira ON grupo_rodada(expira);
CREATE INDEX IF NOT EXISTS grupo_rodada_anfitriao ON grupo_rodada(anfitriao);

ALTER TABLE resenha ADD COLUMN amei INTEGER NOT NULL DEFAULT 0;
