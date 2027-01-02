-- Painel Administrativo de IA do Worker (Onda 1): telemetria nao-bloqueante
-- sem conteudo nem PII, tarifas versionadas, orcamentos por ambiente,
-- configuracao por recurso, referencias do cofre de segredos, auditoria
-- sanitizada e agregados autorizados do Farol (sem nenhum dado individual).

CREATE TABLE IF NOT EXISTS ia_telemetria (
  id INTEGER PRIMARY KEY AUTOINCREMENT,
  ts INTEGER NOT NULL,
  ambiente TEXT NOT NULL,
  recurso TEXT NOT NULL,
  provedor TEXT NOT NULL,
  modelo TEXT NOT NULL,
  status TEXT NOT NULL,
  erro_codigo TEXT,
  latencia_ms INTEGER NOT NULL DEFAULT 0,
  cache_hit INTEGER NOT NULL DEFAULT 0,
  fallback_used INTEGER NOT NULL DEFAULT 0,
  input_tokens INTEGER,
  output_tokens INTEGER,
  billable_units INTEGER,
  unit_type TEXT NOT NULL DEFAULT 'tokens',
  cost_status TEXT NOT NULL,
  cost_usd REAL,
  cost_brl REAL,
  tarifa_id INTEGER
);
CREATE INDEX IF NOT EXISTS ia_tel_amb_ts ON ia_telemetria(ambiente, ts DESC);
CREATE INDEX IF NOT EXISTS ia_tel_amb_rec_ts ON ia_telemetria(ambiente, recurso, ts DESC);
CREATE INDEX IF NOT EXISTS ia_tel_amb_prov_ts ON ia_telemetria(ambiente, provedor, modelo, ts DESC);

CREATE TABLE IF NOT EXISTS ia_tarifa (
  id INTEGER PRIMARY KEY AUTOINCREMENT,
  provedor TEXT NOT NULL,
  modelo TEXT NOT NULL,
  moeda TEXT NOT NULL DEFAULT 'USD',
  cambio_brl REAL NOT NULL DEFAULT 5.80,
  unit_type TEXT NOT NULL DEFAULT 'tokens',
  tarifa_entrada REAL,
  tarifa_saida REAL,
  tarifa_unidade REAL,
  confianca TEXT NOT NULL DEFAULT 'confirmed',
  vigencia_inicio INTEGER NOT NULL,
  vigencia_fim INTEGER,
  nota TEXT NOT NULL DEFAULT '',
  criado_em INTEGER NOT NULL,
  atualizado_em INTEGER NOT NULL,
  atualizado_por TEXT NOT NULL DEFAULT 'sistema'
);
CREATE INDEX IF NOT EXISTS ia_tarifa_lookup ON ia_tarifa(provedor, modelo, vigencia_inicio DESC);

CREATE TABLE IF NOT EXISTS ia_orcamento (
  ambiente TEXT PRIMARY KEY,
  orcamento_mensal_brl REAL NOT NULL DEFAULT 150.0,
  orcamento_diario_brl REAL NOT NULL DEFAULT 10.0,
  alerta_aviso_pct INTEGER NOT NULL DEFAULT 80,
  alerta_critico_pct INTEGER NOT NULL DEFAULT 100,
  moeda_exibicao TEXT NOT NULL DEFAULT 'BRL',
  atualizado_em INTEGER NOT NULL,
  atualizado_por TEXT NOT NULL DEFAULT 'sistema'
);

CREATE TABLE IF NOT EXISTS ia_admin_config (
  ambiente TEXT NOT NULL,
  recurso TEXT NOT NULL,
  habilitado INTEGER NOT NULL DEFAULT 1,
  provedor_primario TEXT NOT NULL DEFAULT 'openai',
  modelo_primario TEXT NOT NULL DEFAULT 'gpt-4o-mini',
  segredo_ref TEXT NOT NULL DEFAULT '',
  provedor_fallback TEXT NOT NULL DEFAULT '',
  modelo_fallback TEXT NOT NULL DEFAULT '',
  segredo_fallback_ref TEXT NOT NULL DEFAULT '',
  limite_rpm INTEGER NOT NULL DEFAULT 60,
  limite_tpm INTEGER NOT NULL DEFAULT 120000,
  max_tokens INTEGER NOT NULL DEFAULT 700,
  timeout_ms INTEGER NOT NULL DEFAULT 4500,
  atualizado_em INTEGER NOT NULL,
  atualizado_por TEXT NOT NULL DEFAULT 'sistema',
  PRIMARY KEY (ambiente, recurso)
);

CREATE TABLE IF NOT EXISTS ia_segredo_ref (
  ref_id TEXT PRIMARY KEY,
  ambiente TEXT NOT NULL,
  provedor TEXT NOT NULL,
  slot TEXT NOT NULL DEFAULT 'primary',
  rotulo TEXT NOT NULL DEFAULT '',
  estado TEXT NOT NULL DEFAULT 'pendente',
  identificacao_mascarada TEXT NOT NULL DEFAULT '',
  binding_env TEXT NOT NULL DEFAULT '',
  versao INTEGER NOT NULL DEFAULT 1,
  atualizado_em INTEGER NOT NULL,
  atualizado_por TEXT NOT NULL DEFAULT 'sistema',
  rotacionado_em INTEGER
);
CREATE INDEX IF NOT EXISTS ia_segredo_amb ON ia_segredo_ref(ambiente, provedor);

CREATE TABLE IF NOT EXISTS ia_auditoria (
  id INTEGER PRIMARY KEY AUTOINCREMENT,
  ts INTEGER NOT NULL,
  ator TEXT NOT NULL,
  ambiente TEXT NOT NULL,
  acao TEXT NOT NULL,
  alvo TEXT NOT NULL,
  resumo_diff_json TEXT NOT NULL DEFAULT '{}'
);
CREATE INDEX IF NOT EXISTS ia_aud_amb_ts ON ia_auditoria(ambiente, ts DESC);

CREATE TABLE IF NOT EXISTS ia_farol_visita_agregado (
  ambiente TEXT NOT NULL,
  dia TEXT NOT NULL,
  versao_recomendador TEXT NOT NULL,
  visitas_elegiveis INTEGER NOT NULL DEFAULT 0 CHECK (visitas_elegiveis >= 0),
  visitas_sucesso_10min INTEGER NOT NULL DEFAULT 0 CHECK (visitas_sucesso_10min >= 0 AND visitas_sucesso_10min <= visitas_elegiveis),
  autorizado INTEGER NOT NULL DEFAULT 0,
  origem_agregado TEXT NOT NULL DEFAULT 'sintetico',
  atualizado_em INTEGER NOT NULL,
  PRIMARY KEY (ambiente, dia, versao_recomendador)
);
CREATE INDEX IF NOT EXISTS ia_farol_agg_amb_dia ON ia_farol_visita_agregado(ambiente, dia DESC);
