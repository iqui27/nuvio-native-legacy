-- MIGRACAO 029 — preferencias de aviso por celular (Nuvio Companion).
-- NULL = padrao: tudo ligado menos resenha, sem horario de silencio.
-- SO ADITIVA. Aplicar ANTES de publicar o worker: a rota push/chamar le estas colunas.
--   npx wrangler@4 d1 execute nuvio-recomendacoes --remote \
--     --config servidor/recomendacoes/wrangler.toml \
--     --file servidor/recomendacoes/migracao-029-companion-avisos.sql

ALTER TABLE companion_push ADD COLUMN tipos TEXT;
ALTER TABLE companion_push ADD COLUMN silencio_ini INTEGER;
ALTER TABLE companion_push ADD COLUMN silencio_fim INTEGER;
ALTER TABLE companion_push ADD COLUMN fuso TEXT;
ALTER TABLE companion_push ADD COLUMN resenha_em INTEGER;
