// Erro unico para "nao deu para ler o banco (D1)". Quem edita configuracao,
// orcamento ou chaves precisa PARAR quando a leitura falha: seguir com valores
// padrao gravaria padroes por cima do que esta valendo.

export const MENSAGEM_BANCO_INDISPONIVEL =
  "O banco de dados não respondeu. Os valores atuais não podem ser mostrados nem alterados agora.";

export class ErroBancoIndisponivel extends Error {
  constructor(causa = null) {
    super("banco_indisponivel");
    this.name = "ErroBancoIndisponivel";
    this.causa = causa;
  }
}

export function ehErroDeBanco(err) {
  if (err instanceof ErroBancoIndisponivel) return true;
  return /D1_ERROR|D1_EXEC_ERROR|database (is )?(unavailable|locked|closed)|no such table/i.test(String(err?.message || err));
}
