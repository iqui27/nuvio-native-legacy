-- TASK-91: cache PRIVADO de traducao por conta+perfil. A chave e um HMAC que
-- ja embute conta, edicao, impressao do arquivo, idiomas, bloco e modelo —
-- nada do conteudo das falas vai para coluna propria alem do JSON traduzido,
-- e nenhuma linha e compartilhada entre usuarios.
CREATE TABLE IF NOT EXISTS ia_traducao_cache (
  chave      TEXT PRIMARY KEY,
  falas_json TEXT NOT NULL,
  expira     INTEGER NOT NULL
);
CREATE INDEX IF NOT EXISTS ia_traducao_cache_expira ON ia_traducao_cache(expira);
