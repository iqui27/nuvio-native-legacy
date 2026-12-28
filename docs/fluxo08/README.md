# Fluxo 08 · Ajustes — lote PR 1294

> **Rodada 2 (PR #1385):** as decisões atuais dos Ajustes na TV estão em [`DECISOES-AJUSTES.md`](DECISOES-AJUSTES.md).

## Escopo

Fluxo 08 usa atlas visual, lote de telas, pilotos de UX, contratos de movimento, componentes compartilhados, implementação nativa e provas por plataforma.

Este PR fecha o lote Ajustes com **135 estados** das famílias N, P e I. Sense fica fora deste PR e segue em outro fluxo.

A cobertura do atlas `l7BJA` contém **167 specs**

| Família | Quantidade | Cobertura |
|---|---:|---|
| N · navegação, níveis, overlays e estados | 24 | Atlas `l7BJA` |
| P · páginas de Ajustes | 27 | Atlas `l7BJA` |
| I · integrações e teclados | 84 | Atlas `l7BJA` |
| S · Sense, pausa, Guia e Registro | 32 | Atlas `l7BJA` |
| **Total** | **167** | `l7BJA` |

## Pranchas de trabalho

| Prancha | Papel | Estado |
|---|---|---|
| `l7BJA` | Atlas `[spec]` e handoff oficial | Fonte dos 167 estados |
| `ggqUo` | Lote visual organizado por raias, rodada 1 | Implementação e paridade por lote |
| `m2wgNg` | Pilotos P1–P6 e contratos de motion | UX, materiais e movimento |
| `V23iNv` | Lote r2 do Sense | Overlay, folhas e modais |

## Escopo deste PR

| Grupo | Estados | Situação |
|---|---:|---|
| N · navegação, níveis, overlays e estados | 24 | Capturas e contratos neste PR |
| P · páginas de Ajustes | 27 | Capturas e contratos neste PR |
| I · integrações e teclados | 84 | Capturas e contratos neste PR |
| S · Sense, pausa, Guia e Registro | 32 | Deferido para outro fluxo |
| **Total do atlas** | **167** | Distribuído entre fluxos |

## Ordem de entrega

1. **Base e tokens**
   - catálogo, persistência, escopo por TV e perfil, sincronização e filtros de plataforma
   - tokens de tipografia, superfícies, foco, marcas, materiais e motion
2. **Raiz e navegação**
   - N-01 a N-24
   - P-01 a P-03
   - P1 e P2 dos pilotos
3. **Páginas e editores**
   - P-04 a P-27
   - folhas, modais, PIN, fileiras, cores e vidro
4. **Integrações**
   - I-01 a I-84
   - Debrid, add-ons, servidores pessoais, TV ao vivo, Trakt, Simkl e teclado
5. **Sense, Guia e Registro**
   - S-01 a S-32 em outro fluxo
6. **Motion**
   - contratos M1–M4
   - ida, volta, interrupção, reduced motion, foco e respostas assíncronas
7. **Provas**
   - captura Pencil e app em 1920×1080
   - comparação por região, hashes, gate de movimento e regressão
   - matriz anexada em `platform-matrix.json`, com PASS, PARTIAL e BLOCKED por plataforma
8. **PRs**
   - uma PR por lote implementável
   - PR final de integração com tabela completa de estados e vereditos separados

## Regra de conclusão

Um estado só fica concluído quando possui

- specId e estado
- material e locale
- foco esperado
- implementação e rota de entrada
- teste funcional
- PNG da prancha e PNG do app quando houver prova visual
- resultado de motion quando houver transição
- plataforma coberta ou pendência explícita

`ggqUo` é a prancha central do lote visual da rodada 1. Ela não substitui o atlas, os pilotos, o lote r2 do Sense ou as provas de plataforma.

## Evidência anexada no PR 1294

- `docs/fluxo08/paired-captures.json` registra três pares `Pencil × app` em 1920×1080, hashes SHA-256 e proveniência.
- `docs/fluxo08/evidence/pencil/` contém exports atuais do atlas para `N-01`, `I-01` e `I-03`.
- `docs/fluxo08/evidence/app/` contém três capturas nativas frescas de Ajustes.
- `docs/fluxo08/platform-matrix.json` registra a matriz local e os bloqueios de toolchain.
- `tests/fluxo08_visual_gate.sh` valida dimensões, hashes, 34 sequências e os contratos 220/320/120 ms.

O gate passa. Três pares Ajustes e os frames de motion são capturas SDL nativas frescas em Cocoa/Metal. O manifest marca os 32 estados Sense como escopo de outro fluxo.
