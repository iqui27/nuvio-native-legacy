# Fluxo 08 · Ajustes — entrega completa

## Escopo

O Fluxo 08 é composto pelo atlas visual, o lote de telas, os pilotos de UX, os contratos de movimento, os componentes compartilhados, o lote r2 do Sense, a implementação nativa e as provas por plataforma.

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
   - S-01 a S-32
   - lote r2, pausa, diagnóstico, velocidade, relatório e Spotlight
6. **Motion**
   - contratos M1–M4
   - ida, volta, interrupção, reduced motion, foco e respostas assíncronas
7. **Provas**
   - captura Pencil e app em 1920×1080
   - comparação por região, hashes, gate de movimento e regressão
   - validação em macOS, Windows, Tizen, webOS, Android TV, iOS e Android Mobile quando aplicável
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

- `docs/fluxo08/paired-captures.json` registra quatro pares `Pencil × app` em 1920×1080, hashes SHA-256 e proveniência.
- `docs/fluxo08/evidence/pencil/` contém exports atuais do atlas para `N-01`, `I-01`, `I-03` e `S-13`.
- `docs/fluxo08/evidence/app/` contém três capturas nativas frescas de Ajustes e um baseline nativo de Sense.
- `tests/fluxo08_visual_gate.sh` valida dimensões, hashes, 34 sequências e os contratos 220/320/120 ms.

O gate passa. Três pares Ajustes e os frames de motion são capturas SDL nativas frescas em Cocoa/Metal. S-13 Sense mantém baseline nativo, pois exige harness separado. O manifest marca essa diferença de proveniência.
