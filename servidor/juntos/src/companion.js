// PWA Nuvio Companion (/c, /c/:codigo, /g, /g/:codigo, /c/manifest.webmanifest, /c/sw.js).
// Autocontido (HTML + CSS + JS inline, zero CDN, zero framework), visual escuro
// (#0d0d0d / #ffd06c) fiel aos mockups aprovados, PT/EN/ES via navigator.language
// e zero jargao tecnico exposto ao usuario.
import { CENA_COMPANION, ICONES_PWA } from "./icones-pwa.js";
import { ICONES_ATALHOS } from "./icones-atalhos.js";
import { JS_NOVO } from "./companion-novo.js";
import { JS_CONTA, ORIGEM_NUVIO, chavePublicaNuvio } from "./companion-conta.js";
import { JS_ACENTO } from "./companion-acento.js";
import { JS_GUIA } from "./companion-guia.js";
import { CSS_NOVO } from "./companion-novo-css.js";
import { FONTES_NOVO } from "./companion-novo-fontes.js";
import { JS_FUNCOES } from "./companion-novo-funcoes.js";
import { JS_CELULAR } from "./companion-celular.js";
import { LIBS } from "./companion-libs.js";

const TEXTOS = {
  pt: {
    tituloApp: "Nuvio Companion",
    tvPadrao: "TV da sala",
    celPadrao: "Celular",
    abaControle: "Controle",
    abaGrupo: "Grupo",
    abaResenha: "Resenha",
    abaLetterboxd: "Letterboxd",
    abasAria: "Módulos do Companion",
    conectarTitulo: "Conectar a uma TV",
    conectarSub: "Digite os 6 números que aparecem na tela da TV.",
    codLabel: "Código de 6 dígitos",
    nomeLabel: "Nome deste aparelho",
    conectarBtn: "Conectar à TV",
    conectarDica: "Na TV, abra Perfil e Stats › Celulares para ver o código e o QR.",
    ouIrGrupo: "Ou entrar em votação em grupo por código",
    irParearTv: "Conectar a uma TV",
    codInvalido: "Digite os 6 números mostrados na TV.",
    codExpirado: "Código não encontrado ou vencido. Peça um novo na TV.",
    muitasTentativas: "Muitas tentativas. Espere alguns minutos.",
    erroServidor: "Não foi possível falar com a TV agora. Tente de novo.",
    confirmandoTitulo: "Confirmando na TV…",
    confirmandoSub: "Confirme esta conexão na tela da TV para continuar.",
    recusadoTv: "A TV recusou a conexão.",
    revogado: "Este aparelho foi desconectado da TV.",
    tvDesconectadaNome: "{n} desconectou este celular.",
    statusConectado: "Conectado",
    controleTv: "Controle conectado · {n}",
    trocaNaoSalva: "Não foi possível salvar a troca. A TV anterior continua conectada.",
    statusReconectando: "Reconectando…",
    statusPendente: "Aguardando TV",
    statusPausado: "Controle pausado",
    statusOffline: "Sem conexão",
    statusOutraAba: "Aberto em outra aba",
    tvDesconectadaTitulo: "TV desconectada",
    tvDesconectadaSub: "Quando a TV abrir o Nuvio, o controle aparece aqui.",
    offlineTitulo: "Conexão interrompida",
    offlineSub: "Ao reconectar, você volta ao que estiver na TV.",
    tentarAgora: "Tentar agora",
    outraAbaTitulo: "Aberto em outra aba",
    outraAbaSub: "O controle está ativo em outra aba deste aparelho.",
    reconectarAqui: "Usar esta aba",
    pinTitulo: "Tela de PIN",
    pinSub: "Por segurança, o PIN é digitado só no controle da TV.",
    infantilTitulo: "Perfil Infantil",
    infantilSub: "O controle e a busca estão em pausa. Seu Diário continua disponível neste celular.",
    abrirDiario: "Abrir meu Diário", diarioPessoal: "Seu Diário",
    diarioParear: "Conecte o celular de novo em um perfil adulto para abrir seu Diário.", diarioVazio: "Seu Diário ainda está vazio. Importe seu histórico ou avalie um título no seu perfil.",
    diarioErro: "Não foi possível carregar seu Diário.", diarioLendo: "Abrindo seu Diário…",
    escolhaTitulo: "Escolha de perfil",
    escolhaSub: "Escolha um perfil na TV para continuar.",
    pausadoPerfilTitulo: "Controle em pausa",
    pausadoPerfilSub: "Outro perfil está usando a TV agora.",
    buscarTitulo: "Buscar na TV",
    buscarPlaceholder: "Títulos, pessoas",
    buscarDica: "O que você escrever aparece na TV.",
    outroDigitando: "{n} está digitando na TV.",
    assumirTeclado: "Assumir teclado",
    buscasRapidas: "Buscas rápidas",
    popularesNaTv: "Populares na TV",
    naTvAgora: "Na TV agora",
    pausar: "Pausar",
    continuar: "Continuar",
    voltar10: "−10 s",
    avancar10: "+10 s",
    legendas: "Legendas",
    audio: "Áudio",
    desligadas: "Desligadas",
    original: "Original",
    travaAtiva: "Sem passar na frente",
    assistirNaTv: "Assistir na TV",
    salvar: "Salvar",
    salvo: "✓ Salvo",
    assistirJuntos: "Assistir Juntos",
    salaAberta: "Sala aberta na TV",
    salaSub: "Entre direto pelo celular para conversar e acompanhar.",
    salaMembros: "{a} de {b} na sala",
    entrarSala: "Entrar na Sala",
    abrindoSala: "Abrindo sala…",
    homeTitulo: "Tudo pronto",
    homeSub: "Quando você abrir uma busca, um vídeo ou uma sala na TV, os controles aparecem aqui.",
    abrirBusca: "Abrir busca na TV",
    tvChamando: "A TV está chamando você.",
    votacaoLocal: "No mesmo Wi-Fi, digite o endereço e o código da TV ou leia o QR para votar.",
    fecharAviso: "Entendi",
    ativarAvisos: "Ativar avisos",
    ativandoAvisos: "Ativando…",
    avisosAtivos: "Avisos ativados ✓",
    avisosBloqueados: "Avisos bloqueados. Libere o Nuvio nos ajustes de notificações do celular.",
    avisosIosDica: "Adicione à Tela de Início para receber avisos.",
    avisosErro: "Não foi possível ativar os avisos agora.",
    avisosFora: "Avisos indisponíveis agora",
    verComoInstalar: "Ver como adicionar",
    ajustarAvisos: "Ajustar avisos",
    avTitulo: "Avisos neste celular",
    avTexto: "A TV pede um texto ou o controle",
    avConvites: "Convites para assistir junto",
    avVotacao: "Votação em grupo",
    avResenha: "Resenha depois do filme (até uma por dia)",
    avDetalhes: "Mostrar título e perfil na tela bloqueada",
    avSilencio: "Silêncio em um horário",
    avDas: "Das",
    avAs: "às",
    avTestar: "Enviar um aviso de teste",
    avTesteOk: "Aviso enviado. Deve aparecer em instantes.",
    avDesligar: "Desligar avisos",
    avFalhou: "Não foi possível salvar. Tente de novo.",
    pronto: "Pronto",
    instalarApp: "Adicionar à Tela de Início",
    editorLocal: "No mesmo Wi-Fi, digite o endereço que aparece na TV para editar os canais.",
    recGeracao: "A TV mudou de tela. Tente de novo.",
    recFoco: "Outro celular está digitando na TV.",
    recRapido: "Muitos toques seguidos. Espere um instante.",
    recPerfil: "A TV está em outro perfil.",
    instTitulo: "Nuvio na Tela de Início",
    instSub: "Assim a TV consegue chamar este celular. Depois, abra pelo ícone novo.",
    instIos: ["Toque em Compartilhar (ou em ··· e Compartilhar)", "Escolha Adicionar à Tela de Início", "Toque em Adicionar"],
    instAndroid: ["Abra o menu do navegador", "Toque em Instalar app ou Adicionar à tela inicial"],
    instDentroTitulo: "Abra no navegador",
    instDentroSub: "Este app não deixa instalar. Copie o link e abra no Safari ou no Chrome.",
    instBtn: "Instalar",
    instCopiar: "Copiar link",
    instCopiado: "Link copiado",
    agoraNao: "Agora não",
    desconectarTv: "Desconectar esta TV",
    cancelar: "Cancelar",
    substituirTitle: "Conectar a outra TV?",
    substituirSub: "Este celular já está conectado a {n}. Adicionar a TV com o código {c}? A TV atual continua salva.",
    usarNovoCodigo: "Conectar com novo código",
    voltarTvAtual: "Voltar para TV atual",

    // Modulo Grupo
    grupoEyebrow: "Escolher em grupo",
    grupoEntrarTitulo: "Votar em grupo",
    grupoEntrarSub: "Digite o código de 6 dígitos que está na TV para votar com seus amigos.",
    grupoCodLabel: "Código da rodada",
    grupoVisibilidade: "No fim, o grupo vê quem apoiou cada título.",
    grupoSeuNome: "Seu nome",
    grupoEntrarBtn: "Entrar na votação",
    grupoEntrando: "Entrando…",
    grupoCodInvalido: "Digite os 6 números da rodada mostrados na TV.",
    grupoNaoEncontrado: "Rodada não encontrada ou encerrada.",
    grupoCheio: "Esta rodada está cheia. Peça à TV uma nova votação.",
    grupoErroEntrar: "Não foi possível entrar na rodada agora.",
    grupoEspelhoAtivo: "Votação acontecendo na TV",
    grupoEntrarDaTv: "Votar nesta rodada ({c})",
    grupoMontandoTitulo: "Preparando a rodada",
    grupoMontandoSub: "Aguarde a TV escolher os filtros e abrir a votação.",
    grupoPilhaVazia: "Nenhum título combina com os filtros escolhidos na TV.",
    grupoTitulosPilha: "{n} títulos na rodada",
    grupoParticipantes: "Participantes",
    grupoSugerirLabel: "Sugerir um título",
    grupoSugerirPh: "Nome do filme ou série",
    grupoSugerirBtn: "Sugerir",
    grupoVoceTopa: "Você topa?",
    grupoCartaDe: "Carta {a} de {b}",
    grupoPasso: "Passo",
    grupoSuper: "★ Super-voto",
    grupoTopo: "Topo",
    grupoDesfazer: "Desfazer",
    grupoSuperDica: "1 super-voto por rodada (vale 2 pontos).",
    grupoSuperUsado: "Super-voto já usado nesta rodada.",
    grupoSuperRecusado: "Você já usou seu super-voto nesta rodada.",
    grupoVotosEnviados: "Seus votos foram enviados!",
    grupoAguardandoOutros: "Quando todos terminarem, o grupo verá quem apoiou cada título.",
    grupoProgressoGrupo: "Andamento do grupo",
    grupoCartasResp: "{a}/{b} cartas",
    grupoEmpateTitulo: "Deu empate!",
    grupoEmpateSub: "Escolha seu favorito para decidir ou acompanhe o sorteio na TV.",
    grupoEscolherEste: "Votar neste",
    grupoVotadoEmpate: "Seu voto foi registrado.",
    grupoMatchTitulo: "Deu match!",
    grupoMatchSub: "Escolha do grupo",
    grupoNinguemTopou: "Hoje ninguém topou.",
    grupoNinguemSub: "Aguardem uma nova rodada na TV.",
    grupoVotoSuper: "Super-voto",
    grupoVotoTopo: "Topo",
    grupoAlternativas: "Também passaram perto",
    grupoPontos: "{n} pts",
    grupoAbrirTv: "Assistir agora juntos na TV",
    grupoAbrindoTv: "Abrindo na TV…",
    grupoSalaPronta: "Sala pronta para assistir",
    grupoEncerrado: "Esta rodada foi encerrada.",
    grupoSairRodada: "Sair desta rodada",

    // Modulo Resenha
    resenhaEyebrow: "Meu Diário",
    resenhaTitulo: "Escrever resenha",
    resenhaPrecisaTv: "Conecte o celular a uma TV para publicar e espelhar suas resenhas.",
    resenhaSemTitulo: "Abra um filme ou série na TV para avaliar por aqui.",
    resenhaTituloLabel: "Título",
    resenhaNotaLabel: "Sua nota",
    resenhaSemNota: "Sem nota",
    resenhaAmei: "♥ Amei",
    resenhaOQueMarcou: "O que marcou?",
    resenhaTextoLabel: "Sua resenha",
    resenhaPlaceholder: "O que ficou com você?",
    resenhaSpoiler: "Contém spoiler",
    resenhaVeilAviso: "Véu de spoiler ativo na TV",
    resenhaVisibilidade: "Quem pode ler",
    resenhaAmigos: "Amigos mútuos",
    resenhaSoEu: "Só eu",
    resenhaTraktOk: "Pode levar ao Trakt · {n} palavras.",
    resenhaTraktPassou: "Passou de 200 palavras ({n}). O Trakt aceita até 200 palavras aqui.",
    resenhaTraktCurto: "Para levar ao Trakt, escreva até 200 palavras ({n} agora).",
    resenhaSalvar: "Salvar no Diário",
    resenhaSalvando: "Salvando…",
    resenhaSalva: "Salva no Diário ✓",
    resenhaErro: "Não foi possível salvar a resenha agora.",
    resenhaLevarLb: "Levar ao Letterboxd",
    resenhaLbDica: "Copie sua resenha e cole na página do filme no Letterboxd.",
    resenhaCopiar: "Copiar resenha",
    resenhaCopiada: "Resenha copiada.",
    resenhaCopiarFalhou: "Selecione o texto acima e copie manualmente.",
    resenhaAbrirLb: "Abrir filme no Letterboxd ↗",
    tags: ["Visual", "Trilha", "Atuações", "Roteiro", "Final", "Ritmo lento",
      "Chorei", "Ri muito", "Assustador", "Quero rever", "Superestimado", "Subestimado"],

    // Modulo Letterboxd
    lbEyebrow: "Meu Diário",
    lbTitulo: "Letterboxd",
    lbPrecisaTv: "Conecte o celular a uma TV para importar, exportar ou ligar resenhas à sua conta.",
    lbResumo: "{n} títulos no seu Diário",
    lbTrazerTitulo: "Trazer meu diário",
    lbTrazerDesc: "Escolha seu pacote .zip ou os arquivos diary.csv, ratings.csv e reviews.csv. A leitura acontece neste celular.",
    lbEscolherArqs: "Escolher arquivos",
    lbLendo: "Lendo arquivos…",
    lbPrevia: "{n} registros prontos para importar.",
    lbNenhumReg: "Nenhum registro encontrado. Confira os arquivos escolhidos.",
    lbErroLer: "Não foi possível ler este arquivo. Escolha o pacote .zip ou os arquivos do diário.",
    lbZipSemSuporte: "Este navegador não conseguiu abrir o .zip. Extraia e envie os arquivos .csv.",
    lbLigarCofreCheck: "Guardar meu diário sincronizado nesta conta",
    lbCofreObrigatorio: "Marque a confirmação acima para guardar os registros na sua conta.",
    lbConfirmarImport: "Confirmar {n} registros",
    lbImportando: "Importando…",
    lbImportOk: "Pronto! {c} ligados ao catálogo e {p} pendentes de título.",
    lbImportErro: "Não foi possível importar agora. Tente de novo.",
    lbLevarTitulo: "Levar meu diário",
    lbLevarDesc: "Baixe seu histórico no formato aceito pelo Letterboxd.",
    lbBaixarCsv: "Baixar arquivo do diário",
    lbBaixandoCsv: "Preparando arquivo…",
    lbCsvPronto: "Download iniciado.",
    lbCsvErro: "Não foi possível baixar o diário agora.",
    lbLigarTitulo: "Ligar uma resenha",
    lbUrlLabel: "Link da resenha publicada",
    lbUrlPh: "https://letterboxd.com/usuario/film/filme/",
    lbUrlValida: "Link válido do Letterboxd ✓",
    lbUrlInvalida: "Use um link oficial de resenha (letterboxd.com/usuario/film/… ou boxd.it/…).",
    lbSalvarLink: "Salvar link na TV",
    lbLinkSalvo: "Resenha ligada à TV ✓",
    lbLinkErro: "Não foi possível salvar o link agora.",
  },
  en: {
    tituloApp: "Nuvio Companion",
    tvPadrao: "Living room TV",
    celPadrao: "Phone",
    abaControle: "Remote",
    abaGrupo: "Group",
    abaResenha: "Review",
    abaLetterboxd: "Letterboxd",
    abasAria: "Companion modules",
    conectarTitulo: "Connect to a TV",
    conectarSub: "Type the 6 digits shown on your TV screen.",
    codLabel: "6-digit code",
    nomeLabel: "Device name",
    conectarBtn: "Connect to TV",
    conectarDica: "On your TV, open Profile & Stats › Phones to see the code and QR.",
    ouIrGrupo: "Or join a group vote with a code",
    irParearTv: "Connect to a TV",
    codInvalido: "Enter the 6 digits shown on your TV.",
    codExpirado: "Code not found or expired. Get a new one on the TV.",
    muitasTentativas: "Too many attempts. Wait a few minutes.",
    erroServidor: "Could not reach the TV right now. Try again.",
    confirmandoTitulo: "Confirming on TV…",
    confirmandoSub: "Confirm this connection on your TV screen to continue.",
    recusadoTv: "The TV declined the connection.",
    revogado: "This device was disconnected from the TV.",
    tvDesconectadaNome: "{n} disconnected this phone.",
    statusConectado: "Connected",
    controleTv: "You now control {n}.",
    trocaNaoSalva: "Couldn’t save the change. The previous TV is still connected.",
    statusReconectando: "Reconnecting…",
    statusPendente: "Waiting for TV",
    statusPausado: "Control paused",
    statusOffline: "Disconnected",
    statusOutraAba: "Open in another tab",
    tvDesconectadaTitulo: "TV disconnected",
    tvDesconectadaSub: "When Nuvio opens on the TV, controls will appear here.",
    offlineTitulo: "Connection lost",
    offlineSub: "When reconnected, you return to what is on the TV.",
    tentarAgora: "Try now",
    outraAbaTitulo: "Open in another tab",
    outraAbaSub: "Control is active in another tab on this device.",
    reconectarAqui: "Use this tab",
    pinTitulo: "PIN screen",
    pinSub: "For security, the PIN is only entered with the TV remote.",
    infantilTitulo: "Kids profile",
    infantilSub: "Controls and search are paused. Your diary is still available on this phone.",
    abrirDiario: "Open my diary", diarioPessoal: "Your diary",
    diarioParear: "Pair this phone again from an adult profile to open your diary.", diarioVazio: "Your diary is empty. Import your history or rate a title on your profile.",
    diarioErro: "Could not load your diary.", diarioLendo: "Opening your diary…",
    escolhaTitulo: "Choose a profile",
    escolhaSub: "Pick a profile on the TV to continue.",
    pausadoPerfilTitulo: "Control paused",
    pausadoPerfilSub: "Another profile is using the TV right now.",
    buscarTitulo: "Search on TV",
    buscarPlaceholder: "Titles, people",
    buscarDica: "What you type appears on the TV.",
    outroDigitando: "{n} is typing on the TV.",
    assumirTeclado: "Take over keyboard",
    buscasRapidas: "Quick searches",
    popularesNaTv: "Popular on TV",
    naTvAgora: "On TV now",
    pausar: "Pause",
    continuar: "Resume",
    voltar10: "−10 s",
    avancar10: "+10 s",
    legendas: "Subtitles",
    audio: "Audio",
    desligadas: "Off",
    original: "Original",
    travaAtiva: "No skipping ahead",
    assistirNaTv: "Watch on TV",
    salvar: "Save",
    salvo: "✓ Saved",
    assistirJuntos: "Watch Together",
    salaAberta: "Room open on TV",
    salaSub: "Join directly from your phone to chat and follow along.",
    salaMembros: "{a} of {b} in room",
    entrarSala: "Join Room",
    abrindoSala: "Opening room…",
    homeTitulo: "All set",
    homeSub: "When you open search, playback, or a room on the TV, controls appear here.",
    abrirBusca: "Open search on TV",
    tvChamando: "Your TV is calling you.",
    votacaoLocal: "On the same Wi-Fi, enter the TV address and code or scan the QR code to vote.",
    fecharAviso: "Got it",
    ativarAvisos: "Enable alerts",
    ativandoAvisos: "Enabling…",
    avisosAtivos: "Alerts enabled ✓",
    avisosBloqueados: "Alerts are blocked. Allow Nuvio in your phone's notification settings.",
    avisosIosDica: "Add to Home Screen to receive alerts.",
    avisosErro: "Could not enable alerts right now.",
    avisosFora: "Alerts are unavailable right now",
    verComoInstalar: "See how to add",
    ajustarAvisos: "Alert settings",
    avTitulo: "Alerts on this phone",
    avTexto: "TV asks for text or the remote",
    avConvites: "Invites to watch together",
    avVotacao: "Group voting",
    avResenha: "Review after a movie (up to one a day)",
    avDetalhes: "Show title and profile on the lock screen",
    avSilencio: "Quiet hours",
    avDas: "From",
    avAs: "to",
    avTestar: "Send a test alert",
    avTesteOk: "Alert sent. It should appear shortly.",
    avDesligar: "Turn alerts off",
    avFalhou: "Could not save. Try again.",
    pronto: "Done",
    instalarApp: "Add to Home Screen",
    editorLocal: "On the same Wi-Fi, enter the address shown on the TV to edit channels.",
    recGeracao: "The TV changed screens. Try again.",
    recFoco: "Another phone is typing on the TV.",
    recRapido: "Too many taps. Wait a moment.",
    recPerfil: "The TV is on another profile.",
    instTitulo: "Nuvio on your Home Screen",
    instSub: "This lets the TV call this phone. Then open it from the new icon.",
    instIos: ["Tap Share (or ··· and then Share)", "Choose Add to Home Screen", "Tap Add"],
    instAndroid: ["Open the browser menu", "Tap Install app or Add to Home screen"],
    instDentroTitulo: "Open in your browser",
    instDentroSub: "This app does not allow installing. Copy the link and open it in Safari or Chrome.",
    instBtn: "Install",
    instCopiar: "Copy link",
    instCopiado: "Link copied",
    agoraNao: "Not now",
    desconectarTv: "Disconnect this TV",
    cancelar: "Cancel",
    substituirTitle: "Connect to another TV?",
    substituirSub: "This phone is already connected to {n}. Add the TV for code {c}? Your current TV stays saved.",
    usarNovoCodigo: "Connect with new code",
    voltarTvAtual: "Back to current TV",

    // Group module
    grupoEyebrow: "Group pick",
    grupoEntrarTitulo: "Group vote",
    grupoEntrarSub: "Enter the 6-digit code shown on the TV to vote with friends.",
    grupoCodLabel: "Round code",
    grupoVisibilidade: "At the end, the group sees who backed each title.",
    grupoSeuNome: "Your name",
    grupoEntrarBtn: "Join vote",
    grupoEntrando: "Joining…",
    grupoCodInvalido: "Enter the 6 digits shown on the TV.",
    grupoNaoEncontrado: "Round not found or ended.",
    grupoCheio: "This round is full. Ask the host to start a new one.",
    grupoErroEntrar: "Could not join this round right now.",
    grupoEspelhoAtivo: "Voting active on TV",
    grupoEntrarDaTv: "Join this round ({c})",
    grupoMontandoTitulo: "Setting up the round",
    grupoMontandoSub: "Wait for the TV to choose filters and start voting.",
    grupoPilhaVazia: "No titles match the selected filters on the TV.",
    grupoTitulosPilha: "{n} titles in round",
    grupoParticipantes: "Participants",
    grupoSugerirLabel: "Suggest a title",
    grupoSugerirPh: "Movie or series title",
    grupoSugerirBtn: "Suggest",
    grupoVoceTopa: "Are you in?",
    grupoCartaDe: "Card {a} of {b}",
    grupoPasso: "Pass",
    grupoSuper: "★ Super-vote",
    grupoTopo: "Yes",
    grupoDesfazer: "Undo",
    grupoSuperDica: "1 super-vote per round (worth 2 points).",
    grupoSuperUsado: "Super-vote already used this round.",
    grupoSuperRecusado: "You already used your super-vote this round.",
    grupoVotosEnviados: "Your votes are in!",
    grupoAguardandoOutros: "Once everyone finishes, the group can see who backed each title.",
    grupoProgressoGrupo: "Group progress",
    grupoCartasResp: "{a}/{b} cards",
    grupoEmpateTitulo: "It's a tie!",
    grupoEmpateSub: "Vote for your favorite or watch the tiebreaker on the TV.",
    grupoEscolherEste: "Vote for this",
    grupoVotadoEmpate: "Your tiebreaker vote is saved.",
    grupoMatchTitulo: "It's a match!",
    grupoMatchSub: "Group choice",
    grupoNinguemTopou: "No matches this round.",
    grupoNinguemSub: "Wait for a new round on the TV.",
    grupoVotoSuper: "Super-vote",
    grupoVotoTopo: "Yes",
    grupoAlternativas: "Runners-up",
    grupoPontos: "{n} pts",
    grupoAbrirTv: "Watch together on TV",
    grupoAbrindoTv: "Opening on TV…",
    grupoSalaPronta: "Room ready to watch",
    grupoEncerrado: "This round has ended.",
    grupoSairRodada: "Leave round",

    // Review module
    resenhaEyebrow: "My Diary",
    resenhaTitulo: "Write review",
    resenhaPrecisaTv: "Connect your phone to a TV to save and mirror reviews.",
    resenhaSemTitulo: "Open a movie or series on your TV to review it here.",
    resenhaTituloLabel: "Title",
    resenhaNotaLabel: "Your rating",
    resenhaSemNota: "No rating",
    resenhaAmei: "♥ Loved",
    resenhaOQueMarcou: "What stood out?",
    resenhaTextoLabel: "Your review",
    resenhaPlaceholder: "What stayed with you?",
    resenhaSpoiler: "Contains spoilers",
    resenhaVeilAviso: "Spoiler veil active on TV",
    resenhaVisibilidade: "Who can read",
    resenhaAmigos: "Mutual friends",
    resenhaSoEu: "Only me",
    resenhaTraktOk: "Ready for Trakt · {n} words.",
    resenhaTraktPassou: "Over 200 words ({n}). Trakt accepts up to 200 words here.",
    resenhaTraktCurto: "For Trakt, keep your review within 200 words ({n} now).",
    resenhaSalvar: "Save to Diary",
    resenhaSalvando: "Saving…",
    resenhaSalva: "Saved to Diary ✓",
    resenhaErro: "Could not save your review right now.",
    resenhaLevarLb: "Post on Letterboxd",
    resenhaLbDica: "Copy your review and paste it on the movie page on Letterboxd.",
    resenhaCopiar: "Copy review",
    resenhaCopiada: "Review copied.",
    resenhaCopiarFalhou: "Select the text above and copy it manually.",
    resenhaAbrirLb: "Open film on Letterboxd ↗",
    tags: ["Visual", "Soundtrack", "Acting", "Screenplay", "Ending", "Slow pace",
      "Cried", "Laughed a lot", "Scary", "Want to rewatch", "Overrated", "Underrated"],

    // Letterboxd module
    lbEyebrow: "My Diary",
    lbTitulo: "Letterboxd",
    lbPrecisaTv: "Connect your phone to a TV to import, export, or link reviews.",
    lbResumo: "{n} titles in your Diary",
    lbTrazerTitulo: "Import my diary",
    lbTrazerDesc: "Pick your .zip export or diary.csv, ratings.csv, and reviews.csv. Parsing stays on this phone.",
    lbEscolherArqs: "Choose files",
    lbLendo: "Reading files…",
    lbPrevia: "{n} entries ready to import.",
    lbNenhumReg: "No entries found. Check the selected files.",
    lbErroLer: "Could not read this file. Pick your .zip package or diary files.",
    lbZipSemSuporte: "This browser could not open the .zip file. Extract it and select the .csv files.",
    lbLigarCofreCheck: "Keep my diary synced in this account",
    lbCofreObrigatorio: "Check the confirmation above to store entries in your account.",
    lbConfirmarImport: "Confirm {n} entries",
    lbImportando: "Importing…",
    lbImportOk: "Done! {c} matched to catalog and {p} pending title match.",
    lbImportErro: "Could not import right now. Try again.",
    lbLevarTitulo: "Export my diary",
    lbLevarDesc: "Download your history in Letterboxd's official format.",
    lbBaixarCsv: "Download diary file",
    lbBaixandoCsv: "Preparing file…",
    lbCsvPronto: "Download started.",
    lbCsvErro: "Could not download diary right now.",
    lbLigarTitulo: "Link a review",
    lbUrlLabel: "Published review link",
    lbUrlPh: "https://letterboxd.com/user/film/title/",
    lbUrlValida: "Valid Letterboxd link ✓",
    lbUrlInvalida: "Use an official review link (letterboxd.com/user/film/… or boxd.it/…).",
    lbSalvarLink: "Save link on TV",
    lbLinkSalvo: "Review linked to TV ✓",
    lbLinkErro: "Could not save link right now.",
  },
  es: {
    tituloApp: "Nuvio Companion",
    tvPadrao: "TV de la sala",
    celPadrao: "Teléfono",
    abaControle: "Control",
    abaGrupo: "Grupo",
    abaResenha: "Reseña",
    abaLetterboxd: "Letterboxd",
    abasAria: "Módulos del Companion",
    conectarTitulo: "Conectar a una TV",
    conectarSub: "Escribe los 6 números que aparecen en la TV.",
    codLabel: "Código de 6 dígitos",
    nomeLabel: "Nombre de este dispositivo",
    conectarBtn: "Conectar a la TV",
    conectarDica: "En la TV, abre Perfil y Stats › Móviles para ver el código y el QR.",
    ouIrGrupo: "O entrar a votación en grupo con código",
    irParearTv: "Conectar a una TV",
    codInvalido: "Escribe los 6 números mostrados en la TV.",
    codExpirado: "Código no encontrado o vencido. Pide uno nuevo en la TV.",
    muitasTentativas: "Demasiados intentos. Espera unos minutos.",
    erroServidor: "No se pudo conectar con la TV ahora. Inténtalo de nuevo.",
    confirmandoTitulo: "Confirmando en la TV…",
    confirmandoSub: "Confirma esta conexión en la pantalla de la TV para continuar.",
    recusadoTv: "La TV rechazó la conexión.",
    revogado: "Este dispositivo se desconectó de la TV.",
    tvDesconectadaNome: "{n} desconectó este teléfono.",
    statusConectado: "Conectado",
    controleTv: "Ahora controlas {n}.",
    trocaNaoSalva: "No se pudo guardar el cambio. La TV anterior sigue conectada.",
    statusReconectando: "Reconectando…",
    statusPendente: "Esperando a la TV",
    statusPausado: "Control en pausa",
    statusOffline: "Sin conexión",
    statusOutraAba: "Abierto en otra pestaña",
    tvDesconectadaTitulo: "TV desconectada",
    tvDesconectadaSub: "Cuando la TV abra Nuvio, el control aparecerá aquí.",
    offlineTitulo: "Conexión interrumpida",
    offlineSub: "Al reconectar, volverás a lo que esté en la TV.",
    tentarAgora: "Intentar ahora",
    outraAbaTitulo: "Abierto en otra pestaña",
    outraAbaSub: "El control está activo en otra pestaña de este dispositivo.",
    reconectarAqui: "Usar esta pestaña",
    pinTitulo: "Pantalla de PIN",
    pinSub: "Por seguridad, el PIN se ingresa solo con el control de la TV.",
    infantilTitulo: "Perfil Infantil",
    infantilSub: "El control y la búsqueda están en pausa. Tu diario sigue disponible en este teléfono.",
    abrirDiario: "Abrir mi diario", diarioPessoal: "Tu diario",
    diarioParear: "Vuelve a vincular el teléfono desde un perfil adulto para abrir tu diario.", diarioVazio: "Tu diario está vacío. Importa tu historial o valora un título en tu perfil.",
    diarioErro: "No se pudo cargar tu diario.", diarioLendo: "Abriendo tu diario…",
    escolhaTitulo: "Elegir perfil",
    escolhaSub: "Elige un perfil en la TV para continuar.",
    pausadoPerfilTitulo: "Control en pausa",
    pausadoPerfilSub: "Otro perfil está usando la TV ahora.",
    buscarTitulo: "Buscar en la TV",
    buscarPlaceholder: "Títulos, personas",
    buscarDica: "Lo que escribas aparece en la TV.",
    outroDigitando: "{n} está escribiendo en la TV.",
    assumirTeclado: "Tomar teclado",
    buscasRapidas: "Búsquedas rápidas",
    popularesNaTv: "Populares en la TV",
    naTvAgora: "En la TV ahora",
    pausar: "Pausar",
    continuar: "Continuar",
    voltar10: "−10 s",
    avancar10: "+10 s",
    legendas: "Subtítulos",
    audio: "Audio",
    desligadas: "Desactivados",
    original: "Original",
    travaAtiva: "Sin adelantarse",
    assistirNaTv: "Ver en la TV",
    salvar: "Guardar",
    salvo: "✓ Guardado",
    assistirJuntos: "Ver Juntos",
    salaAberta: "Sala abierta en la TV",
    salaSub: "Entra directo desde tu teléfono para chatear y acompañar.",
    salaMembros: "{a} de {b} en la sala",
    entrarSala: "Entrar a la Sala",
    abrindoSala: "Abriendo sala…",
    homeTitulo: "Todo listo",
    homeSub: "Cuando abras una búsqueda, un video o una sala en la TV, los controles aparecerán aquí.",
    abrirBusca: "Abrir búsqueda en la TV",
    tvChamando: "La TV te está llamando.",
    votacaoLocal: "En la misma red Wi-Fi, escribe la dirección y el código de la TV o escanea el QR para votar.",
    fecharAviso: "Entendido",
    ativarAvisos: "Activar avisos",
    ativandoAvisos: "Activando…",
    avisosAtivos: "Avisos activados ✓",
    avisosBloqueados: "Avisos bloqueados. Permite Nuvio en los ajustes de notificaciones del móvil.",
    avisosIosDica: "Añádelo a la pantalla de inicio para recibir avisos.",
    avisosErro: "No se pudieron activar los avisos ahora.",
    avisosFora: "Avisos no disponibles ahora",
    verComoInstalar: "Ver cómo añadir",
    ajustarAvisos: "Ajustar avisos",
    avTitulo: "Avisos en este móvil",
    avTexto: "La TV pide un texto o el control",
    avConvites: "Invitaciones para ver juntos",
    avVotacao: "Votación en grupo",
    avResenha: "Reseña después de la película (hasta una al día)",
    avDetalhes: "Mostrar título y perfil en la pantalla bloqueada",
    avSilencio: "Horario de silencio",
    avDas: "De",
    avAs: "a",
    avTestar: "Enviar un aviso de prueba",
    avTesteOk: "Aviso enviado. Aparecerá en unos instantes.",
    avDesligar: "Desactivar avisos",
    avFalhou: "No se pudo guardar. Inténtalo de nuevo.",
    pronto: "Listo",
    instalarApp: "Añadir a la pantalla de inicio",
    editorLocal: "En la misma red Wi-Fi, escribe la dirección que aparece en la TV para editar los canales.",
    recGeracao: "La TV cambió de pantalla. Inténtalo de nuevo.",
    recFoco: "Otro móvil está escribiendo en la TV.",
    recRapido: "Demasiados toques seguidos. Espera un momento.",
    recPerfil: "La TV está en otro perfil.",
    instTitulo: "Nuvio en tu pantalla de inicio",
    instSub: "Así la TV puede llamar a este móvil. Después, ábrelo desde el icono nuevo.",
    instIos: ["Toca Compartir (o ··· y Compartir)", "Elige Añadir a pantalla de inicio", "Toca Añadir"],
    instAndroid: ["Abre el menú del navegador", "Toca Instalar aplicación o Añadir a pantalla de inicio"],
    instDentroTitulo: "Ábrelo en el navegador",
    instDentroSub: "Esta app no permite instalar. Copia el enlace y ábrelo en Safari o Chrome.",
    instBtn: "Instalar",
    instCopiar: "Copiar enlace",
    instCopiado: "Enlace copiado",
    agoraNao: "Ahora no",
    desconectarTv: "Desconectar esta TV",
    cancelar: "Cancelar",
    substituirTitle: "¿Conectar a otra TV?",
    substituirSub: "Este teléfono ya está conectado a {n}. ¿Añadir la TV del código {c}? La TV actual seguirá guardada.",
    usarNovoCodigo: "Conectar con nuevo código",
    voltarTvAtual: "Volver a la TV actual",

    // Modulo Grupo
    grupoEyebrow: "Elegir en grupo",
    grupoEntrarTitulo: "Votar en grupo",
    grupoEntrarSub: "Escribe el código de 6 dígitos de la TV para votar con tus amigos.",
    grupoCodLabel: "Código de la ronda",
    grupoVisibilidade: "Al final, el grupo ve quién apoyó cada título.",
    grupoSeuNome: "Tu nombre",
    grupoEntrarBtn: "Entrar a votar",
    grupoEntrando: "Entrando…",
    grupoCodInvalido: "Escribe los 6 números de la ronda mostrados en la TV.",
    grupoNaoEncontrado: "Ronda no encontrada o terminada.",
    grupoCheio: "Esta ronda está llena. Pide otra votación en la TV.",
    grupoErroEntrar: "No se pudo entrar a la ronda ahora.",
    grupoEspelhoAtivo: "Votación activa en la TV",
    grupoEntrarDaTv: "Votar en esta ronda ({c})",
    grupoMontandoTitulo: "Preparando la ronda",
    grupoMontandoSub: "Espera a que la TV ajuste los filtros y abra la votación.",
    grupoPilhaVazia: "Ningún título coincide con los filtros elegidos en la TV.",
    grupoTitulosPilha: "{n} títulos en la ronda",
    grupoParticipantes: "Participantes",
    grupoSugerirLabel: "Sugerir un título",
    grupoSugerirPh: "Nombre de la película o serie",
    grupoSugerirBtn: "Sugerir",
    grupoVoceTopa: "¿Te apuntas?",
    grupoCartaDe: "Carta {a} de {b}",
    grupoPasso: "Paso",
    grupoSuper: "★ Supervoto",
    grupoTopo: "Me apunto",
    grupoDesfazer: "Deshacer",
    grupoSuperDica: "1 supervoto por ronda (vale 2 puntos).",
    grupoSuperUsado: "Ya usaste tu supervoto en esta ronda.",
    grupoSuperRecusado: "Ya usaste tu supervoto en esta ronda.",
    grupoVotosEnviados: "¡Tus votos fueron enviados!",
    grupoAguardandoOutros: "Cuando todos terminen, el grupo verá quién apoyó cada título.",
    grupoProgressoGrupo: "Progreso del grupo",
    grupoCartasResp: "{a}/{b} cartas",
    grupoEmpateTitulo: "¡Empate!",
    grupoEmpateSub: "Elige tu favorito para decidir o sigue el sorteo en la TV.",
    grupoEscolherEste: "Votar por este",
    grupoVotadoEmpate: "Tu voto de desempate fue guardado.",
    grupoMatchTitulo: "¡Hay match!",
    grupoMatchSub: "Elección del grupo",
    grupoNinguemTopou: "Nadie coincidió hoy.",
    grupoNinguemSub: "Espera una nueva ronda en la TV.",
    grupoVotoSuper: "Supervoto",
    grupoVotoTopo: "Me apunto",
    grupoAlternativas: "También estuvieron cerca",
    grupoPontos: "{n} pts",
    grupoAbrirTv: "Ver juntos ahora en la TV",
    grupoAbrindoTv: "Abriendo en la TV…",
    grupoSalaPronta: "Sala lista para ver",
    grupoEncerrado: "Esta ronda terminó.",
    grupoSairRodada: "Salir de la ronda",

    // Modulo Reseña
    resenhaEyebrow: "Mi Diario",
    resenhaTitulo: "Escribir reseña",
    resenhaPrecisaTv: "Conecta el teléfono a una TV para guardar y mostrar reseñas.",
    resenhaSemTitulo: "Abre una película o serie en la TV para reseñar aquí.",
    resenhaTituloLabel: "Título",
    resenhaNotaLabel: "Tu nota",
    resenhaSemNota: "Sin nota",
    resenhaAmei: "♥ Me encantó",
    resenhaOQueMarcou: "¿Qué te marcó?",
    resenhaTextoLabel: "Tu reseña",
    resenhaPlaceholder: "¿Qué se quedó contigo?",
    resenhaSpoiler: "Contiene spoilers",
    resenhaVeilAviso: "Velo de spoiler activo en la TV",
    resenhaVisibilidade: "Quién puede leer",
    resenhaAmigos: "Amigos mutuos",
    resenhaSoEu: "Solo yo",
    resenhaTraktOk: "Listo para Trakt · {n} palabras.",
    resenhaTraktPassou: "Supera 200 palabras ({n}). Trakt acepta hasta 200 palabras aquí.",
    resenhaTraktCurto: "Para llevar a Trakt, usa hasta 200 palabras ({n} ahora).",
    resenhaSalvar: "Guardar en Diario",
    resenhaSalvando: "Guardando…",
    resenhaSalva: "Guardada en Diario ✓",
    resenhaErro: "No se pudo guardar la reseña ahora.",
    resenhaLevarLb: "Llevar a Letterboxd",
    resenhaLbDica: "Copia tu reseña y pégala en la página de la película en Letterboxd.",
    resenhaCopiar: "Copiar reseña",
    resenhaCopiada: "Reseña copiada.",
    resenhaCopiarFalhou: "Selecciona el texto arriba y cópialo manualmente.",
    resenhaAbrirLb: "Abrir película en Letterboxd ↗",
    tags: ["Visual", "Banda sonora", "Actuaciones", "Guion", "Final", "Ritmo lento",
      "Lloré", "Reí mucho", "De miedo", "Quiero volver a ver", "Sobrevalorada", "Subestimada"],

    // Modulo Letterboxd
    lbEyebrow: "Mi Diario",
    lbTitulo: "Letterboxd",
    lbPrecisaTv: "Conecta el teléfono a una TV para importar, exportar o enlazar reseñas.",
    lbResumo: "{n} títulos en tu Diario",
    lbTrazerTitulo: "Traer mi diario",
    lbTrazerDesc: "Elige tu paquete .zip o los archivos diary.csv, ratings.csv y reviews.csv. La lectura ocurre en este teléfono.",
    lbEscolherArqs: "Elegir archivos",
    lbLendo: "Leyendo archivos…",
    lbPrevia: "{n} registros listos para importar.",
    lbNenhumReg: "No se encontraron registros. Revisa los archivos elegidos.",
    lbErroLer: "No se pudo leer este archivo. Elige el paquete .zip o los archivos del diario.",
    lbZipSemSuporte: "Este navegador no pudo abrir el .zip. Extrae y envía los archivos .csv.",
    lbLigarCofreCheck: "Guardar mi diario sincronizado en esta cuenta",
    lbCofreObrigatorio: "Marca la confirmación de arriba para guardar los registros en tu cuenta.",
    lbConfirmarImport: "Confirmar {n} registros",
    lbImportando: "Importando…",
    lbImportOk: "¡Listo! {c} enlazados al catálogo y {p} pendientes de título.",
    lbImportErro: "No se pudo importar ahora. Inténtalo de nuevo.",
    lbLevarTitulo: "Llevar mi diario",
    lbLevarDesc: "Descarga tu historial en el formato oficial de Letterboxd.",
    lbBaixarCsv: "Descargar archivo del diario",
    lbBaixandoCsv: "Preparando archivo…",
    lbCsvPronto: "Descarga iniciada.",
    lbCsvErro: "No se pudo descargar el diario ahora.",
    lbLigarTitulo: "Enlazar una reseña",
    lbUrlLabel: "Enlace de la reseña publicada",
    lbUrlPh: "https://letterboxd.com/usuario/film/pelicula/",
    lbUrlValida: "Enlace válido de Letterboxd ✓",
    lbUrlInvalida: "Usa un enlace oficial de reseña (letterboxd.com/usuario/film/… o boxd.it/…).",
    lbSalvarLink: "Guardar enlace en TV",
    lbLinkSalvo: "Reseña enlazada a la TV ✓",
    lbLinkErro: "No se pudo guardar el enlace ahora.",
  },
};

const ICONES_SVG = {
  search: "M16 16l5 5 M18 10a8 8 0 1 1-16 0 8 8 0 0 1 16 0",
  lock: "M5 10h14v10H5z M8 10V7a4 4 0 0 1 8 0v3",
  tv: "M2 4h20v13H2z M8 21h8 M12 17v4",
  people: "M3 20v-2a5 5 0 0 1 10 0v2 M11 7a3 3 0 1 1-6 0 3 3 0 0 1 6 0 M16 5a3 3 0 0 1 0 6 M17 14a4 4 0 0 1 4 4v2",
  play: "m7 4 13 8-13 8z",
  pause: "M8 5v14 M16 5v14",
  bell: "M4 17h16l-2-3V9a6 6 0 0 0-12 0v5z M10 20h4",
  wifi: "M2 8q10-9 20 0 M5 12q7-6 14 0 M9 16q3-3 6 0 M12 20h.01",
  phone: "M7 3h10v18H7z M11 17.8h2",
  star: "m12 3 2.8 5.7 6.2.9-4.5 4.4 1.1 6.2L12 17.3 6.4 20.2l1.1-6.2L3 9.6l6.2-.9z",
  book: "M4 5a2 2 0 0 1 2-2h13v18H6a2 2 0 0 1-2-2z M8 7h8 M8 11h6",
};


export function manifestCompanion(base = "/c") {
  return JSON.stringify(
    {
      id: base,
      name: "Nuvio Companion",
      short_name: "Nuvio",
      description: "Controle a busca, reprodução, votação em grupo, resenhas e salas da sua TV Nuvio.",
      start_url: base,
      shortcuts: [["Agora", "agora"], ["Buscar", "buscar"], ["Juntos", "juntos"], ["Diário", "diario"]]
        .map(([name, aba]) => ({ name, url: base + "#atalho=" + aba,
          icons: [{ src: "/c/atalho-" + aba + ".png", sizes: "96x96", type: "image/png" }] })),
      share_target: {
        action: base + "/receber", method: "POST", enctype: "application/x-www-form-urlencoded",
        params: { title: "titulo", text: "texto", url: "url" },
      },
      scope: "/",   // /g (votacao) e /j (sala) abrem dentro do app
      display: "standalone",
      background_color: "#0d0d0d",
      theme_color: "#141518",
      icons: [
        { src: "/c/icone-192.png", sizes: "192x192", type: "image/png" },
        { src: "/c/icone-512.png", sizes: "512x512", type: "image/png" },
        { src: "/c/icone-512-m.png", sizes: "512x512", type: "image/png", purpose: "maskable" },
        { src: "/c/icone-512-mono.png", sizes: "512x512", type: "image/png", purpose: "monochrome" },
      ],
    },
    null,
    2
  );
}

// No app instalado, o próprio celular trata o POST. A mesma função atende a primeira
// abertura sem controle do SW. O fragmento não vai na requisição GET nem na cache.
async function receberFilme(req) {
  const u = new URL(req.url);
  u.pathname = u.pathname.replace(/\/receber$/, "");
  u.search = "";
  let dados = [];
  if (Number(req.headers.get("content-length")) <= 32768 && /^application\/x-www-form-urlencoded\b/i.test(req.headers.get("content-type"))) {
    const form = new URLSearchParams(await req.text());
    dados = ["url", "texto", "titulo"].map((k) => (form.get(k) || "").slice(0, 2048).replace(/(https?:\/\/[^\s?#]+)[?#]\S*/gi, "$1"));
  }
  u.hash = "filme=" + encodeURIComponent(JSON.stringify(dados));
  return Response.redirect(u.href, 303);
}

// Service Worker do Nuvio Companion (/c/sw.js).
// Regra obrigatoria Safari iOS: TODO evento "push" chama event.waitUntil(self.registration.showNotification(...)).
export function swCompanion() {
  return `"use strict";
const PADRAO_MSG = {
  pt: { titulo: "Nuvio", texto: "A TV pede um texto. Toque para digitar.", busca: "A TV está chamando para buscar.", central: "A TV está chamando você.", sala: "Convite para assistir juntos na TV.", trava: "Aviso de série na TV.", grupo: "Convite para votar no que assistir em grupo.", resenha: "Escreva sua resenha pelo celular.", diario: "Seu diário está pronto para sincronizar." },
  en: { titulo: "Nuvio", texto: "Your TV needs some text. Tap to type.", busca: "Your TV is calling to search.", central: "Your TV is calling you.", sala: "Invite to watch together on TV.", trava: "Series notice on TV.", grupo: "Invite to vote on what to watch together.", resenha: "Write your review from your phone.", diario: "Your diary is ready to sync." },
  es: { titulo: "Nuvio", texto: "La TV pide un texto. Toca para escribir.", busca: "La TV te llama para buscar.", central: "La TV te está llamando.", sala: "Invitación para ver juntos en la TV.", trava: "Aviso de serie en la TV.", grupo: "Invitación para votar qué ver en grupo.", resenha: "Escribe tu reseña desde tu teléfono.", diario: "Tu diario está listo para sincronizar." }
};

function textosSw() {
  const lang = ((self.navigator && self.navigator.language) || "en").slice(0, 2).toLowerCase();
  return PADRAO_MSG[lang] || PADRAO_MSG.en;
}

const ESTATICOS = ["/c/f/noite.webp", "/c/icone-192.png", "/c/f/inter.woff2", "/c/f/ph.woff2", "/c/f/phf.woff2"];
self.addEventListener("install", (event) => {
  self.skipWaiting();
  event.waitUntil(caches.open("nuvio-casca").then((c) =>
    Promise.all(["/c", ...ESTATICOS].map((url) => c.add(url).catch(() => {})))).catch(() => {}));
});

// Sem rede, só a página sem código e recursos públicos conhecidos ficam disponíveis.
const receber = ${receberFilme.toString()};
self.addEventListener("fetch", (event) => {
  const u = new URL(event.request.url);
  if (event.request.method === "POST" && u.origin === self.location.origin && (u.pathname === "/c/receber" || u.pathname === "/c/novo/receber")) {
    event.respondWith(receber(event.request));
    return;
  }
  if (event.request.method !== "GET" || u.origin !== self.location.origin) return;
  if (!u.search && ESTATICOS.includes(u.pathname)) {
    event.respondWith(fetch(event.request).catch(async () =>
      (await (await caches.open("nuvio-casca")).match(u.pathname)) || Response.error()));
    return;
  }
  if (event.request.mode !== "navigate") return;
  event.respondWith(fetch(event.request).then((resp) => {
    if (resp.ok && (u.pathname === "/c" || u.pathname === "/c/novo") && !u.search) {
      const copia = resp.clone();
      event.waitUntil(caches.open("nuvio-casca").then((c) => c.put(u.pathname, copia)).catch(() => {}));
    }
    return resp;
  }).catch(async () => {
    const c = await caches.open("nuvio-casca");
    return (await c.match(u.pathname)) || (await c.match("/c")) || Response.error();
  }));
});

// O navegador trocou a assinatura: refaz e avisa o servidor, sem esperar o app abrir.
const b64u = (b) => btoa(String.fromCharCode(...new Uint8Array(b))).split("+").join("-").split("/").join("_").split("=").join("");
self.addEventListener("pushsubscriptionchange", (event) => {
  event.waitUntil((async () => {
    const r = await (await caches.open("nuvio-prefs")).match("/c/pref/cred");
    if (!r) return;
    const dados = await r.json();
    const todas = Array.isArray(dados.credenciais) ? dados.credenciais
      : (dados.tvId && dados.celId && dados.celSegredo ? [dados] : []);
    const permitidas = Array.isArray(dados.push) ? new Set(dados.push) : null;
    const credenciais = todas.filter((c) => c && typeof c.tvId === "string" && c.tvId.length <= 128 &&
      typeof c.celId === "string" && c.celId.length <= 128 &&
      typeof c.celSegredo === "string" && c.celSegredo.length > 0 && c.celSegredo.length <= 256 &&
      (!permitidas || permitidas.has(c.tvId)));
    if (!credenciais.length) return;
    const sub = event.newSubscription || await self.registration.pushManager.subscribe({ userVisibleOnly: true, applicationServerKey: dados.chave });
    const p256dh = b64u(sub.getKey("p256dh")), auth = b64u(sub.getKey("auth"));
    await Promise.all(credenciais.map((cred) => fetch(dados.api + "/v1/companion/push/assinar", {
      method: "POST",
      headers: { "content-type": "application/json" },
      body: JSON.stringify({ ...cred, endpoint: sub.endpoint, p256dh, auth }),
    }).catch(() => {})));
  })().catch(() => {}));
});

self.addEventListener("activate", (event) => {
  event.waitUntil(self.clients.claim());
});

// Titulo e perfil so aparecem se a pessoa ligou a opcao neste celular.
async function querDetalhes() {
  try { return !!(await (await caches.open("nuvio-prefs")).match("/c/pref/detalhes")); } catch { return false; }
}

async function avisar(event) {
  const T = textosSw();
  let dados = {};
  if (event.data) {
    try { dados = event.data.json() || {}; }
    catch {
      try { dados = { body: event.data.text() }; } catch { dados = {}; }
    }
  }
  if (dados.detalhe && typeof dados.detalhe === "object" && await querDetalhes()) dados = { ...dados, ...dados.detalhe };
  const titulo = typeof dados.title === "string" && dados.title ? dados.title
    : (typeof dados.titulo === "string" && dados.titulo ? dados.titulo
      : (typeof dados.nomeTv === "string" && dados.nomeTv ? dados.nomeTv : T.titulo));
  let corpo = typeof dados.body === "string" && dados.body ? dados.body : "";
  if (!corpo) {
    if (dados.motivo === "chamar_busca") corpo = T.busca;
    else if (dados.motivo === "chamar_texto") corpo = T.texto;
    else if (dados.motivo === "convite_sala") corpo = T.sala;
    else if (dados.motivo === "convite_trava") corpo = T.trava;
    else if (dados.motivo === "convite_grupo") corpo = T.grupo;
    else if (dados.motivo === "chamar_resenha") corpo = T.resenha;
    else if (dados.motivo === "chamar_diario") corpo = T.diario;
    else corpo = T.central;
  }
  const url = typeof dados.url === "string" && (dados.url.startsWith("/c") || dados.url.startsWith("/g")) ? dados.url : "/c";
  const tvId = typeof dados.tvId === "string" && /^[A-Za-z0-9_-]{1,128}$/.test(dados.tvId) ? dados.tvId : "";
  const tag = typeof dados.tag === "string" && dados.tag ? dados.tag : "nuvio-companion";
  return self.registration.showNotification(titulo, {
    body: corpo,
    icon: "/c/icone-192.png",
    tag,
    renotify: true,
    data: { url, motivo: typeof dados.motivo === "string" ? dados.motivo : null, tvId },
  });
}

self.addEventListener("push", (event) => {
  event.waitUntil(avisar(event));
});

self.addEventListener("notificationclick", (event) => {
  event.notification.close();
  const dados = (event.notification && event.notification.data) || {};
  const raw = dados.url;
  const base = typeof raw === "string" && (raw.startsWith("/c") || raw.startsWith("/g")) ? raw : "/c";
  const tvId = typeof dados.tvId === "string" && /^[A-Za-z0-9_-]{1,128}$/.test(dados.tvId) ? dados.tvId : "";
  let alvo = base;
  if (tvId) {
    const u = new URL(base, (self.location && self.location.origin) || "https://juntos.test");
    u.searchParams.set("tv", tvId);
    alvo = u.pathname + u.search + u.hash;
  }
  event.waitUntil(
    self.clients.matchAll({ type: "window", includeUncontrolled: true }).then((lista) => {
      for (const c of lista) {
        try {
          const u = new URL(c.url);
          if ((u.pathname.startsWith("/c") || u.pathname.startsWith("/g")) && "focus" in c) {
            if (base === "/c#votacao") c.postMessage({ t: "votacao_local", tvId });
            else if (dados.motivo)
              c.postMessage({ t: "chamado", motivo: dados.motivo, tvId });
            return c.focus();
          }
        } catch {}
      }
      if (self.clients.openWindow) return self.clients.openWindow(alvo);
    })
  );
});
`;
}

export function paginaCompanion({ codigo = "", apiBase = "", modo = "controle", novo = true, base = "/c", publicaNuvio = "", nonce = "" } = {}) {
  const codLimpo = String(codigo || "").replace(/\D/g, "").slice(0, 6);
  const apiLimpa = String(apiBase || "").replace(/\/+$/, "");
  const modoInicial = modo === "grupo" ? "grupo" : "controle";

  return `<!doctype html>
<html lang="pt">
<head>
<meta charset="utf-8">
<meta name="viewport" content="width=device-width,initial-scale=1,viewport-fit=cover">
<meta name="referrer" content="no-referrer">
<meta name="robots" content="noindex">
<meta name="theme-color" content="#141518">
<meta name="apple-mobile-web-app-capable" content="yes">
<meta name="apple-mobile-web-app-status-bar-style" content="black-translucent">
<link rel="manifest" href="${base}/manifest.webmanifest">
<link rel="icon" href="/c/icone-32.png" type="image/png">
<link rel="apple-touch-icon" href="/c/icone-180.png">
<meta name="apple-mobile-web-app-title" content="Nuvio">
<title>Nuvio Companion</title>
<style>${novo ? CSS_NOVO : `
:root{
  --ink:#f3f2ef;--sub:#b8b9b9;--focus:#ffd06c;--acento:#ffd06c;--acento-tinta:#241b0c;--acento-fraco:#ffd06c2e;--surface:rgba(14,15,18,.91);
  --bg:#0d0d0d;--card:#141518;--ok:#89d6ab;--warn:#f2debc;--err:#f29b9b;
}
*{box-sizing:border-box;-webkit-tap-highlight-color:transparent}
html,body{margin:0;padding:0;background:var(--bg);color:var(--ink);color-scheme:dark;
  font-family:Inter,-apple-system,BlinkMacSystemFont,"Segoe UI",Roboto,sans-serif}
body{min-height:100dvh;display:flex;justify-content:center;
  padding:max(8px,env(safe-area-inset-top)) 10px max(12px,env(safe-area-inset-bottom))}
main{width:100%;max-width:420px;display:flex;flex-direction:column}
.phone{position:relative;flex:1;min-height:calc(100dvh - 24px);display:flex;flex-direction:column;
  overflow:hidden;border-radius:26px;background:var(--card);
  background-image:radial-gradient(ellipse at 10% 0,#292920,transparent 46%);
  box-shadow:inset 0 0 0 1px #ffffff16,0 12px 32px #0008;font-size:14px}
header{display:flex;gap:10px;align-items:center;justify-content:space-between;
  padding:15px 18px 12px;border-bottom:1px solid #ffffff12}
.place{display:flex;align-items:center;gap:7px;font-size:15px;font-weight:650;letter-spacing:-.02em}
.connection{display:flex;align-items:center;gap:6px;color:#bac3bc;margin-top:3px;font-size:11.5px}
.dot{display:inline-block;width:7px;height:7px;border-radius:50%;background:var(--ok);flex:none}
.dot.warn{background:#ffd06c}
.dot.off{background:#6d6e72}
.avatar{display:grid;place-items:center;width:32px;height:32px;border-radius:50%;
  background:#594936;color:#ffdcac;font-weight:650;flex:none}
.tabs{display:grid;grid-template-columns:repeat(4,minmax(0,1fr));gap:5px;padding:10px 14px;
  border-bottom:1px solid #ffffff12;background:#111215}
.tabs button{min-height:36px;padding:6px 4px;border-radius:10px;font-size:12px;font-weight:650;
  background:#1f2024;color:#c9c8c4;border:0;box-shadow:inset 0 0 0 1px #ffffff14;
  white-space:nowrap;overflow:hidden;text-overflow:ellipsis}
.tabs button[aria-pressed="true"]{background:var(--acento);color:var(--acento-tinta);box-shadow:none}
.phone-body{flex:1;display:flex;flex-direction:column;gap:15px;padding:18px 17px 18px}
.ey{font-size:10px;text-transform:uppercase;font-weight:650;letter-spacing:.09em;color:var(--sub)}
.mut{color:var(--sub);line-height:1.48}
.stack{display:grid;gap:10px}
.row{display:flex;align-items:center;gap:8px;flex-wrap:wrap}
.between{justify-content:space-between}
h1,h2,h3,p,figure{margin:0}
h2{font-size:clamp(21px,5vw,27px);font-weight:650;letter-spacing:-.04em;line-height:1.12}
h3{font-size:15px;font-weight:650;letter-spacing:-.02em}
p{font-size:13px;color:#babbb8;line-height:1.46}
button,input,select,textarea{font:inherit}
button,select{cursor:pointer}
button{touch-action:manipulation;color:inherit;border:0;background:#27282a;border-radius:999px;
  padding:.6em 1em;font-weight:600;line-height:1.2;min-height:40px;transition:transform .1s ease,background .12s ease}
button:hover:not(:disabled){background:#37383c}
button:active:not(:disabled){transform:translateY(1px)}
button.primary{background:var(--acento);color:var(--acento-tinta);min-height:44px}
button.primary:hover:not(:disabled){background:var(--acento);filter:brightness(1.08)}
button.ghost{background:transparent;box-shadow:inset 0 0 0 1px #ffffff24;color:#d8d7d3}
button.textbtn{background:transparent;color:var(--focus);padding:.35em .2em;min-height:34px;border-radius:8px;justify-self:start}
button.danger{background:#2c1d1e;color:#f3b4b4;box-shadow:inset 0 0 0 1px #ffffff16}
button[aria-pressed="true"]:not(.tab-btn){background:var(--acento-fraco);color:var(--focus);box-shadow:inset 0 0 0 1px var(--acento)}
button:disabled,input:disabled,textarea:disabled,select:disabled{cursor:default;opacity:.52}
button:focus-visible,input:focus-visible,select:focus-visible,textarea:focus-visible,a:focus-visible{outline:2px solid var(--focus);outline-offset:2px}
select{color:inherit;border:0;background:#27282a;border-radius:12px;padding:.55em .9em;font-weight:600;min-height:38px;max-width:100%}
.icon{width:1.22em;height:1.22em;vertical-align:-.22em;fill:none;stroke:currentColor;
  stroke-width:1.75;stroke-linecap:round;stroke-linejoin:round;flex:none}
button .icon{pointer-events:none}
.field{display:flex;align-items:center;gap:8px;padding:0 13px;border-radius:12px;
  background:#252628;box-shadow:inset 0 0 0 1px #ffffff27}
.field:focus-within{box-shadow:inset 0 0 0 2px #e7c47f}
.field input,.field textarea{width:100%;min-width:0;font-size:16px;color:#f7f5f1;border:0;padding:12px 0;background:transparent;outline:0}
.field textarea{min-height:84px;resize:vertical;font-size:14px;line-height:1.45}
.field input:focus-visible,.field textarea:focus-visible{outline:0}
.code-input{font-size:26px!important;font-weight:680;letter-spacing:.18em;text-align:center;font-variant-numeric:tabular-nums}
.suggest{display:flex;gap:6px;flex-wrap:wrap}
.suggest button,.chips button{font-size:12.5px;min-height:34px;padding:.45em .8em}
.chips{display:flex;gap:6px;flex-wrap:wrap}
.notice{border-radius:12px;background:#332e23;padding:12px;display:grid;gap:8px}
.notice button{justify-self:start}
.notice p{color:var(--warn)}
.call-banner{border-radius:14px;background:var(--acento-fraco);
  box-shadow:inset 0 0 0 1px var(--acento-fraco);padding:12px 13px;display:flex;align-items:center;
  justify-content:space-between;gap:10px}
.call-banner b{font-size:13.5px;color:var(--ink)}
.call-banner button{min-height:34px;padding:.4em .85em;font-size:12px}
.erro{color:var(--err);font-size:13px;min-height:18px}
.status-msg{color:var(--ok);font-size:12.5px;min-height:16px}
.status-msg.err{color:var(--err)}
.status-msg.warn{color:var(--warn)}
.security{width:46px;height:46px;border-radius:14px;display:grid;place-items:center;background:#2c2d2e;font-size:21px}
.hero,.artcard{min-height:166px;border-radius:14px;display:flex;flex-direction:column;justify-content:flex-end;
  align-items:flex-start;gap:4px;padding:14px;
  background-image:linear-gradient(0deg,#090b0dea 0%,#090b0d44 95%),radial-gradient(circle at 75% 20%,#3d3221,#16171a);
  background-size:cover;background-position:center;box-shadow:inset 0 0 0 1px #ffffff16}
.artcard{min-height:212px}
.hero h2,.artcard h2{font-size:25px}
.hero p,.artcard p{color:#f1f0eb}
.transport{display:grid;grid-template-columns:1fr auto 1fr;gap:7px}
.transport button{font-size:13px;padding:.6em .8em}
.votes{display:grid;grid-template-columns:1fr 1.25fr 1fr;gap:7px}
.votes button{font-size:13px;padding:.65em .5em;min-height:44px}
.line{display:flex;justify-content:space-between;gap:8px;align-items:center;font-size:13px}
.progress{margin:5px 0;height:5px;background:#ffffff24;border-radius:5px;overflow:hidden}
.progress i{display:block;background:var(--focus);height:5px;transition:width .25s linear}
.time{font-variant-numeric:tabular-nums;color:#babbb8;font-size:11px}
.mini-posters{display:grid;grid-template-columns:repeat(3,minmax(0,1fr));gap:8px}
.mini-posters figure{min-width:0}
.cover{width:100%;aspect-ratio:2/3;display:grid;place-items:center;text-align:center;padding:6px;
  border-radius:6px;background:linear-gradient(155deg,#2a2b30,#18191d);color:#d7d6d1;font-size:11px;font-weight:600;
  background-size:cover;background-position:center;box-shadow:inset 0 0 0 1px #ffffff14}
.mini-posters figcaption{font-size:11px;text-overflow:ellipsis;overflow:hidden;white-space:nowrap;margin-top:4px;color:#c8c8c4}
.room-card,.panel{border-radius:14px;background:#1d1e22;box-shadow:inset 0 0 0 1px #ffffff1c;padding:14px;display:grid;gap:10px}
.section-sep{border-top:1px solid #ffffff14;padding-top:13px;display:grid;gap:10px}
.edit-title{display:grid;grid-template-columns:46px minmax(0,1fr);gap:11px;align-items:center}
.stars-wrap{display:grid;gap:6px}
.stars{position:relative;width:max-content;color:#57524c;letter-spacing:2px;font-size:24px;line-height:1.1}
.stars span{position:absolute;inset:0 auto 0 0;overflow:hidden;color:#ffd06c}
input[type="range"]{width:100%;accent-color:var(--focus);margin:0;min-height:28px}
.check{display:flex;align-items:center;gap:8px;font-size:13px;color:var(--ink);cursor:pointer;min-height:34px}
.check input{width:17px;height:17px;accent-color:var(--focus);flex:none}
.file-btn{position:relative;display:inline-flex;align-items:center;justify-content:center;
  min-height:42px;padding:.6em 1em;border-radius:999px;background:#27282a;font-weight:600;
  box-shadow:inset 0 0 0 1px #ffffff24;cursor:pointer;overflow:hidden}
.file-btn input{position:absolute;inset:0;opacity:0;cursor:pointer}
.action-link{display:inline-flex;align-items:center;justify-content:center;min-height:40px;
  padding:.55em 1em;border-radius:999px;background:#27282a;color:var(--ink);text-decoration:none;
  font-weight:600;box-shadow:inset 0 0 0 1px #ffffff24}
.runner-row{display:flex;align-items:center;justify-content:space-between;gap:8px;padding:8px 10px;
  border-radius:10px;background:#24252a;font-size:13px}
.footer-actions{margin-top:auto;padding-top:12px;border-top:1px solid #ffffff12;display:grid;gap:8px}
.push-row{display:flex;align-items:center;justify-content:space-between;gap:8px;flex-wrap:wrap}
.push-note{font-size:12px;color:var(--sub)}
.pulse{animation:pulse 1.6s ease-in-out infinite}
@keyframes pulse{0%,100%{opacity:1}50%{opacity:.45}}
@media(max-width:460px){body{padding:0}.phone{border-radius:0;min-height:100dvh;box-shadow:none}}
@media(prefers-reduced-motion:reduce){*,*::before,*::after{animation-duration:.01ms!important;transition-duration:.01ms!important}}
.folha{position:fixed;inset:0;z-index:5;display:flex;align-items:flex-end;justify-content:center;background:#000a}
.folha>div{width:100%;max-width:420px;padding:22px 18px max(18px,env(safe-area-inset-bottom));border-radius:26px 26px 0 0;background:#1d1e22;display:grid;gap:14px;text-align:center}
.folha img{width:64px;height:64px;border-radius:15px;justify-self:center}
.folha ol{margin:0;padding:0 0 0 24px;text-align:left;display:grid;gap:12px;font-size:15px;line-height:1.35}
.folha .ajustes{text-align:left;max-height:88dvh;overflow:auto}
.folha .hora{width:136px;flex:none;min-height:40px;padding:0 10px;border:0;border-radius:10px;background:#2b2c31;color:var(--ink);font:inherit;color-scheme:dark}
.ajustes .check{min-height:44px;font-size:15px}
.ajustes .check input[type=checkbox]{width:22px;height:22px}
#recado{position:fixed;left:50%;bottom:max(24px,env(safe-area-inset-bottom));z-index:6;transform:translate(-50%,20px);max-width:88vw;padding:12px 18px;
  border-radius:999px;background:#f3f2ef;color:#141518;font-size:14px;font-weight:600;text-align:center;opacity:0;pointer-events:none;transition:opacity .2s,transform .2s}
#recado.on{opacity:1;transform:translate(-50%,0)}
`}</style>
</head>
<body>
${novo ? '<div id="fone"><div id="luz" aria-hidden="true"><i></i><i></i></div><div id="app"></div><div id="recado" role="status"></div></div>'
    : '<main><article class="phone" id="app"></article></main>\n<div id="recado" role="status"></div>'}
<script${/^[0-9a-f]{32}$/.test(nonce) ? ' nonce="' + nonce + '"' : ""}>
"use strict";
const TEXTOS = ${JSON.stringify(TEXTOS)};
const ICONES = ${JSON.stringify(ICONES_SVG)};
const CODIGO_URL = ${JSON.stringify(codLimpo)};
const MODO_INICIAL = ${JSON.stringify(modoInicial)};
const API_BASE = ${JSON.stringify(apiLimpa)};
const NUVIO_PUBLICA = ${JSON.stringify(chavePublicaNuvio(publicaNuvio))};
const NUVIO_API = ${JSON.stringify(ORIGEM_NUVIO)};
const ENDERECO = ${JSON.stringify(base)};
const CHAVE_STORAGE = "nuvio_companion_v1";
const CHAVE_STORAGE_V2 = "nuvio_companion_v2";
const CHAVE_TV_ATIVA = "nuvio_companion_tv_ativa_v1";
const CHAVE_GRUPO_SESSAO = "nuvio_grupo_sessao_v1";
const MAX_TVS_LOCAIS = 20;
const LISTA_TAGS_OFICIAIS = ["visual", "soundtrack", "acting", "screenplay", "ending", "slow pace",
  "cried", "laughed a lot", "scary", "want to rewatch", "overrated", "underrated"];

const lang = (navigator.language || "en").slice(0, 2).toLowerCase();
const T = TEXTOS[lang] || TEXTOS.en;
document.documentElement.lang = TEXTOS[lang] ? lang : "en";

const $ = (id) => document.getElementById(id);
const esc = (v) => String(v ?? "").replace(/[&<>"']/g, (c) => ({ "&": "&amp;", "<": "&lt;", ">": "&gt;", '"': "&quot;", "'": "&#39;" }[c]));
const posterOk = (v) => typeof v === "string" && /^https:\\/\\/[^\\s"'()<>\\\\]+$/.test(v);
const fmt = (s, vars) => String(s).replace(/\\{(\\w+)\\}/g, (_, k) => (vars && vars[k] != null ? String(vars[k]) : ""));
const ic = (name) => '<svg class="icon" aria-hidden="true" viewBox="0 0 24 24"><path d="' + (ICONES[name] || "") + '"/></svg>';
const fmtCod = (c) => {
  const d = String(c || "").replace(/\\D/g, "").slice(0, 6);
  return d.length > 3 ? d.slice(0, 3) + " " + d.slice(3) : d;
};
const fmtEstrelas = (nota10) => {
  if (!nota10 || nota10 <= 0) return T.resenhaSemNota;
  const v = (nota10 / 2).toFixed(1);
  return (lang === "en" ? v : v.replace(".", ",")) + "★";
};
const fmtTempo = (seg) => {
  const n = Math.max(0, Math.floor(Number(seg) || 0));
  const h = Math.floor(n / 3600);
  const m = Math.floor((n % 3600) / 60);
  const s = String(n % 60).padStart(2, "0");
  return h ? h + ":" + String(m).padStart(2, "0") + ":" + s : m + ":" + s;
};
const nomePadraoCel = () => {
  const ua = navigator.userAgent || "";
  if (/iPhone/i.test(ua)) return "iPhone";
  if (/iPad/i.test(ua)) return "iPad";
  if (/Android/i.test(ua)) return "Android";
  return T.celPadrao;
};
const contarPalavras = (texto) => {
  const s = String(texto || "").trim();
  return s ? s.split(/\\s+/u).length : 0;
};
const popcount12 = (m) => {
  let x = (m || 0) & 4095, c = 0;
  while (x) { c += x & 1; x >>= 1; }
  return c;
};

// ---- Letterboxd: parsing 100% local (.csv e .zip stored/deflate) -----------
function linkReviewOk(url) {
  if (typeof url !== "string" || url.length > 200) return false;
  return /^https:\\/\\/letterboxd\\.com\\/[A-Za-z0-9_-]{1,40}\\/film\\/[a-z0-9-]{1,100}\\/(\\d{1,4}\\/)?$/i.test(url)
    || /^https:\\/\\/boxd\\.it\\/[A-Za-z0-9]{1,12}$/i.test(url);
}

function lerCsv(texto) {
  let s = String(texto ?? "");
  if (s.charCodeAt(0) === 0xfeff) s = s.slice(1);
  const linhas = [];
  let campo = "", linha = [], aspas = false, tocou = false;
  const fimCampo = () => { linha.push(campo); campo = ""; tocou = true; };
  const fimLinha = () => {
    if (!tocou && !linha.length && campo === "") return;
    linha.push(campo); linhas.push(linha);
    campo = ""; linha = []; tocou = false;
  };
  for (let i = 0; i < s.length; i++) {
    const c = s[i];
    if (aspas) {
      if (c === '"') { if (s[i + 1] === '"') { campo += '"'; i++; } else aspas = false; }
      else campo += c;
    } else if (c === '"') { aspas = true; tocou = true; }
    else if (c === ",") fimCampo();
    else if (c === "\\r") { if (s[i + 1] === "\\n") i++; fimLinha(); }
    else if (c === "\\n") fimLinha();
    else campo += c;
  }
  fimLinha();
  return linhas;
}

function lerCsvObjetos(texto) {
  const m = lerCsv(texto);
  if (!m.length) return [];
  const cab = m[0].map((c) => c.trim());
  return m.slice(1).map((l) => {
    const o = {};
    cab.forEach((k, i) => { o[k] = l[i] ?? ""; });
    return o;
  });
}

function dataValida(d) {
  const m = /^(\\d{4})-(\\d{2})-(\\d{2})$/.exec(String(d || ""));
  if (!m) return false;
  const t = new Date(Date.UTC(+m[1], +m[2] - 1, +m[3]));
  return t.getUTCFullYear() === +m[1] && t.getUTCMonth() === +m[2] - 1 && t.getUTCDate() === +m[3];
}

function linhasDoExport(partes) {
  const diary = partes?.diary || "", ratings = partes?.ratings || "", reviews = partes?.reviews || "";
  const nota10De = (r) => {
    const n = parseFloat(String(r || "").replace(",", "."));
    return (n >= 0.5 && n <= 5) ? Math.round(n * 2) : 0;
  };
  const chaveFilme = (nome, ano) => String(nome || "").trim().toLowerCase() + "|" + String(ano || "").trim();
  const saida = [], porDia = new Map(), porFilme = new Set();
  const poe = (o, data) => {
    if (!o.Name || !dataValida(data)) return null;
    const k = chaveFilme(o.Name, o.Year) + "|" + data;
    let l = porDia.get(k);
    if (!l) {
      l = { titulo: o.Name.trim(), ano: parseInt(o.Year, 10) || 0, data, nota10: 0, rever: 0, tags: "", link: "" };
      porDia.set(k, l); saida.push(l); porFilme.add(chaveFilme(o.Name, o.Year));
    }
    return l;
  };
  for (const o of lerCsvObjetos(diary)) {
    const l = poe(o, o["Watched Date"] || o.Date);
    if (!l) continue;
    l.nota10 = l.nota10 || nota10De(o.Rating);
    if (/^yes$/i.test((o.Rewatch || "").trim())) l.rever = 1;
    if (o.Tags && !l.tags) l.tags = o.Tags.trim();
  }
  for (const o of lerCsvObjetos(reviews)) {
    const l = poe(o, o["Watched Date"] || o.Date);
    if (!l) continue;
    l.nota10 = l.nota10 || nota10De(o.Rating);
    if (/^yes$/i.test((o.Rewatch || "").trim())) l.rever = 1;
    if (o.Tags && !l.tags) l.tags = o.Tags.trim();
    if (!l.link && linkReviewOk((o["Letterboxd URI"] || "").trim())) l.link = o["Letterboxd URI"].trim();
  }
  for (const o of lerCsvObjetos(ratings)) {
    const nota = nota10De(o.Rating);
    if (porFilme.has(chaveFilme(o.Name, o.Year))) {
      for (const l of saida) if (!l.nota10 && chaveFilme(l.titulo, l.ano) === chaveFilme(o.Name, o.Year)) l.nota10 = nota;
      continue;
    }
    poe(o, o.Date);
    const l = porDia.get(chaveFilme(o.Name, o.Year) + "|" + o.Date);
    if (l) l.nota10 = nota;
  }
  return saida;
}

async function inflarDeflate(dados) {
  if (typeof DecompressionStream !== "function") {
    const e = new Error("sem_suporte");
    e.codigo = "sem_suporte";
    throw e;
  }
  const ds = new DecompressionStream("deflate-raw");
  const w = ds.writable.getWriter();
  w.write(dados).catch(() => {}); w.close().catch(() => {});
  return new Uint8Array(await new Response(ds.readable).arrayBuffer());
}

async function lerZipLocal(bytes) {
  const b = bytes instanceof Uint8Array ? bytes : new Uint8Array(bytes);
  const u16 = (o) => b[o] | (b[o + 1] << 8);
  const u32 = (o) => (b[o] | (b[o + 1] << 8) | (b[o + 2] << 16) | (b[o + 3] << 24)) >>> 0;
  let eocd = -1;
  for (let i = b.length - 22; i >= Math.max(0, b.length - 22 - 65535); i--) {
    if (u32(i) === 0x06054b50) { eocd = i; break; }
  }
  if (eocd < 0) throw new Error("zip_invalido");
  const n = u16(eocd + 10);
  let p = u32(eocd + 16);
  const dec = new TextDecoder("utf-8");
  const saida = {};
  const LIMITE_CSV = 32 * 1024 * 1024;
  for (let i = 0; i < n; i++) {
    if (p + 46 > b.length || u32(p) !== 0x02014b50) throw new Error("zip_invalido");
    const metodo = u16(p + 10), comp = u32(p + 20), real = u32(p + 24);
    const nl = u16(p + 28), el = u16(p + 30), cl = u16(p + 32), lo = u32(p + 42);
    const nome = dec.decode(b.subarray(p + 46, p + 46 + nl));
    p += 46 + nl + el + cl;
    if (!/\\.csv$/i.test(nome) || nome.endsWith("/") || real > LIMITE_CSV) continue;
    if (lo + 30 > b.length || u32(lo) !== 0x04034b50) throw new Error("zip_invalido");
    const ini = lo + 30 + u16(lo + 26) + u16(lo + 28);
    if (ini + comp > b.length) throw new Error("zip_invalido");
    const cru = b.subarray(ini, ini + comp);
    let dados;
    if (metodo === 0) dados = cru;
    else if (metodo === 8) dados = await inflarDeflate(cru);
    else continue;
    saida[nome] = dec.decode(dados);
  }
  return saida;
}

// ---- Storage local: varios vinculos, uma TV ativa por aba -------------------
// A v2 guarda todas as TVs. A v1 continua sendo escrita apenas com o vinculo
// ativo para que uma aba com o app antigo ainda consiga abrir durante o rollout.
const credencialLocalValida = (c) => !!c && typeof c === "object" &&
  typeof c.tvId === "string" && c.tvId.length > 0 && c.tvId.length <= 128 &&
  typeof c.celId === "string" && c.celId.length > 0 && c.celId.length <= 128 &&
  typeof c.celSegredo === "string" && c.celSegredo.length > 0 && c.celSegredo.length <= 256;
const mesmoVinculo = (a, b) => a === b || !!(a && b && a.tvId === b.tvId && a.celId === b.celId);
const mesmoSegredo = (a, b) => mesmoVinculo(a, b) && a.celSegredo === b.celSegredo;
function copiarCredencial(c) {
  if (!credencialLocalValida(c)) return null;
  const o = {
    tvId: c.tvId, celId: c.celId, celSegredo: c.celSegredo,
    nomeTv: typeof c.nomeTv === "string" ? c.nomeTv.slice(0, 80) : "",
    nomeCel: typeof c.nomeCel === "string" ? c.nomeCel.slice(0, 80) : "",
    perfilNome: typeof c.perfilNome === "string" ? c.perfilNome.slice(0, 80) : "",
  };
  if (Number.isInteger(c.perfilDono) && c.perfilDono >= 0 && c.perfilDono <= 32) o.perfilDono = c.perfilDono;
  if (Number.isFinite(c.expira)) o.expira = c.expira;
  // So a contagem do ultimo perfil confirmado fica no celular. Os links,
  // identificadores e dados de acesso do AIOStreams ficam fora do cadastro.
  if (Number.isInteger(c.aioPerfil) && c.aioPerfil >= 1 && c.aioPerfil <= 32 &&
      Number.isInteger(c.aioTotal) && c.aioTotal >= 0 && c.aioTotal <= 128) {
    o.aioPerfil = c.aioPerfil;
    o.aioTotal = c.aioTotal;
  }
  if (Number.isInteger(c.acentoPerfil) && c.acentoPerfil >= 1 && c.acentoPerfil <= 32) o.acentoPerfil = c.acentoPerfil;
  if (c.acentoImersivo === 1) o.acentoImersivo = 1;
  for (const k of ["acento", "acentoTinta", "acentoMarca"]) {
    if (typeof c[k] === "string" && /^[0-9a-f]{6}$/.test(c[k])) o[k] = c[k];
  }
  return o;
}
function mapaVazio() { return Object.create(null); }
function estadoTvsVazio() {
  return { v: 2, ativo: "", ativoEm: 0, vinculos: mapaVazio(), versoes: mapaVazio(), removidos: mapaVazio(), espelho: null };
}
function lerJsonStorage(chave) {
  try {
    const raw = localStorage.getItem(chave);
    return raw ? JSON.parse(raw) : null;
  } catch { return null; }
}
function normalizarEstadoTvs(raw) {
  const e = estadoTvsVazio();
  if (!raw || typeof raw !== "object" || Array.isArray(raw)) return e;
  if (typeof raw.ativo === "string") e.ativo = raw.ativo;
  if (Number.isFinite(raw.ativoEm)) e.ativoEm = raw.ativoEm;
  if (raw.vinculos && typeof raw.vinculos === "object" && !Array.isArray(raw.vinculos)) {
    for (const [id, valor] of Object.entries(raw.vinculos)) {
      const c = copiarCredencial(valor);
      if (c && c.tvId === id && Object.keys(e.vinculos).length < MAX_TVS_LOCAIS) e.vinculos[id] = c;
    }
  }
  if (raw.versoes && typeof raw.versoes === "object" && !Array.isArray(raw.versoes)) {
    for (const [id, v] of Object.entries(raw.versoes)) if (Number.isFinite(v) && v >= 0) e.versoes[id] = v;
  }
  if (raw.removidos && typeof raw.removidos === "object" && !Array.isArray(raw.removidos)) {
    for (const [id, r] of Object.entries(raw.removidos)) {
      const em = typeof r === "number" ? r : r?.em;
      const celId = typeof r === "object" && r && typeof r.celId === "string" ? r.celId : "";
      if (Number.isFinite(em) && em > 0) e.removidos[id] = { em, celId };
    }
  }
  if (raw.espelho && typeof raw.espelho === "object") {
    const c = copiarCredencial(raw.espelho);
    if (c) e.espelho = c;
  }
  return e;
}
function lerEstadoTvsV2() {
  const raw = lerJsonStorage(CHAVE_STORAGE_V2);
  return raw && raw.v === 2 ? normalizarEstadoTvs(raw) : null;
}
function lerCredencialLegada() {
  const o = lerJsonStorage(CHAVE_STORAGE);
  return credencialLocalValida(o) ? copiarCredencial(o) : null;
}
let sequenciaVersao = 0;
function versaoAgora() {
  sequenciaVersao = (sequenciaVersao + 1) % 1000;
  return Date.now() * 1000 + sequenciaVersao;
}
function clonarEstadoTvs(e) {
  return normalizarEstadoTvs(JSON.parse(JSON.stringify({
    v: 2, ativo: e.ativo, ativoEm: e.ativoEm,
    vinculos: e.vinculos, versoes: e.versoes, removidos: e.removidos, espelho: e.espelho,
  })));
}
function primeiroTv(e) {
  return Object.keys(e.vinculos)[0] || "";
}
function tvAtivaValida(e, id) {
  return typeof id === "string" && Object.hasOwn(e.vinculos, id) ? id : "";
}
// O espelho v1 so e importado quando uma aba antiga o alterou. Se ele for
// exatamente o que a v2 gravou, a v2 e a fonte mais completa.
function carregarEstadoTvs() {
  const v2 = lerEstadoTvsV2();
  const legado = lerCredencialLegada();
  const e = v2 || estadoTvsVazio();
  if (legado) {
    const tomb = e.removidos[legado.tvId];
    const eraEspelho = e.espelho && mesmoSegredo(e.espelho, legado);
    const existente = e.vinculos[legado.tvId];
    const igual = existente && mesmoSegredo(existente, legado);
    // O espelho v1 nunca reintroduz uma TV que a v2 removeu. A versao e
    // deterministica para uma leitura repetida nao parecer mais nova que o
    // tombstone ou que a escolha feita nesta aba.
    if (!tomb && !eraEspelho && !igual) {
      e.vinculos[legado.tvId] = legado;
      e.versoes[legado.tvId] = (e.versoes[legado.tvId] || 0) + 1;
      if (!e.ativo || !Object.hasOwn(e.vinculos, e.ativo)) {
        e.ativo = legado.tvId;
        e.ativoEm = 0;
      }
    }
  }
  if (!tvAtivaValida(e, e.ativo)) e.ativo = primeiroTv(e);
  return e;
}
function mesclarEstadoTvs(local, disco) {
  const m = estadoTvsVazio();
  const removidos = new Set([...Object.keys(local.removidos), ...Object.keys(disco.removidos)]);
  for (const id of removidos) {
    const a = local.removidos[id], b = disco.removidos[id];
    m.removidos[id] = !a ? b : !b ? a : (a.em >= b.em ? a : b);
  }
  const ids = new Set([...Object.keys(local.vinculos), ...Object.keys(disco.vinculos)]);
  for (const id of ids) {
    const vl = local.versoes[id] || 0, vd = disco.versoes[id] || 0;
    const removido = m.removidos[id];
    const rt = removido?.em || 0;
    if (rt > 0 && rt >= Math.max(vl, vd)) continue;
    const c = vl >= vd ? local.vinculos[id] : disco.vinculos[id];
    if (c && removido?.celId && c.celId === removido.celId) continue;
    if (c) {
      m.vinculos[id] = copiarCredencial(c);
      m.versoes[id] = Math.max(vl, vd);
      if (rt) delete m.removidos[id];
    }
  }
  const localAtivo = tvAtivaValida(m, local.ativo), discoAtivo = tvAtivaValida(m, disco.ativo);
  if (localAtivo && (!discoAtivo || local.ativoEm >= disco.ativoEm)) {
    m.ativo = local.ativo; m.ativoEm = local.ativoEm;
  } else if (discoAtivo) {
    m.ativo = disco.ativo; m.ativoEm = disco.ativoEm;
  }
  if (!tvAtivaValida(m, m.ativo)) { m.ativo = primeiroTv(m); m.ativoEm = versaoAgora(); }
  const entradas = Object.entries(m.removidos).sort((a, b) => b[1].em - a[1].em).slice(0, 100);
  m.removidos = Object.assign(mapaVazio(), Object.fromEntries(entradas));
  return m;
}
function serializarEstadoTvs(e) {
  return JSON.stringify({
    v: 2, ativo: e.ativo, ativoEm: e.ativoEm,
    vinculos: e.vinculos, versoes: e.versoes, removidos: e.removidos, espelho: e.espelho,
  });
}
let estadoTvs = carregarEstadoTvs();
let tvAtiva = "";
try { tvAtiva = tvAtivaValida(estadoTvs, sessionStorage.getItem(CHAVE_TV_ATIVA)); } catch {}
if (!tvAtiva) tvAtiva = estadoTvs.ativo;
if (!tvAtivaValida(estadoTvs, tvAtiva)) tvAtiva = primeiroTv(estadoTvs);
const credInicial = tvAtiva ? estadoTvs.vinculos[tvAtiva] : null;
let credNoDisco = credInicial;
function salvarTvAtivaSessao() {
  try { if (tvAtiva) sessionStorage.setItem(CHAVE_TV_ATIVA, tvAtiva); else sessionStorage.removeItem(CHAVE_TV_ATIVA); } catch {}
}
function credencialAtiva() {
  return tvAtiva && Object.hasOwn(estadoTvs.vinculos, tvAtiva) ? estadoTvs.vinculos[tvAtiva] : null;
}
function persistirEstadoTvs(ativarGlobal = false) {
  const anterior = clonarEstadoTvs(estadoTvs);
  if (ativarGlobal && tvAtivaValida(estadoTvs, tvAtiva)) {
    estadoTvs.ativo = tvAtiva;
    estadoTvs.ativoEm = versaoAgora();
  }
  estadoTvs = mesclarEstadoTvs(estadoTvs, carregarEstadoTvs());
  const ativa = tvAtivaValida(estadoTvs, estadoTvs.ativo) ? estadoTvs.vinculos[estadoTvs.ativo] : null;
  estadoTvs.espelho = ativa ? copiarCredencial(ativa) : null;
  const cruV2 = lerJsonStorage(CHAVE_STORAGE_V2);
  const cruV1 = lerJsonStorage(CHAVE_STORAGE);
  try {
    localStorage.setItem(CHAVE_STORAGE_V2, serializarEstadoTvs(estadoTvs));
    if (ativa) localStorage.setItem(CHAVE_STORAGE, JSON.stringify(ativa));
    else localStorage.removeItem(CHAVE_STORAGE);
  } catch {
    estadoTvs = anterior;
    try {
      if (cruV2 === null) localStorage.removeItem(CHAVE_STORAGE_V2); else localStorage.setItem(CHAVE_STORAGE_V2, JSON.stringify(cruV2));
      if (cruV1 === null) localStorage.removeItem(CHAVE_STORAGE); else localStorage.setItem(CHAVE_STORAGE, JSON.stringify(cruV1));
    } catch {}
    return false;
  }
  credNoDisco = credencialAtiva();
  atualizarCachePush();
  sincronizarPassagem();
  return true;
}
function lerCredencial() {
  return credencialAtiva();
}
function gravarVinculo(cred, { reativar = false, ativar = false } = {}) {
  const c = copiarCredencial(cred);
  if (!c) return false;
  if (!reativar && estadoTvs.removidos[c.tvId]) return false;
  const anterior = clonarEstadoTvs(estadoTvs);
  const tvAtivaAnterior = tvAtiva;
  estadoTvs = mesclarEstadoTvs(estadoTvs, carregarEstadoTvs());
  if (!reativar && estadoTvs.removidos[c.tvId]) return false;
  estadoTvs.vinculos[c.tvId] = c;
  estadoTvs.versoes[c.tvId] = versaoAgora();
  delete estadoTvs.removidos[c.tvId];
  if (ativar) tvAtiva = c.tvId;
  if (!persistirEstadoTvs(ativar)) {
    estadoTvs = anterior;
    tvAtiva = tvAtivaAnterior;
    return false;
  }
  if (ativar) salvarTvAtivaSessao();
  credNoDisco = credencialAtiva();
  return true;
}
function salvarCredencial(cred, { reativar = false, ativar = false } = {}) {
  if (tvAnterior && cred !== tvAnterior) return false;
  return gravarVinculo(cred, { reativar, ativar });
}
function removerVinculoLocal(tvId) {
  const anterior = clonarEstadoTvs(estadoTvs);
  estadoTvs = mesclarEstadoTvs(estadoTvs, carregarEstadoTvs());
  const removido = estadoTvs.vinculos[tvId];
  if (!removido) return credencialAtiva();
  delete estadoTvs.vinculos[tvId];
  delete estadoTvs.versoes[tvId];
  estadoTvs.removidos[tvId] = { em: versaoAgora(), celId: removido.celId };
  if (estadoTvs.ativo === tvId) {
    estadoTvs.ativo = primeiroTv(estadoTvs);
    estadoTvs.ativoEm = versaoAgora();
  }
  if (tvAtiva === tvId) tvAtiva = tvAtivaValida(estadoTvs, estadoTvs.ativo) || primeiroTv(estadoTvs);
  if (!persistirEstadoTvs(false)) {
    estadoTvs = anterior;
    tvAtiva = tvAtivaValida(estadoTvs, tvAtiva) || primeiroTv(estadoTvs);
    return credencialAtiva();
  }
  salvarTvAtivaSessao();
  return credencialAtiva();
}
function limparCredencial() {
  pintarAcento(null);
  const id = tvAtiva || st.cred?.tvId || "";
  if (!id) {
    try { localStorage.removeItem(CHAVE_STORAGE); } catch {}
    credNoDisco = null;
    return;
  }
  removerVinculoLocal(id);
}
function listarTvsLocais() {
  return Object.values(estadoTvs.vinculos).map((c) => ({
    tvId: c.tvId, nomeTv: c.nomeTv || "", nomeCel: c.nomeCel || "",
    perfilDono: Number(c.perfilDono) || 0, perfilNome: c.perfilNome || "",
    ativa: c.tvId === tvAtiva,
  }));
}
function ativarTv(tvId, { retomar = true } = {}) {
  estadoTvs = mesclarEstadoTvs(estadoTvs, carregarEstadoTvs());
  const c = estadoTvs.vinculos[tvId];
  if (!credencialLocalValida(c)) return false;
  const anterior = { cred: st.cred, tvAtiva, nomeForm: st.nomeForm, estado: clonarEstadoTvs(estadoTvs) };
  const pendente = tvAnterior && st.cred && !mesmoVinculo(st.cred, tvAnterior) ? st.cred : null;
  tvAnterior = null;
  pedidoPar++;
  limparTransporte();
  if (pendente) encerrarVinculo(pendente).catch(() => {});
  tvAtiva = tvId;
  estadoTvs.ativo = tvId;
  estadoTvs.ativoEm = versaoAgora();
  st.cred = c;
  st.nomeForm = c.nomeCel || st.nomeForm;
  st.codigoUrl = "";
  st.codigoForm = "";
  st.substituirConfirmado = true;
  st.erroParear = "";
  st.tab = "controle";
  salvarTvAtivaSessao();
  limparCodigoDaUrl();
  if (!persistirEstadoTvs(true)) {
    estadoTvs = anterior.estado;
    tvAtiva = anterior.tvAtiva;
    st.cred = anterior.cred;
    st.nomeForm = anterior.nomeForm;
    salvarTvAtivaSessao();
    if (st.cred) retomarTv();
    render();
    return false;
  }
  pintarAcento(c);
  render();
  if (retomar) retomarTv();
  return true;
}
// Cor de destaque do perfil da TV. Fica com a credencial para o app ja abrir
// na cor certa; sem ela (TV antiga), vale a cor padrao do CSS.
function corValida(c) {
  const hex = /^[0-9a-f]{6}$/;
  return !!c && hex.test(c.acento) && hex.test(c.acentoTinta) && hex.test(c.acentoMarca);
}
function pintarAcento(c) {
  const s = document.documentElement.style;
  if (!corValida(c)) {
    for (const v of ["--acento", "--acento-tinta", "--acento-fraco", "--focus"]) s?.removeProperty?.(v);
    return false;
  }
  if (!s?.setProperty) return false;
  s.setProperty("--acento", "#" + c.acento);
  s.setProperty("--acento-tinta", "#" + c.acentoTinta);
  s.setProperty("--acento-fraco", "#" + c.acento + "2e");
  s.setProperty("--focus", "#" + c.acentoMarca);
  return true;
}
function lerGrupoSessao() {
  try {
    const raw = sessionStorage.getItem(CHAVE_GRUPO_SESSAO);
    return raw ? JSON.parse(raw) : null;
  } catch { return null; }
}
function salvarGrupoSessao(o) {
  try { if (o) sessionStorage.setItem(CHAVE_GRUPO_SESSAO, JSON.stringify(o)); else sessionStorage.removeItem(CHAVE_GRUPO_SESSAO); } catch {}
}

pintarAcento(credInicial);
const grupoGuardado = lerGrupoSessao();
const mesmoGrupo = grupoGuardado && (!CODIGO_URL ||
  (MODO_INICIAL === "grupo" && grupoGuardado.codigo === CODIGO_URL));
const sessaoGrupoSalva = mesmoGrupo && (grupoGuardado.celId || "") === (credInicial?.celId || "") ? grupoGuardado : null;
if (grupoGuardado && !sessaoGrupoSalva) salvarGrupoSessao(null);

// Tela que o aviso abre com o app fechado (mesmos hashes de PUSH_POR_MOTIVO no servidor).
const HASH_MOTIVO = {
  "#texto": "chamar_texto", "#editor": "chamar_editor", "#votacao": "chamar_grupo", "#sala": "convite_sala", "#resenha": "chamar_resenha", "#diario": "chamar_diario",
};
const ABA_MOTIVO = {
  chamar_busca: "controle", chamar_texto: "controle", chamar_central: "controle", convite_sala: "controle", convite_trava: "controle",
  chamar_editor: "controle",
  chamar_resenha: "resenha", chamar_diario: "letterboxd", chamar_grupo: "grupo", convite_grupo: "grupo",
};
function abaDoMotivo(motivo) { return Object.hasOwn(ABA_MOTIVO, motivo) ? ABA_MOTIVO[motivo] : ""; }

const st = {
  tab: abaDoMotivo(HASH_MOTIVO[location.hash]) || (MODO_INICIAL === "grupo" || (!credInicial && sessaoGrupoSalva) ? "grupo" : "controle"),
  semTvMostrarParear: MODO_INICIAL !== "grupo",
  cred: credInicial,
  codigoUrl: MODO_INICIAL === "controle" ? CODIGO_URL : "",
  substituirConfirmado: MODO_INICIAL === "grupo",
  codigoForm: (MODO_INICIAL === "controle" && CODIGO_URL) ? fmtCod(CODIGO_URL) : "",
  nomeForm: credInicial?.nomeCel || nomePadraoCel(),
  erroParear: "",
  pareando: false,
  wsUrl: "",
  bilhete: "",
  vapidPublica: "",
  wsStatus: "idle",
  tentativa: 0,
  snap: null,
  textoLocal: "",
  posLocal: 0,
  posBaseEm: 0,
  chamado: HASH_MOTIVO[location.hash] && location.hash !== "#texto" ? { motivo: HASH_MOTIVO[location.hash] } : null,
  salaUrl: "",
  salaSalaId: "",
  pedindoSala: false,
  detalhes: false,
  instalar: false,
  ajAvisos: false,
  prefs: null,
  pushEstado: "idle",
  recursos: [],
  avisoErro: "",

  grupo: {
    codForm: MODO_INICIAL === "grupo" && CODIGO_URL
      ? fmtCod(CODIGO_URL)
      : (sessaoGrupoSalva?.codigo ? fmtCod(sessaoGrupoSalva.codigo) : ""),
    nomeForm: sessaoGrupoSalva?.nome || credInicial?.nomeCel || nomePadraoCel(),
    perfil: sessaoGrupoSalva?.perfil || 0,
    pedido: 0,
    conectando: false,
    erro: "",
    aviso: "",
    wsStatus: "idle", // idle | connecting | online | offline | substituido | encerrada
    tentativa: 0,
    wsUrl: sessaoGrupoSalva?.ws || "",
    bilhete: sessaoGrupoSalva?.bilhete || "",
    codigo: sessaoGrupoSalva?.codigo || "",
    grupoId: sessaoGrupoSalva?.id || "",
    pessoaId: sessaoGrupoSalva?.pessoaId || "",
    snap: null,
    abrindoTv: false,
    sugestaoTxt: "",
  },

  ...diarioVazio(),
};

function diarioVazio() {
  return {
    resenha: {
      imdbAtivo: "", tituloAtivo: "", posterAtivo: "", midia: "movie",
      rascunhos: {}, // por imdb
      mostrarLb: false, copiaMsg: "", carregadoImdb: "",
    },
    lb: {
      resumoCarregado: false, lendo: false, erroResumo: "", titulos: [], cofreLigado: 0, totalTitulos: 0,
      pendentes: null, versaoLeitura: 0, msgImport: "", erroImport: false,
      ligarCofre: false, importando: false, baixando: false, msgExport: "",
      linkImdb: "", linkUrl: "", salvandoLink: false, msgLink: "", erroLink: false,
    },
  };
}

// Cada troca invalida tambem leituras de arquivo e respostas HTTP do perfil anterior.
function limparDadosPerfil() {
  clearTimeout(textoTimer);
  clearTimeout(resenhaEspelhoTimer);
  Object.assign(st, diarioVazio(), { salaUrl: "", salaSalaId: "", pedindoSala: false });
  if (typeof nLimpaSessao === "function") nLimpaSessao();
}

let ws = null;
let gWs = null;
let reconTimer = 0;
let gReconTimer = 0;
let pollPendenteTimer = 0;
let textoTimer = 0;
let resenhaEspelhoTimer = 0;
let swReg = null;
let pushEmCurso = null;
let limparPushAnterior = Promise.resolve();

function limparTimers() {
  clearTimeout(reconTimer); reconTimer = 0;
  clearTimeout(pollPendenteTimer); pollPendenteTimer = 0;
  clearTimeout(textoTimer); textoTimer = 0;
  clearTimeout(resenhaEspelhoTimer); resenhaEspelhoTimer = 0;
}

function fecharWs() {
  if (ws) {
    try { ws.onopen = ws.onmessage = ws.onclose = ws.onerror = null; ws.close(); } catch {}
    ws = null;
  }
}

function fecharGrupoWs() {
  clearTimeout(gReconTimer); gReconTimer = 0;
  if (gWs) {
    try { gWs.onopen = gWs.onmessage = gWs.onclose = gWs.onerror = null; gWs.close(); } catch {}
    gWs = null;
  }
}

let recadoTimer = 0;
function dizer(texto) {
  const el = $("recado");
  if (!el) return;
  el.textContent = texto;
  el.className = "on";
  clearTimeout(recadoTimer);
  recadoTimer = setTimeout(() => { el.className = ""; }, 3500);
}

// ---- Instalar na Tela de Inicio ---------------------------------------------
const UA = navigator.userAgent || "";
const EH_ANDROID = /Android/i.test(UA);
const EH_IOS = !EH_ANDROID && (/iPhone|iPad|iPod/i.test(UA) || (/Macintosh/.test(UA) && navigator.maxTouchPoints > 1));
const EH_CELULAR = EH_IOS || EH_ANDROID;
const DENTRO_DE_APP = /Instagram|FBAN|FBAV|FB_IAB|Line[/]|TikTok|; wv[)]/i.test(UA);
const CHAVE_INSTALAR = "nuvio_instalar_v1";
let conviteInstalar = null;
let instalarVisto = false;
function instalado() {
  return navigator.standalone === true || !!window.matchMedia?.("(display-mode: standalone)").matches;
}
window.addEventListener?.("beforeinstallprompt", (e) => { e.preventDefault(); conviteInstalar = e; if (st.instalar) render(); });
window.addEventListener?.("appinstalled", () => { conviteInstalar = null; st.instalar = false; render(); });

// Oferece sozinho so depois de pareado, fora de chamado, e no maximo duas vezes, com 14 dias entre elas.
function talvezInstalar(tela) {
  if (typeof nGuiaPendente === "function" && nGuiaPendente()) return;
  if (instalarVisto || st.chamado || st.tab !== "controle" || tela !== "home" || !EH_CELULAR || instalado()) return;
  if (!EH_IOS && !conviteInstalar) return;
  instalarVisto = true;
  let r = {};
  try { r = JSON.parse(localStorage.getItem(CHAVE_INSTALAR)) || {}; } catch {}
  if (r.n >= 2 || Date.now() - (r.em || 0) < 14 * 86400000) return;
  st.instalar = true;
}
function recusarInstalar() {
  st.instalar = false;
  try {
    const r = JSON.parse(localStorage.getItem(CHAVE_INSTALAR)) || {};
    localStorage.setItem(CHAVE_INSTALAR, JSON.stringify({ n: (r.n || 0) + 1, em: Date.now() }));
  } catch {}
  render();
}
// O iPhone leva so os cookies para o app instalado (ver passagem.js).
async function passagem(rota, corpo) {
  try {
    const r = await fetch(rota, { method: "POST", headers: { "content-type": "application/json" }, body: JSON.stringify(corpo) });
    return r.ok ? await r.json() : null;
  } catch { return null; }
}
let passagemDe = "";
function assinaturaPassagem() {
  const vinculos = Object.values(estadoTvs.vinculos).map(copiarCredencial).filter(Boolean)
    .sort((a, b) => a.tvId.localeCompare(b.tvId));
  return JSON.stringify([tvAtiva, vinculos]);
}
function sincronizarPassagem() {
  if (!EH_IOS || instalado() || assinaturaPassagem() === passagemDe) return;
  deixarPassagem();
}
function deixarPassagem() {
  passagemDe = assinaturaPassagem();
  if (!EH_IOS || instalado()) return;
  const credenciais = Object.values(estadoTvs.vinculos).filter(credencialLocalValida).map((c) => ({
    tvId: c.tvId, celId: c.celId, celSegredo: c.celSegredo,
    nomeTv: c.nomeTv || "", nomeCel: c.nomeCel || "",
    ...(Number.isInteger(c.perfilDono) ? { perfilDono: c.perfilDono } : {}),
    ...(Number.isFinite(c.expira) ? { expira: c.expira } : {}),
  }));
  passagem("/c/passagem", { credenciais, ativa: tvAtiva });
}
function importarCredenciaisPassagem(lista, ativa) {
  if (!Array.isArray(lista)) return false;
  estadoTvs = mesclarEstadoTvs(estadoTvs, carregarEstadoTvs());
  const validas = [];
  const vistos = new Set();
  for (const item of lista.slice(0, MAX_TVS_LOCAIS)) {
    const c = copiarCredencial(item);
    if (!c || vistos.has(c.tvId)) continue;
    if (estadoTvs.removidos[c.tvId]) continue;
    vistos.add(c.tvId);
    validas.push(c);
  }
  if (!validas.length) return false;
  const anterior = clonarEstadoTvs(estadoTvs);
  for (const c of validas) {
    estadoTvs.vinculos[c.tvId] = c;
    estadoTvs.versoes[c.tvId] = versaoAgora();
    delete estadoTvs.removidos[c.tvId];
  }
  const id = validas.some((c) => c.tvId === ativa) ? ativa : validas[0].tvId;
  tvAtiva = id;
  estadoTvs.ativo = id;
  estadoTvs.ativoEm = versaoAgora();
  if (!persistirEstadoTvs(true)) {
    estadoTvs = anterior;
    return false;
  }
  salvarTvAtivaSessao();
  return true;
}
function renderInstalar() {
  if (!st.instalar) return "";
  const direto = !EH_IOS && conviteInstalar;
  const passos = DENTRO_DE_APP || direto ? [] : (EH_IOS ? T.instIos : T.instAndroid);
  return '<div class="folha" role="dialog" aria-modal="true" aria-label="' + esc(T.instTitulo) + '"><div>' +
    '<img src="/c/icone-192.png" alt="">' +
    '<h2>' + esc(DENTRO_DE_APP ? T.instDentroTitulo : T.instTitulo) + '</h2>' +
    '<p>' + esc(DENTRO_DE_APP ? T.instDentroSub : T.instSub) + '</p>' +
    (passos.length ? '<ol>' + passos.map((p) => '<li>' + esc(p) + '</li>').join("") + '</ol>' : '') +
    (DENTRO_DE_APP ? '<button type="button" class="primary" data-act="instalar-copiar">' + esc(T.instCopiar) + '</button>'
      : direto ? '<button type="button" class="primary" data-act="instalar-ja">' + esc(T.instBtn) + '</button>' : '') +
    '<button type="button" class="' + (passos.length ? "primary" : "ghost") + '" data-act="instalar-fechar">' + esc(passos.length ? T.fecharAviso : T.agoraNao) + '</button>' +
    '</div></div>';
}

function enviarWs(obj) {
  if (ws && ws.readyState === 1) { ws.send(JSON.stringify(obj)); return true; }
  return false;
}

function enviarGrupoWs(obj) {
  if (gWs && gWs.readyState === 1) { gWs.send(JSON.stringify(obj)); return true; }
  return false;
}

async function postApi(caminho, corpo, signal) {
  const base = API_BASE || location.origin;
  const r = await fetch(base + caminho, {
    method: "POST", signal,
    headers: { "content-type": "application/json" },
    body: JSON.stringify(corpo),
  });
  const ct = (r.headers.get("content-type") || "").toLowerCase();
  if (ct.includes("text/csv")) {
    return { ok: r.ok, status: r.status, csv: await r.text(), dados: null };
  }
  let dados = null;
  try { dados = await r.json(); } catch {}
  return { ok: r.ok, status: r.status, dados, csv: "" };
}

function erroApi(res, padrao) {
  if (res.status === 429) return T.muitasTentativas;
  if (res.status === 404 || res.status === 400) return T.codExpirado;
  if (res.status === 403) return T.revogado;
  return padrao;
}

// ---- Pareamento & Sessao Companion (Onda 3) ---------------------------------
// O codigo da URL vale uma vez: sem tira-lo, recarregar pergunta "outra TV?".
function limparCodigoDaUrl() {
  st.codigoUrl = "";
  if (!location.pathname) return;
  const limpo = location.pathname.replace(/\\/[0-9]{3}-?[0-9]{3}\\/?$/, "");
  if (limpo !== location.pathname) history.replaceState(null, "", limpo + location.search + location.hash);
}
// Ao adicionar outra TV, a anterior continua salva e so deixa de ser a ativa
// quando o novo vinculo e confirmado. Fechar a pagina durante a espera preserva
// todas as TVs que ja estavam no aparelho.
let tvAnterior = null;
let pedidoPar = 0;
let revisaoSessao = 0;
function adotarVinculoDeOutraAba() {
  const anterior = clonarEstadoTvs(estadoTvs);
  estadoTvs = mesclarEstadoTvs(estadoTvs, carregarEstadoTvs());
  // Outra aba pode ter removido a TV que esta aba usa, ou refeito o pareamento
  // dela. Trocas de TV ativa em outra aba nao mudam a TV desta aba.
  const atual = st.cred;
  if (tvAnterior) {
    const antigo = estadoTvs.vinculos[tvAnterior.tvId];
    if (!antigo || !mesmoSegredo(antigo, tvAnterior)) {
      const pendente = atual && !mesmoVinculo(atual, tvAnterior) ? atual : null;
      tvAnterior = null;
      limparTransporte();
      st.cred = null;
      tvAtiva = tvAtivaValida(estadoTvs, estadoTvs.ativo) || primeiroTv(estadoTvs);
      st.cred = credencialAtiva();
      credNoDisco = st.cred;
      limparCodigoDaUrl();
      if (st.cred) { st.wsStatus = "substituido"; pintarAcento(st.cred); }
      render();
      if (pendente) encerrarVinculo(pendente).catch(() => {});
      return true;
    }
    credNoDisco = credencialAtiva();
    return false;
  }
  if (!atual) {
    if (!st.pareando) {
      const id = tvAtivaValida(estadoTvs, tvAtiva) || tvAtivaValida(estadoTvs, estadoTvs.ativo) || primeiroTv(estadoTvs);
      if (id) {
        tvAtiva = id;
        st.cred = estadoTvs.vinculos[id];
        credNoDisco = st.cred;
        st.wsStatus = "substituido";
        salvarTvAtivaSessao();
        pintarAcento(st.cred);
        render();
        return true;
      }
    }
    credNoDisco = credencialAtiva();
    return false;
  }
  if (!credencialLocalValida(atual)) return false;
  const salvo = estadoTvs.vinculos[atual.tvId];
  if (!salvo) {
    const eraConhecido = credNoDisco && mesmoVinculo(credNoDisco, atual);
    if (!eraConhecido && !estadoTvs.removidos[atual.tvId]) {
      credNoDisco = credencialAtiva();
      return false;
    }
    limparTransporte();
    tvAtiva = tvAtivaValida(estadoTvs, estadoTvs.ativo) || primeiroTv(estadoTvs);
    st.cred = credencialAtiva();
    credNoDisco = st.cred;
    salvarTvAtivaSessao();
    limparCodigoDaUrl();
    if (st.cred) { st.wsStatus = "substituido"; pintarAcento(st.cred); }
    render();
    return true;
  }
  if (!mesmoSegredo(salvo, atual)) {
    limparTransporte();
    tvAtiva = salvo.tvId;
    st.cred = salvo;
    credNoDisco = salvo;
    salvarTvAtivaSessao();
    limparCodigoDaUrl();
    st.wsStatus = "substituido";
    pintarAcento(salvo);
    render();
    return true;
  }
  if (JSON.stringify(salvo) !== JSON.stringify(atual)) st.cred = salvo;
  credNoDisco = salvo;
  if (!anterior.ativo && estadoTvs.ativo) render();
  return false;
}
window.addEventListener?.("storage", (ev) => {
  if (!ev.key || ev.key === CHAVE_STORAGE || ev.key === CHAVE_STORAGE_V2) {
    if (!adotarVinculoDeOutraAba()) render();
  }
});
function encerrarVinculo(cred) {
  const { tvId, celId, celSegredo } = cred;
  return postApi("/v1/companion/celular/desconectar", { tvId, celId, celSegredo });
}
function confirmarNovaTv() {
  if (!tvAnterior || !st.cred || tvAnterior === st.cred) return true;
  if (adotarVinculoDeOutraAba()) return false;
  const antiga = tvAnterior;
  const nova = st.cred;
  // A TV de destino pode ja estar salva sem ser a ativa. O vinculo novo grava
  // por cima do dela, entao guarde o antigo para tira-lo do servidor.
  const substituida = estadoTvs.vinculos[nova.tvId];
  tvAnterior = null;
  // Sem espaço para persistir a troca, não revogue o único vínculo que vai
  // sobreviver quando a pessoa fechar esta aba. As demais TVs continuam salvas.
  // A aprovacao no destino conclui o pareamento: a nova TV passa a ser a
  // ativa desta aba, sem revogar nem apagar as demais.
  if (!salvarCredencial(nova, { reativar: true, ativar: true })) {
    tvAnterior = antiga;
    desconectarLocal(T.trocaNaoSalva);
    encerrarVinculo(nova).catch(() => {});
    return false;
  }
  dizer(fmt(T.controleTv, { n: st.cred.nomeTv || T.tvPadrao }));
  limparPushAnterior = Promise.resolve();
  // Refazer o pareamento de uma TV salva (ativa ou nao) aposenta so o celular
  // antigo dela. Adicionar uma TV diferente nunca revoga os vinculos que ja existiam.
  if (substituida && substituida.celId !== nova.celId) encerrarVinculo(substituida).catch(() => {});
  return true;
}
function retomarTv(aoRenovar) {
  const cred = st.cred;
  if (!cred) return;
  renovarSessao().then((ok) => {
    if (st.cred !== cred) return;
    if (ok) { conectarWs(); detectarPush(); agendarPollPendente(); aoRenovar?.(); }
    else if (st.cred && !ws) agendarReconexao();
  });
}
function limparTransporte() {
  if (st.grupo.perfil) sairGrupoLocal("", false);
  revisaoSessao++;
  pedidoPar++;
  limparTimers();
  fecharWs();
  limparDadosPerfil();
  Object.assign(st, { snap: null, wsUrl: "", bilhete: "", wsStatus: "idle", tentativa: 0,
    pareando: false, textoLocal: "", chamado: null, instalar: false, ajAvisos: false,
    prefs: null, vapidPublica: "", codigoForm: "", erroParear: "", tab: "controle", recursos: [],
    detalhes: false, pushEstado: "idle" });
  swReg = null; pushEmCurso = null;
}
async function resgatarCodigo(trocar = false) {
  if (st.pareando || (st.cred && !trocar)) return;
  const d = st.codigoForm.replace(/\\D/g, "");
  if (d.length !== 6) {
    st.erroParear = T.codInvalido;
    render();
    return;
  }
  const pedido = ++pedidoPar;
  st.pareando = true;
  st.erroParear = "";
  render();
  try {
    const nomeCel = (st.nomeForm || "").trim() || nomePadraoCel();
    const res = await postApi("/v1/companion/parear/resgatar", { codigo: d, nomeCel });
    if (pedido !== pedidoPar || adotarVinculoDeOutraAba()) {
      if (res.ok && res.dados?.celSegredo) encerrarVinculo(res.dados).catch(() => {});
      return;
    }
    if (!res.ok || !res.dados || !res.dados.tvId || !res.dados.celId || !res.dados.celSegredo) {
      st.erroParear = erroApi(res, T.erroServidor);
      st.pareando = false;
      render();
      return;
    }
    // A TV atual so e desmontada depois do aceite do codigo: ate aqui a tela de
    // troca continua visivel, com o caminho de volta. limparTransporte tambem
    // avanca pedidoPar, por isso vem depois da conferencia acima.
    if (trocar && st.cred) {
      tvAnterior = st.cred;
      limparTransporte();
      st.tab = "controle";
    }
    if (!aplicarVinculoResgatado(res.dados, nomeCel)) return;
  } catch {
    if (pedido !== pedidoPar) return;
    st.erroParear = T.erroServidor;
    st.pareando = false;
    render();
  }
}

function aplicarVinculoResgatado(d0, nomeCel) {
  st.pareando = false;
  st.erroParear = "";
  st.cred = { perfilDono: d0.perfilDono, expira: d0.expira, tvId: d0.tvId, celId: d0.celId, celSegredo: d0.celSegredo,
    nomeTv: d0.nomeTv || T.tvPadrao, nomeCel, perfilNome: typeof d0.perfilNome === "string" ? d0.perfilNome.slice(0, 80) : "" };
  // O primeiro vinculo pode ficar pendente no disco. Um vinculo adicional so
  // entra no cofre depois da aprovacao na TV de destino.
  if (!tvAnterior && !salvarCredencial(st.cred, { reativar: true, ativar: true })) st.wsStatus = "offline";
  limparCodigoDaUrl();
  st.substituirConfirmado = false;
  st.wsUrl = d0.ws || "";
  st.bilhete = d0.bilhete || "";
  st.vapidPublica = d0.vapidPublica || "";
  st.recursos = Array.isArray(d0.recursos) ? d0.recursos.filter((x) => typeof x === "string").slice(0, 20) : [];
  st.snap = { t: "estado", status: d0.estado || "pendente", expira: d0.expira, tvId: d0.tvId, nomeTv: d0.nomeTv || T.tvPadrao, celId: d0.celId, geracao: 1, provisorio: true };
  if (d0.estado === "ativo" && !confirmarNovaTv()) return false;
  conectarWs();
  agendarPollPendente();
  return true;
}

async function listarTvsConta() {
  const conta = typeof nConta !== "undefined" && nConta;
  if (!conta && !st.cred) return { ok: false, status: 0, tvs: [] };
  const res = conta ? await nApiTvsConta(conta) : await postApi("/v1/companion/celular/tvs", credCorpo());
  const tvs = (Array.isArray(res.dados?.tvs) ? res.dados.tvs : []).slice(0, 100).map((x) => ({
    tvId: typeof x.tvId === "string" ? x.tvId : "",
    nomeTv: typeof x.nomeTv === "string" ? x.nomeTv.slice(0, 80) : "",
    perfilNome: typeof x.perfilNome === "string" ? x.perfilNome.slice(0, 80) : "",
    inf: x.inf ? 1 : 0,
    atualizado: Number(x.atualizado) || 0,
    podeVincular: x.podeVincular ? 1 : 0,
    pareamentoAberto: x.pareamentoAberto ? 1 : 0,
  })).filter((x) => /^[0-9a-f]{32}$/.test(x.tvId));
  return { ok: res.ok, status: res.status, tvs };
}

async function vincularTvConta(alvoTvId, codigoRaw) {
  const conta = typeof nConta !== "undefined" && nConta;
  if ((!conta && !st.cred) || st.pareando) return { ok: false, status: 0 };
  const origem = st.cred;
  const nomeCel = origem?.nomeCel || st.nomeForm?.trim() || nomePadraoCel();
  const codigo = String(codigoRaw || "").replace(/\\D/g, "").slice(0, 6);
  if (!/^[0-9a-f]{32}$/.test(alvoTvId) || codigo.length !== 6) return { ok: false, status: 400 };
  tvAnterior = origem;
  limparTransporte();
  st.cred = null;
  const pedido = ++pedidoPar;
  st.pareando = true;
  st.erroParear = "";
  render();
  try {
    const dados = { alvoTvId, codigo, nomeCel };
    const res = conta ? await nApiTvsConta(conta, "vincular", dados)
      : await postApi("/v1/companion/celular/tvs/vincular", {
        tvId: origem.tvId, celId: origem.celId, celSegredo: origem.celSegredo, ...dados,
      });
    if (pedido !== pedidoPar || (conta && nConta?.chave !== conta.chave)) {
      if (res.ok && res.dados?.celSegredo) encerrarVinculo(res.dados).catch(() => {});
      return { ok: false, status: 0 };
    }
    if (!res.ok || !res.dados?.celSegredo) {
      st.pareando = false;
      if (restaurarTvAnterior()) retomarTv();
      render();
      return { ok: false, status: res.status };
    }
    const ok = aplicarVinculoResgatado(res.dados, nomeCel);
    return { ok, status: res.status };
  } catch {
    if (pedido !== pedidoPar) return { ok: false, status: 0 };
    st.pareando = false;
    if (restaurarTvAnterior()) retomarTv();
    render();
    return { ok: false, status: 0 };
  }
}

function restaurarTvAnterior() {
  if (!tvAnterior) return false;
  st.cred = tvAnterior;
  tvAtiva = st.cred.tvId;
  tvAnterior = null;
  salvarTvAtivaSessao();
  persistirEstadoTvs(true);
  return true;
}

async function renovarSessao(esperandoAceite = false) {
  if (!st.cred) return false;
  const cred = st.cred, versao = ++revisaoSessao;
  try {
    const res = await postApi("/v1/companion/celular/sessao", {
      tvId: st.cred.tvId,
      celId: st.cred.celId,
      celSegredo: st.cred.celSegredo,
    });
    if (st.cred !== cred || versao !== revisaoSessao || adotarVinculoDeOutraAba()) return false;
    if (res.status === 403 || res.status === 404) {
      const venceu = cred.expira && Date.now() >= cred.expira * 1000;
      desconectarLocal(venceu ? T.codExpirado : st.snap?.status === "pendente" ? T.recusadoTv : T.revogado);
      return false;
    }
    if (!res.ok || !res.dados || !res.dados.bilhete) {
      st.wsStatus = "offline";
      render();
      return false;
    }
    const d = res.dados;
    st.cred.nomeTv = d.nomeTv || st.cred.nomeTv;
    st.cred.perfilDono = d.perfilDono;
    st.cred.perfilNome = typeof d.perfilNome === "string" ? d.perfilNome.slice(0, 80) : (st.cred.perfilNome || "");
    st.cred.expira = d.expira;
    if (d.estado === "ativo" && !confirmarNovaTv()) return false;
    salvarCredencial(st.cred);
    st.wsUrl = d.ws || st.wsUrl;
    st.bilhete = d.bilhete;
    st.vapidPublica = d.vapidPublica || st.vapidPublica;
    if (Array.isArray(d.recursos)) st.recursos = d.recursos.filter((x) => typeof x === "string").slice(0, 20);
    const virouAtivo = st.snap && st.snap.status === "pendente" && d.estado === "ativo";
    if (!st.snap || virouAtivo) {
      st.snap = { t: "estado", status: d.estado || "pendente", expira: d.expira, tvId: d.tvId, nomeTv: st.cred.nomeTv, celId: d.celId, geracao: 1, provisorio: true };
    }
    if (virouAtivo && esperandoAceite) conectarWs();
    return true;
  } catch {
    if (st.cred !== cred || versao !== revisaoSessao || adotarVinculoDeOutraAba()) return false;
    st.wsStatus = "offline";
    render();
    return false;
  }
}

function wsDestino() {
  if (st.wsUrl) {
    const sep = st.wsUrl.includes("?") ? "&" : "?";
    return st.wsUrl + sep + "b=" + encodeURIComponent(st.bilhete);
  }
  const proto = location.protocol === "https:" ? "wss://" : "ws://";
  return proto + location.host + "/tv/ws?b=" + encodeURIComponent(st.bilhete);
}

function agendarPollPendente() {
  clearTimeout(pollPendenteTimer);
  if (!st.cred || !st.snap || st.snap.status !== "pendente") return;
  pollPendenteTimer = setTimeout(async () => {
    if (!st.cred || !st.snap || st.snap.status !== "pendente") return;
    if (document.visibilityState === "visible") await renovarSessao(true);
    agendarPollPendente();
  }, 4000);
}

function agendarReconexao() {
  clearTimeout(reconTimer);
  if (!st.cred || st.wsStatus === "substituido") return;
  st.tentativa += 1;
  const base = Math.min(30000, 1000 * (2 ** Math.min(st.tentativa - 1, 5)));
  const jitter = base * (0.75 + Math.random() * 0.5);
  reconTimer = setTimeout(async () => {
    const ok = await renovarSessao();
    if (ok) conectarWs();
    else if (st.cred) agendarReconexao();
  }, Math.round(jitter));
}

function conectarWs() {
  if (!st.cred || !st.bilhete) return;
  clearTimeout(reconTimer);
  fecharWs();
  st.wsStatus = "connecting";
  render();
  try {
    ws = new WebSocket(wsDestino());
  } catch {
    st.wsStatus = "offline";
    render();
    agendarReconexao();
    return;
  }
  ws.onopen = () => {
    st.tentativa = 0;
    st.wsStatus = "online";
    enviarWs({ t: "visivel", v: document.visibilityState === "visible" ? 1 : 0 });
    render();
  };
  ws.onmessage = (ev) => {
    let m;
    try { m = JSON.parse(ev.data); } catch { return; }
    tratarMensagemWs(m);
  };
  ws.onclose = (ev) => {
    ws = null;
    if (!st.cred) return;
    if (ev.code === 4403) {
      const msg = st.snap && st.snap.status === "pendente" ? T.recusadoTv : T.revogado;
      desconectarLocal(msg);
      return;
    }
    if (ev.code === 4001) {
      st.wsStatus = "substituido";
      render();
      return;
    }
    st.wsStatus = "offline";
    render();
    agendarReconexao();
  };
}

function tratarMensagemWs(m) {
  if (!m || typeof m.t !== "string" || adotarVinculoDeOutraAba()) return;
  if (m.t === "parear_aceito") {
    renovarSessao(true).catch(() => {});
    return;
  }
  if (m.t === "estado") {
    const prev = st.snap;
    const prevTela = prev ? (prev.tela || (prev.estado && prev.estado.tela)) : "";
    const nextTela = m.tela || (m.estado && m.estado.tela) || "";
    const prevGer = prev ? prev.geracao : 0;
    const prevStatus = prev ? prev.status : "";
    const prevFoco = prev && prev.focoTeclado ? prev.focoTeclado.celId : "";
    const nextFoco = m.focoTeclado ? m.focoTeclado.celId : "";

    // O snap provisorio (antes do primeiro estado) nao tem dados de perfil: trocar
    // de TV ja os apagou. So a aprovacao (pendente -> outro) e' sessao nova; senao
    // a primeira resposta (ativo, restrito ou perfil em uso) apagava a central.
    const mudouSessao = prev && (prev.provisorio ? prevStatus === "pendente" && m.status !== "pendente" :
      prevGer !== m.geracao || prev.perfil !== m.perfil ||
      prevStatus !== m.status || (prevStatus === "restrito" && prevTela !== nextTela) || (prev.estado?.chave && prev.estado.chave !== m.estado?.chave));
    if (mudouSessao) limparDadosPerfil();
    // O diario pedido antes do primeiro estado foi pedido como perfil 1. Se a TV
    // estiver em outro perfil ou fora do uso normal, ele nao pode ficar na tela.
    else if (prev?.provisorio && (m.status !== "ativo" || (m.perfil || 1) !== 1)) Object.assign(st, diarioVazio());
    if ((mudouSessao || prev?.provisorio) && m.status === "restrito" && (st.tab === "resenha" || st.tab === "letterboxd")) st.tab = "controle";
    else if (typeof nF !== "undefined" && nF.campo.id && nF.campo.id !== m.estado?.campoId) {
      nF.campo = { id: 0, texto: "", ver: "" };
      if (nOcupado === "campo") nOcupado = "";
    }
    st.snap = m;
    if (st.grupo.perfil) {
      if (m.status !== "ativo" || st.grupo.perfil !== (m.perfil || 1)) sairGrupoLocal("", false);
      else if (st.grupo.bilhete && st.grupo.wsStatus === "idle" && st.tab === "grupo") conectarGrupoWs();
    }
    if (m.status !== "pendente") {
      if (st.cred && ["ativo", "restrito", "pausado_perfil"].includes(m.status)) {
        delete st.cred.expira;
        if (!confirmarNovaTv()) return;
      }
      clearTimeout(pollPendenteTimer);
      pollPendenteTimer = 0;
    } else {
      agendarPollPendente();
    }
    if (m.nomeTv && st.cred) {
      st.cred.nomeTv = m.nomeTv;
      salvarCredencial(st.cred);
    }
    if (m.status === "ativo" && m.estado) {
      const e = m.estado;
      const acentoPerfil = Number(m.perfil) || 1, acentoImersivo = e.acentoImersivo === 1 ? 1 : 0;
      if (st.cred && corValida(e) && (e.acento !== st.cred.acento || e.acentoTinta !== st.cred.acentoTinta ||
          e.acentoMarca !== st.cred.acentoMarca || acentoPerfil !== st.cred.acentoPerfil ||
          acentoImersivo !== (st.cred.acentoImersivo || 0))) {
        Object.assign(st.cred, { acento: e.acento, acentoTinta: e.acentoTinta, acentoMarca: e.acentoMarca,
          acentoPerfil, acentoImersivo });
        salvarCredencial(st.cred);
        if (typeof nPintarAcento !== "function") pintarAcento(e);
      }
      st.posLocal = Number(e.pos) || 0;
      st.posBaseEm = Date.now();
      if (e.salaId && st.salaSalaId && e.salaId !== st.salaSalaId) {
        st.salaUrl = ""; st.salaSalaId = ""; st.pedindoSala = false;
      }
      if (prevGer !== m.geracao || prevTela !== nextTela || document.activeElement?.id !== "query") {
        st.textoLocal = e.consulta || "";
      }
      if (e.grupoCod && e.grupoCod !== st.grupo.codigoSaida && !st.grupo.codForm && st.grupo.wsStatus === "idle") {
        st.grupo.codForm = fmtCod(e.grupoCod);
      }
      const imdbTv = e.resenhaImdb || e.imdb || "";
      if (imdbTv && imdbTv !== st.resenha.imdbAtivo && document.activeElement?.id !== "revText" &&
          !(st.resenha.imdbAtivo && (st.tab === "resenha" || st.tab === "letterboxd"))) {
        st.resenha.imdbAtivo = imdbTv;
        st.resenha.tituloAtivo = e.titulo || imdbTv;
        st.resenha.posterAtivo = e.poster || "";
        if (st.tab === "resenha" && st.resenha.carregadoImdb !== imdbTv) {
          carregarResenhaServidor(imdbTv);
        }
      }
      if (e.resenhaLinkLb && imdbTv && document.activeElement?.id !== "lbUrl") {
        st.lb.linkImdb = imdbTv;
        st.lb.linkUrl = e.resenhaLinkLb;
      }
      if (Number.isInteger(e.diarioTotal) && e.diarioTotal > 0) {
        st.lb.totalTitulos = e.diarioTotal;
      }
      if (st.vapidPublica && !(typeof nCompletarPrimeirosAvisos === "function" && nCompletarPrimeirosAvisos()) &&
          !swReg && st.pushEstado !== "busy") detectarPush();
      sincronizarPassagem();
      talvezInstalar(nextTela);
    } else {
      st.textoLocal = "";
      if (!diarioDoDono(m) && (m.status === "restrito" || m.status === "pausado_perfil")) {
        st.lb.versaoLeitura += 1;
        st.lb.pendentes = null;
        st.lb.msgImport = "";
      }
    }

    const inp = $("query");
    if (
      inp &&
      document.activeElement === inp &&
      st.tab === "controle" &&
      m.status === "ativo" &&
      nextTela === "busca" &&
      prevStatus === "ativo" &&
      prevTela === "busca" &&
      !mudouSessao && prev.tvOnline === m.tvOnline &&
      prevFoco === nextFoco &&
      !m.estado?.campoId
    ) {
      atualizarCabecalho();
      return;
    }
    if (!mudouSessao && document.activeElement?.id === "revText" && st.tab === "resenha" && m.status === "ativo") {
      atualizarCabecalho();
      return;
    }
    render();
    return;
  }
  if (m.t === "chamado") {
    st.chamado = m.motivo === "cancelado" ? null : m;
    st.tab = abaDoMotivo(m.motivo) || st.tab;
    if (st.chamado) st.instalar = false;
    if (m.id) enviarWs({ t: "chamado_aberto", id: m.id });
    if (m.motivo === "chamar_texto") {   // o campo aberto na TV e a propria resposta: nada por cima dele
      st.chamado = null;
      if (typeof nLargaPagina === "function") nLargaPagina();
      render();
      $("nTexto")?.focus();
      return;
    }
    render();
    if (m.motivo === "chamar_busca") $("query")?.focus();
    return;
  }
  if (m.t === "entrar_sala" && typeof m.url === "string" && m.url.startsWith("/j/")) {
    st.salaUrl = m.url;
    st.salaSalaId = m.salaId || "";
    const deviaAbrir = st.pedindoSala;
    st.pedindoSala = false;
    if (deviaAbrir) { location.href = m.url; return; }
    render();
    return;
  }
  if (m.t === "cofre") { if (typeof nRecebeCofre === "function") nRecebeCofre(m); return; }
  if (m.t === "recusado") {
    if (m.motivo === "revogado" || m.motivo === "recusado_tv") {
      desconectarLocal(m.motivo === "recusado_tv" ? T.recusadoTv : T.revogado);
      return;
    }
    const porque = { rapido: T.recRapido, sem_foco: T.recFoco, geracao: T.recGeracao, perfil: T.recPerfil }[m.motivo];
    if (porque) dizer(porque);
  }
}

// Sair pelo celular tambem encerra o pareamento no servidor, para os avisos pararem.
function sairDaTv() {
  const cred = st.cred, voltando = !!tvAnterior;
  enviarWs({ t: "desconectar" });
  desconectarLocal("");
  if (!voltando && !st.cred) salvarDetalhes(false);
  if (!cred) return;
  const cancelarPush = () => { if (!voltando && !st.cred) return cancelarAssinaturaPushLocal(); };
  encerrarVinculo(cred).catch(() => {}).then(cancelarPush);
}

function desconectarLocal(motivo = "") {
  if (adotarVinculoDeOutraAba()) return;
  const saindo = st.cred;
  limparTransporte();
  limparCodigoDaUrl();
  if (tvAnterior) {
    st.cred = tvAnterior;
    tvAtiva = st.cred.tvId;
    tvAnterior = null;
    salvarTvAtivaSessao();
    persistirEstadoTvs(true);
    pintarAcento(st.cred);
    render();
    if (motivo) dizer(motivo);
    retomarTv();
    return;
  }
  if (saindo) {
    const fallback = removerVinculoLocal(saindo.tvId);
    if (fallback) {
      st.cred = fallback;
      st.erroParear = "";
      pintarAcento(fallback);
      deixarPassagem();
      render();
      // O controle da outra TV so e anunciado depois que a sessao dela renovar.
      const saiu = fmt(T.tvDesconectadaNome, { n: saindo.nomeTv || T.tvPadrao }), destino = fallback.nomeTv || T.tvPadrao;
      if (motivo) dizer(saiu);
      retomarTv(motivo ? () => dizer(saiu + " " + fmt(T.controleTv, { n: destino })) : undefined);
      return;
    }
  }
  st.cred = null;
  tvAtiva = "";
  salvarTvAtivaSessao();
  st.erroParear = motivo || "";
  deixarPassagem();
  (async () => (await caches.open("nuvio-prefs")).delete(PREF_CRED))().catch(() => {});
  cancelarAssinaturaPushLocal();
  render();
}

// ---- Grupo (Votar em grupo via /v1/grupo/celular/entrar + /grupo/ws) --------
async function entrarGrupo(codigoRaw) {
  if (st.grupo.conectando || (st.cred && st.snap?.status !== "ativo")) return;
  const codigo = String(codigoRaw || st.grupo.codForm || "").replace(/\\D/g, "").slice(0, 6);
  if (codigo.length !== 6) {
    st.grupo.erro = T.grupoCodInvalido;
    render();
    return;
  }
  const nome = (st.grupo.nomeForm || st.cred?.nomeCel || "").trim().slice(0, 32) || nomePadraoCel();
  const pedido = ++st.grupo.pedido;
  st.grupo.conectando = true;
  st.grupo.perfil = st.cred ? st.snap.perfil || 1 : 0;
  st.grupo.erro = "";
  st.grupo.aviso = "";
  render();
  try {
    const corpo = { codigo, nome };
    if (st.cred) {
      corpo.tvId = st.cred.tvId;
      corpo.celId = st.cred.celId;
      corpo.celSegredo = st.cred.celSegredo;
    }
    const res = await postApi("/v1/grupo/celular/entrar", corpo);
    if (pedido !== st.grupo.pedido) return;
    if (!res.ok || !res.dados || !res.dados.bilhete) {
      st.grupo.erro = res.status === 429 ? T.muitasTentativas : (res.status === 404 || res.status === 400 ? T.grupoNaoEncontrado : T.grupoErroEntrar);
      st.grupo.conectando = false;
      render();
      return;
    }
    const d = res.dados;
    st.grupo.conectando = false;
    st.grupo.grupoId = d.id || "";
    st.grupo.codigo = d.codigo || codigo;
    st.grupo.codForm = fmtCod(st.grupo.codigo);
    st.grupo.pessoaId = d.pessoaId || "";
    st.grupo.nomeForm = d.nome || nome;
    st.grupo.bilhete = d.bilhete;
    st.grupo.wsUrl = d.ws || "";
    st.grupo.snap = null;
    if (MODO_INICIAL === "grupo") limparCodigoDaUrl();
    salvarGrupoSessao({
      celId: st.cred?.celId || "",
      perfil: st.grupo.perfil,
      id: st.grupo.grupoId,
      codigo: st.grupo.codigo,
      pessoaId: st.grupo.pessoaId,
      nome: st.grupo.nomeForm,
      bilhete: st.grupo.bilhete,
      ws: st.grupo.wsUrl,
    });
    conectarGrupoWs();
  } catch {
    if (pedido !== st.grupo.pedido) return;
    st.grupo.conectando = false;
    st.grupo.erro = T.grupoErroEntrar;
    render();
  }
}

function wsDestinoGrupo() {
  const b = encodeURIComponent(st.grupo.bilhete);
  if (st.grupo.wsUrl) {
    const sep = st.grupo.wsUrl.includes("?") ? "&" : "?";
    return st.grupo.wsUrl + sep + "b=" + b;
  }
  const proto = location.protocol === "https:" ? "wss://" : "ws://";
  return proto + location.host + "/grupo/ws?b=" + b;
}

function conectarGrupoWs() {
  if (!st.grupo.bilhete) return;
  fecharGrupoWs();
  st.grupo.wsStatus = "connecting";
  render();
  try {
    gWs = new WebSocket(wsDestinoGrupo());
  } catch {
    st.grupo.wsStatus = "offline";
    render();
    return;
  }
  gWs.onopen = () => {
    st.grupo.tentativa = 0;
    st.grupo.wsStatus = "online";
    render();
  };
  gWs.onmessage = (ev) => {
    let m;
    try { m = JSON.parse(ev.data); } catch { return; }
    if (!m || typeof m.t !== "string") return;
    if (m.t === "grupo") {
      st.grupo.snap = m;
      st.grupo.abrindoTv = false;
      render();
      return;
    }
    if (m.t === "recusado") {
      if (m.motivo === "super_voto_usado") st.grupo.aviso = T.grupoSuperRecusado;
      else if (m.motivo === "pilha_vazia") st.grupo.aviso = T.grupoPilhaVazia;
      else if (m.motivo === "encerrada") { sairGrupoLocal(T.grupoEncerrado); return; }
      render();
      return;
    }
    if (m.t === "grupo_fim") {
      sairGrupoLocal(T.grupoEncerrado);
      return;
    }
    if (m.t === "grupo_sala") {
      st.grupo.abrindoTv = false;
      render();
    }
  };
  gWs.onclose = (ev) => {
    gWs = null;
    if (!st.grupo.bilhete) return;
    if (ev.code === 4409) { sairGrupoLocal(T.grupoCheio); return; }
    if (ev.code === 4401 || ev.code === 4403 || ev.code === 4404 || ev.code === 4410) {
      sairGrupoLocal(ev.code === 4410 ? T.grupoEncerrado : T.grupoNaoEncontrado);
      return;
    }
    if (ev.code === 4001) {
      st.grupo.wsStatus = "substituido";
      render();
      return;
    }
    st.grupo.wsStatus = "offline";
    render();
    if (st.grupo.tentativa < 5) {
      st.grupo.tentativa += 1;
      gReconTimer = setTimeout(() => conectarGrupoWs(), Math.min(15000, 1000 * (2 ** st.grupo.tentativa)));
    }
  };
}

function sairGrupoLocal(erroMsg = "", atualizar = true) {
  fecharGrupoWs();
  ++st.grupo.pedido;
  st.grupo.perfil = 0;
  st.grupo.conectando = false;
  st.grupo.tentativa = 0;
  salvarGrupoSessao(null);
  st.grupo.bilhete = "";
  st.grupo.wsUrl = "";
  st.grupo.grupoId = "";
  st.grupo.codigoSaida = st.grupo.codigo;
  st.grupo.codigo = "";
  st.grupo.codForm = "";
  st.grupo.pessoaId = "";
  st.grupo.sugestaoTxt = "";
  st.grupo.snap = null;
  st.grupo.wsStatus = "idle";
  st.grupo.erro = erroMsg || "";
  st.grupo.aviso = "";
  st.grupo.abrindoTv = false;
  if (atualizar) render();
}

// ---- Resenha & Letterboxd API -----------------------------------------------
// No modo infantil, o servidor determina o dono pelo vínculo. Nunca enviar
// o perfil da criança, nem usar o que está na TV ou no Grupo para o Diário.
function diarioDoDono(s = st.snap) {
  return !!(s && s.status === "restrito" && (s.tela || s.estado?.tela) === "infantil");
}
function diarioDisponivel() {
  return !!(st.cred && (st.snap?.status === "ativo" || diarioDoDono()));
}
function perfilDiario() {
  if (!diarioDisponivel()) throw new Error("diario indisponivel");
  return diarioDoDono() ? { diarioDono: 1 } : { diarioDono: 0, perfil: st.snap.perfil || 1 };
}
// O WS pode anunciar o perfil antes de a TV confirmar a troca no servidor.
// Só este 409 é seguro de repetir. Os demais erros ainda exigem decisão do usuário.
async function postDiario(rota, dados) {
  const escopo = st.lb, cred = st.cred;
  for (let rodada = 0; ; rodada++) {
    if (escopo !== st.lb || cred !== st.cred || !diarioDisponivel()) throw new Error("perfil mudou");
    const r = await postApi(rota, dados);
    if (rodada >= 2 || r.status !== 409 || r.dados?.codigo !== "perfil_em_transicao") return r;
    await new Promise((ok) => setTimeout(ok, 500 * (rodada + 1)));
  }
}
function titulosDisponiveisResenha() {
  const lista = [];
  const vistos = new Set();
  const add = (imdb, titulo, poster, midia) => {
    if (!imdb || !/^tt\\d{1,12}$/.test(imdb) || vistos.has(imdb)) return;
    vistos.add(imdb);
    lista.push({ imdb, titulo: titulo || imdb, poster: poster || "", midia: midia === "series" ? "series" : "movie" });
  };
  if (!diarioDisponivel()) return lista;
  if (diarioDoDono()) {
    for (const x of st.lb.titulos) add(x.imdb, x.titulo, "", x.midia);
    return lista;
  }
  const e = st.snap?.estado;
  if (e) {
    add(e.resenhaImdb || e.imdb, e.titulo || e.grupoVencedor || e.resenhaImdb || e.imdb, e.poster);
    if (e.imdb && e.imdb !== e.resenhaImdb) add(e.imdb, e.titulo || e.imdb, e.poster);
    if (Array.isArray(e.populares)) {
      for (const p of e.populares) add(p.imdb, p.titulo, p.poster);
    }
  }
  if (st.grupo?.snap?.vencedor?.imdb) {
    add(st.grupo.snap.vencedor.imdb, st.grupo.snap.vencedor.titulo, st.grupo.snap.vencedor.poster);
  }
  for (const x of st.lb.titulos) add(x.imdb, x.titulo, "", x.midia);
  if (st.resenha.imdbAtivo && !vistos.has(st.resenha.imdbAtivo)) {
    add(st.resenha.imdbAtivo, st.resenha.tituloAtivo, st.resenha.posterAtivo);
  }
  return lista;
}

function rascunhoAtual(imdb) {
  const id = imdb || st.resenha.imdbAtivo || "";
  if (!st.resenha.rascunhos[id]) {
    st.resenha.rascunhos[id] = { nota10: 8, amei: 0, tags: 0, texto: "", spoiler: 0, visivel: 1, salvando: false, salvo: false, erro: "" };
  }
  return st.resenha.rascunhos[id];
}

async function carregarResenhaServidor(imdb) {
  if (!st.cred || !imdb || !/^tt\\d{1,12}$/.test(imdb)) return;
  const resenha = st.resenha;
  resenha.carregadoImdb = imdb;
  const item = titulosDisponiveisResenha().find((x) => x.imdb === imdb);
  resenha.midia = item?.midia || "movie";
  if (rascunhoAtual(imdb).editado) return;
  try {
    const res = await postDiario("/v1/companion/celular/resenha/obter", {
      tvId: st.cred.tvId,
      celId: st.cred.celId,
      celSegredo: st.cred.celSegredo,
      ...perfilDiario(),
      imdb,
      midia: st.resenha.midia,
    });
    if (st.resenha !== resenha || resenha.carregadoImdb !== imdb || rascunhoAtual(imdb).editado) return;
    if (res.ok && res.dados) {
      const r = res.dados.resenha;
      if (r) {
        const d = rascunhoAtual(imdb);
        d.nota10 = Number.isInteger(r.nota10) ? r.nota10 : d.nota10;
        d.amei = r.amei ? 1 : 0;
        d.tags = Number.isInteger(r.tags) ? (r.tags & 4095) : d.tags;
        d.texto = typeof r.texto === "string" ? r.texto : d.texto;
        d.spoiler = r.spoiler ? 1 : 0;
        d.visivel = r.visivel === 0 ? 0 : 1;
        d.salvo = true;
      }
      if (res.dados.linkLb) {
        st.lb.linkImdb = imdb;
        st.lb.linkUrl = res.dados.linkLb;
      }
      render();
    }
  } catch {}
}

function notificarResenhaTv(imdb, d, linkLb = "") {
  if (!st.snap || st.snap.status !== "ativo") return;
  const msg = {
    t: "cmd",
    geracao: st.snap.geracao,
    op: "resenha_atualizada",
    imdb,
    nota10: d.nota10,
    spoiler: d.spoiler ? 1 : 0,
    visivel: d.visivel ? 1 : 0,
    amei: d.amei ? 1 : 0,
  };
  if (linkLb) msg.linkLb = linkLb;
  enviarWs(msg);
}

function editarResenha(d) {
  d.versao = (d.versao || 0) + 1;
  d.editado = true;
  if (d.salvo) {
    // Nota e texto mudam sem remontar o formulário para preservar o cursor.
    const salvar = document.querySelector?.('[data-act="rev-save"]');
    if (salvar?.lastChild?.nodeType === 3) salvar.lastChild.textContent = T.resenhaSalvar;
  }
  d.salvo = false;
}
async function salvarResenha() {
  const resenha = st.resenha;
  const imdb = resenha.imdbAtivo;
  if (!st.cred || !imdb) return;
  const d = rascunhoAtual(imdb);
  if (d.salvando || popcount12(d.tags) > 3) return;
  const versao = d.versao;
  d.salvando = true;
  d.erro = "";
  render();
  try {
    const res = await postDiario("/v1/companion/celular/resenha", {
      tvId: st.cred.tvId,
      celId: st.cred.celId,
      celSegredo: st.cred.celSegredo,
      ...perfilDiario(),
      imdb,
      midia: st.resenha.midia,
      nota10: d.nota10,
      amei: d.amei ? 1 : 0,
      tags: d.tags & 4095,
      texto: d.texto.slice(0, 500),
      spoiler: d.spoiler ? 1 : 0,
      visivel: d.visivel ? 1 : 0,
    });
    if (st.resenha !== resenha) return;
    d.salvando = false;
    if (!res.ok) {
      d.erro = T.resenhaErro;
      render();
      return;
    }
    // Se a pessoa continuou escrevendo enquanto salvava, a confirmação
    // pertence ao texto anterior e a edição atual ainda pode ser salva.
    d.salvo = versao === d.versao;
    if (d.salvo) notificarResenhaTv(imdb, d);
    render();
  } catch {
    if (st.resenha !== resenha) return;
    d.salvando = false;
    d.erro = T.resenhaErro;
    render();
  }
}

async function carregarResumoDiario() {
  const lb = st.lb;
  if (!diarioDisponivel() || lb.resumoCarregado || lb.lendo) return;
  lb.lendo = true;
  lb.erroResumo = "";
  try {
    const res = await postDiario("/v1/companion/celular/diario/resumo", credCorpo({
      ...perfilDiario(), ...(diarioDoDono() ? {} : { incluirTitulos: 1 }),
    }));
    if (st.lb !== lb) return;
    if (res.ok && res.dados && (!diarioDoDono() || Array.isArray(res.dados.titulos))) {
      lb.resumoCarregado = true;
      lb.cofreLigado = res.dados.cofreLigado ? 1 : 0;
      lb.totalTitulos = Number(res.dados.totalTitulos) || 0;
      lb.titulos = (Array.isArray(res.dados.titulos) ? res.dados.titulos : []).filter((v) => v && v.imdb).slice(0, 40);
      if (st.tab === "resenha" && !st.resenha.imdbAtivo) {
        const id = titulosDisponiveisResenha()[0]?.imdb;
        if (id) { st.resenha.imdbAtivo = id; carregarResenhaServidor(id); }
      }
    } else {
      lb.erroResumo = diarioDoDono() && (res.status === 403 || res.ok) ? T.diarioParear : T.diarioErro;
    }
  } catch {
    lb.erroResumo = T.diarioErro;
  } finally {
    lb.lendo = false;
    if (st.lb === lb) render();
  }
}

async function lerArquivosLb(fileList) {
  const lb = st.lb;
  const ver = ++lb.versaoLeitura;
  st.lb.pendentes = null;
  st.lb.erroImport = false;
  st.lb.msgImport = T.lbLendo;
  render();
  try {
    const partes = {};
    const coletar = (caminho, txt) => {
      const segs = String(caminho || "").split("/");
      if (segs.includes("__MACOSX")) return;
      const nome = (segs.pop() || "").toLowerCase();
      if (nome === "diary.csv" || nome === "ratings.csv" || nome === "reviews.csv") {
        partes[nome.slice(0, -4)] = txt;
      }
    };
    for (const f of fileList) {
      if (/\\.zip$/i.test(f.name)) {
        const csvs = await lerZipLocal(await f.arrayBuffer());
        for (const [n, t] of Object.entries(csvs)) coletar(n, t);
      } else {
        coletar(f.name, await f.text());
      }
    }
    if (st.lb !== lb || ver !== lb.versaoLeitura) return;
    const linhas = linhasDoExport(partes);
    if (!linhas.length) {
      st.lb.pendentes = null;
      st.lb.erroImport = true;
      st.lb.msgImport = T.lbNenhumReg;
    } else {
      st.lb.pendentes = linhas;
      st.lb.erroImport = false;
      st.lb.msgImport = fmt(T.lbPrevia, { n: linhas.length });
    }
  } catch (err) {
    if (st.lb !== lb || ver !== lb.versaoLeitura) return;
    st.lb.pendentes = null;
    st.lb.erroImport = true;
    st.lb.msgImport = err && err.codigo === "sem_suporte" ? T.lbZipSemSuporte : T.lbErroLer;
  }
  render();
}

async function confirmarImportacaoLb() {
  const lb = st.lb;
  if (!st.cred || lb.importando || !lb.pendentes?.length) return;
  if (!st.lb.cofreLigado && !st.lb.ligarCofre) {
    st.lb.erroImport = true;
    st.lb.msgImport = T.lbCofreObrigatorio;
    render();
    return;
  }
  st.lb.importando = true;
  st.lb.erroImport = false;
  st.lb.msgImport = T.lbImportando;
  render();
  try {
    const todas = st.lb.pendentes;
    let casadas = 0, pendentes = 0, totalTitulos = st.lb.totalTitulos;
    for (let i = 0; i < todas.length; i += 400) {
      const lote = todas.slice(i, i + 400);
      const res = await postDiario("/v1/companion/celular/letterboxd/importar", {
        tvId: st.cred.tvId,
        celId: st.cred.celId,
        celSegredo: st.cred.celSegredo,
        ...perfilDiario(),
        linhas: lote,
        ligarCofre: (i === 0 && st.lb.ligarCofre) ? 1 : 0,
      });
      if (st.lb !== lb) return;
      if (!res.ok || !res.dados) {
        st.lb.importando = false;
        st.lb.erroImport = true;
        st.lb.msgImport = T.lbImportErro;
        render();
        return;
      }
      casadas += Number(res.dados.casadas) || 0;
      pendentes += Number(res.dados.pendentes) || 0;
      if (Number.isFinite(res.dados.totalTitulos)) totalTitulos = res.dados.totalTitulos;
      if (st.lb.ligarCofre) st.lb.cofreLigado = 1;
    }
    st.lb.importando = false;
    st.lb.pendentes = null;
    st.lb.totalTitulos = totalTitulos;
    st.lb.erroImport = false;
    st.lb.msgImport = fmt(T.lbImportOk, { c: casadas, p: pendentes });
    if (st.snap && st.snap.status === "ativo") {
      enviarWs({ t: "cmd", geracao: st.snap.geracao, op: "diario_atualizado", total: totalTitulos, casadas, pendentes });
    }
  } catch {
    if (st.lb !== lb) return;
    st.lb.importando = false;
    st.lb.erroImport = true;
    st.lb.msgImport = T.lbImportErro;
  }
  render();
}

async function baixarCsvLb() {
  const lb = st.lb;
  if (!st.cred) return;
  st.lb.baixando = true;
  st.lb.msgExport = T.lbBaixandoCsv;
  render();
  try {
    const res = await postDiario("/v1/companion/celular/letterboxd/exportar", {
      tvId: st.cred.tvId,
      celId: st.cred.celId,
      celSegredo: st.cred.celSegredo,
      ...perfilDiario(),
    });
    if (st.lb !== lb) return;
    const csv = res.csv || (res.dados && res.dados.csv) || "";
    if (!res.ok || !csv) {
      st.lb.baixando = false;
      st.lb.msgExport = T.lbCsvErro;
      render();
      return;
    }
    const blob = new Blob([csv], { type: "text/csv;charset=utf-8" });
    const u = URL.createObjectURL(blob);
    const a = document.createElement("a");
    a.href = u;
    a.download = "nuvio-letterboxd.csv";
    document.body.appendChild(a);
    a.click();
    a.remove();
    setTimeout(() => URL.revokeObjectURL(u), 1000);
    st.lb.baixando = false;
    st.lb.msgExport = T.lbCsvPronto;
  } catch {
    if (st.lb !== lb) return;
    st.lb.baixando = false;
    st.lb.msgExport = T.lbCsvErro;
  }
  render();
}

async function salvarLinkLb() {
  const lb = st.lb;
  const url = lb.linkUrl.trim();
  const imdb = st.lb.linkImdb || st.resenha.imdbAtivo || st.snap?.estado?.imdb || "";
  if (!st.cred || !linkReviewOk(url) || !imdb) return;
  st.lb.salvandoLink = true;
  st.lb.erroLink = false;
  st.lb.msgLink = "";
  render();
  try {
    const res = await postDiario("/v1/companion/celular/letterboxd/link", {
      tvId: st.cred.tvId,
      celId: st.cred.celId,
      celSegredo: st.cred.celSegredo,
      ...perfilDiario(),
      chave: imdb,
      imdb,
      url,
    });
    if (st.lb !== lb) return;
    st.lb.salvandoLink = false;
    if (!res.ok) {
      st.lb.erroLink = true;
      st.lb.msgLink = T.lbLinkErro;
      render();
      return;
    }
    st.lb.erroLink = false;
    st.lb.msgLink = T.lbLinkSalvo;
    notificarResenhaTv(imdb, rascunhoAtual(imdb), url);
  } catch {
    if (st.lb !== lb) return;
    st.lb.salvandoLink = false;
    st.lb.erroLink = true;
    st.lb.msgLink = T.lbLinkErro;
  }
  render();
}

// ---- Web Push ---------------------------------------------------------------
function urlB64ParaBytes(b64u) {
  const p = b64u.replace(/-/g, "+").replace(/_/g, "/");
  const bin = atob(p + "===".slice((p.length + 3) % 4));
  const out = new Uint8Array(bin.length);
  for (let i = 0; i < bin.length; i++) out[i] = bin.charCodeAt(i);
  return out;
}
function bytesParaB64u(buf) {
  const bytes = new Uint8Array(buf);
  let s = "";
  for (const b of bytes) s += String.fromCharCode(b);
  return btoa(s).replace(/\\+/g, "-").replace(/\\//g, "_").replace(/=+$/, "");
}
function pushSuportado() {
  return "Notification" in window && "serviceWorker" in navigator && "PushManager" in window;
}

async function cancelarAssinaturaPushLocal() {
  try {
    const reg = swReg || await navigator.serviceWorker?.getRegistration?.("/c");
    const sub = await reg?.pushManager.getSubscription();
    if (sub) await sub.unsubscribe();
  } catch {}
}

// Fica no Cache Storage porque o service worker nao le localStorage.
const PREF_DETALHES = "/c/pref/detalhes";
const PREF_CRED = "/c/pref/cred";
function credenciaisPushLocais() {
  return Object.values(estadoTvs.vinculos)
    .filter(credencialLocalValida)
    .map((c) => ({ tvId: c.tvId, celId: c.celId, celSegredo: c.celSegredo }));
}
function atualizarCachePush({ adicionar = "", remover = "" } = {}) {
  if (typeof caches === "undefined") return Promise.resolve(null);
  return (async () => {
    try {
      const cache = await caches.open("nuvio-prefs");
      const anterior = await cache.match(PREF_CRED);
      let dados = {};
      if (anterior) { try { dados = await anterior.json(); } catch {} }
      // Cache antigo nao tem a lista: era uma unica TV e ela tinha avisos.
      // Sem a lista, o service worker reassina todas as credenciais salvas.
      const push = new Set(Array.isArray(dados.push) ? dados.push : Object.keys(estadoTvs.vinculos));
      if (adicionar) push.add(adicionar);
      if (remover) push.delete(remover);
      for (const id of [...push]) if (!estadoTvs.vinculos[id]) push.delete(id);
      const credenciais = credenciaisPushLocais();
      if (!credenciais.length) { await cache.delete(PREF_CRED); return new Set(); }
      const chave = st.vapidPublica || (typeof dados.chave === "string" ? dados.chave : "");
      await cache.put(PREF_CRED, new Response(JSON.stringify({
        api: API_BASE, chave, credenciais, push: [...push],
      })));
      return push;
    } catch { return null; }
  })();
}
async function lerDetalhes() {
  try { return !!(await (await caches.open("nuvio-prefs")).match(PREF_DETALHES)); } catch { return false; }
}
async function pushPermitido(tvId) {
  try {
    const r = await (await caches.open("nuvio-prefs")).match(PREF_CRED);
    if (!r) return true; // Sem cache: instalacao antiga ou primeiro uso.
    const d = await r.json();
    return !Array.isArray(d.push) || d.push.includes(tvId);
  } catch { return true; }
}
async function salvarDetalhes(v) {
  try {
    const c = await caches.open("nuvio-prefs");
    if (v) await c.put(PREF_DETALHES, new Response("1")); else await c.delete(PREF_DETALHES);
  } catch {}
  st.detalhes = await lerDetalhes();
}

async function detectarPush() {
  if (!st.cred || !st.vapidPublica) return;
  if (typeof nAvisosInicio !== "undefined" && nAvisosInicio === "aguardaTV" && !nAtivo()) return;
  if (typeof nCompletarPrimeirosAvisos === "function" && nCompletarPrimeirosAvisos()) return;
  if (st.snap?.status === "pendente" || pushEmCurso === st.cred) return;
  if (!pushSuportado()) {
    if (EH_IOS && !instalado()) {
      st.pushEstado = "ios_hint";
      render();
    }
    return;
  }
  const cred = pushEmCurso = st.cred;
  try {
    await limparPushAnterior;
    if (st.cred !== cred) return;
    const reg = await navigator.serviceWorker.register("/c/sw.js", { scope: "/c" });
    if (st.cred !== cred) return;
    swReg = reg;
    if (Notification.permission === "denied") {
      st.pushEstado = "denied";
      render();
      return;
    }
    const sub = await reg.pushManager.getSubscription();
    if (sub && st.cred === cred) {
      if (!(await pushPermitido(cred.tvId))) {
        if (st.cred !== cred) return;
        st.detalhes = false;
        st.pushEstado = "idle";
        render();
        return;
      }
      const ok = await enviarAssinaturaPush(sub, { lembrar: false });
      const detalhes = ok && await lerDetalhes();
      if (st.cred !== cred) return;
      st.detalhes = !!detalhes;
      st.pushEstado = ok ? "ok" : "erro";
      render();
    }
  } catch {
    if (st.cred === cred) { st.pushEstado = "erro"; render(); }
  } finally {
    if (pushEmCurso === cred) pushEmCurso = null;
  }
}

async function assinarPushDe(cred, sub) {
  const kP256 = sub.getKey("p256dh");
  const kAuth = sub.getKey("auth");
  if (!kP256 || !kAuth) return false;
  const res = await postApi("/v1/companion/push/assinar", {
    tvId: cred.tvId,
    celId: cred.celId,
    celSegredo: cred.celSegredo,
    endpoint: sub.endpoint,
    p256dh: bytesParaB64u(kP256),
    auth: bytesParaB64u(kAuth),
  });
  return res.ok;
}
async function enviarAssinaturaPush(sub, { lembrar = true } = {}) {
  if (!st.cred || !sub) return false;
  const cred = st.cred;
  const ok = await assinarPushDe(cred, sub);
  if (st.cred !== cred) return false;
  // O service worker usa isto se o navegador trocar a assinatura com o app fechado.
  if (ok) {
    if (lembrar) atualizarCachePush({ adicionar: cred.tvId });
    else atualizarCachePush();
  }
  return ok;
}

async function ativarAvisos() {
  if (!st.cred || !st.vapidPublica) return;
  if (!pushSuportado()) {
    st.pushEstado = "ios_hint";
    render();
    return;
  }
  st.pushEstado = "busy";
  const cred = st.cred;
  st.avisoErro = "";
  render();
  try {
    // Primeira espera do toque: o iPhone so aceita o pedido logo depois dele.
    const perm = Notification.permission === "granted" ? "granted" : await Notification.requestPermission();
    if (st.cred !== cred) return;
    if (perm !== "granted") {
      st.pushEstado = perm === "denied" ? "denied" : "idle";
      render();
      return;
    }
    const reg = swReg || (await navigator.serviceWorker.register("/c/sw.js", { scope: "/c" }));
    if (st.cred !== cred) return;
    swReg = reg;
    await navigator.serviceWorker.ready;
    let sub = await reg.pushManager.getSubscription();
    if (st.cred !== cred) return;
    if (!sub) {
      sub = await reg.pushManager.subscribe({
        userVisibleOnly: true,
        applicationServerKey: urlB64ParaBytes(st.vapidPublica),
      });
    }
    if (st.cred !== cred) return;
    const ok = await enviarAssinaturaPush(sub);
    if (st.cred !== cred) return;
    st.pushEstado = ok ? "ok" : "erro";
  } catch {
    if (st.cred !== cred) return;
    st.pushEstado = "erro";
  }
  render();
}

// ---- Ajustes dos avisos ------------------------------------------------------
function credCorpo(extra) {
  return { tvId: st.cred.tvId, celId: st.cred.celId, celSegredo: st.cred.celSegredo, ...extra };
}
async function salvarPrefs(mudanca) {
  let fuso = "";
  try { fuso = Intl.DateTimeFormat().resolvedOptions().timeZone; } catch {}
  const res = await postApi("/v1/companion/push/preferencias", credCorpo({ ...mudanca, fuso }));
  const d = res.ok ? res.dados : null;
  if (d && d.tipos) st.prefs = { tipos: d.tipos, silencio: d.silencio };
  else dizer(T.avFalhou);
  render();
  return !!d;
}
async function abrirAjustesAvisos() {
  st.detalhes = await lerDetalhes();
  if (await salvarPrefs({})) { st.ajAvisos = true; render(); }
}
async function desligarAvisos() {
  const cred = st.cred;
  const res = await postApi("/v1/companion/push/cancelar", credCorpo());
  if (!res.ok) { dizer(T.avFalhou); return; }
  try {
    const restantes = await atualizarCachePush({ remover: cred.tvId });
    if (restantes && !restantes.size) {
      const cache = await caches.open("nuvio-prefs");
      const sub = await swReg?.pushManager.getSubscription();
      if (sub) await sub.unsubscribe();
      await cache.delete(PREF_CRED);
    }
  } catch {}
  st.ajAvisos = false;
  st.pushEstado = "idle";
  render();
}
const paraHora = (m) => String(Math.floor(m / 60)).padStart(2, "0") + ":" + String(m % 60).padStart(2, "0");
const deHora = (v) => Number(v.slice(0, 2)) * 60 + Number(v.slice(3, 5));
document.addEventListener("change", (ev) => {
  const k = ev.target?.dataset?.pref;
  if (!k || !st.prefs) return;
  if (k === "detalhes") { salvarDetalhes(ev.target.checked).then(render); return; }
  if (k === "silencio") { salvarPrefs({ silencio: ev.target.checked ? { ini: 1380, fim: 480 } : null }); return; }
  if (k === "ini" || k === "fim") {
    if (ev.target.value && st.prefs.silencio) salvarPrefs({ silencio: { ...st.prefs.silencio, [k]: deHora(ev.target.value) } });
    return;
  }
  salvarPrefs({ tipos: { [k]: ev.target.checked ? 1 : 0 } });
});
function renderAjustesAvisos() {
  if (!st.ajAvisos || !st.prefs) return "";
  const { tipos, silencio } = st.prefs;
  const linha = (k, rot, on) => '<label class="check"><input type="checkbox" data-pref="' + k + '" ' + (on ? "checked" : "") + '>' + esc(rot) + '</label>';
  const hora = (k, rot) => '<label class="check">' + esc(rot) + ' <input type="time" class="hora" data-pref="' + k + '" value="' + paraHora(silencio[k]) + '"></label>';
  return '<div class="folha" role="dialog" aria-modal="true" aria-label="' + esc(T.avTitulo) + '"><div class="ajustes">' +
    '<h2>' + esc(T.avTitulo) + '</h2>' +
    linha("texto", T.avTexto, tipos.texto) + linha("convites", T.avConvites, tipos.convites) +
    linha("votacao", T.avVotacao, tipos.votacao) + linha("resenha", T.avResenha, tipos.resenha) +
    linha("detalhes", T.avDetalhes, st.detalhes) + linha("silencio", T.avSilencio, silencio) +
    (silencio ? '<div class="push-row">' + hora("ini", T.avDas) + hora("fim", T.avAs) + '</div>' : '') +
    '<button type="button" class="primary" data-act="avisos-fechar">' + esc(T.pronto) + '</button>' +
    '<div class="push-row"><button type="button" class="ghost" data-act="avisos-teste">' + esc(T.avTestar) + '</button>' +
    '<button type="button" class="danger" data-act="avisos-desligar">' + esc(T.avDesligar) + '</button></div>' +
    '</div></div>';
}

// ---- Renderizacao -----------------------------------------------------------
function statusCabecalho() {
  const s = st.snap;
  if (!st.cred) {
    if (st.grupo.wsStatus === "online") return { cls: "", txt: T.statusConectado };
    if (st.grupo.wsStatus === "connecting") return { cls: "warn", txt: T.statusReconectando };
    return { cls: "off", txt: "" };
  }
  if (st.wsStatus === "substituido") return { cls: "warn", txt: T.statusOutraAba };
  if (st.wsStatus === "offline" || st.wsStatus === "connecting") return { cls: "warn", txt: st.wsStatus === "connecting" ? T.statusReconectando : T.statusOffline };
  if (!s && st.wsStatus === "idle") return { cls: "warn", txt: T.statusReconectando };
  if (s && s.status === "pendente") return { cls: "warn", txt: T.statusPendente };
  if (s && (s.status === "restrito" || s.status === "pausado_perfil")) return { cls: "off", txt: T.statusPausado };
  if (s && s.tvOnline === 0) return { cls: "off", txt: T.tvDesconectadaTitulo };
  return { cls: "", txt: T.statusConectado };
}

function atualizarCabecalho() {
  const el = $("connLine");
  if (!el) return;
  const info = statusCabecalho();
  el.innerHTML = '<i class="dot ' + info.cls + '"></i>' + esc(info.txt);
}

function renderAbas(desabilitadas) {
  const abas = [
    ["controle", T.abaControle],
    ["grupo", T.abaGrupo],
    ["resenha", T.abaResenha],
    ["letterboxd", T.abaLetterboxd],
  ];
  return '<nav class="tabs" aria-label="' + esc(T.abasAria) + '">' +
    abas.map(([k, rot]) =>
      '<button type="button" class="tab-btn" data-act="tab-' + k + '" aria-pressed="' + (st.tab === k ? "true" : "false") + '" ' +
      (desabilitadas ? "disabled" : "") + '>' + esc(rot) + '</button>'
    ).join("") +
    '</nav>';
}

function renderParear() {
  return '<div class="stack">' +
    '<span class="ey">Nuvio</span>' +
    '<h2>' + esc(T.conectarTitulo) + '</h2>' +
    '<p>' + esc(T.conectarSub) + '</p>' +
    '</div>' +
    '<form id="pairForm" class="stack" autocomplete="off">' +
    '<label class="stack"><span class="ey">' + esc(T.codLabel) + '</span>' +
    '<div class="field"><input id="codInput" class="code-input" inputmode="numeric" autocomplete="one-time-code" maxlength="7" placeholder="000 000" value="' + esc(st.codigoForm) + '"></div></label>' +
    '<label class="stack"><span class="ey">' + esc(T.nomeLabel) + '</span>' +
    '<div class="field">' + ic("phone") + '<input id="nomeInput" maxlength="40" placeholder="' + esc(T.celPadrao) + '" value="' + esc(st.nomeForm) + '"></div></label>' +
    '<button id="pairBtn" class="primary" type="submit" ' + (st.pareando ? "disabled" : "") + '>' + esc(st.pareando ? T.confirmandoTitulo : T.conectarBtn) + '</button>' +
    '</form>' +
    '<p class="erro" role="alert">' + esc(st.erroParear) + '</p>' +
    '<p class="mut">' + esc(T.conectarDica) + '</p>' +
    '<div class="footer-actions">' +
    '<button type="button" class="ghost" data-act="tab-grupo">' + ic("people") + ' ' + esc(T.ouIrGrupo) + '</button>' +
    '</div>';
}

function renderTrocaCodigo() {
  return '<div class="security">' + ic("tv") + '</div>' +
    '<div class="stack">' +
    '<h2>' + esc(T.substituirTitle) + '</h2>' +
    '<p>' + esc(fmt(T.substituirSub, { n: st.cred.nomeTv || T.tvPadrao, c: st.codigoUrl })) + '</p>' +
    '</div>' +
    '<div class="stack">' +
    '<button class="primary" type="button" data-act="usar-novo-codigo">' + esc(T.usarNovoCodigo) + '</button>' +
    '<button class="ghost" type="button" data-act="manter-tv">' + esc(T.voltarTvAtual) + '</button>' +
    '</div>';
}

function renderGuarda(icone, titulo, sub, extra = "") {
  return '<div class="security">' + ic(icone) + '</div>' +
    '<div class="stack"><h2>' + esc(titulo) + '</h2><p>' + esc(sub) + '</p></div>' + extra;
}

function renderHero(e) {
  const hasPoster = posterOk(e.poster);
  const bg = hasPoster
    ? 'style="background-image:linear-gradient(0deg,#090b0dea 0%,#090b0d33 95%),url(&quot;' + esc(e.poster) + '&quot;)"'
    : "";
  return '<section class="hero" ' + bg + '>' +
    '<span class="ey">' + esc(T.naTvAgora) + '</span>' +
    '<h2>' + esc(e.titulo || st.cred?.nomeTv || T.tvPadrao) + '</h2>' +
    (e.ep ? '<p>' + esc(e.ep) + '</p>' : '') +
    '</section>';
}

function renderCardSala(e) {
  const temSala = !!(e && e.salaId);
  if (!temSala && !st.salaUrl) return "";
  const membrosTxt = e && e.salaMax > 0 ? fmt(T.salaMembros, { a: e.salaMembros || 1, b: e.salaMax }) : "";
  const btnTxt = st.pedindoSala ? T.abrindoSala : T.entrarSala;
  return '<section class="room-card">' +
    '<span class="ey">' + esc(T.assistirJuntos) + '</span>' +
    '<h3>' + esc((e && e.titulo) || T.salaAberta) + '</h3>' +
    '<p>' + esc(membrosTxt || T.salaSub) + '</p>' +
    '<button class="primary" type="button" data-act="entrar-sala" ' + (st.pedindoSala ? "disabled" : "") + '>' + esc(btnTxt) + '</button>' +
    '</section>';
}

function renderCardEspelhoGrupo(e) {
  if (!e || !e.grupoCod) return "";
  const deuMatch = e.grupoFase === "match" && e.grupoVencedor;
  return '<section class="room-card">' +
    '<span class="ey">' + esc(T.grupoEspelhoAtivo) + '</span>' +
    '<h3>' + esc(e.grupoVencedor || fmtCod(e.grupoCod)) + '</h3>' +
    '<p>' + esc(fmtCod(e.grupoCod)) + (e.grupoMembros ? ' · ' + e.grupoMembros + ' ' + esc(T.grupoParticipantes.toLowerCase()) : '') + '</p>' +
    '<div class="row">' +
    '<button type="button" class="' + (deuMatch ? "ghost" : "primary") + '" data-act="ir-grupo-espelho">' + esc(fmt(T.grupoEntrarDaTv, { c: fmtCod(e.grupoCod) })) + '</button>' +
    (deuMatch ? '<button type="button" class="primary" data-act="g-abrir-tv-espelho">' + esc(T.grupoAbrirTv) + '</button>' : '') +
    '</div>' +
    '</section>';
}

function renderBusca(s, e) {
  const foco = s.focoTeclado;
  const bloqueado = !!(foco && foco.celId && foco.celId !== st.cred?.celId);
  const nomeOutro = foco && foco.nome ? foco.nome : T.celPadrao;
  const chips = (Array.isArray(e.recentes) ? e.recentes : []).slice(0, 6);
  const pops = Array.isArray(e.populares) ? e.populares.slice(0, 3) : [];

  return '<div class="stack"><span class="ey">' + esc(s.nomeTv || T.tvPadrao) + '</span><h2>' + esc(T.buscarTitulo) + '</h2></div>' +
    '<label class="field">' + ic("search") +
    '<input id="query" type="search" aria-label="' + esc(T.buscarPlaceholder) + '" autocomplete="off" placeholder="' + esc(T.buscarPlaceholder) + '" value="' + esc(st.textoLocal) + '" ' + (bloqueado ? "disabled" : "") + '>' +
    '</label>' +
    (bloqueado
      ? '<div class="notice"><p>' + esc(fmt(T.outroDigitando, { n: nomeOutro })) + '</p><button type="button" data-act="assumir-foco">' + esc(T.assumirTeclado) + '</button></div>'
      : '<p>' + esc(T.buscarDica) + '</p>') +
    (chips.length ? '<div class="stack"><h3>' + esc(T.buscasRapidas) + '</h3><div class="suggest">' +
    chips.map((c) => '<button type="button" data-quick="' + esc(c) + '" ' + (bloqueado ? "disabled" : "") + '>' + esc(c) + '</button>').join("") +
    '</div></div>' : '') +
    (pops.length
      ? '<div class="stack"><span class="ey">' + esc(T.popularesNaTv) + '</span><div class="mini-posters">' +
        pops.map((p) => {
          const okImg = posterOk(p.poster);
          const capa = okImg
            ? '<span class="cover" style="background-image:url(&quot;' + esc(p.poster) + '&quot;)"></span>'
            : '<span class="cover">' + esc(p.titulo) + '</span>';
          return '<figure>' + capa + '<figcaption>' + esc(p.titulo) + '</figcaption></figure>';
        }).join("") +
        '</div></div>'
      : '') +
    renderCardEspelhoGrupo(e) +
    renderCardSala(e);
}

function renderPlayer(e) {
  const dur = Math.max(0, Number(e.dur) || 0);
  const pos = Math.min(dur || Infinity, Math.max(0, Number(st.posLocal) || 0));
  const pct = dur > 0 ? Math.min(100, Math.round((100 * pos) / dur)) : 0;
  const legOpts = Array.isArray(e.legendas) && e.legendas.length ? e.legendas : [e.legenda || T.desligadas, T.desligadas].filter((v, i, a) => v && a.indexOf(v) === i);
  const audOpts = Array.isArray(e.audios) && e.audios.length ? e.audios : [e.audio || T.original, T.original].filter((v, i, a) => v && a.indexOf(v) === i);

  return renderHero(e) +
    '<div><div class="progress"><i id="progBar" style="width:' + pct + '%"></i></div>' +
    '<div class="row between time"><span id="progCur">' + fmtTempo(pos) + '</span><span>' + (dur > 0 ? fmtTempo(dur) : "--:--") + '</span></div></div>' +
    '<div class="transport">' +
    '<button type="button" data-cmd="seek_rel" data-delta="-10">' + esc(T.voltar10) + '</button>' +
    '<button type="button" class="primary" data-cmd="' + (e.tocando ? "pausa" : "play") + '">' + ic(e.tocando ? "pause" : "play") + ' ' + esc(e.tocando ? T.pausar : T.continuar) + '</button>' +
    '<button type="button" data-cmd="seek_rel" data-delta="10">' + esc(T.avancar10) + '</button>' +
    '</div>' +
    '<label class="line">' + esc(T.legendas) + '<select id="selLegenda">' +
    legOpts.map((o) => '<option value="' + esc(o) + '" ' + (o === e.legenda ? "selected" : "") + '>' + esc(o) + '</option>').join("") +
    '</select></label>' +
    '<label class="line">' + esc(T.audio) + '<select id="selAudio">' +
    audOpts.map((o) => '<option value="' + esc(o) + '" ' + (o === e.audio ? "selected" : "") + '>' + esc(o) + '</option>').join("") +
    '</select></label>' +
    renderCardSala(e);
}

function renderSerie(e) {
  return renderHero(e) +
    (e.trava ? '<div class="row"><b>' + ic("lock") + ' ' + esc(T.travaAtiva) + '</b></div>' : '') +
    '<div class="row">' +
    '<button type="button" class="primary" data-cmd="assistir">' + ic("play") + ' ' + esc(T.assistirNaTv) + '</button>' +
    '<button type="button" data-cmd="salvar">' + esc(e.salvo ? T.salvo : T.salvar) + '</button>' +
    '</div>' +
    renderCardEspelhoGrupo(e) +
    renderCardSala(e);
}

function renderHome(s, e) {
  return '<div class="stack"><span class="ey">' + esc(s.nomeTv || T.tvPadrao) + '</span>' +
    '<h2>' + esc(T.homeTitulo) + '</h2>' +
    '<p>' + esc(T.homeSub) + '</p></div>' +
    '<div class="row"><button type="button" class="primary" data-cmd="abrir_busca">' + ic("search") + ' ' + esc(T.abrirBusca) + '</button></div>' +
    renderCardEspelhoGrupo(e) +
    renderCardSala(e);
}

function renderGrupoModulo() {
  const g = st.grupo;
  const gs = g.snap;
  const eTv = st.snap && st.snap.status === "ativo" ? st.snap.estado : null;

  if (!gs || g.wsStatus === "idle" || g.wsStatus === "encerrada") {
    const atalhoTv = eTv && eTv.grupoCod
      ? '<div class="panel"><span class="ey">' + esc(T.grupoEspelhoAtivo) + '</span>' +
        '<h3>' + esc(fmtCod(eTv.grupoCod)) + (eTv.grupoVencedor ? ' · ' + esc(eTv.grupoVencedor) : '') + '</h3>' +
        '<button type="button" class="primary" data-act="grupo-entrar-tv">' + esc(fmt(T.grupoEntrarDaTv, { c: fmtCod(eTv.grupoCod) })) + '</button></div>'
      : "";
    return '<div class="stack"><span class="ey">' + esc(T.grupoEyebrow) + '</span>' +
      '<h2>' + esc(T.grupoEntrarTitulo) + '</h2>' +
      '<p>' + esc(T.grupoEntrarSub) + '</p></div>' +
      atalhoTv +
      '<form id="grupoForm" class="stack" autocomplete="off">' +
      '<label class="stack"><span class="ey">' + esc(T.grupoCodLabel) + '</span>' +
      '<div class="field"><input id="gCodInput" class="code-input" inputmode="numeric" maxlength="7" placeholder="000 000" value="' + esc(g.codForm) + '"></div></label>' +
      '<label class="stack"><span class="ey">' + esc(T.grupoSeuNome) + '</span>' +
      '<div class="field"><input id="gNomeInput" maxlength="32" placeholder="' + esc(T.celPadrao) + '" value="' + esc(g.nomeForm) + '"></div></label>' +
      '<button type="submit" class="primary" ' + (g.conectando ? "disabled" : "") + '>' + esc(g.conectando ? T.grupoEntrando : T.grupoEntrarBtn) + '</button>' +
      '</form>' +
      '<p class="erro" role="alert">' + esc(g.erro || g.aviso) + '</p>' +
      (!st.cred ? '<button type="button" class="textbtn" data-act="ir-parear">' + esc(T.irParearTv) + '</button>' : '');
  }

  let corpo = "";
  const pilha = Array.isArray(gs.pilha) ? gs.pilha : [];
  const membros = Array.isArray(gs.membros) ? gs.membros : [];
  const meusVotos = gs.meusVotos || {};
  const avisoHtml = g.aviso ? '<p class="status-msg warn" role="status">' + esc(g.aviso) + '</p>' : '';

  if (gs.fase === "montando") {
    corpo = '<div class="stack"><span class="ey">' + esc(T.grupoEyebrow) + ' · ' + esc(fmtCod(gs.codigo)) + '</span>' +
      '<h2>' + esc(T.grupoMontandoTitulo) + '</h2>' +
      '<p>' + esc(T.grupoMontandoSub) + '</p></div>' +
      '<div class="panel"><h3>' + esc(pilha.length ? fmt(T.grupoTitulosPilha, { n: pilha.length }) : T.grupoPilhaVazia) + '</h3>' +
      (pilha.length ? '<div class="mini-posters">' + pilha.slice(0, 6).map((c) => {
        const capa = posterOk(c.poster)
          ? '<span class="cover" style="background-image:url(&quot;' + esc(c.poster) + '&quot;)"></span>'
          : '<span class="cover">' + esc(c.titulo) + '</span>';
        return '<figure>' + capa + '<figcaption>' + esc(c.titulo) + '</figcaption></figure>';
      }).join("") + '</div>' : '') +
      '<div class="section-sep"><span class="ey">' + esc(T.grupoParticipantes) + ' (' + membros.length + ')</span>' +
      '<div class="suggest">' + membros.map((m) => '<span>' + esc(m.nome) + '</span>').join(" · ") + '</div></div>' +
      '<form id="gSugerirForm" class="section-sep" autocomplete="off">' +
      '<label class="stack" style="gap:4px"><span class="ey">' + esc(T.grupoSugerirLabel) + '</span>' +
      '<div class="field"><input id="gSugerirInput" maxlength="100" placeholder="' + esc(T.grupoSugerirPh) + '" value="' + esc(g.sugestaoTxt) + '"></div></label>' +
      '<button type="submit">' + esc(T.grupoSugerirBtn) + '</button>' +
      '</form>' +
      '</div>';
  } else if (gs.fase === "votando") {
    const proxima = pilha.find((c) => meusVotos[c.id] === undefined);
    const respondidas = Object.keys(meusVotos).length;
    const superUsado = !!gs.meuSuperVotoUsado;

    let blocoCarta = "";
    if (proxima) {
      const hasPoster = posterOk(proxima.poster);
      const bg = hasPoster
        ? 'style="background-image:linear-gradient(0deg,#090b0dea 0%,#090b0d44 95%),url(&quot;' + esc(proxima.poster) + '&quot;)"'
        : "";
      const meta = [proxima.ano || "", proxima.durLabel || "", ...(proxima.generos || [])].filter(Boolean).join(" · ");
      blocoCarta = '<div class="stack"><span class="ey">' + esc(T.grupoEyebrow) + '</span><h2>' + esc(T.grupoVoceTopa) + '</h2></div>' +
        '<article class="artcard" ' + bg + '>' +
        '<span class="ey">' + esc(fmt(T.grupoCartaDe, { a: respondidas + 1, b: pilha.length })) + '</span>' +
        '<h2>' + esc(proxima.titulo) + '</h2>' +
        (meta ? '<p>' + esc(meta) + '</p>' : '') +
        '</article>' +
        '<div class="votes">' +
        '<button type="button" data-act="g-votar" data-carta="' + esc(proxima.id) + '" data-voto="0">' + esc(T.grupoPasso) + '</button>' +
        '<button type="button" data-act="g-votar" data-carta="' + esc(proxima.id) + '" data-voto="2" ' + (superUsado ? "disabled" : "") + '>' + esc(T.grupoSuper) + '</button>' +
        '<button type="button" class="primary" data-act="g-votar" data-carta="' + esc(proxima.id) + '" data-voto="1">' + esc(T.grupoTopo) + '</button>' +
        '</div>' +
        '<div class="row between"><small class="mut">' + esc(superUsado ? T.grupoSuperUsado : T.grupoSuperDica) + '</small>' +
        (respondidas > 0 ? '<button type="button" class="textbtn" data-act="g-desfazer">' + esc(T.grupoDesfazer) + '</button>' : '') +
        '</div>';
    } else {
      blocoCarta = '<div class="stack"><span class="ey">' + esc(T.grupoEyebrow) + '</span>' +
        '<h2>' + esc(T.grupoVotosEnviados) + '</h2>' +
        '<p>' + esc(T.grupoAguardandoOutros) + '</p>' +
        (respondidas > 0 ? '<button type="button" class="textbtn" data-act="g-desfazer">' + esc(T.grupoDesfazer) + '</button>' : '') +
        '</div>';
    }

    const progHtml = '<div class="panel"><span class="ey">' + esc(T.grupoProgressoGrupo) + '</span>' +
      membros.map((m) => {
        const pct = m.total > 0 ? Math.round((100 * m.respondidas) / m.total) : 0;
        return '<div class="stack" style="gap:3px"><div class="row between"><small>' + esc(m.nome) + '</small><small class="mut">' + esc(fmt(T.grupoCartasResp, { a: m.respondidas, b: m.total })) + '</small></div>' +
          '<div class="progress"><i style="width:' + pct + '%"></i></div></div>';
      }).join("") +
      '</div>';

    corpo = blocoCarta + avisoHtml + progHtml;
  } else if (gs.fase === "desempate") {
    const cands = gs.desempate?.candidatos || [];
    const cont = gs.desempate?.votosContagem || {};
    const meuVoto = gs.desempate?.meuVoto || "";
    corpo = '<div class="stack"><span class="ey">' + esc(T.grupoEyebrow) + '</span>' +
      '<h2>' + esc(T.grupoEmpateTitulo) + '</h2>' +
      '<p>' + esc(T.grupoEmpateSub) + '</p></div>' +
      '<div class="stack">' + cands.map((c) => {
        const votado = meuVoto === c.id;
        return '<div class="panel">' +
          '<div class="row between"><h3>' + esc(c.titulo) + '</h3><small class="mut">' + esc(fmt(T.grupoPontos, { n: cont[c.id] || 0 })) + '</small></div>' +
          '<button type="button" class="' + (votado ? "primary" : "") + '" data-act="g-desempate" data-carta="' + esc(c.id) + '" aria-pressed="' + votado + '">' + esc(T.grupoEscolherEste) + '</button>' +
          '</div>';
      }).join("") + '</div>' +
      (meuVoto ? '<p class="status-msg">' + esc(T.grupoVotadoEmpate) + '</p>' : '');
  } else if (gs.fase === "match" || gs.fase === "sala") {
    const venc = gs.vencedor;
    if (!venc) {
      corpo = '<div class="stack"><span class="ey">' + esc(T.grupoEyebrow) + '</span>' +
        '<h2>' + esc(T.grupoNinguemTopou) + '</h2>' +
        '<p>' + esc(T.grupoNinguemSub) + '</p></div>';
    } else {
      const rankItem = (gs.ranking || []).find((r) => r.cartaId === venc.id);
      const votosHtml = rankItem && Array.isArray(rankItem.votos)
        ? rankItem.votos.map((v) => '<div class="row"><small><b>' + (v.valor === 2 ? "★" : "✓") + '</b> ' + esc(v.nome) + ' · ' + esc(v.valor === 2 ? T.grupoVotoSuper : T.grupoVotoTopo) + '</small></div>').join("")
        : "";
      const hasPoster = posterOk(venc.poster);
      const bg = hasPoster
        ? 'style="background-image:linear-gradient(0deg,#090b0dea 0%,#090b0d44 95%),url(&quot;' + esc(venc.poster) + '&quot;)"'
        : "";
      const alts = Array.isArray(gs.alternativas) ? gs.alternativas : [];
      const podeAbrirTv = !!(st.cred && st.snap && st.snap.status === "ativo" && st.snap.tvOnline !== 0);
      corpo = '<div class="stack"><span class="ey">' + esc(T.grupoMatchTitulo) + '</span></div>' +
        '<article class="artcard" ' + bg + '>' +
        '<span class="ey">' + esc(gs.fase === "sala" ? T.grupoSalaPronta : T.grupoMatchSub) + '</span>' +
        '<h2>' + esc(venc.titulo) + '</h2>' +
        (venc.ano ? '<p>' + esc(String(venc.ano) + (venc.durLabel ? " · " + venc.durLabel : "")) + '</p>' : '') +
        '</article>' +
        (votosHtml ? '<div class="panel">' + votosHtml + '</div>' : '') +
        (podeAbrirTv && gs.fase === "match"
          ? '<button type="button" class="primary" data-act="g-abrir-tv" ' + (g.abrindoTv ? "disabled" : "") + '>' + esc(g.abrindoTv ? T.grupoAbrindoTv : T.grupoAbrirTv) + '</button>'
          : '') +
        (alts.length
          ? '<div class="stack"><span class="ey">' + esc(T.grupoAlternativas) + '</span>' +
            alts.map((a) => '<div class="runner-row"><span>' + esc(a.carta.titulo) + '</span><small class="mut">' + esc(fmt(T.grupoPontos, { n: a.pontos })) + '</small></div>').join("") +
            '</div>'
          : '');
    }
  }

  return corpo +
    '<div class="footer-actions">' +
    '<button type="button" class="ghost" data-act="g-sair">' + esc(T.grupoSairRodada) + '</button>' +
    '</div>';
}

function renderResenhaModulo() {
  if (!st.cred || !st.snap || st.snap.status !== "ativo") {
    return '<div class="stack"><span class="ey">' + esc(T.resenhaEyebrow) + '</span>' +
      '<h2>' + esc(T.resenhaTitulo) + '</h2>' +
      '<p>' + esc(T.resenhaPrecisaTv) + '</p></div>';
  }
  const titulos = titulosDisponiveisResenha();
  const imdb = st.resenha.imdbAtivo || (titulos[0] && titulos[0].imdb) || "";
  if (!imdb) {
    return '<div class="stack"><span class="ey">' + esc(T.resenhaEyebrow) + '</span>' +
      '<h2>' + esc(T.resenhaTitulo) + '</h2>' +
      '<p>' + esc(T.resenhaSemTitulo) + '</p></div>';
  }
  st.resenha.imdbAtivo = imdb;
  const atualObj = titulos.find((x) => x.imdb === imdb) || { imdb, titulo: st.resenha.tituloAtivo || imdb, poster: st.resenha.posterAtivo || "" };
  const d = rascunhoAtual(imdb);
  const nTags = popcount12(d.tags);
  const palavras = contarPalavras(d.texto);
  const traktTxt = palavras > 200
    ? fmt(T.resenhaTraktPassou, { n: palavras })
    : (palavras >= 5 ? fmt(T.resenhaTraktOk, { n: palavras }) : fmt(T.resenhaTraktCurto, { n: palavras }));
  const pctEstrela = Math.min(100, Math.max(0, d.nota10 * 10));
  const capa = posterOk(atualObj.poster)
    ? '<span class="cover" style="background-image:url(&quot;' + esc(atualObj.poster) + '&quot;)"></span>'
    : '<span class="cover">' + esc((atualObj.titulo || "N").slice(0, 1)) + '</span>';

  return '<div class="stack"><span class="ey">' + esc(T.resenhaEyebrow) + '</span><h2>' + esc(T.resenhaTitulo) + '</h2></div>' +
    '<div class="edit-title">' + capa +
    '<label class="stack" style="gap:4px"><span class="ey">' + esc(T.resenhaTituloLabel) + '</span>' +
    '<select id="revTitle">' + titulos.map((x) => '<option value="' + esc(x.imdb) + '" ' + (x.imdb === imdb ? "selected" : "") + '>' + esc(x.titulo) + '</option>').join("") + '</select></label></div>' +
    '<div class="section-sep">' +
    '<div class="row between"><span>' + esc(T.resenhaNotaLabel) + ' · <b id="revScore">' + esc(fmtEstrelas(d.nota10)) + '</b></span>' +
    '<button type="button" data-act="rev-love" aria-pressed="' + (d.amei ? "true" : "false") + '" style="min-height:34px;padding:.4em .85em;font-size:13px">' + esc(T.resenhaAmei) + '</button></div>' +
    '<div class="stars-wrap">' +
    '<span class="stars" aria-hidden="true">★★★★★<span id="revStarFill" style="width:' + pctEstrela + '%">★★★★★</span></span>' +
    '<input type="range" id="revRating" min="0" max="10" step="1" value="' + d.nota10 + '" aria-label="' + esc(T.resenhaNotaLabel) + '">' +
    '</div></div>' +
    '<div class="section-sep">' +
    '<div class="row between"><h3>' + esc(T.resenhaOQueMarcou) + '</h3><small class="mut">' + nTags + '/3</small></div>' +
    '<div class="chips">' + T.tags.map((rot, i) => {
      const ativo = !!(d.tags & (1 << i));
      return '<button type="button" data-act="rev-tag" data-bit="' + i + '" aria-pressed="' + (ativo ? "true" : "false") + '" ' + (!ativo && nTags >= 3 ? "disabled" : "") + '>' + esc(rot) + '</button>';
    }).join("") + '</div></div>' +
    '<div class="section-sep">' +
    '<label class="stack" style="gap:6px"><span class="ey">' + esc(T.resenhaTextoLabel) + '</span>' +
    '<div class="field"><textarea id="revText" maxlength="500" placeholder="' + esc(T.resenhaPlaceholder) + '">' + esc(d.texto) + '</textarea></div></label>' +
    '<div class="row between"><label class="check"><input type="checkbox" id="revSpoiler" ' + (d.spoiler ? "checked" : "") + '> ' + esc(T.resenhaSpoiler) + '</label><small id="revCount" class="mut">' + d.texto.length + '/500</small></div>' +
    (d.spoiler ? '<small class="status-msg warn">' + esc(T.resenhaVeilAviso) + '</small>' : '') +
    '<label class="line">' + esc(T.resenhaVisibilidade) + '<select id="revVis">' +
    '<option value="1" ' + (d.visivel ? "selected" : "") + '>' + esc(T.resenhaAmigos) + '</option>' +
    '<option value="0" ' + (!d.visivel ? "selected" : "") + '>' + esc(T.resenhaSoEu) + '</option>' +
    '</select></label>' +
    '<small id="revTrakt" class="mut">' + esc(traktTxt) + '</small>' +
    '<button type="button" class="primary" data-act="rev-save" ' + (d.salvando ? "disabled" : "") + '>' + esc(d.salvando ? T.resenhaSalvando : (d.salvo ? T.resenhaSalva : T.resenhaSalvar)) + '</button>' +
    (d.erro ? '<p class="erro" role="alert">' + esc(d.erro) + '</p>' : '') +
    '<button type="button" class="textbtn" data-act="rev-toggle-lb">' + esc(T.resenhaLevarLb) + '</button>' +
    (st.resenha.mostrarLb
      ? '<div class="panel"><p>' + esc(T.resenhaLbDica) + '</p>' +
        '<button type="button" data-act="rev-copy" ' + (d.texto.trim() ? "" : "disabled") + '>' + esc(T.resenhaCopiar) + '</button>' +
        '<a class="action-link" target="_blank" rel="noopener noreferrer" href="https://letterboxd.com/imdb/' + encodeURIComponent(imdb) + '/">' + esc(T.resenhaAbrirLb) + '</a>' +
        (st.resenha.copiaMsg ? '<p class="status-msg">' + esc(st.resenha.copiaMsg) + '</p>' : '') +
        '</div>'
      : '') +
    '</div>';
}

function renderLetterboxdModulo() {
  const lb = st.lb;
  if (!st.cred || !st.snap || st.snap.status !== "ativo") {
    return '<div class="stack"><span class="ey">' + esc(T.lbEyebrow) + '</span>' +
      '<h2>' + esc(T.lbTitulo) + '</h2>' +
      '<p>' + esc(T.lbPrecisaTv) + '</p></div>';
  }
  const url = lb.linkUrl.trim();
  const urlValida = url ? linkReviewOk(url) : false;
  const titulos = titulosDisponiveisResenha();
  const linkImdb = lb.linkImdb || (titulos[0] && titulos[0].imdb) || st.snap?.estado?.imdb || "";
  if (linkImdb && !lb.linkImdb) lb.linkImdb = linkImdb;

  return '<div class="stack"><span class="ey">' + esc(T.lbEyebrow) + '</span>' +
    '<h2>' + esc(T.lbTitulo) + '</h2>' +
    (lb.totalTitulos > 0 ? '<small class="mut">' + esc(fmt(T.lbResumo, { n: lb.totalTitulos })) + '</small>' : '') +
    '</div>' +
    '<div class="section-sep">' +
    '<h3>' + esc(T.lbTrazerTitulo) + '</h3>' +
    '<p>' + esc(T.lbTrazerDesc) + '</p>' +
    '<label class="file-btn">' + esc(T.lbEscolherArqs) +
    '<input id="lbFiles" type="file" multiple accept=".csv,.zip" aria-label="' + esc(T.lbEscolherArqs) + '">' +
    '</label>' +
    (lb.msgImport ? '<p class="status-msg ' + (lb.erroImport ? "err" : "") + '" role="status">' + esc(lb.msgImport) + '</p>' : '') +
    (lb.pendentes && !lb.cofreLigado
      ? '<label class="check"><input type="checkbox" id="lbCofre" ' + (lb.ligarCofre ? "checked" : "") + '> ' + esc(T.lbLigarCofreCheck) + '</label>'
      : '') +
    (lb.pendentes
      ? '<button type="button" class="primary" data-act="lb-confirmar" ' + (lb.importando ? "disabled" : "") + '>' + esc(lb.importando ? T.lbImportando : fmt(T.lbConfirmarImport, { n: lb.pendentes.length })) + '</button>'
      : '') +
    '</div>' +
    '<div class="section-sep">' +
    '<h3>' + esc(T.lbLevarTitulo) + '</h3>' +
    '<p>' + esc(T.lbLevarDesc) + '</p>' +
    '<button type="button" data-act="lb-exportar" ' + (lb.baixando ? "disabled" : "") + '>' + esc(lb.baixando ? T.lbBaixandoCsv : T.lbBaixarCsv) + '</button>' +
    (lb.msgExport ? '<p class="status-msg">' + esc(lb.msgExport) + '</p>' : '') +
    '</div>' +
    '<div class="section-sep">' +
    '<h3>' + esc(T.lbLigarTitulo) + '</h3>' +
    (titulos.length
      ? '<label class="stack" style="gap:4px"><span class="ey">' + esc(T.resenhaTituloLabel) + '</span>' +
        '<select id="lbTitle">' + titulos.map((x) => '<option value="' + esc(x.imdb) + '" ' + (x.imdb === lb.linkImdb ? "selected" : "") + '>' + esc(x.titulo) + '</option>').join("") + '</select></label>'
      : '') +
    '<label class="stack" style="gap:4px"><span class="ey">' + esc(T.lbUrlLabel) + '</span>' +
    '<div class="field"><input id="lbUrl" type="url" placeholder="' + esc(T.lbUrlPh) + '" value="' + esc(lb.linkUrl) + '" aria-invalid="' + (url && !urlValida ? "true" : "false") + '"></div></label>' +
    '<small id="lbUrlMsg" class="status-msg ' + (url && !urlValida ? "err" : "") + '">' + esc(url ? (urlValida ? T.lbUrlValida : T.lbUrlInvalida) : lb.msgLink) + '</small>' +
    '<button type="button" data-act="lb-salvar-link" ' + (!urlValida || !lb.linkImdb || lb.salvandoLink ? "disabled" : "") + '>' + esc(T.lbSalvarLink) + '</button>' +
    (!lb.linkImdb ? '<small class="mut">' + esc(T.resenhaSemTitulo) + '</small>' : '') +
    '</div>';
}

function renderRodapeAcoes() {
  if (!st.cred) return "";
  let pushBloco = "";
  if (st.vapidPublica && st.snap && st.snap.status === "ativo") {
    if (st.pushEstado === "ok") {
      pushBloco = '<div class="push-row"><span class="push-note">' + esc(T.avisosAtivos) + '</span>' +
        '<button type="button" class="ghost" data-act="ajustar-avisos">' + esc(T.ajustarAvisos) + '</button></div>';
    } else if (st.pushEstado === "denied") {
      pushBloco = '<span class="push-note">' + esc(T.avisosBloqueados) + '</span>';
    } else if (st.pushEstado === "ios_hint") {
      pushBloco = '<div class="push-row"><span class="push-note">' + esc(T.avisosIosDica) + '</span>' +
        '<button type="button" class="ghost" data-act="instalar">' + esc(T.verComoInstalar) + '</button></div>';
    } else {
      pushBloco = '<div class="push-row"><button type="button" class="ghost" data-act="ativar-avisos" ' +
        (st.pushEstado === "busy" ? "disabled" : "") + '>' + ic("bell") + ' ' +
        esc(st.pushEstado === "busy" ? T.ativandoAvisos : T.ativarAvisos) + '</button>' +
        (st.pushEstado === "erro" ? '<span class="push-note">' + esc(T.avisosErro) + '</span>' : '') +
        '</div>';
    }
  }
  if (!st.vapidPublica && st.wsUrl && st.snap && st.snap.status === "ativo")
    pushBloco = '<span class="push-note">' + esc(T.avisosFora) + '</span>';
  if (EH_CELULAR && !instalado() && st.pushEstado !== "ios_hint" && st.snap && st.snap.status === "ativo")
    pushBloco += '<button type="button" class="ghost" data-act="instalar">' + ic("phone") + ' ' + esc(T.instalarApp) + '</button>';
  return '<div class="footer-actions">' +
    pushBloco +
    '<button type="button" class="danger" data-act="desconectar">' + esc(st.snap && st.snap.status === "pendente" ? T.cancelar : T.desconectarTv) + '</button>' +
    '</div>';
}

// Muda so o que mudou: a rolagem, o cursor e os menus abertos sobrevivem ao estado da TV.
function casar(a, b) {
  const velhos = [...a.childNodes], novos = [...b.childNodes];
  for (let i = 0; i < Math.max(velhos.length, novos.length); i++) {
    const x = velhos[i], y = novos[i];
    if (!y) { x.remove(); continue; }
    if (!x) { a.append(y); continue; }
    if (x.nodeName !== y.nodeName || x.id !== y.id || x.type !== y.type) { x.replaceWith(y); continue; }
    if (x.nodeType === 3) { if (x.data !== y.data) x.data = y.data; continue; }
    for (const at of [...x.attributes]) if (!y.hasAttribute(at.name)) x.removeAttribute(at.name);
    for (const at of y.attributes) if (x.getAttribute(at.name) !== at.value) x.setAttribute(at.name, at.value);
    const valor = y.value;   // casar() leva os filhos embora, e o texto da textarea e um filho
    casar(x, y);
    if (x.nodeName === "INPUT" && x.type === "checkbox") x.checked = y.checked;
    else if (/^(INPUT|TEXTAREA|SELECT)$/.test(x.nodeName) && x.type !== "file" && x.value !== valor) x.value = valor;
  }
}
function pintar(app, html) {
  if (!app.firstElementChild) { app.innerHTML = html; return; }
  const t = document.createElement("template");
  t.innerHTML = html;
  casar(app, t.content);
}

function render() {
  const app = $("app");
  if (!app) return;
  const old = document.activeElement;
  const oldAct = old?.dataset?.act;
  const oldId = old?.id;
  const enderecoLocal = $("enderecoLocal")?.value;

  if (!st.cred && st.tab === "controle") {
    pintar(app, '<header><div><b class="place">' + ic("tv") + ' ' + esc(T.tituloApp) + '</b></div></header>' +
      '<div class="phone-body">' + renderParear() + '</div>');
    if (oldId && $(oldId)) $(oldId).focus({ preventScroll: true });
    return;
  }

  if (st.cred && st.codigoUrl && !st.substituirConfirmado) {
    pintar(app, '<header><div><b class="place">' + ic("tv") + ' ' + esc(st.cred.nomeTv || T.tvPadrao) + '</b></div></header>' +
      '<div class="phone-body">' + renderTrocaCodigo() + '</div>');
    return;
  }

  const s = st.snap || { status: st.cred ? "pendente" : "convidado", nomeTv: st.cred ? st.cred.nomeTv : T.tituloApp };
  const nomeCab = st.cred ? (s.nomeTv || st.cred.nomeTv || T.tvPadrao) : T.tituloApp;
  const info = statusCabecalho();
  const inicial = ((s.perfilNome || st.cred?.nomeCel || st.grupo.nomeForm || "N").trim().slice(0, 1) || "N").toUpperCase();
  const restrito = !!(st.cred && (s.status === "restrito" || s.status === "pausado_perfil"));

  let banner = "";
  if (st.chamado && st.cred && s.status === "ativo") {
    const editor = st.chamado.motivo === "chamar_editor";
    const local = editor || st.chamado.motivo === "chamar_grupo";
    banner = '<div class="call-banner" role="status"><b>' + ic("bell") + ' ' + esc(local ? (editor ? T.editorLocal : T.votacaoLocal) : T.tvChamando) + '</b>' +
      '<button type="button" data-act="fechar-chamado">' + esc(T.fecharAviso) + '</button></div>';
    if (local) {
      banner += '<form id="votacaoLocal" class="stack"><input id="enderecoLocal" required autocomplete="off" autocapitalize="none" spellcheck="false" aria-label="' + esc((editor ? T.editorLocal : T.votacaoLocal)) + '" placeholder="192.168.1.10:12345/abcdefgh">' +
        '<button class="primary" type="submit">' + esc(T.entrarSala) + '</button></form>';
    }
  }

  let corpo = "";
  if (st.tab === "grupo" && !restrito) {
    corpo = renderGrupoModulo();
  } else if (!st.cred) {
    corpo = st.tab === "resenha" ? renderResenhaModulo() : (st.tab === "letterboxd" ? renderLetterboxdModulo() : renderParear());
  } else if (st.wsStatus === "substituido") {
    corpo = renderGuarda("phone", T.outraAbaTitulo, T.outraAbaSub, '<button type="button" class="primary" data-act="reconectar">' + esc(T.reconectarAqui) + '</button>');
  } else if (!st.snap && st.wsStatus === "offline") {
    corpo = renderGuarda("wifi", T.offlineTitulo, T.offlineSub, '<button type="button" class="primary" data-act="reconectar">' + esc(T.tentarAgora) + '</button>');
  } else if (s.status === "pendente") {
    corpo = '<div class="security pulse">' + ic("tv") + '</div>' +
      '<div class="stack"><h2>' + esc(T.confirmandoTitulo) + '</h2><p>' + esc(T.confirmandoSub) + '</p></div>';
  } else if (s.status === "restrito") {
    const telaR = s.tela || (s.estado && s.estado.tela) || "escolha";
    if (telaR === "pin") corpo = renderGuarda("lock", T.pinTitulo, T.pinSub);
    else if (telaR === "infantil") corpo = renderGuarda("lock", T.infantilTitulo, T.infantilSub);
    else corpo = renderGuarda("people", T.escolhaTitulo, T.escolhaSub);
  } else if (s.status === "pausado_perfil") {
    corpo = renderGuarda("lock", T.pausadoPerfilTitulo, T.pausadoPerfilSub);
  } else if (st.wsStatus === "offline" && !s.estado) {
    corpo = renderGuarda("wifi", T.offlineTitulo, T.offlineSub, '<button type="button" class="primary" data-act="reconectar">' + esc(T.tentarAgora) + '</button>');
  } else if (s.tvOnline === 0) {
    corpo = renderGuarda("tv", T.tvDesconectadaTitulo, T.tvDesconectadaSub);
  } else if (st.wsStatus === "offline") {
    corpo = renderGuarda("wifi", T.offlineTitulo, T.offlineSub, '<button type="button" class="primary" data-act="reconectar">' + esc(T.tentarAgora) + '</button>');
  } else if (st.tab === "resenha") {
    corpo = renderResenhaModulo();
  } else if (st.tab === "letterboxd") {
    corpo = renderLetterboxdModulo();
  } else {
    const e = s.estado || {};
    const tela = s.tela || e.tela || "home";
    if (tela === "busca") corpo = renderBusca(s, e);
    else if (tela === "player") corpo = renderPlayer(e);
    else if (tela === "serie" || tela === "detalhe") corpo = renderSerie(e);
    else if (tela === "sala") corpo = renderCardSala(e) || renderHome(s, e);
    else corpo = renderHome(s, e);
  }

  pintar(app, '<header><div><b class="place">' + ic("tv") + ' ' + esc(nomeCab) + '</b>' +
    (info.txt ? '<span class="connection" id="connLine"><i class="dot ' + info.cls + '"></i>' + esc(info.txt) + '</span>' : '') +
    '</div>' +
    (restrito ? '' : '<span class="avatar" title="' + esc(s.perfilNome || st.cred?.nomeCel || st.grupo.nomeForm || "") + '">' + esc(inicial) + '</span>') +
    '</header>' +
    renderAbas(restrito) +
    '<div class="phone-body">' + banner + corpo + renderRodapeAcoes() + '</div>' + renderInstalar() + renderAjustesAvisos());

  if (enderecoLocal && $("enderecoLocal")) $("enderecoLocal").value = enderecoLocal;
  if (oldAct) document.querySelector('[data-act="' + CSS.escape(oldAct) + '"]')?.focus({ preventScroll: true });
  else if (oldId && $(oldId)) $(oldId).focus({ preventScroll: true });
}

// ---- Eventos de usuario -----------------------------------------------------
document.addEventListener("input", (ev) => {
  const id = ev.target.id;
  if (id === "codInput") {
    const d = ev.target.value.replace(/\\D/g, "").slice(0, 6);
    st.codigoForm = fmtCod(d);
    if ($("pairBtn")) $("pairBtn").disabled = st.pareando || d.length !== 6;
    ev.target.value = st.codigoForm;
    st.erroParear = "";
    return;
  }
  if (id === "gCodInput") {
    const d = ev.target.value.replace(/\\D/g, "").slice(0, 6);
    st.grupo.codForm = fmtCod(d);
    if ($("entrarGrupo")) $("entrarGrupo").disabled = st.grupo.conectando || d.length !== 6;
    ev.target.value = st.grupo.codForm;
    st.grupo.erro = "";
    return;
  }
  if (id === "nomeInput" || id === "nQrNome") { st.nomeForm = ev.target.value.slice(0, 40); return; }
  if (id === "gNomeInput") { st.grupo.nomeForm = ev.target.value.slice(0, 32); return; }
  if (id === "gSugerirInput") { st.grupo.sugestaoTxt = ev.target.value.slice(0, 100); return; }
  if (id === "query") {
    st.textoLocal = ev.target.value;
    clearTimeout(textoTimer);
    textoTimer = setTimeout(() => {
      if (st.snap && st.snap.status === "ativo") {
        enviarWs({ t: "texto", geracao: st.snap.geracao, q: st.textoLocal });
      }
    }, 55);
    return;
  }
  if (id === "revRating") {
    const imdb = st.resenha.imdbAtivo;
    const d = rascunhoAtual(imdb);
    d.nota10 = Math.max(0, Math.min(10, Math.round(Number(ev.target.value) || 0)));
    editarResenha(d);
    if ($("revScore")) $("revScore").textContent = fmtEstrelas(d.nota10);
    if ($("revStarFill")) $("revStarFill").style.width = (d.nota10 * 10) + "%";
    clearTimeout(resenhaEspelhoTimer);
    resenhaEspelhoTimer = setTimeout(() => notificarResenhaTv(imdb, d), 120);
    return;
  }
  if (id === "revText") {
    const imdb = st.resenha.imdbAtivo;
    const d = rascunhoAtual(imdb);
    d.texto = ev.target.value.slice(0, 500);
    if (ev.target.value !== d.texto) ev.target.value = d.texto;
    editarResenha(d);
    if ($("revCount")) $("revCount").textContent = d.texto.length + "/500";
    if ($("revTrakt")) {
      const p = contarPalavras(d.texto);
      $("revTrakt").textContent = p > 200 ? fmt(T.resenhaTraktPassou, { n: p })
        : (p >= 5 ? fmt(T.resenhaTraktOk, { n: p }) : fmt(T.resenhaTraktCurto, { n: p }));
    }
    return;
  }
  if (id === "lbUrl") {
    st.lb.linkUrl = ev.target.value;
    const u = st.lb.linkUrl.trim();
    const ok = u ? linkReviewOk(u) : false;
    ev.target.setAttribute("aria-invalid", u && !ok ? "true" : "false");
    const msg = $("lbUrlMsg");
    if (msg) {
      msg.className = "status-msg " + (u && !ok ? "err" : "");
      msg.textContent = u ? (ok ? T.lbUrlValida : T.lbUrlInvalida) : "";
    }
    const btn = document.querySelector('[data-act="lb-salvar-link"]');
    if (btn) btn.disabled = !ok || !st.lb.linkImdb || st.lb.salvandoLink;
  }
});

navigator.serviceWorker?.addEventListener("message", (event) => {
  const tvAviso = typeof event.data?.tvId === "string" ? event.data.tvId : "";
  if (tvAviso && tvAviso !== tvAtiva && estadoTvs.vinculos[tvAviso]) ativarTv(tvAviso);
  if (event.data?.t === "chamado" && abaDoMotivo(event.data.motivo)) {
    tratarMensagemWs({ t: "chamado", motivo: event.data.motivo });
    return;
  }
  if (event.data?.t !== "votacao_local") return;
  st.chamado = { motivo: "chamar_grupo" };
  render();
});

document.addEventListener("submit", (ev) => {
  // O endereço é digitado e aberto no aparelho. Não passa pelo relay.
  if (ev.target.id === "votacaoLocal") {
    ev.preventDefault();
    const campo = $("enderecoLocal");
    const endereco = campo.value.trim().replace(/^http:\\/\\//i, "");
    const partes = endereco.match(/^([0-9.]+):([0-9]{4,5})\\/([a-z0-9]{8})$/i);
    if (partes) {
      const ip = partes[1].split(".").map(Number);
      const lan = ip[0] === 10 || (ip[0] === 172 && ip[1] >= 16 && ip[1] <= 31) ||
        (ip[0] === 192 && ip[1] === 168) || (ip[0] === 100 && ip[1] >= 64 && ip[1] <= 127);
      if (lan && ip.length === 4 && ip.every(n => n <= 255) && ip.join(".") === partes[1] &&
          +partes[2] > 1024 && +partes[2] <= 65535) {
        location.assign("http://" + endereco);
        return;
      }
    }
    campo.setCustomValidity(st.chamado?.motivo === "chamar_editor" ? T.editorLocal : T.votacaoLocal);
    campo.oninput = () => campo.setCustomValidity("");
    campo.reportValidity();
    return;
  }
  if (ev.target.id === "pairForm") { ev.preventDefault(); resgatarCodigo(); }
  else if (ev.target.id === "grupoForm") { ev.preventDefault(); entrarGrupo(); }
  else if (ev.target.id === "gSugerirForm") {
    ev.preventDefault();
    const t = (st.grupo.sugestaoTxt || "").trim();
    if (!t) return;
    enviarGrupoWs({ t: "sugerir_titulo", carta: { titulo: t } });
    st.grupo.sugestaoTxt = "";
    render();
  }
});

document.addEventListener("change", (ev) => {
  const id = ev.target.id;
  if (id === "lbFiles") {
    if (ev.target.files && ev.target.files.length) lerArquivosLb([...ev.target.files]);
    return;
  }
  if (id === "lbCofre") { st.lb.ligarCofre = ev.target.checked; return; }
  if (id === "lbTitle") { st.lb.linkImdb = ev.target.value; render(); return; }
  if (id === "revTitle") {
    st.resenha.imdbAtivo = ev.target.value;
    carregarResenhaServidor(st.resenha.imdbAtivo);
    render();
    return;
  }
  if (id === "revSpoiler") {
    const imdb = st.resenha.imdbAtivo;
    const d = rascunhoAtual(imdb);
    d.spoiler = ev.target.checked ? 1 : 0;
    editarResenha(d);
    notificarResenhaTv(imdb, d);
    render();
    return;
  }
  if (id === "revVis") {
    const d = rascunhoAtual(st.resenha.imdbAtivo);
    d.visivel = ev.target.value === "0" ? 0 : 1;
    editarResenha(d);
    render();
    return;
  }
  if (!st.snap || st.snap.status !== "ativo") return;
  if (id === "selLegenda") enviarWs({ t: "cmd", geracao: st.snap.geracao, op: "legenda", valor: ev.target.value });
  else if (id === "selAudio") enviarWs({ t: "cmd", geracao: st.snap.geracao, op: "audio", valor: ev.target.value });
});

document.addEventListener("click", async (ev) => {
  const b = ev.target.closest("button");
  if (!b || b.disabled) return;
  const act = b.dataset.act || "";

  if (act === "desconectar") { sairDaTv(); return; }
  if (act === "instalar") { st.instalar = true; render(); return; }
  if (act === "instalar-fechar") { recusarInstalar(); return; }
  if (act === "instalar-copiar") {
    try { await navigator.clipboard.writeText(location.origin + ENDERECO); dizer(T.instCopiado); } catch { dizer(location.origin + ENDERECO); }
    return;
  }
  if (act === "instalar-ja") {
    const c = conviteInstalar;
    conviteInstalar = null;
    st.instalar = false;
    render();
    if (c) {
      try { await c.prompt(); } catch { st.instalar = true; render(); }
    }
    return;
  }
  if (act === "ativar-avisos") { ativarAvisos(); return; }
  if (act === "ajustar-avisos") { abrirAjustesAvisos(); return; }
  if (act === "avisos-fechar") { st.ajAvisos = false; render(); return; }
  if (act === "avisos-teste") {
    const res = await postApi("/v1/companion/push/teste", credCorpo());
    dizer(res.ok ? T.avTesteOk : T.avisosErro);
    return;
  }
  if (act === "avisos-desligar") { desligarAvisos(); return; }
  if (act === "fechar-chamado") {
    if (HASH_MOTIVO[location.hash]) history.replaceState(null, "", location.pathname + location.search);
    st.chamado = null;
    render();
    return;
  }
  if (act === "ir-parear") { st.tab = "controle"; render(); return; }
  if (act === "usar-novo-codigo") {
    st.codigoForm = fmtCod(st.codigoUrl);
    resgatarCodigo(true);
    return;
  }
  if (act === "manter-tv") {
    pedidoPar++;
    st.pareando = false;
    st.erroParear = "";
    limparCodigoDaUrl();
    st.codigoForm = "";
    st.substituirConfirmado = true;
    render();
    if (!ws) retomarTv();
    return;
  }
  if (act === "reconectar") {
    st.tentativa = 0;
    renovarSessao().then((ok) => { if (ok) conectarWs(); });
    return;
  }

  if (act.startsWith("tab-")) {
    const alvo = act.slice(4);
    st.tab = alvo;
    if (alvo === "resenha") {
      carregarResumoDiario();
      const lista = titulosDisponiveisResenha();
      const atual = b.dataset.imdb;
      const imdb = (atual && lista.some((x) => x.imdb === atual) && atual) || st.resenha.imdbAtivo || lista[0]?.imdb || "";
      if (imdb) {
        st.resenha.imdbAtivo = imdb;
        if (st.resenha.carregadoImdb !== imdb) carregarResenhaServidor(imdb);
      }
    }
    if (alvo === "letterboxd") carregarResumoDiario();
    render();
    return;
  }

  // Acoes do modulo Grupo (podem rodar inclusive sem TV pareada)
  if (act === "grupo-entrar-tv" && st.snap?.estado?.grupoCod) {
    entrarGrupo(st.snap.estado.grupoCod);
    return;
  }
  if (act === "ir-grupo-espelho" && st.snap?.estado?.grupoCod) {
    st.tab = "grupo";
    st.grupo.codForm = fmtCod(st.snap.estado.grupoCod);
    render();
    return;
  }
  if (act === "g-abrir-tv-espelho" && st.cred && st.snap?.status === "ativo" && st.snap?.estado?.grupoCod) {
    const e = st.snap.estado;
    enviarWs({
      t: "cmd",
      geracao: st.snap.geracao,
      op: "grupo_abrir_sala",
      titulo: e.grupoVencedor || "",
      codigo: e.grupoCod,
    });
    return;
  }
  if (act === "g-votar") {
    const cartaId = b.dataset.carta || "";
    const voto = Number(b.dataset.voto);
    st.grupo.aviso = "";
    enviarGrupoWs({ t: "votar", cartaId, voto });
    if (st.cred && st.snap && st.snap.status === "ativo") {
      enviarWs({ t: "cmd", geracao: st.snap.geracao, op: "grupo_votar", codigo: st.grupo.codigo, cartaId, voto });
    }
    return;
  }
  if (act === "g-desfazer") { enviarGrupoWs({ t: "desfazer_voto" }); return; }
  if (act === "g-desempate") {
    enviarGrupoWs({ t: "desempate_voto", cartaId: b.dataset.carta || "" });
    return;
  }
  if (act === "g-abrir-tv") {
    const venc = st.grupo.snap?.vencedor;
    if (!venc || !st.cred || !st.snap || st.snap.status !== "ativo") return;
    st.grupo.abrindoTv = true;
    render();
    enviarWs({
      t: "cmd",
      geracao: st.snap.geracao,
      op: "grupo_abrir_sala",
      imdb: venc.imdb || "",
      titulo: venc.titulo || "",
      codigo: st.grupo.codigo,
    });
    if (st.grupo.snap.anfitriao === st.grupo.pessoaId) {
      enviarGrupoWs({ t: "abrir_sala" });
    }
    return;
  }
  if (act === "g-sair") { sairGrupoLocal(""); return; }
  if (act === "g-retomar") { st.grupo.tentativa = 0; conectarGrupoWs(); return; }

  // O Diário do adulto continua disponível quando a TV está em modo infantil.
  if (!diarioDisponivel()) return;

  if (act === "rev-love") {
    const d = rascunhoAtual(st.resenha.imdbAtivo);
    d.amei = d.amei ? 0 : 1;
    editarResenha(d);
    notificarResenhaTv(st.resenha.imdbAtivo, d);
    render();
    return;
  }
  if (act === "rev-tag") {
    const bitIdx = Number(b.dataset.bit);
    if (!Number.isInteger(bitIdx) || bitIdx < 0 || bitIdx >= 12) return;
    const d = rascunhoAtual(st.resenha.imdbAtivo);
    const mask = 1 << bitIdx;
    if (!(d.tags & mask) && popcount12(d.tags) >= 3) return;
    d.tags ^= mask;
    editarResenha(d);
    render();
    return;
  }
  if (act === "rev-save") { salvarResenha(); return; }
  if (act === "rev-toggle-lb") { st.resenha.mostrarLb = !st.resenha.mostrarLb; st.resenha.copiaMsg = ""; render(); return; }
  if (act === "rev-copy") {
    const d = rascunhoAtual(st.resenha.imdbAtivo);
    try {
      await navigator.clipboard.writeText(d.texto);
      st.resenha.copiaMsg = T.resenhaCopiada;
    } catch {
      try {
        const ta = $("revText");
        if (ta) { ta.focus(); ta.select(); }
        const ok = document.execCommand && document.execCommand("copy");
        st.resenha.copiaMsg = ok ? T.resenhaCopiada : T.resenhaCopiarFalhou;
      } catch {
        st.resenha.copiaMsg = T.resenhaCopiarFalhou;
      }
    }
    render();
    return;
  }
  if (act === "lb-confirmar") { confirmarImportacaoLb(); return; }
  if (act === "lb-exportar") { baixarCsvLb(); return; }
  if (act === "lb-salvar-link") { salvarLinkLb(); return; }

  if (st.snap.status !== "ativo") return;
  if (act === "assumir-foco") { enviarWs({ t: "assumir_foco", geracao: st.snap.geracao }); return; }
  if (act === "entrar-sala") {
    if (st.salaUrl) { location.href = st.salaUrl; return; }
    const e = st.snap.estado || {};
    if (e.salaId) {
      st.pedindoSala = true;
      enviarWs({ t: "cmd", geracao: st.snap.geracao, op: "pedir_sala", salaId: e.salaId });
      render();
    }
    return;
  }
  if (b.dataset.quick !== undefined) {
    const q = b.dataset.quick;
    st.textoLocal = q;
    const inp = $("query");
    if (inp) inp.value = q;
    enviarWs({ t: "texto", geracao: st.snap.geracao, q });
    return;
  }
  if (b.dataset.cmd) {
    const op = b.dataset.cmd;
    const msg = { t: "cmd", geracao: st.snap.geracao, op };
    if (op === "seek_rel") msg.delta = Number(b.dataset.delta) || 0;
    if ((op === "assistir" || op === "salvar") && st.snap.estado?.imdb) msg.imdb = st.snap.estado.imdb;
    if (!enviarWs(msg)) dizer(T.offlineTitulo);
  }
});

document.addEventListener("visibilitychange", () => {
  if (st.cred) {
    if (ws && ws.readyState === 1) {
      enviarWs({ t: "visivel", v: document.visibilityState === "visible" ? 1 : 0 });
    } else if (document.visibilityState === "visible" && st.wsStatus === "offline") {
      renovarSessao().then((ok) => { if (ok) conectarWs(); });
    }
  }
  if (document.visibilityState === "visible" && st.grupo.bilhete && st.grupo.wsStatus === "offline") {
    conectarGrupoWs();
  }
});

setInterval(() => {
  if (!st.snap || st.snap.status !== "ativo" || !st.snap.estado) return;
  const e = st.snap.estado;
  if ((st.snap.tela || e.tela) !== "player" || !e.tocando) return;
  const dur = Number(e.dur) || 0;
  const decorrido = (Date.now() - st.posBaseEm) / 1000;
  st.posLocal = Math.min(dur || Infinity, Math.max(0, (Number(e.pos) || 0) + decorrido));
  if (typeof nPinta === "function") return nPinta();
  const bar = $("progBar");
  const cur = $("progCur");
  if (bar && dur > 0) bar.style.width = Math.min(100, Math.round((100 * st.posLocal) / dur)) + "%";
  if (cur) cur.textContent = fmtTempo(st.posLocal);
}, 1000);

setInterval(() => {
  if (ws && ws.readyState === 1) ws.send('{"t":"ping"}');
  if (gWs && gWs.readyState === 1) gWs.send('{"t":"ping"}');
}, 30000);

window.addEventListener?.("online", () => {
  if (st.cred && st.wsStatus === "offline") renovarSessao().then((ok) => { if (ok) conectarWs(); });
});

${novo ? JS_NOVO + JS_FUNCOES + JS_CELULAR + JS_GUIA + JS_CONTA + JS_ACENTO : ""}
(async function iniciar() {
  // Toque num aviso com o app fechado: abre a TV que originou o chamado.
  try {
    const url = new URL(location.href);
    const tvUrl = url.searchParams.get("tv") || "";
    if (tvUrl && estadoTvs.vinculos[tvUrl]) {
      tvAtiva = tvUrl;
      st.cred = estadoTvs.vinculos[tvUrl];
      st.nomeForm = st.cred.nomeCel || st.nomeForm;
      estadoTvs.ativo = tvUrl;
      estadoTvs.ativoEm = versaoAgora();
      salvarTvAtivaSessao();
      persistirEstadoTvs(true);
      pintarAcento(st.cred);
    }
    if (url.searchParams.has("tv")) {
      url.searchParams.delete("tv");
      history.replaceState(null, "", url.pathname + url.search + url.hash);
    }
  } catch {}
  // A medição pode renderizar de imediato em telas largas. Inicialize o guia
  // e todas as outras partes da página antes de consultar a primeira postura.
  if (typeof nIniciarConta === "function") nIniciarConta();
  if (typeof nEntrada === "function") nEntrada();
  if (typeof nMede === "function") nMede();
  render();
  // Guarda a pagina para abrir sem rede, mesmo sem avisos ligados.
  navigator.serviceWorker?.register?.("/c/sw.js", { scope: "/c" })?.catch?.(() => {});
  if (!st.cred && instalado()) {
    const r = await passagem("/c/passagem/abrir", {});
    const lista = Array.isArray(r?.credenciais) ? r.credenciais : (r?.cred ? [r.cred] : []);
    if (lista.length && !st.cred && importarCredenciaisPassagem(lista, r?.ativa)) {
      st.cred = credencialAtiva();
      st.nomeForm = st.cred?.nomeCel || st.nomeForm;
      render();
    }
  }
  if (!st.cred && st.codigoUrl && MODO_INICIAL === "controle") {
    // QR lido pela câmera do sistema. Não reenviar o código ao recarregar.
    limparCodigoDaUrl();
    await resgatarCodigo();
  } else if (st.cred && (!st.codigoUrl || st.substituirConfirmado)) {
    const ok = await renovarSessao();
    if (ok) {
      conectarWs();
      detectarPush();
      agendarPollPendente();
    } else if (st.cred) {
      agendarReconexao();
    }
  }
  if (!st.cred && st.tab === "grupo" && st.grupo.bilhete) {
    conectarGrupoWs();
  }
})();
</script>
</body>
</html>`;
}

const SEM_CACHE = { "cache-control": "no-store" };
export const REC_PADRAO = "https://nuvio-recomendacoes.henriquef29.workers.dev";

export function normalizarApi(bruto, apenasLocal) {
  if (typeof bruto !== "string" || !bruto) return "";
  let u;
  try { u = new URL(bruto.trim()); } catch { return ""; }
  if (u.username || u.password || u.search || u.hash) return "";
  if (u.pathname && u.pathname !== "/") return "";
  const local = u.hostname === "localhost" || u.hostname === "127.0.0.1" || u.hostname === "[::1]";
  if (apenasLocal) {
    if (!local || (u.protocol !== "http:" && u.protocol !== "https:")) return "";
  } else {
    if (u.protocol !== "https:" && !(u.protocol === "http:" && local)) return "";
  }
  return u.origin;
}

export function respostaCompanion(req, url, env = {}) {
  const rota = url.pathname;
  if (req.method === "POST" && (rota === "/c/receber" || rota === "/c/novo/receber")) return receberFilme(req);
  if (req.method !== "GET") return null;

  if (rota === "/c/manifest.webmanifest" || rota === "/c/novo/manifest.webmanifest") {
    return new Response(manifestCompanion(rota.replace("/manifest.webmanifest", "")), {
      headers: {
        "content-type": "application/manifest+json; charset=utf-8",
        "cache-control": "public, max-age=3600",
        "x-content-type-options": "nosniff",
      },
    });
  }

  if (rota === "/c/f/noite.webp") {
    return new Response(Uint8Array.from(atob(CENA_COMPANION), (c) => c.charCodeAt(0)), {
      headers: { "content-type": "image/webp", "cache-control": "public, max-age=604800", "x-content-type-options": "nosniff" },
    });
  }
  const icone = ICONES_PWA[rota] || ICONES_ATALHOS[rota];
  if (icone) {
    return new Response(Uint8Array.from(atob(icone), (c) => c.charCodeAt(0)), {
      headers: { "content-type": "image/png", "cache-control": "public, max-age=86400", "x-content-type-options": "nosniff" },
    });
  }

  if (Object.hasOwn(LIBS, rota)) {
    return new Response(LIBS[rota], {
      headers: { "content-type": "text/javascript; charset=utf-8", "cache-control": "public, max-age=604800", "x-content-type-options": "nosniff" },
    });
  }

  if (Object.hasOwn(FONTES_NOVO, rota)) {
    return new Response(Uint8Array.from(atob(FONTES_NOVO[rota]), (c) => c.charCodeAt(0)), {
      headers: { "content-type": "font/woff2", "cache-control": "public, max-age=604800", "x-content-type-options": "nosniff" },
    });
  }

  if (rota === "/c/sw.js") {
    return new Response(swCompanion(), {
      headers: {
        "content-type": "application/javascript; charset=utf-8",
        ...SEM_CACHE,
        "service-worker-allowed": "/c",
        "x-content-type-options": "nosniff",
      },
    });
  }

  const comp = rota.match(/^\/c(?:\/novo)?(?:\/([0-9]{6}|[0-9]{3}-[0-9]{3}))?\/?$/);
  const grupo = !comp ? rota.match(/^\/g(?:\/([0-9]{6}|[0-9]{3}-[0-9]{3}))?\/?$/) : null;
  if (!comp && !grupo) return null;

  const apiDefault = normalizarApi(env.REC_URL, false) || REC_PADRAO;
  const apiOverride = normalizarApi(url.searchParams.get("api"), true);
  const apiBase = apiOverride || apiDefault;
  const connectSrc = ["'self'", "wss:", "ws:", apiDefault];
  if (apiOverride && apiOverride !== apiDefault) connectSrc.push(apiOverride);
  // A opcao de bancada ?api= nunca recebe o Bearer da conta nem restaura
  // a sessao do navegador. So a API HTTPS configurada pelo operador.
  const publicaNuvio = !apiOverride && apiDefault.startsWith("https://")
    ? chavePublicaNuvio(env.NUVIO_LOGIN_PUBLIC_KEY) : "";
  if (publicaNuvio) connectSrc.push(ORIGEM_NUVIO);
  const codRaw = comp ? comp[1] : grupo[1];
  const codigo = codRaw ? codRaw.replace("-", "") : "";
  const modo = grupo ? "grupo" : "controle";
  // /c/novo foi o endereco de teste: quem instalou por ele continua com a mesma identidade.
  const base = rota.startsWith("/c/novo") ? "/c/novo" : "/c";
  const nonce = crypto.randomUUID().replaceAll("-", "");
  return new Response(paginaCompanion({ codigo, apiBase, modo, base, publicaNuvio, nonce }), {
    headers: {
      "content-type": "text/html; charset=utf-8",
      ...SEM_CACHE,
      "referrer-policy": "no-referrer",
      "content-security-policy":
        `default-src 'none'; script-src 'self' 'nonce-${nonce}'; style-src 'unsafe-inline'; font-src 'self'; ` +
        `connect-src ${connectSrc.join(" ")}; img-src 'self' https: data:; manifest-src 'self'; worker-src 'self'; ` +
        "base-uri 'none'; form-action 'none'; frame-ancestors 'none'",
      "x-content-type-options": "nosniff",
    },
  });
}
