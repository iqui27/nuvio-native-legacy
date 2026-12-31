// Camada de desenho: um shader unico com SDF de retangulo arredondado, capaz de
// desenhar card com textura, sombra difusa, retangulo de cor e o hero com
// gradiente. Um so programa GL evita troca de estado a cada primitiva, que e o
// que mais custa nesta GPU.
#ifndef NV_GFX_H
#define NV_GFX_H
#include <math.h>
#include "gl_compat.h"
#include "nv_tokens.h"
extern int gfx_hdr_output; // 0 SDR, 1 PQ, 2 linear scRGB, 3 HLG, 4 linear BT.2020, 5 limited PQ.

typedef enum {
  GFX_CARD   = 0,  // textura com cantos, parallax e especular
  GFX_SOMBRA = 1,  // mancha difusa (cor de uCor; `foco` = intensidade)
  GFX_COR    = 2,  // retangulo/pill de cor solida
  GFX_HERO   = 3,  // arte com gradiente para o fundo (aceita alpha p/ crossfade)
  GFX_VEU    = 4,  // veu escuro na base do card, sob texto sobreposto
  GFX_TEXTO  = 5,  // glifo: a forma vem do alpha da textura, nao do RGB
  GFX_FUNDO  = 6,  // arte desfocada por mipmap; `foco` carrega o bias
  GFX_VEU_TOPO = 7,// degrade escuro do topo para baixo (barra de cabecalho)
  GFX_SNAP   = 8,  // imagem ja pronta: sem SDF, sem efeito, so o quad
  GFX_PLAY   = 9,  // triangulo de "reproduzir", apontando para a direita
  GFX_BLUR   = 10, // uma passada de desfoque gaussiano; uPar da a direcao
  // Fundo da tela de DETALHE: a arte em "cover" ja fundida na vinheta
  // horizontal do app web. Um modo so, e nao arte + veu por cima, porque sao
  // duas camadas de tela CHEIA — nesta GPU o custo e de preenchimento, e a
  // segunda passada sozinha derrubava o quadro.
  GFX_DETALHE = 11,
  // Hero em tela cheia. Mesma ideia do GFX_HERO, com as rampas do OUTRO estado
  // da preferencia: cobrem mais da tela e sao mais fundas. Dois modos e nao um
  // parametrizado porque as paradas estao anotadas junto das medidas, e e assim
  // que este shader vem sendo mantido.
  GFX_HERO_CHEIO = 12,
  // Contorno sem miolo, cheio ou tracejado. Usa o mesmo SDF dos outros modos —
  // o traco e `-espessura < d < 0`, POR DENTRO do rect —, entao serve para
  // retangulo arredondado tanto quanto para circulo (raio 0.5 = circulo).
  // Prefira gfx_anel / gfx_anel_fora, que recebem a espessura em pixels.
  //
  // Passe a espessura em `parx`, na mesma escala normalizada de `raio`, e o
  // numero de tracos do pontilhado em `pary` (0 = anel continuo). Exemplo, o
  // circulo tracejado de "episodio nao assistido":
  //
  //   gfx_rect(r, 0, GFX_ANEL, 0, 0.06f, 12.0f, 0.5f, 1,1,1, 0.55f);
  //
  // Nao pinte o miolo da cor do fundo para simular anel: onde o veu esta em
  // 0.06 o fundo aparece atraves dele e o tampao se ve como mancha clara.
  GFX_ANEL = 13,
  // Icones dos botoes redondos da tela de titulo. Existem como SDF pelo mesmo
  // motivo do GFX_PLAY: os glifos sao SVG no web e a familia embarcada nao
  // garante simbolo nenhum. Antes os tres botoes eram "+" e dois "...", que nao
  // dizem o que fazem.
  //
  // GFX_OLHO — "marcar como assistido". Lente (dois arcos), iris cheia e, com
  // `parx > 0.5`, o risco na diagonal do estado "nao assistido".
  GFX_OLHO = 14,
  // GFX_FONTES — tres barras empilhadas, simbolo de "lista de fontes". Ocupou o
  // lugar do glifo do YouTube: este app nao toca trailer do YouTube (nao ha
  // extrator de stream), e um botao que promete o que nao faz e pior que um
  // botao com outra funcao. Fontes e coisa que o app SABE fazer.
  GFX_FONTES = 15,
  // GFX_MARCA — logo de UMA COR: a forma vem do ALPHA da textura e a cor vem de
  // uCor. E o oposto do GFX_TEXTO, que preserva o RGB da textura.
  //
  // Existe para o logo do titulo. O TMDB serve logos claros e escuros sem
  // marcar qual e qual, e logo preto sobre backdrop escuro some. Tingir pelo
  // GFX_TEXTO nao serve: la o RGB da textura passa direto, e TEM de passar —
  // senao o logo do IMDb vira silhueta branca e todo texto colorido da tela
  // perde a cor, que ja vem assada pelo SDL_ttf.
  //
  // Use SO com arte de uma cor. Logo colorido (o dourado, o vermelho) vai por
  // GFX_CARD, senao vira mancha chapada.
  GFX_MARCA = 16,
  // GFX_VEU_BAIXO — degrade PURAMENTE VERTICAL, transparente em cima e opaco
  // na base. E o par do GFX_VEU_TOPO.
  //
  // A COR DA BASE E A QUE VOCE PASSA (uCor.rgb). Para escurecer, passe 0,0,0.
  // Para APAGAR uma arte contra o fundo da pagina, passe a cor do fundo e
  // alfa 1: convergir para preto onde a pagina e #0D0D0D deixa uma emenda reta
  // na altura em que a arte acaba.
  //
  // O player usava GFX_VEU aqui, que escurece a base E A ESQUERDA. Aquele veu
  // foi feito para o hero da home, onde o texto fica no canto inferior
  // esquerdo; no player a componente lateral deixava o canto superior esquerdo
  // do retangulo escuro enquanto o direito era transparente, e a borda entre os
  // dois lia como uma placa — o "retangulo reto" que o dono apontou.
  //
  // A curva e o smoothstep ELEVADO AO QUADRADO: um smoothstep simples ainda
  // deixa uma banda percebivel onde a rampa comeca, porque o olho enxerga a
  // segunda derivada. Ao quadrado o inicio e quase plano e a transicao some.
  GFX_VEU_BAIXO = 17,
  GFX_SOCIAL = 18, // static wine/coral ambient background, no texture or blur
  // Foto circular sem o SDF de card. O disco tem sua propria mascara radial,
  // para a borda ficar uniforme e sem rebarbas em qualquer tamanho.
  GFX_AVATAR = 19,
  // Retrato editorial: foto limpa ancorada a direita, dessaturada e dissolvida
  // no fundo. Feito para pessoas, nao para backdrops 16:9 com texto embutido.
  GFX_RETRATO = 20,
  // Disco geometrico sólido. Usado como base do avatar e do foco para que o
  // contorno seja sempre concentrico, em vez de ser pintado sobre a foto.
  GFX_DISCO = 21,
  GFX_EDITORIAL = 22, // unmodified cinematic art, edge fade only; caller fits aspect
  // GFX_VEU_CARD — o veu do card de episodio, com a rampa AVALIADA POR PIXEL e
  // respeitando os cantos arredondados.
  //
  // Existia como 14 retangulos empilhados, um por degrau da rampa. Numa TV de
  // 55" isso e visivel: o dono mandou a foto do card com as faixas contadas a
  // olho, "da pra ver a graduacao do degrade". Nao adianta subir o numero de
  // degraus — o olho enxerga a SEGUNDA derivada, e a emenda entre faixas
  // continua aparecendo (e a mesma razao por que GFX_VEU_BAIXO eleva o
  // smoothstep ao quadrado). Cada faixa ainda era um quad de largura inteira
  // com SDF, entao eram 14 passadas de preenchimento por card.
  //
  // A rampa e a MESMA de antes, a do `linear-gradient` do app web: alfa 0.06 no
  // topo, 0.18 a 22%, 0.62 a 52%, 0.86 a 82% e 0.95 na base — so que agora
  // interpolada no fragmento.
  GFX_VEU_CARD = 23,
  // GFX_BRILHO_TOPO — realce CLARO no alto do card, com a rampa por pixel e
  // respeitando os cantos arredondados. E o par claro do GFX_VEU_CARD.
  //
  // Existe porque o "efeito de profundidade" (cardDepth* do web) era desenhado
  // com DOIS RETANGULOS CHAPADOS: um branco de 12 a 30 px no topo e outro
  // cobrindo 28% da altura. O dono descreveu o resultado como "uma barra grossa
  // no topo, fica estranho", e era literalmente isso — inclusive passando por
  // cima dos cantos arredondados, porque gfx_cor com raio proprio nao
  // acompanha o canto do card embaixo.
  //
  // uPar.x = ate onde a rampa vai, em fracao da ALTURA DESTE retangulo. A cor
  // vem de uCor.rgb (branco para realce), o alfa de uCor.a.
  // uPar.y > 0 inverte o sentido: cheia da BASE ate uPar.y, zero em uPar.x
  // (medidos da base) — o veu escuro da legenda do cartao deitado.
  GFX_BRILHO_TOPO = 24,
  // GFX_ARTE — a imagem como ela e, so que com os CANTOS ARREDONDADOS.
  //
  // Existe por causa do logo de canal que traz fundo proprio (o quadrado preto
  // do HBO Max, o cinza do Disney+): ele era desenhado por GFX_TEXTO, que nao
  // tem SDF nenhum, entao o quadrado do arquivo aparecia com canto vivo dentro
  // de um cartao arredondado — foi o que o dono viu.
  //
  // Nenhum dos modos que ja tinham SDF servia: o GFX_CARD escurece a arte em
  // 20% quando `foco` e 0 e ainda recorta 3% de cada borda para o parallax
  // (over-scan), o que num logo come a margem que o proprio arquivo reserva; o
  // GFX_MARCA joga fora o RGB e pinta de uma cor so. Aqui o RGB e o alpha vao
  // inteiros, multiplicados so pela mascara do SDF.
  GFX_ARTE = 25,
  // GFX_LUZ — luz difusa DENTRO de um retangulo arredondado: a queda radial
  // do GFX_SOMBRA, so que recortada pelos cantos do painel (uRaio) em vez de
  // pela tesoura. Existe para a "luz entrando pelo canto" dos paineis
  // flutuantes (menu.c, 21/09/2026): com gfx_recorte a mancha pintava o
  // canto por fora do arredondado e o cartao saia com um canto QUADRADO — foi
  // o que a captura do cartao de lembrete mostrou. Aqui um so desenho do
  // tamanho do painel faz os dois, e ainda custa menos preenchimento que uma
  // mancha de 1,3x a largura sob a tesoura.
  //
  //   uPar.xy = centro da luz, em fracao do retangulo (pode ficar fora dele)
  //   uFoco   = alcance da luz, em fracao da ALTURA do retangulo
  //   uCor    = cor e alfa no centro; falloff suave usa highp quando disponivel
  //             e smoothstep cubico elevado ao quadrado para abrir a penumbra.
  //
  // Use gfx_luz_canto, que faz essa conta em pixels.
  GFX_LUZ = 26,
  // GFX_SINO — glifo vetorial do toast de avisos. O toast aparece antes que o
  // cache de texturas tenha necessariamente terminado de carregar, entao o
  // sino nao pode depender de PNG assincrono para existir no primeiro quadro.
  GFX_SINO = 27,
  // GFX_ESQUELETO — superficie de card CARREGANDO com uma faixa de luz que
  // atravessa a tela (skeleton shimmer). Use gfx_esqueleto, que calcula a onda
  // e cai no GFX_COR parado com animacoes reduzidas.
  GFX_ESQUELETO = 28,
  // GFX_LINHA — segmento de reta com nucleo e halo, resolvido no fragmento.
  // Existe para a constelacao da tela Explorar: nao havia primitiva de linha
  // (so retangulos alinhados), e pontilhar com dezenas de discos custava um
  // desenho por ponto. O segmento vai de um canto ao oposto do retangulo,
  // descontada a margem do halo:
  //   uPar.x = 0 -> do alto-esquerda ao baixo-direita; 1 -> baixo-esq ao alto-dir
  //   uFoco  = meia espessura do nucleo, em fracao da ALTURA do retangulo
  //   uRaio  = alcance do halo (e margem), na mesma unidade
  // O retangulo e o envelope do segmento: quem chama parte linhas longas em
  // pedacos para o envelope nao virar area de tela cheia (ver explorar.c).
  GFX_LINHA = 29,
  // GFX_CEU — ceu procedural da Explorar numa passada: base escura, nebulosa
  // tingida por uCor e estrelas por celula de grade com cintilacao.
  //   uPar  = deriva da grade (parallax), em celulas
  //   uFoco = tempo em segundos (0 = parado, para animacoes reduzidas)
  // Substitui o preenchimento de fundo da tela, entao nao soma camada cheia.
  GFX_CEU = 30,
  // COR VIVA (corviva.h). Os dois primeiros NAO se pedem pelo nome: gfx_rect
  // troca GFX_COR e GFX_ANEL por eles quando a cor passada e exatamente o
  // destaque vivo e o tema e "Dinâmica gradiente" ou "imersiva" — e assim que
  // o botao, a linha em foco e o anel de ~40 arquivos viram degrade sem que
  // nenhum mude. As paradas vem de nv_grad_viva, e a luz anda devagar com
  // nv_tempo_viva (o degrade "respira"; parado com animacoes reduzidas).
  GFX_COR_GRAD = 31,
  GFX_ANEL_GRAD = 32,
  // GFX_AMBIENTE — a cor da arte VAZANDO na interface: quatro luzes grandes e
  // macias (esquerda, direita, topo, base) com as cores de regiao da arte,
  // numa passada so de tela cheia, com dither contra faixas. Use gfx_ambiente.
  GFX_AMBIENTE = 33,
  // GFX_COPIA — a textura INTEIRA, RGB e ALPHA, sem SDF nem efeito. E a
  // ampliacao do alvo interno de 1280x720 (gpunivel.h, nivel 2): o alpha tem
  // de passar junto, senao o furo do plano de video some. uPar.y > 0.5 = a
  // fonte e um FBO (origem embaixo), como no GFX_SNAP.
  GFX_COPIA = 36,
  // GFX_VITRINE — a arte do destaque nos layouts PADRAO e DINAMICA da home
  // (ajustes_home_layout). Cover com ANCORAGEM vertical, cantos por SDF, o veu
  // de leitura (esquerda e base) ASSADO na propria passada, e um esvanecer
  // opcional da base em ALFA. Um modo so e nao arte + veu por cima, pelo mesmo
  // motivo do GFX_DETALHE: o custo desta GPU e o de preenchimento, e cada
  // camada extra de um destaque de ponta a ponta e uma tela cheia a mais.
  //
  //   uPar.x  = ancoragem vertical do recorte, 0 (topo) a 1 (base); 0,5 = centro
  //   uPar.y  = 1 dissolve a base em alfa (o fundo atras aparece);
  //             0 deixa a arte inteira
  //   uCor.r  = inicio do veu inferior em 0..1; 0 usa o padrao 0,38
  //   uCor.a  = alfa da arte; uCor.g/b nao sao usados nos dois casos acima
  //   uPar.y < 0 (Cinema do Fluxo00) dissolve o topo ate a fracao -uPar.y.
  //   Nesse caso uCor.rgb traz as opacidades dos veus esquerdo, direito e inferior.
  //   uFoco   = forca do veu de leitura, 0 a 1 (0 = arte pura, sobre o trailer)
  //   uRaio   = canto, como no GFX_CARD (fracao da altura)
  //   uTexAsp = w/h da textura (gfx_tex_aspect_atual)
  GFX_VITRINE = 34,
  // GFX_FUNDO_DIN — o fundo da home DINAMICA: SO COR, um degrade vertical de
  // uma cor (a do titulo em foco). Sem textura e sem arte desfocada.
  //   uCor.rgb = cor do topo; uCor.a = alfa
  //   uFoco    = quanto da cor sobra na base (0..1)
  //   uPar.x   = 0 = alfa cheio ate a base; > 0 = onde o ALFA comeca a
  //              esvair (fracao da altura, 1-smoothstep ate a base)
  //   uPar.y   = fade endpoint when > uPar.x; otherwise the bottom edge
  GFX_FUNDO_DIN = 35,
  // GFX_HERO_CAM / GFX_HERO_CHEIO_CAM — as camadas do destaque numa passada
  // (o crossfade). So por gfx_hero_camadas.
  GFX_HERO_CAM = 37,
  GFX_HERO_CHEIO_CAM = 38,
  // GFX_JANELA — o CARTAO DO CARROSSEL da Dinamica (detail.c): a arte em
  // "cover" na TELA CHEIA, vista por uma janela arredondada. A arte nunca
  // escala: o rect e a abertura, e gfx_janela_atual diz onde ela fica no
  // quadro da arte (x, y, w, h em fracao da tela). Esticar o cartao so
  // aumenta a abertura. Leva a vinheta do GFX_DETALHE (mesma curva, medida no
  // quadro da arte) com forca em uFoco, e o apagar da pagina rolada em
  // uPar.x (mistura com o fundo, opaco); uPar.y escolhe o veu: 0 = so o canto
  // de baixo a esquerda (cartao), 1 = a vinheta da pagina — no cartao do tamanho da tela os
  // dois modos dao o mesmo pixel, e a troca entre eles nao se ve.
  // Cor com r < 0.5 = SO O VEU (cor do fundo com alpha, sem a arte): por cima
  // do furo do trailer que toca no cartao.
  GFX_JANELA = 39,
  // VEU EM DEGRADE DE CSS (Glass UI do player, 03/10): o preto (ou uCor.rgb)
  // cheio numa borda do rect e zero na outra, pelo dither de nv_dither. Os
  // veus do mockup sao linear-gradient de varias paradas; aqui viram uma curva
  // so: (1-d)^uFoco com uFoco > 0, ou 1-smoothstep(d) com uFoco = 0. `d` e a
  // distancia da borda cheia, em fracao do rect, dividida por uPar.y (o ponto
  // em que o veu zera; 1 = a borda oposta). uPar.x escolhe a borda cheia:
  // 0 = baixo, 1 = cima, 2 = esquerda, 3 = direita. Use por gfx_veu_css.
  GFX_VEU_CSS = 40,
  // GFX_MINI — o alvo de uma miniatura (gfx_mini_desenhar): FBO lido de cabeca
  // para cima, cantos por SDF.
  GFX_MINI = 41,
  // GFX_TEXTURA — o recorte do titulo numa pilula/barra (cor de destaque
  // "Textura"). Nao se pede direto: gfx_rect troca para ele todo GFX_COR
  // cheio na cor exata do destaque enquanto gfx_textura_definir tem textura.
  GFX_TEXTURA = 42,
  // GFX_VIDRO — o vidro do PlxNative (fs_glass): o backdrop desfocado da
  // propria tela (uTex, meia resolucao, coordenada de tela) com lente, luz de
  // borda, aro e scrim; sem uTex sai chapado. Nao se pede direto: gfx_vidro.
  GFX_VIDRO = 43,
  // GFX_VITRINE_DIN — o GFX_VITRINE OPACO sobre o fundo da Dinamica
  // (GFX_FUNDO_DIN) calculado no proprio fragmento: o destaque e o fundo numa
  // passada so. Nao se pede direto: gfx_rect troca o GFX_VITRINE por ele
  // quando o fundo da Dinamica esta pendente e o destaque cobre o topo da tela
  // (ver gfx_fundo_din_desenhar). uDin = cor do topo e queda.
  GFX_VITRINE_DIN = 44,
  // GFX_HOLOFOTE — the Stage row spotlight in ONE full-screen pass: a tinted
  // dark veil everywhere except a soft ellipse, plus a faint beam from the top
  // edge down to the lit poster. No texture, no blur.
  //   uPar     = ellipse centre (fraction of the rect)
  //   uRaio    = ellipse x radius, uFoco = y radius (fractions of the HEIGHT)
  //   uCor.a   = veil alpha outside the light
  //   uCor.r   = poster floor y (fraction of height)
  //   uCor.g   = beam x (fraction of width), uCor.b = floor pool radius
  //              (fraction of height). uAcento = current app accent.
  GFX_HOLOFOTE = 45,
  // Selected internally for GFX_CARD while the Hero reading tint is active.
  GFX_CARD_HERO = 46,
  GFX_PALCO_CHAO = 47, // Stage floor glow without a fullscreen veil.
  // GFX_PALCO_ARTE — Stage backdrop art, one pass, alpha-faded into the page.
  //   uPar.x = 0 Cortina (left/bottom mask), 1 Aura (saturated, vignette;
  //            pass the gfx_desfocado copy), 2 Triptych centre panel,
  //            3 Triptych side panel (grey, dim), 4 Monument (accent duotone)
  //   uPar.y = horizontal cover anchor, 0 left .. 1 right
  //   uFoco  = Triptych skew: top edge shift, in fractions of the rect width
  //   uCor.a = alpha; uTexAsp = texture w/h
  GFX_PALCO_ARTE = 48,
  // Integer prescale with a bilinear transition. uPar=inverse source size,
  // uFoco=integer scale; alpha remains the original bilinear sample.
  GFX_COPIA_NITIDA = 49,
// Opt-in upscalers (Settings > This TV > Upscaling algorithm), compiled on demand
  // on first use. Source = internal FBO: uPar = source size in texels.
  GFX_COPIA_EASU = 50,     // FSR 1 EASU
  GFX_COPIA_LANCZOS = 51,  // Lanczos3
  GFX_RCAS = 52,           // FSR 1 RCAS (sharpening after upscale)
  GFX_HDR_OUTPUT = 53,     // Final SDR UI to HDR conversion; preserves all color accuracy
  // Filmography mock's HSL stops, elliptical light and two reading veils.
  // uPar.x = palette hue (0..1), uCor.a = screen entry/exit alpha.
  GFX_FILMO_FUNDO = 54,
  // VINHETA RADIAL (gradiente radial do Pencil): elipse inscrita no rect,
  // distancia normalizada r (1 = meio da borda). Alfa linear de 0 em uPar.x
  // ate uCor.a em uPar.y; cor uCor.rgb. Sem textura e sem ler a tela.
  GFX_VINHETA = 55,
  // ARTE DE TELA NUM RECORTE (o backdrop do cartao de vidro do login): a
  // textura em "cover" sobre a TELA inteira, lida na coordenada de tela do
  // fragmento, e so o pedaco dentro do rect (cantos por SDF, raio em fracao da
  // altura) e pintado. uPar.x = largura/altura da tela; gfx_tex_aspect_atual =
  // a da textura. Para a copia de gfx_desfocado da arte de fundo.
  GFX_TELA_ARTE = 56,
  // FLUXO 01 (M6, efeitos-fundo.md). Os tres seguem a convencao do Pencil:
  // GFX_GRAD4 — degrade linear de ate 4 paradas RGBA nao pre-multiplicadas
  // (rotation 180 = cima->baixo, 270 = esquerda->direita), com cantos.
  GFX_GRAD4 = 57,
  // GFX_SOMBRA_CX — box-shadow do CSS: retangulo desfocado por gaussiano de
  // sigma = blur/2, em forma fechada (produto de erf), sem FBO.
  GFX_SOMBRA_CX = 58,
  // GFX_BRILHO — elipse com a arte do cartao em foco ja desfocada
  // (gfx_brilho_gerar) e a borda da propria elipse desfocada pelo mesmo
  // sigma, como o effect.blur de camada do Pencil.
  GFX_BRILHO = 59,
  // GFX_ARTE_M6 — arte em cover puro (o "cover" do Pencil), sem escurecer em
  // repouso, sem especular e sem virar contain; uPar.y > 0.5 arredonda so os
  // cantos de cima (a arte do topo de um cartao que segue em baixo).
  GFX_ARTE_M6 = 60,
  // Área sob um segmento. uPar são as alturas normalizadas da borda superior.
  GFX_AREA_GRAFICO = 61,
  // GFX_HERO_M6 — A3: arte do hero M6 em cover + veus lateral e base numa
  // passada opaca (sem blend e sem discard, libera Forward Pixel Kill).
  GFX_HERO_M6 = 62,
  // Fundo da Dinamica + primeira arte de luz em cover, sem tela intermediaria.
  GFX_LUZ_DIN = 63,
  // Compostos opcionais: o diagnostico de 64 bits usa os modos originais.
  GFX_ARTE_CB = 64,
  GFX_VEUS_CB = 65,
  // Um fundo de tela cheia adiado (gfx_luz_canal_adiar) com o GFX_VEU_CSS que veio
  // por cima. So gfx_rect escolhe este modo.
  GFX_FUNDO_VEU = 66,
  // O par de degrades cruzados de gfx_degrade_par numa passada.
  GFX_DEGRADE_PAR = 67,
  // Os veus de leitura da pausa numa passada. Nao se pede direto: gfx_veu_leitura.
  GFX_VEU_LEITURA = 68,
  // Os veus e a luz ambiente da Home, sozinhos e na passada da arte. So gfx_veu_luz e
  // gfx_veu_luz_juntar.
  GFX_VEU_LUZ = 69,
  GFX_LUZ_DIN_VEU = 70,
  // ESTUDO HOME CRISTAL: a arte do cartao com fosco progressivo sob o texto,
  // bisel e luz em dois cantos; e a luz da sala / projetada atras dos cartoes.
  GFX_CRISTAL = 71,
  GFX_SALA = 72,
  // O mesmo cartao SEM foco: so arte, fosco e fio. O completo custa caro na
  // Mali-G52 da TCL e so o cartao em foco precisa dele.
  GFX_CRISTAL_R = 73,
  // DESTAQUE DA DINAMICA NUMA PASSADA OPACA: arte em cover (uTex) + os tres veus
  // da luz ambiente ja somados num alvo pequeno (uTexB, pre-multiplicado).
  GFX_HERO_LUZ = 74,
  GFX_VEU_ASSA = 75,    // assa os tres veus da luz ambiente, calculados em float
  GFX_FUNDO_FINO = 76,  // poe o fundo da sala na tela: decodifica e pontilha com ruido azul
  GFX_BANNER = 77,      // arte da colecao atras do cabecalho: alisa os degraus e se dissolve no fundo
  GFX_HERO_DUO = 78,    // troca do destaque: as duas artes e o veu numa passada opaca
  // O cristal do Fluxo 07: nivel em `foco`, forma em `parx`, lado em px em `pary`.
  GFX_CRISTAL_F07 = 79,
  // Placa de logo numa passada: a marca recortada (gfx_janela_atual) sobre uCor,
  // que segue ate os cantos. parx inverte tudo e pary so a marca (claro <-> escuro,
  // com a cor mantida). Ver guia_logo_placa.
  GFX_LOGO = 80,
  GFX_NMODOS = 81
} GfxModo;



// Cor de token (NV_C_*, 0xRRGGBBAA de nv_tokens.h) em componentes 0..1 ou 0..255.
#define GFX_TOK_R(c) ((float)(((c) >> 24) & 255u) / 255.0f)
#define GFX_TOK_G(c) ((float)(((c) >> 16) & 255u) / 255.0f)
#define GFX_TOK_B(c) ((float)(((c) >> 8) & 255u) / 255.0f)
#define GFX_TOK_A(c) ((float)((c) & 255u) / 255.0f)
#define GFX_TOK_RGB(c) GFX_TOK_R(c), GFX_TOK_G(c), GFX_TOK_B(c)
#define GFX_TOK_RGBA(c) GFX_TOK_R(c), GFX_TOK_G(c), GFX_TOK_B(c), GFX_TOK_A(c)
#define GFX_TOK_BYTES(c) (int)(((c) >> 24) & 255u), (int)(((c) >> 16) & 255u), (int)(((c) >> 8) & 255u)
#define GFX_HEXBYTE_F(v) ((float)(v) / 255.0f)

typedef struct {
  float x, y, w, h;
} GfxRect;

// A textura do titulo para o modo Textura (ajustes_textura_quadro): `janela`
// e o recorte (x, y, w, h em fracao da imagem), `aspecto` o w/h da textura,
// `forca` 1 ou 0,35 (sutil), `veu` o alfa do veu atras do rotulo e
// `veuBranco` 1 quando a tinta e escura. tex 0 desliga.
void gfx_textura_definir(GLuint tex, const float janela[4], float aspecto,
                         float forca, float veu, int veuBranco);
int  gfx_textura_ativa(void);
// O matiz da Imersiva por cima de um miolo de vidro (16% da luz do destaque,
// com a forca da luz ambiente). gfx_vidro_painel/folha ja o chamam.
void gfx_vidro_matiz(GfxRect r, float raio, float a);
// O miolo de cor lisa (cr,cg,cb,ca) E a matiz acima numa passada so — o mesmo
// pixel que gfx_cor(miolo) + gfx_vidro_matiz(r, raio, a), uma camada a menos.
void gfx_vidro_miolo(GfxRect r, float raio, float cr, float cg, float cb, float ca, float a);

// Proporcao (w/h) da textura a desenhar. 0 = mapeia direto (texto, veu).
// Definir ANTES de gfx_rect para que a arte seja recortada, nunca esticada.
// Cor em que as rampas do destaque se dissolvem; [0] < 0 = a de tema.h (NV_COR_FUNDO).
// Tem de ser a cor PINTADA atras, senao a borda da arte aparece como uma linha.
extern float gfx_fundo_rampa[3];
extern float gfx_tex_aspect_atual;
// 1 = a textura do proximo GFX_ARTE tem alfa 255 em todo pixel (tex_opaca).
// Com ela, um GFX_ARTE de tela cheia, canto vivo e alfa 1 esconde tudo o que
// estiver por baixo, e a luz ambiente pendente (gfx_ambiente) nao e pintada.
// Quem liga desliga logo depois do desenho, como gfx_tex_aspect_atual.
extern int gfx_arte_opaca_atual;
int gfx_arte_veu(GfxRect r, GLuint tex, float base, float aEsq, float aDir, float a);
// Deslize da arte do destaque dentro do proprio retangulo, em fracao da largura
// (so GFX_HERO, GFX_HERO_CHEIO e GFX_VITRINE). Quem define devolve a 0.
extern float gfx_desliza_atual;
// 1 = o GFX_CARD deve sempre preencher a moldura com cover. Usado pela forma
// editorial 4:3, que nao pode cair no contain quando recebe arte 16:9.
extern float gfx_card_forcar_cover_atual;
// 1 = o GFX_CARD escurece a arte pelos dois veus de borda da tela de perfis
// (os mesmos GFX_VEU_TOPO 330 px / 0,92 e GFX_VEU_BAIXO 300 px / 0,95, em
// coordenada de tela). Sobre fundo preto e o mesmo pixel que os dois veus
// desenhados por cima, sem as duas passadas de largura inteira. So a parede
// de capas (psestilos.c) liga; quem liga desliga.
extern float gfx_card_veu_tela_atual;
// Hero A horizontal tint inside GFX_CARD; callers reset alpha to zero after drawing.
extern float gfx_card_heroi_veu_atual[4];
// 1 = o cartaz em foco ganha o rebordo claro no GFX_CARD; 0 = nao ganha. E um
// ajuste da pessoa (Ajustes > Foco no cartaz), lido uma vez por quadro pela
// tela que desenha; o brilho e o especular do foco nao dependem dele.
extern float gfx_borda_foco_atual;
// Deslocamento da luz do foco no GFX_CARD (revela.h, revela_varre): 0 = faixa
// especular no repouso. Quem define para um card devolve a 0 logo depois.
extern float gfx_varre_atual;
// O VEU DA BASE DENTRO DA ARTE DO CARD. {fracao1, alfa1, fracao2, alfa2}: os
// veus de gfx_veu_base que o PROXIMO GFX_CARD ja aplica no proprio fragmento.
// Como passada separada o veu dividia com a arte a cobertura da borda e, no
// pixel da borda, deixava arte quase sem veu: um fio claro na base do card.
// Quem chama: limpa, poe os veus (gfx_veu_card_por), desenha a arte, liga
// gfx_veu_na_arte (gfx_veu_base passa a pular os mesmos veus) e limpa no fim.
// Draw a rectangle except for opaque interiors that will be painted later.
void gfx_rect_furos(GfxRect r, GLuint tex, GfxModo modo, float foco,
                    float parx, float pary, float raio, float cr, float cg,
                    float cb, float ca, const GfxRect *furos, int n);
int  gfx_opt_a4_ativo(void);
void gfx_furo_definir(const GfxRect *furo);
void gfx_furo_limpar(void);
extern float gfx_veu_card_atual[4];
extern int gfx_veu_na_arte;
int  gfx_veu_card_por(float fracao, float alfa);
void gfx_veu_card_limpar(void);
// Opacidade de grupo: deve voltar a 1 ao terminar o grupo.
extern float gfx_opacidade_grupo;
// Opt-in for axis-aligned card rows; restores legacy submission elsewhere.
extern int gfx_cortar_invisiveis;
// Transformacao de grupo (Ajustes v2: a lista que cresce por cima do menu):
// todo retangulo e recorte desenhado ate gfx_sem_transformar sai escalado por
// `s` em torno de (ox, oy) e deslocado por (dx, dy), em coordenadas de layout.
// Nao aninha. Miniaturas e passadas internas ficam de fora.
void gfx_transformar(float ox, float oy, float s, float dx, float dy);
void gfx_sem_transformar(void);
// Cascata: `amp` px a mais na vertical, que cada desenho perde em `dur` s com
// atraso de ate `atraso` s pela propria altura (topo primeiro). `t` e o relogio
// da entrada, em s. amp 0 (ou t alem do fim) desliga.
void gfx_cascata(float amp, float t, float atraso, float dur);
// Dentro da cascata: tudo o que vier usa a altura `y` (fundo, icone e rotulo de um botao
// andam juntos). -1 = cada desenho por si; -2 = parado (fundo de tela). Devolve o de antes.
float gfx_cascata_grupo(float y);
// Ha um gfx_transformar ativo? Durante uma transicao o desenho sai escalado
// e os retangulos das funcoes nao sao os da tela: quem registra alvos de
// ponteiro/toque espera ele voltar 0.
int  gfx_transformado(void);
// COMPOR com a transformacao ativa (gfx_transformar nao aninha): escala `s` em
// torno de (cx, cy) e desloca (dx, dy) DENTRO da que ja vale. Quem chama le a
// de antes com gfx_transforma_ler e a devolve com gfx_transforma_por.
typedef struct { int on; float ox, oy, s, dx, dy; } GfxTransforma;
GfxTransforma gfx_transforma_ler(void);
void gfx_transforma_por(GfxTransforma t);
void gfx_transformar_sobre(float cx, float cy, float s, float dx, float dy);
// GIRO DE GRUPO: todo retangulo desenhado ate gfx_sem_girar sai girado `rad`
// radianos em torno de (cx, cy), em coordenadas de layout. Existe para a parede
// inclinada da escolha de perfil e o feixe do projetor (perfilsel.c). O recorte
// (tesoura) NAO gira. Nao aninha; passadas internas ficam de fora.
void gfx_girar(float rad, float cx, float cy);
void gfx_sem_girar(void);
// GIRO EM TORNO DO EIXO VERTICAL que passa por (cx, cy), com perspectiva: a
// carta que vira (Mural da colecao). `dist` e a distancia do olho em unidades
// de layout. As mesmas regras do gfx_girar; o recorte tambem nao acompanha.
void gfx_virar(float rad, float cx, float cy, float dist);
void gfx_sem_virar(void);
// Janela do GFX_JANELA: x, y, w, h do rect no quadro da arte em tela cheia,
// em fracao (0..1). Quem desenha devolve a {0,0,1,1}.
extern float gfx_janela_atual[4];

// Snapshot: renderiza uma tela inteira para textura, para poder redesenha-la
// como um unico quad. Existe porque a home continua visivel pela moldura da
// tela de detalhe, e redesenhar hero + ~20 cards a cada quadro so para preencher
// uma borda de 120px derrubava o app para 30fps. A home nao muda enquanto o
// detalhe esta aberto, entao basta guardar a imagem dela.
//
// A meia resolucao e deliberada: o snapshot aparece escurecido e so nas bordas,
// e ninguem distingue — mas o custo de preenchimento cai a um quarto.
// Recorte de tesoura: limita o desenho a um retangulo da tela. Serve para
// pintar so a parte que aparece — no detalhe, o cartao cobre o centro e a home
// atras so e vista pela moldura, entao pintar a tela inteira por baixo dele e
// trabalho jogado fora.
void gfx_recorte(float x, float y, float w, float h);

// --- ICONES ------------------------------------------------------------------
//
// Os glifos da interface vinham DESENHADOS NO SHADER (GFX_OLHO, GFX_FONTES, o
// "+" feito de dois retangulos). Cada um era uma aproximacao a mao do SVG
// original, e o resultado o dono resumiu assim: "ta muito feio esses icones,
// nao invente essas merdas, usa SVG reais".
//
// Agora sao os ARQUIVOS DE VERDADE. Os .svg do app web foram rasterizados a
// 128px para deploy/app/art/icones/ (script /tmp/svg2png.py: injeta
// width/height, troca currentColor por branco e chama sips). O PNG guarda a
// forma no ALPHA, entao gfx_icone desenha com GFX_MARCA e a COR vem do
// chamador — o mesmo arquivo serve preto sobre pilula branca e branco sobre
// circulo escuro.
//
// `nome` e o basename sem extensao: "mais", "visto", "naovisto", "fontes",
// "play", "pause", "legenda", "audio", "aspecto", "avancar", "episodios",
// "trailer".
// Excecao: aj_smartphone acompanha o nucleo como o mesmo PNG embutido. O TPK
// pode atualizar somente a .so e conservar arte antiga sem esse arquivo.
// Carga preguiçosa, uma textura de 128x128; gfx_encerrar devolve a textura.
void gfx_icones_dir(const char *dirArte);
// Resolve packaged artwork against the runtime art directory.
void gfx_arte_caminho(const char *rel, char *out, unsigned n);
void gfx_icone(GfxRect r, const char *nome, float cr, float cg, float cb, float ca);
void gfx_sem_recorte(void);
// Recorte aninhado: cruza o pedido com a tesoura ativa (o corpo de uma ilha
// que ainda cresce) em vez de troca-la, e gfx_recorte_voltar devolve a de fora.
typedef struct { int ativo, box[4]; } GfxRecorteAnt;
GfxRecorteAnt gfx_recorte_dentro(float x, float y, float w, float h);
void gfx_recorte_voltar(GfxRecorteAnt ant);

int  gfx_snap_iniciar(int w, int h);

// Desfoque por REDUCAO, no lugar do mipmap. O mipmap parecia a saida barata,
// mas as texturas de arte nao tem lado potencia de dois, e em GLES2 a piramide
// de uma textura NPOT e mal definida — o resultado era um padrao de listras
// verticais no fundo da pagina, bem visivel contra a referencia. Aqui a arte e
// desenhada num alvo minusculo e depois esticada com filtro linear: o borrao
// sai liso e custa uma leitura por pixel.
// `via` escolhe o alvo: 0 = pagina de detalhe, 1 = fundo da home. Dois alvos
// porque as duas telas coexistem — o detalhe cobre a home, mas a home continua
// desenhada por tras dele, e um alvo so faria as duas brigarem pela mesma
// textura a cada quadro.
int  gfx_borrao_iniciar(int w, int h);
void gfx_borrao_gerar(int via, unsigned int tex, float texAspecto);
void gfx_borrao_desenhar(int via, GfxRect r, float alpha);
void gfx_borrao_encerrar(void);
// Copia DESFOCADA e pequena (96x54) de uma textura de arte, para o ajuste
// "Desfocar nao assistidos" (#133). Gerada na primeira chamada e guardada; as
// seguintes devolvem a mesma textura. `chave` e o caminho da arte, e com o
// nome GL identifica a copia (o nome sozinho volta de glGenTextures com outra
// imagem depois de um despejo). Desenhe como qualquer arte, por GFX_CARD e
// com gfx_tex_aspect_atual = tex_aspecto(caminho): a copia guarda a imagem
// INTEIRA e ja sai de pe.
//
// Devolve 0 enquanto nao ha copia (limite de geracoes por quadro, ou alvo de
// render indisponivel). Nesse caso NAO desenhe a arte nitida no lugar — o
// ajuste existe para esconder o spoiler; pinte o fundo do card.
GLuint gfx_desfocado(GLuint src, const char *chave);
GLuint gfx_desfocado_tela(GLuint src, const char *chave, float raioPx);
// Um pixel da copia desfocada (u da esquerda, v de cima). So diagnostico.
int gfx_desfocado_px(GLuint tex, float u, float v, unsigned char rgb[3]);
int  gfx_snap_ok(void);        // 1 quando o FBO do snapshot existe
void gfx_snap_comecar(void);   // redireciona o desenho para o snapshot
void gfx_snap_terminar(void);   // volta para a tela
int  gfx_snap_vazio(int *maxCanal);   // 1 = o snapshot (alvo ligado) saiu preto
void gfx_snap_desenhar(void);  // pinta o snapshot ocupando a tela toda
void gfx_snap_desenhar_veu(float r, float g, float b, float forca); // o mesmo, ja com o veu, numa passada so
void gfx_snap_encerrar(void);
int  gfx_snap_ativo(void);     // 1 enquanto o desenho vai para o snapshot
// Cresce a cada gfx_snap_comecar: quem guardou algo no FBO sabe se outro
// desenho passou por cima desde entao (explorar.c, o ceu assado).
unsigned gfx_snap_geracao(void);
// Reusa o snapshot apenas para arte opaca + veus estaticos na grade nativa.
// Retorna 0 quando o chamador precisa desenhar direto (video, transicao, etc.).
int gfx_fundo_fixo(GLuint tex, float aspecto, int variante,
                   void (*pintar)(GLuint, float, int));
// Inclui o tom do veu na chave quando a luz da arte pode mudar.
int gfx_fundo_fixo_tom(GLuint tex, float aspecto, int variante, float tom,
                       void (*pintar)(GLuint, float, int));
// O PISO: copia da tela como esta, para nao repintar camadas paradas a cada
// quadro. copiar devolve 0 se o quadro nao serve (giro, snapshot, brilho do
// OSD); ok = a copia existe no tamanho do alvo atual. Quem usa decide quando
// ela caduca e a libera ao sair.
int  gfx_piso_copiar(void);
int  gfx_piso_ok(void);
void gfx_piso_desenhar(void);
void gfx_piso_liberar(void);
// Cresce a cada copia: ha uma textura so, e quem copiou sabe se outro passou por cima.
unsigned gfx_piso_geracao(void);
// Conta `r` como vidro ja pintado (ele veio na copia do piso).
void gfx_vidro_registrar(GfxRect r);

void gfx_tamanho_alvo(int w, int h);
void gfx_tamanho_tela(int *w, int *h);   // current drawable, excluding internal render passes
float gfx_px_por_unidade(void);   // pixels do alvo da tela por unidade de layout (assrender.c, #335)

// MINIATURA: uma tela DE VERDADE desenhada num alvo proprio e mostrada
// reduzida (previa das Novidades da 1.8.0, inspetor do Guia de uso). Entre
// comecar e terminar o desenho segue em coordenadas de layout: o ponto
// (x0, y0) cai no canto de cima do alvo e cada unidade vale `esc` pixels.
// Nada de gfx_desfocado/gfx_ambiente/snapshot la dentro.
typedef struct { GLuint fbo, tex; int w, h; } GfxMini;
int  gfx_mini_alvo(GfxMini *m, int w, int h);   // cria ou recria; 0 = sem FBO
void gfx_mini_comecar(GfxMini *m, float x0, float y0, float esc);
// Como comecar, sem limpar: acrescenta ao que o alvo ja tem.
void gfx_mini_retomar(GfxMini *m, float x0, float y0, float esc);
void gfx_mini_terminar(void);
int  gfx_mini_ativo(void);
void gfx_mini_desenhar(const GfxMini *m, GfxRect r, float raioPx, float a);
void gfx_mini_liberar(GfxMini *m);
// A FOLHA PRONTA: um painel pintado uma vez no lugar final e copiado da tela, para a
// abertura dele levar so a imagem. `m` guarda duas lado a lado: 0 = o painel vazio, 1 = com o
// conteudo. desenhar mostra, pela janela `forma` de cantos `raioPx`, o que esta em `lugar`,
// com `cheia` de 0 a 1 entre as duas, numa passada so. 0 = nao deu: desenhe direto.
int  gfx_folha_copiar(GfxMini *m, GfxRect lugar, int qual);
int  gfx_folha_desenhar(const GfxMini *m, GfxRect forma, GfxRect lugar, float raioPx, float cheia, float a);
// Dentro da miniatura: a base de `r` some ate `alfa` (o .gv.fade do mockup).
void gfx_mini_esvanecer(GfxRect r, float alfa);   // drawable real, para restaurar viewport
// GROUP OPACITY (subtitles, owner 14/11/2026): CSS `opacity` on a group.
// What is drawn between comecar and terminar (layout units, inside `caixa`)
// is composed at full opacity in an offscreen target, and terminar draws the
// finished picture ONCE with `alpha`: a border or shadow under the letters
// never shows through them. comecar returns 1 when it composes (draw at
// alpha 1) and 0 when it doesn't (alpha ~1, already inside a miniature, or
// no FBO: draw at `alpha` as before); always pair it with terminar.
typedef struct { GfxMini m; float x0, y0, esc, grupoAnt; int ativo; } GfxGrupo;
int  gfx_grupo_comecar(GfxGrupo *g, GfxRect caixa, float alpha);
void gfx_grupo_terminar(GfxGrupo *g, float alpha);
// TAMANHO DA INTERFACE (Ajustes > Aparencia). As camadas que nao sao a home
// nem o detalhe (Ajustes, player, folhas, ilhas, menus, modais) desenham numa
// TELA VIRTUAL de 1920/s x 1080/s, e o gfx amplia tudo por s na hora de
// rasterizar: retangulos, recortes, furos e alvos do ponteiro. O texto dessas
// camadas e rasterizado JA no tamanho ampliado (text.c), nunca esticado.
//   gfx_escala_ui      o fator configurado (1, 1.2, 1.3, 1.5)
//   gfx_escala         o fator ATIVO agora (1 fora de uma camada ampliada)
//   gfx_escala_entrar  liga o fator configurado; devolve o anterior
//   gfx_escala_sair    devolve o anterior (aninhar e seguro: nao multiplica)
// Com s = 1 nenhum caminho muda: e o mesmo pixel de antes.
void  gfx_escala_ui_definir(float s);
float gfx_escala_ui(void);
float gfx_escala(void);
// 1 se `chave` (ou all) esta em NUVIO_OPT_OFF.
int gfx_opt_fora(const char *chave);
// Pixels fisicos por unidade de layout em cada eixo, quando o texto pode cair na
// grade da tela. 0 em 1080p (ja cai) e sob ampliacao, transformacao ou alvo proprio.
int gfx_texto_grade(float *ex, float *ey);
float gfx_escala_entrar(void);
void  gfx_escala_sair(float anterior);
// ESCALA DE TEXTO E COMPONENTES (Ajustes > Aparencia). Cobre o que o Tamanho
// da interface nao cobre: home, detalhe, biblioteca. Os posters mantem os
// controles proprios (fileiras, FIL_ESTILO_TAMS): gfx_poster_k() e o fator
// que as constantes de poster do layout.h multiplicam para voltar ao px de
// antes dentro de uma camada de texto.
//   gfx_escala_ui       agora devolve o PRODUTO (interface x texto): as
//                       camadas ampliadas ja existentes seguem as duas
//   gfx_escala_ui_base  so o Tamanho da interface
//   gfx_escala_txt      so a escala de texto (1 = de sempre)
//   gfx_escala_txt_entrar liga so a escala de texto; sair e o mesmo
void  gfx_escala_txt_definir(float s);
float gfx_escala_ui_base(void);
float gfx_escala_txt(void);
float gfx_escala_txt_entrar(void);
// O fator da tela virtual de uma camada de texto: a escala de texto quando a
// camada ativa e exatamente ela, senao 1 (a tela de sempre).
float gfx_escala_tela_txt(void);
float gfx_poster_k(void);
int  gfx_iniciar(void);
void gfx_tex_aquecer(GLuint tex); // amostra offscreen antes de publicar arte nova
void gfx_encerrar(void);

// O gfx_rect lembra a ultima textura que ele mesmo bindou e pula rebinds
// repetidos. Quem binda ou destroi textura POR FORA dele precisa avisar:
// passe o nome destruido, ou 0 para "esqueca tudo" (apos um upload).
void gfx_tex_esquecer(GLuint tex);
GLuint gfx_tex_rgba_criar(int w, int h, const unsigned char *rgba);
void   gfx_tex_rgba_destruir(GLuint tex);
unsigned gfx_ctx_geracao(void);

// Desenha um retangulo. `foco` 0..1 controla especular/sombra; `parx/pary`
// so deslocam a luz; a arte nunca e cortada nem deslocada (#176); `raio` em fracao do menor lado.
// TELEMETRIA DE QUADRO. Zerados por gfx_novo_quadro, uma vez por quadro.
//
// O QUE ESTES NUMEROS JA RESPONDERAM (medido na TV, home rolando, 1920x1080):
// o pior quadro gastava ~20ms dentro de app_desenhar e a suspeita era travessia
// de GL. Nao era: com 123 desenhos por quadro, gfx_rect somava 1,9ms — menos de
// 10% do quadro. O custo estava em CPU de layout/texto, fora deste arquivo.
//
// `gfx_fill` e o que sobrou de util no dia a dia: a nota no topo do gfx.c diz
// que DUAS camadas de tela cheia derrubavam esta Mali para ~40fps, e sem medir
// a area "quantas camadas cheias tem esta tela" e chute. Medido: home 1,4-1,9
// telas de preenchimento; DETALHE 2,2-3,5 telas, com 2 desenhos cobrindo mais
// de meia tela cada. A tela de detalhe e a que anda perto do limite.
//
// Os relogios finos (gfx_ms_rect, tex_ms_busca) ficam atras de NV_PERF_FINO
// porque custam DUAS leituras de relogio por desenho — cerca de 250 chamadas
// por quadro so para medir. Ligue com -DNV_PERF_FINO quando a pergunta voltar.
extern int    gfx_n_text;   // text texture draws in this frame
extern int    gfx_n_rect;   // chamadas de gfx_rect
extern int    gfx_n_prog;   // trocas de programa GL (glUseProgram)
extern int    gfx_n_bind;   // trocas de textura (glBindTexture)
extern unsigned gfx_furo_assin;  // holes drawn this frame (player_skip_present)
extern double gfx_ms_rect;  // ms de CPU dentro de gfx_rect
extern unsigned gfx_furo_assin;  // holes drawn this frame (player_skip_present)
extern int    gfx_n_outros;  // chamadas de recorte/FBO/desfoque
extern double gfx_ms_outros; // ms de CPU nesses pontos de GL
extern double gfx_fill;      // area submetida no quadro, em telas cheias
// O mesmo, RECORTADO na tela: retangulo que sai pelas bordas (a prateleira que
// sangra, o destaque rolado) so conta o que aparece. E o mais proximo do
// preenchimento real que da para tirar sem GPU; nao enxerga a tesoura.
extern double gfx_fill_vis;
// O PREENCHIMENTO QUE A GPU PAGA: o quad em pixels do alvo, cortado pelo alvo e
// pela tesoura, em telas do alvo da tela. Os alvos pequenos (luz assada 320x180,
// snapshot) contam pelo tamanho deles, e o clear de cor chapada (gfx_rect de
// tela cheia opaca, gfx_furo) nao conta: e um glClear. `_mist` e a parte
// desenhada COM mistura (le a tela; a Mali nao descarta o que fica por baixo).
// `_ult` = o do quadro anterior (o log le estes).
extern double gfx_fill_gpu, gfx_fill_gpu_mist;
extern double gfx_fill_gpu_ult, gfx_fill_gpu_mist_ult;
extern int    gfx_n_cheio;   // desenhos cobrindo >= 50% da tela
extern int    gfx_n_cheio_gpu;   // o mesmo, pela area que a GPU pinta (gfx_fill_gpu)
extern int    gfx_n_cheio_mistura;   // desses, com mistura (so -DNV_FLUIDEZ_PERF)
// O mesmo gfx_fill repartido por modo (programa): diz QUAL shader cobre a
// tela, que e a pergunta de uma GPU presa em preenchimento (gpunivel.h).
extern double gfx_fill_modo[GFX_NMODOS];
extern int gfx_n_assados;
extern int gfx_rastro_grandes;   // rastro: imprime todo desenho >= 12% da tela
// INSTRUMENTO DE CAMPO: bit N ligado = o modo N nao e desenhado. main.c le a
// lista de /tmp/nuvio-gfx-off a cada 3 s (numeros separados por espaco). Serve
// para medir na TV quanto fps cada tipo de desenho custa, sem recompilar.
extern unsigned long long gfx_modos_desligados;
extern double gfx_fill_modo_ult[GFX_NMODOS];
// Quadros iniciados: quem anima por reaparicao compara com o ultimo quadro em
// que desenhou (um relogio de parede confunde engasgo com reaparicao).
extern unsigned gfx_quadro_n;
void gfx_novo_quadro(void);

// EFEITOS LEVES (nivel 1 de gpunivel.h). 1 = sem o dither dos degrades (o
// ruido highp por pixel em todo veu, rampa do destaque e luz) e sem os dois
// realces puramente decorativos (GFX_BRILHO_TOPO CLARO, GFX_LUZ; o veu escuro
// de gfx_veu_base fica, ele carrega o texto). E um uniform, e
// nao outra compilacao: trocar de nivel no meio da sessao nao pode custar a
// compilacao inteira dos shaders (0,7-2 s numa TV fraca).
// VEU SO NA BASE de um card: degrade vertical que chega a zero em `fracao` da
// altura (medida da base), com os cantos de baixo do card. `raio` e o do card
// (fracao da altura DELE). Substitui o GFX_VEU de cartao inteiro, que cobria
// arte onde nao ha texto e custava fps na C9 (29/09: 48 -> 60 sem ele).
void gfx_veu_base(GfxRect card, float raio, float fracao, float alfa);
// REALCE CLARO NO TOPO de um cartao (GFX_BRILHO_TOPO): rampa de `alcance`
// (fracao da altura) a partir do topo, com os cantos do cartao. Desenha so a
// faixa da rampa: o mesmo pixel de pedir o cartao inteiro, com ~90% menos
// preenchimento (ver gfx.c).
void gfx_brilho_topo(GfxRect r, float raio, float alcance,
                     float cr, float cg, float cb, float ca);
// Veu em degrade (GFX_VEU_CSS): `borda` 0 = cheio embaixo, 1 = em cima,
// 2 = a esquerda, 3 = a direita; `curva` > 0 e o expoente de (1-d), 0 = a
// queda suave; `fim` (0..1] e onde zera. Preto a `a`.
void gfx_veu_css(GfxRect r, int borda, float curva, float fim, float a);
// gfx_veu_css com um chapado preto de alfa `base` por baixo, composto na mesma
// passada (uma tela cheia misturada a menos que gfx_cor + gfx_veu_css).
void gfx_veu_css_base(GfxRect r, int borda, float curva, float fim, float a, float base);
void gfx_definir_efeitos_leves(int leves);
int  gfx_efeitos_leves(void);
// EFEITOS MINIMOS (nivel 2 de gpunivel.h), por cima dos leves: sem a luz de
// tela cheia do tema imersivo (gfx_ambiente) e sem sombra/halo (GFX_SOMBRA).
// Resolucao nativa: tira camadas que so enfeitam em vez de borrar o texto.
void gfx_definir_efeitos_minimos(int minimos);
int  gfx_efeitos_minimos(void);

void gfx_rect(GfxRect r, GLuint tex, GfxModo modo, float foco,
              float parx, float pary, float raio,
              float cr, float cg, float cb, float ca);

typedef struct {
  float x, y, w, h;
  float u0, v0, u1, v1;
} GfxGlifoQuad;

int gfx_texto_lote_falhou(void);
void gfx_texto_lote_forcar_falha(int falhar);
int gfx_texto_lote(GLuint tex, const GfxGlifoQuad *quads, int nQuads,
                   GfxRect bounds, float cr, float cg, float cb, float ca);

// Canto de `px` pixels na convencao do shader: fracao da ALTURA, preso a metade
// do menor lado. Dividir pela largura engorda o canto de peca em retrato.
static inline float gfx_raio_px(GfxRect r, float px) {
  float m = (r.w < r.h ? r.w : r.h) * 0.5f;
  return r.h > 0.0f ? (px < m ? px : m) / r.h : 0.0f;
}
// Atalhos legiveis para os casos comuns.
void gfx_cor(GfxRect r, float raio, float cr, float cg, float cb, float ca);
// Multiplicador de COR (nao de alfa) aplicado a GFX_COR/TEXTO/ANEL/MARCA: o brilho
// da interface do player (esmaecer.h). 1 = sem efeito; quem muda restaura.
extern float gfx_osd_mult;
// UI em HDR (esmaecer.h): HDR_UI_BRILHO enquanto o video do player esta em
// HDR/DV, 1 fora. Vale para texto, cor e logos; quem muda restaura.
// SOBRE O FOCO (0 nao, 1 Claro, 2 Discreto). SOBRE O FOCO CLARO (plrui.h, PLRUI_SOBRE_FOCO): a linha foi desenhada para fundo escuro.
// Enquanto ligado, tinta clara neutra vira escura, cinza vira escura mais fraca, chapa escura
// vira um cinza leve e cor viva escurece. No Discreto o cinza vira branco a 82% e a cor clareia. Texto (text.c), icone, marca e chapa; foto nao muda.
extern int gfx_sobre_claro;
// O FOCO NO APP INTEIRO (26/12/2026). Pinta a superficie de foco no estilo escolhido (Claro ou
// Discreto) e guarda a AREA dela: ate o proximo foco, tudo o que for desenhado com o centro ali
// dentro (texto, icone, chapa) troca de tinta sozinho, e o contorno que viria na borda nao sai.
// Assim uma tela feita para fundo escuro nao precisa ser reescrita linha a linha. So age com
// ajustes_player_foco ligado; nas folhas novas do player quem manda e o PLRUI_SOBRE_FOCO.
void gfx_foco_pintar(GfxRect r, float raio, float f, float a);
extern int gfx_foco_sem_sombra;    // 1 = so a superficie (Hub AIOStreams, como nos Ajustes)
int  gfx_foco_dentro(GfxRect r);   // 0 fora, 1 sobre o Claro, 2 sobre o Discreto
void gfx_foco_area_limpar(void);
// As cores de estado do Hub sobre o foco claro: a cor escurecida por conta ainda sai fraca no branco.
static inline int gfx_estado_sobre_claro(float *r, float *g, float *b) {
  static const unsigned DE[4] = { NV_C_STATUS_GREEN, NV_C_STATUS_RED, NV_C_STATUS_YELLOW, NV_C_AMBER };
  static const unsigned PARA[4] = { NV_C_FOCO_CLARO_VERDE, NV_C_FOCO_CLARO_VERMELHO, NV_C_FOCO_CLARO_AMBAR, NV_C_FOCO_CLARO_AMBAR };
  for (int i = 0; i < 4; i++)
    if (fabsf(*r - GFX_TOK_R(DE[i])) + fabsf(*g - GFX_TOK_G(DE[i])) + fabsf(*b - GFX_TOK_B(DE[i])) < 0.012f) {
      *r = GFX_TOK_R(PARA[i]); *g = GFX_TOK_G(PARA[i]); *b = GFX_TOK_B(PARA[i]);
      return 1;
    }
  return 0;
}
static inline void gfx_tinta_sobre_claro(int chapa, float *r, float *g, float *b, float *a) {
  float mx = fmaxf(*r, fmaxf(*g, *b)), mn = fminf(*r, fminf(*g, *b));
  if (gfx_sobre_claro == 2) {
    if (mx - mn > 0.12f) { if (mx > 0.45f) { *r += (1 - *r) * 0.48f; *g += (1 - *g) * 0.48f; *b += (1 - *b) * 0.48f; } }
    else if (!chapa && mx > 0.35f) { if (mx < 0.86f) *a *= 0.82f; *r = *g = *b = 1.0f; }
    return;
  }
  if (gfx_foco_sem_sombra && gfx_estado_sobre_claro(r, g, b)) return;
  if (mx - mn > 0.12f) { if (mx > 0.45f) { *r *= 0.58f; *g *= 0.58f; *b *= 0.58f; } return; }
  if (mx > 0.35f) { if (mx < 0.78f) *a *= 0.72f; *r = 0.043f; *g = 0.047f; *b = 0.055f; }
  else if (chapa && mx > 0.08f) { *r = *g = *b = 0.0f; *a *= 0.09f; }
}
extern float gfx_hdr_ui;
// A mancha GFX_SOMBRA em `s` sem o miolo `furo`, que um painel OPACO pintado em
// seguida cobre inteiro (mesmo pixel, menos preenchimento). Ver gfx.c.
void gfx_sombra_vazada(GfxRect s, float foco, float parx, float raio, float cr, float cg, float cb, float ca,
                       GfxRect furo);
// A sombra `s` de um painel que vem por cima com alfa `alfaPainel` e canto de
// `raioPx` pixels: vazada quando o painel e opaco (>= 0,98), inteira senao.
void gfx_sombra_sob(GfxRect s, float foco, float parx, float raio, float cr, float cg, float cb,
                    float ca, GfxRect painel, float raioPx, float alfaPainel);
// Destaque em camadas numa passada so (o crossfade): devolve 0 sem desenhar
// se nao puder garantir o mesmo pixel do caminho em duas passadas.
// Cinema B: os mesmos alfas e recortes do caminho em camadas. Retorno 0
// solicita o caminho original (por exemplo para HDR ou shader indisponivel).
int gfx_arte_cb(GLuint atual, float asp, float alfa, GLuint anterior, float aspAnt, float base);
// A troca de cena em cortina: `e` 0..1 ja com a curva, (dx, dy) o sentido da
// tecla. Uma passada, duas leituras, nenhum par de fotos somado. `nova` 0:
// a anterior se recolhe e revela o que ja foi desenhado. 0 = nao pode.
int gfx_cortina_cb(GLuint nova, float asp, GLuint anterior, float aspAnt, float e, float dx, float dy, float a);
// `horizontal` do segundo veu: 0 = de baixo para cima, 1 = da esquerda,
// GFX_VEU_RADIAL = eliptico com centro (0, cy) e semi-eixos rx/ry em fracao
// da tela (o "R c=0,cy s=2rx x 2ry" do Pencil).
typedef struct { int n; float p[8]; unsigned c[8]; float rx, ry, cy; } GfxVeuCb;
#define GFX_VEU_RADIAL 2
int gfx_veus_cb(const GfxVeuCb *vertical, const GfxVeuCb *segundo, int horizontal, float alfa);
// O mesmo para o destaque da Dinamica (GFX_VITRINE), junto com o fundo pendente.
int gfx_vitrine_duas(GfxRect r, GLuint texA, float aspA, float alfaA, GLuint texB, float aspB, float alfaB,
                     float veu, float ancora, float dissolve, float raio, float veuIni);
// A troca que empurra: a arte A entra em `dA` e a B sai em `dB` (fracao da largura,
// dA - dB = +-1), as duas com alfa 1. 0 = nao coube, desenhe as duas em separado.
int gfx_vitrine_desliza(GfxRect r, GLuint texA, float aspA, float dA, GLuint texB, float aspB, float dB,
                        float veu, float ancora, float dissolve, float veuIni);
int gfx_hero_camadas(GfxRect r, GfxModo modo, GLuint texA, float aspA, float alfaA,
                     GLuint texB, float aspB, float alfaB);
// A luz ambiente do tema "Dinâmica imersiva", tela cheia, com `alfa` a mais
// por cima da forca que corviva ja anima. Nao desenha nada fora dele: o custo
// e zero nos outros temas. main.c chama logo depois do glClear.
// Assa a luz imersiva no quadro pequeno. Chamar ANTES do clear da tela (ver gfx.c).
void gfx_ambiente_preparar(void);
// O VIDRO (port do PlxNative, ver gfx.c): o que JA esta pintado atras de `r` e
// capturado, desfocado em meia resolucao e lido pela superficie, com o scrim
// por cima. Um backdrop por quadro, dividido entre as superficies e reusado
// entre quadros enquanto nada pintado antes delas muda. `cinza` = o tom do
// scrim (R = G = B); `dens` = alfa dele no painel (a barra usa o perfil
// proprio, escalado pela "Opacidade do vidro"). Chapado (so o scrim) com "Vidro
// fosco" desligado, efeitos minimos, video por baixo, ou sobre outro vidro.
enum { GFX_VIDRO_PAINEL = 0, GFX_VIDRO_BARRA = 1, GFX_VIDRO_ILHA = 2 };
enum {
  GFX_MAT_ILHA = 0,
  GFX_MAT_MODAL = 1,
  GFX_MAT_CHROME = 2,
  GFX_MAT_CONTROLE = 3,
  GFX_MAT_CONTROLE_ANINHADO = 4,
  // Foco de botao de modal e de ilha: segue "Foco na cor de destaque"
  // (desligado = $glass-fg sem brilho; ligado = acento com o brilho dele).
  GFX_MAT_FOCO = 5,
  // Foco no acento por escolha da prancha (Assistir, chips do Guia e do
  // Diario): nao depende do ajuste.
  GFX_MAT_FOCO_ACENTO = 6
};
// Tinta (token RGBA) do texto e do icone sobre GFX_MAT_FOCO.
unsigned gfx_mat_foco_tinta(void);
void gfx_vidro(GfxRect r, float raio, int tipo, float cinza, float dens, float a);
void gfx_material_tv(GfxRect r, float raio, int papel, float a);
void gfx_material_tv_regional(GfxRect r, float raio, int papel, float a, int semCaptura);
void gfx_cartaz_tv(GfxRect r, float raio, float foco, float a);
// A27 TOP CHROME (avatar chip, top bar, clock island): one material, one tint.
// gfx_chrome_tinta = scrim alpha from "Opacidade do vidro", >= the floor;
// gfx_chrome = the glass (BARRA), or opaque NV_C_SOLID_INFO ($solid-info), rimless, without vidro.
// gfx_chrome_dens = the density solve for that glass (luma ceiling, top cap,
// bottom cap). Higher opacity lowers the ceiling and raises the caps, so the
// scrim over bright art thickens. 78% stays 0.125 / 0.72 / 0.82.
#define GFX_CHROME_TINTA_MIN 0.30f
float gfx_chrome_tinta(void);
void gfx_chrome(GfxRect r, float raio, float a);
void gfx_chrome_dens(float out[3]);
// O MATERIAL PADRAO de todo popup/dialogo/painel/ilha no vidro: o gfx_vidro do
// cinza 0,06 na densidade `dens` (GFX_VIDRO_DENS, GFX_VIDRO_DENS_MODAL) vezes a
// "Opacidade do vidro". Compartilha o backdrop do quadro; nunca um gfx_cor.
#define GFX_VIDRO_DENS       0.80f
#define GFX_VIDRO_DENS_MODAL 0.86f
void gfx_vidro_material(GfxRect r, float raio, float dens, float a);
extern int gfx_vidro_sem_aro;   // set around one glass draw: no light rim
// Cor chapada que cobriria o proximo vidro inteiro. Sobre o video, entra nele;
// gfx_vidro_tampa_gasta() diz se entrou (senao quem pediu ainda precisa pintar).
void gfx_vidro_tampa(float cr, float cg, float cb, float ca);
int  gfx_vidro_tampa_gasta(void);
// 1 while drawing a glass LAYER above the screen (sidebar): earlier glasses it
// covers no longer force it flat (set/cleared by the caller around the draw).
extern int gfx_vidro_camada;
// O mesmo com "Interface de vidro" desligada: a cor lisa (sr,sg,sb) a `sa`.
void gfx_vidro_ou_solido(GfxRect r, float raio, float dens, float a,
                         float sr, float sg, float sb, float sa);
// Conteudo mudou sem passar por gfx_rect (textura reenviada no lugar): o
// proximo quadro recaptura.
void gfx_vidro_sujar(void);
// Detail title <-> episodes (#205): this frame's glass backdrop may reuse the
// capture of the same crossfade step (>= 0); -1 (reset every frame) = exact.
void gfx_vidro_fundo_passo(int passo);
// Capturas e passadas de desfoque do quadro corrente (zeradas em gfx_novo_quadro).
extern int gfx_vidro_capturas, gfx_vidro_passadas;
// Cache de blur 480x270 (<= 2 passadas) para abertura/morph de Pergunta/Folha (P5).
GLuint gfx_modal_blur_obter(void);
int gfx_modal_blur_possivel(void);
GLuint gfx_modal_blur_manter(void);   // a captura que ja existe, sem conferir o quadro (fundo congelado)
void   gfx_modal_blur_invalidar(void);
extern int gfx_modal_blur_capturas, gfx_modal_blur_passadas, gfx_modal_blur_w, gfx_modal_blur_h;
// Blur writes and framebuffer copy area, in drawable screens per frame.
extern double gfx_vidro_fill, gfx_vidro_copia;
// O quadro tem video vivo (furo) por baixo: o vidro sai chapado ate o proximo
// gfx_novo_quadro (a tela ali e o furo, nao o que passa no video).
void gfx_vidro_fosco_bloquear(void);
// Call right after a full-screen veil: glass drawn earlier no longer makes a
// glass over it go flat (modal islands over the Home sidebar).
void gfx_vidro_cobrir(void);
// Glass drawn with a blur source this frame (zeroed in gfx_novo_quadro).
extern int gfx_vidro_com_fonte;
// Smoked (flat tinted) glasses drawn this frame: no capture, no blur (zeroed in gfx_novo_quadro).
extern int gfx_vidro_chapados;
extern int gfx_vidro_area;                                // glass area (px^2) drawn this frame
int  gfx_link_ocorreu(void);                              // 1 if a shader linked since the last check (clears flag)
// CANAIS DE FUNDO DA LUZ ASSADA (fundo.c, "Arte borrada" e "Frost" de tela
// cheia): o quadro pequeno (320x180, GL_RGB) do `canal` (0..1), pintado por
// `pintar(ctx)` em coordenadas de layout de tela cheia pelo MESMO assado da luz
// imersiva, so quando `chave` (n <= 24 floats) muda. Devolve a textura (0 =
// sem FBO: desenhe direto).
GLuint gfx_luz_canal(int canal, const float *chave, int n, void (*pintar)(void *), void *ctx);
// O MESMO fundo de tela cheia (alfa 1, sem veu), ADIADO como a luz imersiva
// pendente: o primeiro desenho decide. A arte com rampa de tela cheia
// (GFX_DETALHE, GFX_HERO*) le o fundo pelo uAmb e sai opaca numa passada so;
// um veu de cor de tela cheia vai junto na passada do fundo; qualquer outro
// desenho pinta o fundo antes, como gfx_luz_canal_desenhar faria. Devolve 0
// (e nao adia) dentro de snapshot/miniatura, com tesoura ou opacidade de grupo.
// Quem precisa LER a tela logo depois do fundo (conferencia) nao adia.
int gfx_luz_canal_adiar(GLuint tex, int pontilhar);
// A passada de tela da luz imersiva (GFX_SNAP de tela cheia, opaca e sem
// mistura com alfa 1). `veu` = { r, g, b, forca } aplicado na mesma passada, ou
// NULL; `pontilhar` = a cor pelo nv_dither.
void gfx_luz_canal_desenhar(GLuint tex, float a, const float *veu, int pontilhar);
extern int gfx_n_fundo_assados;
// 1 = o desenho direto de sempre, sem quadro pequeno (testes comparam os dois).
extern int gfx_fundo_assado_desligado;
// DIAGNOSTICO DE UMA VEZ (fundo.c): le um pixel do quadro pequeno `tex` ou do
// alvo atual (u da esquerda, v de cima, 0..1), e grava em BMP o quadro pequeno
// (320x180) ou o alvo atual (metade do tamanho). Devolvem 0 se nao deu.
int gfx_luz_canal_px(GLuint tex, float u, float v, unsigned char rgb[3]);
int gfx_tela_px(float u, float v, unsigned char rgb[3]);
int gfx_luz_canal_bmp(GLuint tex, const char *caminho);
int gfx_tela_bmp(const char *caminho);
// Fator da opacidade do vidro: 1,0 = os 78% de sempre (ajustes_vidro_opacidade / 0,78).
float gfx_vidro_opacidade(void);
// A luz de borda unica de todo vidro (gfx_vidro painel e gfx_vidro_chip ja a
// desenham; ver gfx.c).
void gfx_vidro_luz(GfxRect r, float raio, float a);
// Vidro chapado de chip/selo/trilho/fundo de foco: tom e alfa (`fundo` x
// opacidade) do gfx_vidro_painel, aro e luz de borda, sem passada de fundo.
void gfx_vidro_chip(GfxRect r, float raio, float fundo, float a);
void gfx_ambiente(float alfa);
// Pinta a luz que gfx_ambiente deixou pendente, se ainda houver (ver a nota
// em gfx.c). main.c chama no fim do desenho do quadro; e inofensivo repetir.
void gfx_ambiente_descarregar(void);
// O mesmo, sem pintar dentro dos `n` (<= 4) furos que paineis opacos cobrem em
// seguida com alfa 1 (o MESMO quad em faixas uSub: mesmo pixel fora deles).
void gfx_ambiente_descarregar_fora(const GfxRect *furos, int n);
// --- FUNDO DA HOME DINAMICA (GFX_FUNDO_DIN) ---------------------------------
// Um quad de tela cheia, OPACO e sem mistura, com um degrade vertical de uma
// cor: `topo` no alto e topo*`queda` na base. E o unico custo do fundo — nada
// e assado nem decodificado por troca de titulo. Substitui o clear.
// ADIADO ate o primeiro desenho do quadro: se ele e o destaque (GFX_VITRINE)
// de largura inteira, a partir do topo e com alfa 1, os dois saem numa passada
// opaca (GFX_VITRINE_DIN) e o fundo so e pintado onde o destaque nao chega;
// senao o fundo e pintado antes dele, como sempre. Mesmo pixel.
void          gfx_fundo_din_desenhar(const float topo[3], float queda);
// Sonda de custo da fusao do fundo (gfx_fusao_custo.inc). So com -DNV_LAB_FUSAO_CUSTO=1.
int           gfx_lab_fusao_custo(void);
// Um cartaz OPACO desenhado sobre o fundo da Dinamica adiado (Android): marca
// o retangulo (sem os cantos de `raioPx`) na profundidade para o fundo nao ser
// sombreado embaixo dele. No-op fora desse regime. Ver dinAdiado em gfx.c.
void          gfx_mascara_opaca(GfxRect r, float raioPx);
// Contorno de `esp` PIXELS por dentro de r: a borda de fora do anel e a borda
// de r, entao anel e miolo no mesmo rect dao uma borda so. `raio` e o de r,
// normalizado pela altura, como em gfx_cor.
void gfx_anel(GfxRect r, float raio, float esp,
              float cr, float cg, float cb, float ca);
// Arco do circulo inscrito em r: `esp` px por dentro, de `ini` (fracao de
// volta, 0 = topo) por `frac` voltas no sentido horario. Um quad (GFX_ANEL).
void gfx_arco(GfxRect r, float esp, float ini, float frac,
              float cr, float cg, float cb, float ca);
// Painel opaco grande de cor com canto arredondado: clear tesourado no miolo,
// faixa de borda pelo shader (mesmo pixel de gfx_cor; bem mais barato na GPU).
void gfx_cor_painel(GfxRect r, float raio, float cr, float cg, float cb, float ca);
// Anel de foco POR FORA de uma peca: `folga` px de vao e `esp` px de traco,
// concentrico com ela (o raio em pixels cresce folga + esp). `raio` e o da
// PECA. E o jeito de desenhar anel em volta de botao, cartao ou celula.
void gfx_anel_fora(GfxRect peca, float raio, float folga, float esp,
                   float cr, float cg, float cb, float ca);
// Cartao focado com material tipo vidro: mancha de accent atras, base escura
// translucida, lavagem em degrade por pixel e reflexo de topo muito leve.
// A area extra fica limitada a um unico item focado, nunca a tela inteira.
void gfx_cartao_foco_vidro(GfxRect r, float raio, float foco, float alfa,
                           float cr, float cg, float cb);
// --- INTERFACE DE VIDRO (Ajustes > Aparencia; ajustes_vidro()) ---------------
// O miolo comum do visual "vidro" (referencia: outro fork do app, em video):
// superficie translucida que deixa a arte de tras passar, borda de fio de
// cabelo, cantos generosos, e o foco marcado por CONTORNO BRANCO em vez de
// preenchimento na cor de realce ou brilho colorido. Quem decide se usa e a
// tela (ajustes_vidro()); estas funcoes so desenham, e desligado nenhuma delas
// e chamada — o desenho antigo fica byte a byte o mesmo.
//
// SEM DESFOQUE DE FUNDO, de proposito: o vidro real pede uma copia do quadro
// ATRAS de cada painel, e nesta GPU (C9) ate um quad de tela cheia com blend
// derrubou o quadro (ver a luz imersiva, assada em 320x180). Aqui e uma cor
// unica com alfa — a arte de tras aparece por ela, so que nitida — e o custo
// e o de um gfx_cor por painel.
//
// Superficie de um painel/pilula/linha: cinza-frio translucido + aro de 1,5 px
// a 14 % de branco. `fundo` e o alfa do miolo (0,55 em pilula sobre pagina
// escura; ~0,78 num painel flutuante sobre arte, onde o texto precisa de
// contraste). Em repouso 0,16 x 0,55 sobre o fundo #0D0D0D da 0,11 — o cinza
// das pilulas do video de referencia.
// Scoped pre-blurred full-screen artwork, independent of the glass toggle.
// Returns the previous source; restore it after drawing the owning screen.
GLuint gfx_vidro_fonte_fixa(GLuint tex);
void gfx_vidro_folha(GfxRect r, float raio, float a);
void gfx_vidro_folha_com_sombra(GfxRect r, float raioPx, float a);
// Borda de vidro (Liquid Glass): fio claro de 1 px e a luz que escorre do alto,
// por cima do miolo. Nada em efeitos minimos (TVs fracas: so translucido liso).
void gfx_vidro_borda(GfxRect r, float raio, float a);
void gfx_vidro_superficie(GfxRect r, float raio, float a);
// Fio de REPOUSO de um cartao/painel de vidro. Obedece a "Contorno do vidro";
// o anel de FOCO (gfx_vidro_foco) nunca passa por aqui.
void gfx_vidro_aro(GfxRect r, float raio, float esp, float cr, float cg, float cb, float ca);
void gfx_vidro_painel(GfxRect r, float raio, float fundo, float a);
// Same glass material, without perimeter highlights, for approved flat controls.
void gfx_vidro_painel_sem_aro(GfxRect r, float raio, float fundo, float a);
// FOCO de uma pilula/linha JA desenhada com gfx_vidro_painel: o miolo clareia
// (branco a 9 %) e o contorno de 2 px em branco acende com a mola `foco`.
void gfx_vidro_elevacao_sob(GfxRect r, float foco, float a, float raioPx, float alfaR);
void gfx_vidro_elevacao(GfxRect r, float foco, float a);   // sombra caida do foco, antes da superficie
void gfx_vidro_foco(GfxRect r, float raio, float foco, float a);
// FOCO de um cartaz/cartao de arte: contorno na cor do realce (branco no padrao) de 3 px POR FORA, com 2 px
// de vao — limpo, sem brilho colorido nem sombra.
void gfx_vidro_cartao(GfxRect r, float raio, float foco, float a);
// Accent focus plate: tinted glass or solid tint, using the caller's geometry.
// Returns 0 without drawing when disabled; the caller keeps its legacy gray.
int gfx_foco_placa(GfxRect r, float raio, float foco, float a);
// Alpha of the accent tint in that plate (lower for light accents, for text contrast).
// FOCO de botao de acao e item de menu: a pilula vira BRANCA cheia (a mola
// interpola a opacidade), e o texto passa a escuro em foco >= 0,5 — quem chama
// escolhe a tinta com gfx_vidro_tinta.
// Com vidro e realce colorido ela e vidro tingido: realce a GFX_VIDRO_ACENTO_ALFA
// (cor viva), aro claro e brilho de topo como as pilulas de vidro em repouso.
#define GFX_VIDRO_ACENTO_ALFA 0.92f
void gfx_vidro_pilula_cheia(GfxRect r, float raio, float foco, float a);
// Tinta do texto sobre a superficie de vidro: escura sobre a pilula branca do
// foco, clara (235) no resto.
int  gfx_vidro_tinta(float foco);
// 1 = o vidro do quadro desfoca o fundo; 0 = chapado (o fundo passa nitido).
int  gfx_vidro_fosco_efetivo(void);
unsigned gfx_vidro_tinta_rgb(float foco);
#define GFX_CINZA_RGB(tom) ((unsigned)(tom) * 65793u)
#define GFX_RGB_BYTES(rgb) (int)(((rgb) >> 16) & 255u), (int)(((rgb) >> 8) & 255u), (int)((rgb) & 255u)
#define GFX_RGB_NORMALIZADO(rgb) (((rgb) >> 16) & 255u) / 255.0f, (((rgb) >> 8) & 255u) / 255.0f, ((rgb) & 255u) / 255.0f
// Como gfx_vidro_painel, mas com lavagem e aro na COR DO REALCE: a acao
// principal em repouso (Play) e as marcas de estado mantem o tema visivel.
void gfx_vidro_painel_acento(GfxRect r, float raio, float fundo, float a);
// A luz de realce dos paineis flutuantes (ver GFX_LUZ): `raio` e o dos cantos
// do painel, na mesma fracao do menor lado que gfx_cor usa; (cx, cy) e o
// centro da luz em pixels RELATIVOS ao canto superior esquerdo de `r` (pode
// ser negativo, para a luz entrar de fora); `alcance` e onde ela morre, em
// pixels. Um desenho do tamanho do painel — conte-o como tal em gfx_fill.
void gfx_luz_canto(GfxRect r, float raio, float cx, float cy, float alcance,
                   float cr, float cg, float cb, float ca);
// Zera cor E alpha do retangulo, com blend desligado, abrindo a superficie para
// o plano de video que fica atras dela. Ver video.h.
void gfx_furo(GfxRect r);
// O mesmo furo com cantos arredondados (raio em fracao do menor lado, como o
// gfx_cor): o que fica fora do SDF mantem a alpha da superficie e o plano de
// video so aparece pela area arredondada.
void gfx_furo_raio(GfxRect r, float raio);
#ifdef NV_WEBOS
// Desenha o furo e os veus da previa em tela cheia. Retorna 0 sem desenhar
// quando o alvo ou o estado corrente exige as passadas de sempre.
int gfx_furo_veu_guia(float baixo);
#endif
// A CENA PARADA: `fundo` e `desenhar` sao os primeiros desenhos da tela; depois de
// tres quadros iguais o pedaco que `desenhar` tocou sai de uma copia numa passada
// opaca, com os mesmos pixels. `fundo` (opcional) e pintado todo quadro: so para o que
// nao custa fragmento (cor chapada de tela cheia, que e um glClear); sem ele, `desenhar`
// tem de cobrir tudo o que aparece por baixo dele. `desenhar` roda todo quadro (e as
// vezes duas vezes): so desenho pelo gfx.h, sem texto e sem passo de animacao. `i` e a
// copia: GFX_CENA_*.
enum { GFX_CENA_FUNDO, GFX_CENA_DOCA, GFX_CENA_FOLHA, GFX_CENAS };
extern int gfx_cena_ligada;   // Android 1, webOS 2 (so sobre video); 0 = sempre as passadas
extern int gfx_cena_usos, gfx_cena_copias;
void gfx_cena_parada(int i, void (*fundo)(void *), void (*desenhar)(void *), void *ctx);
// O mesmo para a placa de uma folha sobre o video: so usa a copia quando ela e o primeiro
// desenho depois do furo (e do veu chapado). Fora disso `desenhar` pinta como sempre.
void gfx_cena_sobre_video(int i, void (*desenhar)(void *), void *ctx);
// Furo parcial: cor e alfa do retangulo vezes 1 - a (a >= 0,995 e o gfx_furo).
void gfx_furo_alfa(GfxRect r, float a);
// Furo com cantos + veu so-veu do GFX_JANELA (cor 0) numa passada: ver gfx.c.
void gfx_furo_raio_veu(GfxRect r, float raio, float veu, float rolada, float exp, float ca);
void gfx_textura(GfxRect r, GLuint tex);
// Esmaece o quadro inteiro ja desenhado para `a` (0 = transparente, mostra o
// plano de video de baixo). Usado no dissolve do voo da ilha.
void gfx_dissolver_tela(float a);
// Card carregando: a superficie do esqueleto com a luz passando (GFX_ESQUELETO).
void gfx_esqueleto(GfxRect r, float raio, float cr, float cg, float cb, float ca);

// --- FLUXO 01 · M6: degrade, sombra e brilho do foco (efeitos-fundo.md) -----
// Cores em 0xRRGGBBAA, o formato dos tokens NV_C_* (nv_tokens.h).
// Degrade linear de `n` (2..4) paradas em `pos` (0..1, crescentes). `horizontal`
// 0 = de cima para baixo (rotation 180 do Pencil), 1 = da esquerda para a
// direita (rotation 270). `raioPx` em pixels de layout (0 = canto vivo). Antes
// da primeira parada vale a cor dela; depois da ultima, a da ultima.
// Fluxo 04 D8-11..14: o fluxo de luz do Sense (sense-personal-stream-v1).
// `fase` = seed + segundos*(1-still)*0.58; field 0 = cabecalho, 1 = campo
// opaco, 2 = luz translucida (sem base), 3 = faixa de 12 px da escuta na pilula,
// 4 = pigmento do botao do Explorar (sense-explore-button-v4; fase = 1,48 x s),
// 5 = marca do Sense (sense-o1-mark-v1, estrela de 4 pontas em degrade),
// 6 = ondas de pontos da ilha pensando (sense-island-wave-v1; ret 526 x 16). Canto em pixels. 0 = o shader nao montou (use o fundo estatico).
int gfx_sense_fluxo(GfxRect r, float raioPx, float fase, int field, float a);
// Fitas e particulas do veu de Perfis (p8_veu.c), somadas por cima do fundo na
// resolucao do alvo. Tudo normalizado pelo retangulo, y para baixo.
// Fita (modo 0, tira): d = distancia ao centro, s = vao da fita (com sinal),
// op = intensidade, corpo = intensidade do leque, inc = cosseno da inclinacao.
// Particula (modo 1, triangulos): d e s = posicao no disco (-1..1), op = brilho.
// Traco (modo 2, tira): d = distancia ao eixo e s = meia espessura, em px de layout.
// 0 = o shader nao montou: quem chama desenha as fitas de outro jeito.
typedef struct { float x, y, d, s, op, corpo, inc; } GfxVeuVert;
int gfx_veu_pronto(void);
// Arte recortada pelo horizonte (previa de Perfis). hz = n alturas em 1/510 do
// retangulo; acima delas nada e desenhado. veu = forcas esquerda/direita/base,
// como o GFX_VITRINE com uPar.y < 0. 0 = o shader nao montou.
int gfx_cinema_horizonte(GfxRect r, GLuint tex, float ancora, const unsigned char *hz, int n,
                         const float veu[3], float a);
int gfx_veu_malha(GfxRect r, const GfxVeuVert *v, int n, int modo,
                  const float cor[3], float linha, float a);
// Fluxo 01 luz ambiente: degrade radial eliptico (ate 3 paradas 0xRRGGBBAA);
// centro e semi-eixos em fracao do retangulo, y para baixo.
void gfx_degrade_radial(GfxRect r, float cx, float cy, float rx, float ry,
                        int n, const float *pos, const unsigned *cor);
// ATUALIZACAO 15/12 (fluxo04/atualizacao-15-12): os cinco materiais do Sense,
// porte literal dos .glsl. mat: GFX_SM_SEDA (veu; p1 = field), GFX_SM_FLUIDO
// (campo e Pensando; p1 = phase, periodo 5,6 s), GFX_SM_RIM (entrada de voz;
// p1 = mode 0/1/2), GFX_SM_ILHA (luz da ilha; p1 = state 1 Pronto, 2 Feito,
// 3 Erro; p2 = variant), GFX_SM_VEU (palco da abertura I1-03; p1 = state).
// GFX_SM_PAINEL (o veu dos paineis do Sense, shaders/sense-painel-v1.glsl: faixa
// de 300 px; p1 = largura em px logicos; a dobra fica nos 760 px da direita).
// `still` 1 = parado (reduzido). Relogio comum: gfx_sense_relogio. 0 = sem
// shader (use fundo solido e luz estatica).
enum { GFX_SM_SEDA, GFX_SM_FLUIDO, GFX_SM_RIM, GFX_SM_ILHA, GFX_SM_VEU, GFX_SM_PAINEL, GFX_SM_PANO };
int   gfx_sense_material(GfxRect r, float raioPx, int mat, float still, float p1, float p2, float a);
// A SEDA do Sense (Fluxo 04, 26/12): uma dobra azul que nasce do icone na faixa. `entra` 0..1
// abre a cor, `ativo` 0..1 cresce ao ouvir e pensar, `fio` e a linha clara (0 quando cruza
// texto) e `fundo` o azul por baixo (0,62 sobre vidro).
// `alt`: onde a luz ja se apagou (a base do painel, 640 no maximo).
typedef struct { float larg, alt, fase, entra, ativo, fundo, fio; } GfxPano;
typedef struct { GfxMini m; GfxPano p; int tem; unsigned ctx; } GfxPanoCache;
int   gfx_sense_pano(GfxRect r, float raioPx, const GfxPano *p, float a);
void  gfx_sense_pano_assado(GfxPanoCache *c, GfxRect r, float raioPx, const GfxPano *p, float a);
float gfx_sense_relogio(void);
void  gfx_sense_relogio_segurar(unsigned ms);   // o relogio fica parado por estes ms
// A LUZ DA ILHA (senseluz.h, prancha MTIq8): um fio na base cujo desenho sai das
// medidas do estado. `a` base, altura, abertura, brilho; `b` centro, alcance,
// quebra, halo; `c` cor e mistura; `d` lugar e forca do brilho que percorre o fio,
// vago e aro. A MARCA (v2): as quatro petalas com `giro` em quartos de volta,
// `abre` 0..0,12 e `pulso` 0..1. 0 = sem shader, quem chama desenha outra coisa.
int gfx_sense_luz(GfxRect r, float raioPx, float fase, const float a[4], const float b[4], const float c[4], const float d[4], float op);
int gfx_sense_marca(GfxRect r, float giro, float abre, float pulso, float op);
// OS CARDS DO SENSE (sensecard.c): o contorno em degrade ciano > azul > violeta, pintado so
// nas bordas (o miolo do card nao paga preenchimento), e o card no meio do giro: `ang` em
// radianos em volta do eixo vertical, arte na fracao `arteFrac` do alto e painel no resto.
void gfx_sense_aro(GfxRect r, float raioPx, float esp, float a);
int  gfx_sense_virada(GfxRect r, float raioPx, float ang, GLuint tex, float asp, float arteFrac, float a);
// O FIO DE LUZ do Sense (sensefio.c, senseui de Sua Home e A semana): a fita que segue a
// polilinha `xy` (n pontos, de 2 a GFX_FIO_MAX), do lavanda ao gelo, com `w0`..`w1` px de
// espessura e o halo na mesma passada. `ate` 0..1 = quanto ja se acendeu; `luz` 0..1 = onde
// passa o ponto claro, com `forca` (0 = nenhum). Uma chamada de desenho por fio.
#define GFX_FIO_MAX 180
void gfx_sense_fio(const float *xy, int n, float w0, float w1, float ate, float luz, float forca, float a);
// ESTE OU AQUELE: duas artes de tela cheia (1920x1080 de layout) separadas pela costura
// inclinada em `x` (meia inclinacao `k`), com o veu de leitura e o brilho da linha, numa
// passada opaca. `esc*` escurece cada lado, `luz` a linha, `comp` 0..1 = quanto dela existe.
// `_em`: a mesma cena num card de canto `raio`; `x` conta da borda esquerda dele.
void gfx_sense_costura_em(GfxRect r, float raio, GLuint ta, float pa, GLuint tb, float pb, float x, float k, float escA, float escB, float luz, float comp, float a);
void gfx_sense_costura(GLuint ta, float pa, GLuint tb, float pb, float x, float k, float escA, float escB, float luz, float comp, float a);
// A CENA DO DESCANSO (sensedesc.h): arte de tela cheia vista por uma abertura redonda de raio `r`
// em (cx, cy), com o veu de leitura no canto do texto (0 baixo-esquerda, 1 baixo-direita, 2
// alto-esquerda), a borda acesa (`brilho`) e o grao contra faixas. Uma passada opaca sobre o preto,
// so no quadrado que a abertura ocupa.
void gfx_sense_cena(GLuint t, float asp, float cx, float cy, float r, int canto, float brilho, float a);
GLuint gfx_snap_tex(void);
// O snapshot na tela toda, indo do nitido (p 0) ao desfocado sob o veu (p 1).
void gfx_snap_fundo(float raioPx, float p, float veu, float cr, float cg, float cb);
void gfx_degrade(GfxRect r, float raioPx, int horizontal, int n,
                 const float *pos, const unsigned *cor);
// O degrade horizontal e, por cima dele, o vertical do MESMO rect: a mesma
// imagem das duas chamadas de gfx_degrade, sem pintar duas vezes onde se cruzam.
void gfx_degrade_par(GfxRect r, float raioPx, int nx, const float *px, const unsigned *cx,
                     int ny, const float *py, const unsigned *cy);
// Um veu PRETO de tela cheia (w x h, na escala de quem chama) em rampa vertical (`pos` crescentes em fracao da tela,
// `cor` 0x000000AA) e, por cima, duas manchas elipticas inscritas em `el[i].r`, com as
// paradas `corEl` (pontas da mesma tinta, meio preto, fim transparente) vezes
// `forca[i]`: a imagem de gfx_degrade + 2x gfx_degrade_radial, numa passada. 0 = nao
// desenhou nada, use as tres.
typedef struct { GfxRect r; float pos[3]; } GfxVeuElipse;
int gfx_veu_leitura(float w, float h, const float pos[3], const unsigned cor[3], const GfxVeuElipse el[2],
                    const unsigned corEl[3], const float forca[2]);
// Veu lateral (`px`/`ax`: paradas em fracao da largura e alfa) e vertical (`py`/`ay`) na
// tinta `base` e, por cima, a luz radial: centro e semi-eixos em fracao de `r`, cor `luz`
// com alfa `aCentro` no centro, `sombra` com `aMeio` em `meio`, `base` com 0 na borda.
// `a` multiplica os tres alfas. A mesma imagem de gfx_degrade_par + gfx_degrade_radial.
// 0 = nao desenhou nada, use os dois.
typedef struct { float px[4], ax[4], py[4], ay[4], cx, cy, rx, ry, meio, aCentro, aMeio; } GfxVeuLuz;
int  gfx_veu_luz(GfxRect r, const GfxVeuLuz *d, const float base[3], const float luz[3], const float sombra[3], float a);
// Pede a luz NA MESMA PASSADA do proximo desenho, se ele for a arte de tela cheia sobre o
// fundo pendente. Depois dele, gfx_veu_luz_juntou diz se saiu; 0 = desenhe com gfx_veu_luz.
void gfx_veu_luz_juntar(const GfxVeuLuz *d, const float base[3], const float luz[3], const float sombra[3], float a);
int  gfx_veu_luz_juntou(void);
// Com a tela parada: monta um dos programas que so apareceriam no meio de um movimento.
void gfx_aquecer(void);
// box-shadow: `card` e o retangulo da peca, `dx`/`dy` o offset e `blur` o
// raio do Pencil/CSS (sigma = blur / 2). `raioPx` e o canto da peca.
void gfx_sombra_caixa(GfxRect card, float raioPx, float dx, float dy, float blur,
                      unsigned cor);
void gfx_sombra_caixa_sob(GfxRect card, float raioPx, float dx, float dy, float blur,
                          unsigned cor, float alfaCartao);
// Preserva a curva de gfx_sombra_caixa e omite o miolo coberto pela arte em cover.
void gfx_sombra_sob_arte(GfxRect card, float raioPx, float dx, float dy, float blur,
                         unsigned cor, float alfaArte);
// Brilho do cartao em foco (componente IVR3l): `gerar` prepara a elipse
// inscrita na caixa de `boxW` x `boxH` px com a arte `tex` (aspecto `texAsp`)
// em cover, recortada nela e desfocada inteira pelo `blur` do Pencil (sigma =
// blur / 2); so refaz quando a arte, a caixa ou o desfoque mudam. Devolve a
// vaga (1..2: o brilho que sai e o que entra) ou 0 sem alvo de render (o
// chamador segue sem brilho). `desenhar` pinta a vaga em `box`, alfa `a`.
int  gfx_brilho_gerar(GLuint tex, float texAsp, float boxW, float boxH, float blur);
void gfx_brilho_desenhar(int vaga, GfxRect box, float blur, float a);
// O mesmo, pulando `furo`: o miolo que um cartao OPACO pinta em seguida.
void gfx_brilho_desenhar_fora(int vaga, GfxRect box, float blur, float a, GfxRect furo);
void gfx_brilho_encerrar(void);
extern int gfx_brilho_geracoes, gfx_brilho_fbo_trocas;
// Arte em cover puro com cantos de `raioPx` (so os de cima com `soTopo`).
void gfx_arte_cover(GfxRect r, GLuint tex, float texAsp, float raioPx, int soTopo, float a);
// O mesmo, com `pb` de 0 (cor) a 1 (preto e branco).
int gfx_veu_tabelas(void);   // quantos veus pretos sobre video sairam da tabela (teste)
int  gfx_programas_enxutos(void);
// O cartao do titulo (GFX_JANELA, janela em gfx_janela_atual) com as duas rampas de
// tres paradas da mesma tinta, em x e em y (fracao de r), numa passada. `pg`/`e` =
// uPar do GFX_JANELA. Devolve 0 sem desenhar nada quando nao da para juntar.
int gfx_janela_veus(GfxRect r, GLuint tex, float texAsp, float raioPx, float pg, float e, float a,
                    const float *px, const unsigned *cx, const float *py, const unsigned *cy);
void gfx_arte_cover_veu(GfxRect r, GLuint tex, float texAsp, float raioPx, float a,
                        float y0, float h, int n, const float *pos, const unsigned *cor);
void gfx_arte_cover_pb(GfxRect r, GLuint tex, float texAsp, float raioPx, int soTopo, float pb, float a);
// Logo com a cor e o alfa da propria imagem (r ja no aspecto dela).
// Acabamento dos cartoes (ajustes_cartao_acab + 1): 1 Padrao, 2 Cristal, 3 Projecao.
extern int gfx_home_estilo;
// `base`/`lado`: onde o fosco comeca embaixo e onde acaba a esquerda (0 = sem;
// lado >= 2 = tudo fosco). `raio` em fracao da altura, como o GFX_CARD.
void gfx_cristal(GfxRect r, GLuint tex, float asp, float raio, float f, float base,
                 float lado, float ancY, float varre, float a);
// VEUS DA LUZ AMBIENTE ASSADOS (homeluz.c): lateral, vertical e radial na paleta
// da arte, somados num alvo pequeno antes do clear do proximo quadro, quando a cor
// muda. 1 = prontos (o assado desta cor, ou o da anterior, a 1 quadro).
int  gfx_veu_assado(const float base[3], const float sombra[3], const float luz[3]);
// arte + veus numa passada; 0 = nao deu. `sai` 0 = parada e opaca; ate 1 a arte
// se dissolve de baixo para cima no que ja esta pintado (as fileiras subindo).
int  gfx_hero_luz(GfxRect r, GLuint tex, float asp, float sai);
// A troca: `antes` -> `tex`. `mistura` 0..1 = quanto da nova; `anda` 0..1 = percurso
// da deriva; `dir` +1/-1 = lado de onde a nova vem (0 = so aproxima). 0 = nao deu.
int  gfx_hero_duo(GfxRect r, GLuint tex, float asp, GLuint antes, float aspAntes, float mistura, float anda, float dir);
// O veu da Dinamica (veuhero.h) assado: pede a versao de (k, quente, fria) para o proximo
// quadro. 1 = a que existe serve agora. Depois, arte + veu numa passada, ou so o veu.
int  gfx_veu_din(float k, float quente, float fria);
int  gfx_hero_veu_din(GfxRect r, GLuint tex, float asp);
int  gfx_veu_din_desenhar(GfxRect r, float a);
void gfx_veu_assado_desenhar(GfxRect r, float a);        // so os veus, uma mistura
// A luz que cai do cartao em foco (acabamento Projecao); `tex` ja desfocada.
void gfx_projecao(GfxRect r, GLuint tex, float a);
// FUNDO DA SALA: o degrade da Dinamica (topo, queda) com a luz de ate duas artes
// ja desfocadas (anterior e atual) em torno de (cx,cy) 0..1. Assado em 240x135 so
// quando algo muda e posto na tela numa passada opaca, no lugar do fundo.
void gfx_sala_fundo(const float topo[3], float queda, const GLuint tex[2], const float asp[2],
                    const float a[2], float cx, float cy);
// Arte da colecao; `desf` = a copia desfocada dela. 0 = nao deu (use GFX_VITRINE).
int  gfx_banner(GfxRect r, GLuint tex, GLuint desf, float asp, float a);
void gfx_logo(GfxRect r, GLuint tex, float a);
// Chave runtime da otimizacao A3 (padrao 1; 0 se NUVIO_OPT_OFF ou
// /tmp/nuvio-opt-off contiver o token `a3` ou `all`).
int gfx_opt_a3_ativo(void);
// A3: arte do hero M6 + veus lateral e base numa passada opaca (sem blend, sem
// discard). Devolve 1 quando desenhou; 0 deixa o chamador seguir no caminho
// padrao (arte + m6_hero_veus).
int gfx_hero_m6(GfxRect r, GLuint tex, float texAsp, unsigned bgCor);

#endif
