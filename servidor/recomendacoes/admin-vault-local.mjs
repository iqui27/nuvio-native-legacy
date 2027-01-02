// Cofre local cifrado em repouso (AES-256-GCM + scrypt) para desenvolvimento
// e demonstracao do Painel Administrativo de IA.
//
// Garantias:
// - Estende VaultAdapterBase de ./src/ia-cofre.js.
// - Criptografa todos os valores em arquivo com permissao estrita 0600.
// - Chave derivada via scryptSync de ADMIN_VAULT_MASTER_KEY ou chave efemera
//   aleatoria por sessao (modo --seed-sintetico).
// - NUNCA imprime segredos em stdout/stderr, nem devolve valores brutos em
//   list(), getMetadata(), toJSON() ou util.inspect().

import {
  createCipheriv,
  createDecipheriv,
  randomBytes,
  scryptSync,
} from "node:crypto";
import {
  chmodSync,
  existsSync,
  mkdirSync,
  readFileSync,
  renameSync,
  unlinkSync,
  writeFileSync,
} from "node:fs";
import { tmpdir } from "node:os";
import path from "node:path";

import {
  mascararSegredo,
  parseSegredoRef,
  VaultAdapterBase,
} from "./src/ia-cofre.js";

const FORMATO_VERSAO = 1;
const ALGORITMO = "aes-256-gcm";
const KDF_NOME = "scrypt";
const TAM_CHAVE = 32;
const TAM_SALT = 16;
const TAM_IV = 12;
const SCRYPT_OPTS = Object.freeze({ N: 16384, r: 8, p: 1 });

function construirCaminhoEfemero() {
  const sufixo = `${process.pid}-${randomBytes(6).toString("hex")}`;
  return path.join(tmpdir(), `nuvio-admin-vault-${sufixo}.enc.json`);
}

function gerarChaveMestraEfemera() {
  return randomBytes(32).toString("hex");
}

function sanitizarEntradaMeta(refId, meta = {}, mascara = "", ts = Math.floor(Date.now() / 1000)) {
  const parsed = parseSegredoRef(refId);
  return {
    ref_id: parsed.ok ? parsed.ref_id : String(refId || ""),
    ambiente: meta?.ambiente || (parsed.ok ? parsed.ambiente : ""),
    provedor: meta?.provedor || (parsed.ok ? parsed.provedor : ""),
    slot: meta?.slot || (parsed.ok ? parsed.slot : ""),
    binding_env: typeof meta?.binding_env === "string" ? meta.binding_env : "",
    identificacao_mascarada: mascara || "",
    atualizado_em: ts,
  };
}

export class EncryptedFileVaultAdapter extends VaultAdapterBase {
  #filePath;
  #materialCripto;
  #salt;
  #derivedKey;
  #ephemeral;
  #cleanupOnClose;
  #entries;

  constructor({
    filePath = "",
    masterKey = "",
    ephemeral = false,
    cleanupOnClose = undefined,
  } = {}) {
    super("encrypted-file-vault", true);

    const caminhoDefinido = typeof filePath === "string" ? filePath.trim() : "";
    this.#ephemeral = Boolean(ephemeral || !caminhoDefinido);
    this.#filePath = caminhoDefinido || construirCaminhoEfemero();
    this.#cleanupOnClose = cleanupOnClose !== undefined ? Boolean(cleanupOnClose) : this.#ephemeral;

    const chaveFornecida = typeof masterKey === "string" ? masterKey.trim() : "";
    const chaveEnv = typeof process.env.ADMIN_VAULT_MASTER_KEY === "string"
      ? process.env.ADMIN_VAULT_MASTER_KEY.trim()
      : "";
    this.#materialCripto = chaveFornecida || chaveEnv || gerarChaveMestraEfemera();
    this.#salt = null;
    this.#derivedKey = null;
    this.#entries = new Map();

    if (existsSync(this.#filePath)) {
      this.#carregarArquivo();
    } else {
      this.#salt = randomBytes(TAM_SALT);
      this.#derivedKey = scryptSync(this.#materialCripto, this.#salt, TAM_CHAVE, SCRYPT_OPTS);
      this.#persistirArquivo();
    }
  }

  get filePath() {
    return this.#filePath;
  }

  get isEphemeral() {
    return this.#ephemeral;
  }

  #derivarChave(saltBuf) {
    return scryptSync(this.#materialCripto, saltBuf, TAM_CHAVE, SCRYPT_OPTS);
  }

  #carregarArquivo() {
    const bruto = readFileSync(this.#filePath, "utf8");
    const envelope = JSON.parse(bruto);
    if (
      !envelope ||
      envelope.v !== FORMATO_VERSAO ||
      envelope.alg !== ALGORITMO ||
      typeof envelope.salt !== "string" ||
      typeof envelope.iv !== "string" ||
      typeof envelope.tag !== "string" ||
      typeof envelope.ciphertext !== "string"
    ) {
      throw new Error("Formato do cofre cifrado local invalido");
    }

    const saltBuf = Buffer.from(envelope.salt, "base64");
    const ivBuf = Buffer.from(envelope.iv, "base64");
    const tagBuf = Buffer.from(envelope.tag, "base64");
    const ctBuf = Buffer.from(envelope.ciphertext, "base64");

    const keyBuf = this.#derivarChave(saltBuf);
    const decipher = createDecipheriv(ALGORITMO, keyBuf, ivBuf);
    decipher.setAuthTag(tagBuf);

    const plainBuf = Buffer.concat([decipher.update(ctBuf), decipher.final()]);
    const dados = JSON.parse(plainBuf.toString("utf8"));

    this.#salt = saltBuf;
    this.#derivedKey = keyBuf;
    this.#entries = new Map();

    if (dados && typeof dados.entries === "object" && dados.entries !== null) {
      for (const [refId, item] of Object.entries(dados.entries)) {
        if (item && typeof item.valor === "string" && item.valor.trim()) {
          const val = item.valor.trim();
          this.#entries.set(refId, {
            valor: val,
            meta: sanitizarEntradaMeta(
              refId,
              item.meta,
              item.meta?.identificacao_mascarada || mascararSegredo(val),
              Number(item.meta?.atualizado_em) || Math.floor(Date.now() / 1000)
            ),
          });
        }
      }
    }
  }

  #persistirArquivo() {
    const dir = path.dirname(this.#filePath);
    if (dir && !existsSync(dir)) {
      mkdirSync(dir, { recursive: true, mode: 0o700 });
    }

    const objEntries = {};
    for (const [refId, item] of this.#entries.entries()) {
      objEntries[refId] = {
        valor: item.valor,
        meta: item.meta,
      };
    }

    const plainJson = JSON.stringify({ entries: objEntries });
    const iv = randomBytes(TAM_IV);
    const cipher = createCipheriv(ALGORITMO, this.#derivedKey, iv);
    const ciphertext = Buffer.concat([cipher.update(plainJson, "utf8"), cipher.final()]);
    const tag = cipher.getAuthTag();

    const envelope = {
      v: FORMATO_VERSAO,
      alg: ALGORITMO,
      kdf: KDF_NOME,
      salt: this.#salt.toString("base64"),
      iv: iv.toString("base64"),
      tag: tag.toString("base64"),
      ciphertext: ciphertext.toString("base64"),
    };

    const tmpPath = `${this.#filePath}.tmp.${process.pid}.${randomBytes(4).toString("hex")}`;
    writeFileSync(tmpPath, JSON.stringify(envelope, null, 2) + "\n", { encoding: "utf8", mode: 0o600 });
    try {
      chmodSync(tmpPath, 0o600);
    } catch { /* melhor esforco */ }
    renameSync(tmpPath, this.#filePath);
    try {
      chmodSync(this.#filePath, 0o600);
    } catch { /* melhor esforco */ }
  }

  // Uso interno exclusivo de resolucao em runtime (nunca chamar para respostas HTTP ou logs).
  async ler(refId) {
    const item = this.#entries.get(refId);
    return item ? item.valor : null;
  }

  async gravar(refId, valor, meta = {}) {
    const parsed = parseSegredoRef(refId);
    if (!parsed.ok) {
      return { ok: false, erro: parsed.erro };
    }
    const limpo = typeof valor === "string" ? valor.trim() : "";
    if (!limpo) {
      return { ok: false, erro: "segredo vazio" };
    }
    const mascara = mascararSegredo(limpo);
    const ts = Math.floor(Date.now() / 1000);
    this.#entries.set(parsed.ref_id, {
      valor: limpo,
      meta: sanitizarEntradaMeta(parsed.ref_id, meta, mascara, ts),
    });
    this.#persistirArquivo();
    return {
      ok: true,
      persistido_no_cofre: true,
      identificacao_mascarada: mascara,
    };
  }

  async remover(refId) {
    if (this.#entries.delete(refId)) {
      this.#persistirArquivo();
    }
    return { ok: true };
  }

  async existe(refId) {
    return this.#entries.has(refId);
  }

  // Devolve EXCLUSIVAMENTE metadados mascarados; NUNCA inclui valores brutos.
  async list() {
    const saida = [];
    for (const item of this.#entries.values()) {
      saida.push({ ...item.meta });
    }
    return saida.sort((a, b) => a.ref_id.localeCompare(b.ref_id));
  }

  // Devolve EXCLUSIVAMENTE metadados mascarados; NUNCA inclui valor bruto.
  async getMetadata(refId) {
    const item = this.#entries.get(refId);
    return item ? { ...item.meta } : null;
  }

  // Zera buffers sensiveis e remove o arquivo efemero ao encerrar.
  close() {
    this.#entries.clear();
    if (Buffer.isBuffer(this.#derivedKey)) {
      this.#derivedKey.fill(0);
    }
    this.#materialCripto = "";
    if (this.#cleanupOnClose && existsSync(this.#filePath)) {
      try {
        writeFileSync(this.#filePath, "", { mode: 0o600 });
      } catch { /* ignora */ }
      try {
        unlinkSync(this.#filePath);
      } catch { /* ignora */ }
    }
  }

  toJSON() {
    return {
      adapter: this.nome,
      algoritmo: ALGORITMO,
      efemero: this.#ephemeral,
      total_refs: this.#entries.size,
    };
  }

  [Symbol.for("nodejs.util.inspect.custom")]() {
    return `EncryptedFileVaultAdapter { adapter: "${this.nome}", alg: "${ALGORITMO}", efemero: ${this.#ephemeral}, total_refs: ${this.#entries.size} }`;
  }
}
