-- MIGRACAO 030 — pedido de pareamento, com prazo unico do QR ate o aceite.
-- Aditiva. Aplicar depois da 024 e ANTES do Worker 2.1. Nao altera vinculos
-- ativos. O Worker revoga pendencias antigas sem codigo na proxima consulta.
-- Trocar o Worker de uma vez para as rotas de pareamento. A versao anterior
-- nao reconhece reservas e nao deve receber um QR emitido pela versao nova.
-- cel_id NULL: ainda pode resgatar. Apos o resgate, so esse celular espera.
-- par_req_id NULL: TV anterior, sem identificador local do pedido.
-- perfil_principal NULL: TV anterior. O Diario das TVs novas usa o id da
-- conta, sem sufixo, para o perfil marcado como principal em diarionuvem.c.
--
-- Para voltar ao Worker antigo, pause novos pareamentos e espere os cinco
-- minutos do QR. Revogue os pedidos pendentes e descarte os codigos reservados
-- antes do rollback (a versao anterior nao reconhece a reserva):
-- UPDATE companion_dispositivo SET revogado=1, estado='revogado' WHERE estado='pendente';
-- DELETE FROM companion_codigo WHERE cel_id IS NOT NULL;
-- Mantenha as colunas, ignoradas pelo Worker antigo.
ALTER TABLE companion_codigo ADD COLUMN cel_id TEXT;
ALTER TABLE companion_codigo ADD COLUMN par_req_id INTEGER;
ALTER TABLE companion_tv ADD COLUMN perfil_principal INTEGER;
