-- MIGRACAO 024 — Nuvio Companion (Onda 3): pareamento TV <-> celular e Web Push.
-- Rotas: src/companion.js. Web Push (RFC 8291 + RFC 8292): src/webpush.js.
--
-- SO ADITIVA E IDEMPOTENTE (IF NOT EXISTS). Sem ela, as rotas /v1/companion/*
-- respondem 503 de forma limpa (sem erro 500) e o restante do worker segue
-- funcionando normalmente.
--
-- Da raiz:
--   npx wrangler@4 d1 execute nuvio-recomendacoes --remote \
--     --config servidor/recomendacoes/wrangler.toml \
--     --file servidor/recomendacoes/migracao-024-companion.sql

CREATE TABLE IF NOT EXISTS companion_tv (
  tv_id        TEXT PRIMARY KEY,
  conta        TEXT NOT NULL,
  nome_tv      TEXT NOT NULL,
  perfil_ativo INTEGER NOT NULL DEFAULT 0,
  perfil_nome  TEXT NOT NULL DEFAULT '',
  inf          INTEGER NOT NULL DEFAULT 0,
  geracao      INTEGER NOT NULL DEFAULT 1,
  criado       INTEGER NOT NULL,
  atualizado   INTEGER NOT NULL
);
CREATE INDEX IF NOT EXISTS companion_tv_conta ON companion_tv (conta);

CREATE TABLE IF NOT EXISTS companion_codigo (
  codigo      TEXT PRIMARY KEY,
  tv_id       TEXT NOT NULL,
  conta       TEXT NOT NULL,
  nome_tv     TEXT NOT NULL,
  perfil_dono TEXT NOT NULL DEFAULT '0',
  escopo      TEXT NOT NULL DEFAULT 'perfil',
  expira      INTEGER NOT NULL,
  criado      INTEGER NOT NULL
);
CREATE INDEX IF NOT EXISTS companion_codigo_tv ON companion_codigo (tv_id);
CREATE INDEX IF NOT EXISTS companion_codigo_expira ON companion_codigo (expira);

CREATE TABLE IF NOT EXISTS companion_dispositivo (
  tv_id        TEXT NOT NULL,
  cel_id       TEXT NOT NULL,
  conta        TEXT NOT NULL,
  nome         TEXT NOT NULL,
  escopo       TEXT NOT NULL DEFAULT 'perfil',
  perfil_dono  TEXT NOT NULL DEFAULT '0',
  segredo_hash TEXT NOT NULL,
  estado       TEXT NOT NULL DEFAULT 'pendente',
  criado       INTEGER NOT NULL,
  visto_em     INTEGER NOT NULL,
  revogado     INTEGER NOT NULL DEFAULT 0,
  PRIMARY KEY (tv_id, cel_id)
);
CREATE INDEX IF NOT EXISTS companion_dispositivo_tv_estado ON companion_dispositivo (tv_id, revogado, estado);
CREATE INDEX IF NOT EXISTS companion_dispositivo_revogado ON companion_dispositivo (revogado, visto_em);

CREATE TABLE IF NOT EXISTS companion_push (
  tv_id      TEXT NOT NULL,
  cel_id     TEXT NOT NULL,
  endpoint   TEXT NOT NULL,
  p256dh     TEXT NOT NULL,
  auth       TEXT NOT NULL,
  atualizado INTEGER NOT NULL,
  PRIMARY KEY (tv_id, cel_id)
);
