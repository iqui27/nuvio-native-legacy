// POST /v1/pessoa/apagar — o PERFIL SAIU DA CONTA.
//
// Cada perfil da casa e uma pessoa (`nuvio:<sub>:<n>`) e a vaga `n` e
// reaproveitada: sem isto, quem for criado nela depois herda amigos, resenhas,
// conquistas, recomendacoes e a copia do Diario de quem saiu.
//
// SO PERFIL ADICIONAL. O principal e a propria conta (`nuvio:<sub>`, sem
// sufixo) e nunca e apagado por aqui; Trakt tambem nao e perfil. Quem pede
// prova a conta pelo token; o cabecalho so escolhe entre os perfis dela.
//
// O QUE FICA, de proposito:
//   bloqueio de OUTRAS pessoas contra esta: remover e recriar o perfil nao pode
//     ser o jeito de furar um bloqueio;
//   pedido recusado (estado 1): a mesma razao, ja expira em 90 dias;
//   registro/triagem/limite: suporte e cotas, com prazo proprio.
const APAGAR = [
  ["contato", "a = ?1 OR b = ?1"],
  ["pedido", "para = ?1 OR (de = ?1 AND estado = 0)"],
  ["bloqueio", "quem = ?1"],
  ["rec", "de = ?1 OR para = ?1"],
  ["perfil", "pessoa = ?1"],
  ["atividade", "pessoa = ?1"],
  ["evento", "pessoa = ?1"],
  ["agora", "pessoa = ?1"],
  ["agregado", "pessoa = ?1"],
  ["agregado_titulo", "pessoa = ?1"],
  ["identidade", "pessoa = ?1"],
  ["fusao", "de = ?1 OR para = ?1"],
  ["resenha", "pessoa = ?1"],
  ["conquista", "pessoa = ?1"],
  ["pessoa_seguida", "dono = ?1"],
  ["enquete_voto", "pessoa = ?1"],
  ["enquete_optout", "pessoa = ?1"],
  ["diario", "pessoa = ?1"],
  ["diario_apagado", "pessoa = ?1"],
  ["diario_rev", "pessoa = ?1"],
  ["diario_lb_pendente", "pessoa = ?1"],
  ["diario_cofre", "pessoa = ?1"],
  ["sala_silencio", "pessoa = ?1 OR de = ?1"],
  ["sala_infantil", "pessoa = ?1"],
  ["convite", "para = ?1 OR de = ?1"],
  ["pessoa", "id = ?1"],
];

export async function rotaPessoaApagar(env, quem, h) {
  const m = /^(nuvio:[^:]+):(\d{1,2})$/.exec(String(quem?.id || ""));
  if (!m) return h.erro("so perfil adicional", 400);
  const [id, conta, n] = m, t = h.agora();
  // Tabela de migracao que ainda nao subiu nao pode derrubar o lote inteiro.
  const r = await env.DB.prepare(
    "SELECT name, CASE WHEN name = 'companion_tv' THEN sql END AS definicao FROM sqlite_master WHERE type = 'table'"
  ).all();
  const ha = new Set((r.results || []).map((x) => x.name));
  const P = (sql, ...v) => env.DB.prepare(sql).bind(...v);
  const cmds = [];
  if (ha.has("trava_membro")) {
    // As TVs dos outros membros precisam saber que a trava mudou.
    cmds.push(
      P("INSERT INTO trava_rev (pessoa, rev) SELECT DISTINCT o.pessoa, 1 FROM trava_membro o " +
        "WHERE o.pessoa <> ?1 AND o.trava IN (SELECT trava FROM trava_membro WHERE pessoa = ?1) " +
        "ON CONFLICT(pessoa) DO UPDATE SET rev = trava_rev.rev + 1", id),
      // Sobrou menos de dois: a trava acaba, como em /v1/trava/sair.
      P("DELETE FROM trava WHERE id IN (SELECT trava FROM trava_membro WHERE pessoa = ?1) AND " +
        "(SELECT COUNT(*) FROM trava_membro o WHERE o.trava = trava.id AND o.pessoa <> ?1 AND o.estado <> 2) < 2", id),
      P("UPDATE trava SET atualizado = ?2, criador = CASE WHEN criador = ?1 THEN " +
        "(SELECT o.pessoa FROM trava_membro o WHERE o.trava = trava.id AND o.pessoa <> ?1 AND o.estado = 1 ORDER BY o.rowid LIMIT 1) " +
        "ELSE criador END WHERE id IN (SELECT trava FROM trava_membro WHERE pessoa = ?1) AND " +
        "EXISTS (SELECT 1 FROM trava_membro o WHERE o.trava = trava.id AND o.pessoa <> ?1 AND o.estado = 1)", id, t),
      P("DELETE FROM trava_membro WHERE pessoa = ?1 OR trava NOT IN (SELECT id FROM trava)", id),
      P("DELETE FROM trava_licenca WHERE de = ?1 OR trava NOT IN (SELECT id FROM trava)", id),
      P("DELETE FROM trava_rev WHERE pessoa = ?1", id));
  }
  // O perfil pode ser recriado na mesma vaga. O controle da casa permanece
  // ativo, mas perde o dono do Diario. O QR e pedidos em aberto nao sobrevivem.
  if ((r.results || []).some((x) => /\bperfil_principal\b/i.test(x.definicao || ""))) cmds.push(
    P("UPDATE companion_tv SET perfil_principal = NULL WHERE conta = ?1 AND perfil_principal = ?2", conta, Number(n)));
  if (ha.has("companion_codigo")) cmds.push(
    P("DELETE FROM companion_codigo WHERE conta = ?1 AND perfil_dono = ?2", conta, n));
  if (ha.has("companion_dispositivo")) cmds.push(
    P("UPDATE companion_dispositivo SET revogado = 1, estado = 'revogado', visto_em = ?3 " +
      "WHERE conta = ?1 AND perfil_dono = ?2 AND (escopo <> 'casa' OR estado = 'pendente') AND revogado = 0", conta, n, t),
    P("UPDATE companion_dispositivo SET perfil_dono = '0' " +
      "WHERE conta = ?1 AND perfil_dono = ?2 AND escopo = 'casa' AND estado = 'ativo' AND revogado = 0", conta, n));
  for (const [tabela, onde] of APAGAR)
    if (ha.has(tabela)) cmds.push(P(`DELETE FROM ${tabela} WHERE ${onde}`, id));
  await env.DB.batch(cmds);          // uma transacao: ou sai tudo, ou nada
  console.log(`pessoa apagada: perfil ${n}`);
  return h.json({ ok: 1, perfil: Number(n) });
}
