-- Aplicar uma vez antes de atualizar o Worker. So afeta a descoberta de TVs.
-- Manter o dono e os vinculos impede uma nova sessao automatica de recriar
-- uma entrada removida ou de desvincular outros celulares da casa.
ALTER TABLE companion_tv ADD COLUMN removida_em INTEGER NOT NULL DEFAULT 0;
