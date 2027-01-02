// Funcoes da TV no celular: digitar em qualquer campo, canais, fonte de TV ao
// vivo, AIOStreams, trilha, registro, comprovante e leitor de QR.
// Vem logo depois de JS_NOVO, no mesmo <script>: sem crase nem interpolacao.
export const JS_FUNCOES = String.raw`
const X_TEXTOS = {
  pt: { digitar: "Digitar", canais: "Canais", trilha: "Trilha", fonte: "Fonte de TV ao vivo", fonteSub: "Xtream, lista M3U ou Stalker", aio: "AIOStreams", aioSub: "Conectar sua instância",
    debrid: "Serviços de Debrid", debridSub: "Real-Debrid, TorBox, Premiumize e AllDebrid", debridTit: "Chaves de Debrid", debridDet: "A chave vai cifrada e fica só nesta TV.", debridChave: "Chave da API", debridOk: "Chave salva e em teste na TV", debridRuim: "A TV não aceitou essa chave.", debridAtivo: "Configurada", debridVazio: "Sem chave", salvar: "Salvar na TV", salvando: "Salvando",
    srv: "Servidores pessoais", srvSub: "Jellyfin, Emby e pasta na rede", srvTit: "Conectar servidor", srvDet: "Envie endereço, usuário e senha juntos para a TV.", srvUrl: "Endereço do servidor", srvPasta: "Pasta na rede", srvOk: "Servidor enviado para a TV", srvRuim: "A TV não aceitou os dados do servidor.",
    p2: "Chaves de API e links", p2Sub: "Gemini, RPDB, fontes, kits e filtros", p2Tit: "Chaves, links e filtros", p2Det: "Cole tokens, URLs longas ou regex no celular e envie direto para a TV.", p2Chaves: "Chaves", p2Links: "Links", p2Filtros: "Filtros", p2Valor: "Valor ou chave", p2Url: "Endereço (URL)", p2Texto: "Texto ou regex", p2Ok: "Aplicado na TV", p2Ruim: "A TV não aceitou esse valor.",
    stalker: "Stalker", portal: "Portal Stalker", mac: "Endereço MAC", stalkerOk: "Portal Stalker salvo na TV",
    registro: "Registro da TV", registroSub: "O que aconteceu, para suporte", recibo: "Pedir ajuda", reciboSub: "Envia o registro e gera um código", outra: "Conectar a outra TV", outraSub: "Leia o QR ou digite o código",
    antiga: "Atualize o Nuvio na TV", antigaSub: "A versão dela ainda não tem digitar, canais e fontes pelo celular.", semResp: "A TV não respondeu. Tente de novo.", semLib: "Não deu para preparar a conexão segura. Confira a internet.",
    semCampo: "Nenhum campo aberto", semCampoSub: "Escolha um campo de texto na TV. Ele aparece aqui na hora.", campoSub: "O que você escrever vai cifrado para a TV.", escreva: "Escreva ou cole aqui", colar: "Colar", limpar: "Limpar",
    enviarTv: "Enviar para a TV", enviado: "Enviado. Olhe para a TV", campoFoi: "A TV não aceitou. Veja se o campo ainda está aberto.", semColar: "Toque no campo e segure para colar.", mostrar: "Mostrar senha", esconder: "Esconder senha",
    canaisSub: "Arraste para mudar a ordem. Toque no olho para ocultar.", lendo: "Lendo os canais da TV", semCanais: "Nenhum canal nesta TV", semCanaisSub: "Adicione uma fonte de TV ao vivo para começar.", filtrar: "Filtrar canais", canalN: "Canal {n}", oculto: "Oculto na TV",
    mais: "Mostrar mais", nenhum: "Nada com esse filtro", nomeCanal: "Nome no Guia", topo: "Levar ao topo", ocultar: "Ocultar da TV", mostrarC: "Mostrar na TV", mover: "Mover {n}", descartar: "Descartar", mudar1: "Enviar 1 mudança", mudarN: "Enviar {n} mudanças", guiaOk: "Guia atualizado na TV", guiaErro: "A TV não aplicou as mudanças.",
    fonteTit: "De onde vêm seus canais?", fonteDet: "A TV guarda a fonte e testa a conexão.", lista: "Lista M3U", nome: "Nome (opcional)", servidor: "Servidor", usuario: "Usuário", senha: "Senha", urlLista: "Endereço da lista", epg: "Guia XMLTV (opcional)", conectar: "Conectar", testando: "Testando conexão", falta: "Preencha os campos obrigatórios.",
    fonteOk: "Conectado: {n} canais", f1: "O servidor não respondeu.", f2: "O servidor recusou o usuário ou a senha.", f3: "O endereço respondeu com uma página, não com a lista.", f4: "O servidor respondeu com erro {n}.", fonteSalva: "A fonte ficou salva na TV. Para corrigir, abra as fontes nos Ajustes dela.", fonteDemora: "A TV ainda está carregando. Os canais aparecem quando terminar.", fonteRuim: "A TV não aceitou esses dados. Confira o endereço.",
    aioTit: "Conecte sua instância", aioDet: "Cole o link de instalação ou use o UUID e a senha. Para uma instância própria, informe o endereço.", aioId: "UUID ou link do AIOStreams", aioOrigem: "Endereço da instância (opcional)", aioOk: "AIOStreams sincronizado", aioAcesso: "Acesso recusado. Confira o endereço da instância, o UUID e a senha.", aioRuim: "A TV não conseguiu conectar. Confira os dados.", aioPlayer: "Feche o vídeo na TV antes de conectar.", aioFaz: "A TV está sincronizando", aioDemora: "A TV ainda está sincronizando. Acompanhe por lá.",
    trilhaVazia: "Abra um filme ou série na TV para ver a trilha.", trilhaNada: "Não achamos a trilha deste título.", trilhaErro: "A busca da trilha falhou.", ouvir: "Ouvir em", procura: "Procurando a trilha", deNovo: "Tentar de novo",
    tudo: "Tudo", avisosL: "Avisos", erros: "Falhas", filtraL: "Filtrar linhas", semLinhas: "Nenhuma linha com esse filtro", semReg: "O registro não está disponível nesta TV.", copiar: "Copiar", copiado: "Copiado", baixar: "Baixar .txt",
    recTit: "Mande o registro para o suporte", recDet: "A TV envia o que aconteceu nela, sem senhas, e devolve um código. Mande o código no seu pedido de ajuda.", recBtn: "Enviar registro", recFaz: "A TV está enviando", recOk: "Relatório recebido", recOkSub: "Mande este código no pedido de ajuda. Vale por 30 dias.", recCod: "Copiar código", recErro: "O envio falhou. Tente de novo em instantes.", recRede: "A TV está sem internet. Ela envia sozinha quando a rede voltar.", recConta: "Entre na sua conta na TV para enviar.",
    lerQr: "Ler o QR da TV", qrSub: "Aponte para o QR que aparece na TV.", qrOu: "Ou digite os 6 números", qrNega: "A câmera está bloqueada. Libere nos ajustes do navegador ou digite o código.", qrSem: "Este aparelho não abriu a câmera. Digite o código.", qrOutro: "Esse QR não é do Nuvio.", cam: "Imagem da câmera",
    tvsTitulo: "Minhas TVs", tvsSub: "Escolha qual TV este celular controla.", tvsSubUma: "Esta TV está salva neste celular.",
    nesteCelular: "Neste celular", naSuaConta: "Na sua conta", controlandoAgora: "Controlando agora", salvaNesteCelular: "Salva neste celular", tvAtiva: "Ativa", tvAtivaAgora: "TV ativa",
    perfilTv: "Perfil {n}", umaTvDisponivel: "1 disponível", tvsDisponiveis: "{n} disponíveis",
    adicionarTv: "Adicionar outra TV", adicionarTvSub: "A TV atual continua salva.", adicionarTitulo: "Adicionar TV", adicionarSub: "Escolha uma TV da conta ou pareie com um código.", adicionarSubSemConta: "Pareie com o QR ou com o código da TV.",
    contaMesma: "Mesma conta Nuvio", contaCarregando: "Buscando TVs da sua conta…", contaErro: "Não foi possível carregar as TVs da conta.", contaErroSub: "Confira a internet e tente de novo.",
    contaVazia: "Nenhuma TV encontrada nesta conta.", contaTudo: "Todas as TVs da conta já estão neste celular.", contaSemAcesso: "Não foi possível confirmar sua conta.", contaSemAcessoSub: "Reconecte a TV atual e tente de novo.",
    pareamentoAberto: "Pronta para conectar", abrirPareamento: "Abra Conectar celular na TV", indisponivelVincular: "Indisponível para vincular agora", perfilInfantilTv: "Perfil infantil ativo na TV — troque para um perfil adulto",
    vincular: "Vincular", comoVincular: "Como vincular", salva: "Salva", ouCodigo: "Ou pareie com um código", digitarCodigo: "Digitar os 6 números",
    segurancaTv: "A TV de destino precisa aprovar a conexão. O nome deste celular aparece nela antes de permitir.",
    menuDaTv: "Menu · {n}", avisosDaTv: "Avisos · {n}", ajustes: "Ajustes", ajudaSuporte: "Ajuda e suporte", atualizarTvs: "Atualizar TVs",
    removerTv: "Remover {n} deste celular", removerTitulo: "Remover {n}?", removerSub: "As outras TVs continuam salvas. Para usar {n} de novo, será preciso parear outra vez.", removerAtivaSub: "As outras TVs continuam salvas. {f} passa a ser a TV ativa. Para usar {n} de novo, será preciso parear outra vez.", removerUnicaSub: "Esta é a única TV salva. O celular para de controlar e de receber avisos dela. Para usar de novo, será preciso parear outra vez.", removerSoEsta: "Só esta TV será removida.", removerUnicaDetalhe: "Nenhum vínculo fica salvo neste celular.", removerConfirm: "Remover esta TV", tvRemovida: "{n} foi removida deste celular.", tvRemovidaUltima: "{n} foi removida. Nenhuma TV ficou salva neste celular.",
    vincularTitulo: "Vincular {n}", vincularCodigoSub: "Digite os 6 números que aparecem na TV.", vincularCodigoSubAberto: "O pareamento está aberto. Digite os 6 números que aparecem na TV.", vincularAgora: "Vincular à TV",
    vinculando: "Vinculando…", vinculandoTitulo: "Conectando à TV", vinculandoSub: "Estamos enviando o pedido para {n}.", vinculandoDica: "A TV atual continua salva mesmo depois da aprovação.",
    codigoInvalido: "Código não encontrado ou vencido. Confira os números na TV.", tvIndisponivel: "Essa TV não está disponível para vincular agora.", erroVincular: "Não foi possível vincular. Confira o código e tente de novo.",
    abrirNaTvTitulo: "Abra Celulares na TV", abrirNaTvSub: "Em {n}, abra Perfil e Stats › Celulares › Conectar celular. Depois volte aqui com os 6 números.", jaAbri: "Já abri, digitar código", tentarNovamente: "Tentar de novo" },
  en: { digitar: "Type", canais: "Channels", trilha: "Soundtrack", fonte: "Live TV source", fonteSub: "Xtream, M3U playlist or Stalker", aio: "AIOStreams", aioSub: "Connect your instance",
    debrid: "Debrid services", debridSub: "Real-Debrid, TorBox, Premiumize & AllDebrid", debridTit: "Debrid keys", debridDet: "Encrypted and stored only on this TV.", debridChave: "API key", debridOk: "Key saved and testing on TV", debridRuim: "The TV didn’t accept this key.", debridAtivo: "Configured", debridVazio: "Not set", salvar: "Save on TV", salvando: "Saving",
    srv: "Personal servers", srvSub: "Jellyfin, Emby & network folder", srvTit: "Connect server", srvDet: "Send address, username and password together to the TV.", srvUrl: "Server address", srvPasta: "Network folder", srvOk: "Server sent to TV", srvRuim: "The TV didn’t accept these server details.",
    p2: "API keys & links", p2Sub: "Gemini, RPDB, fonts, kits & filters", p2Tit: "Keys, links & filters", p2Det: "Paste tokens, long URLs or regex on your phone and send to TV.", p2Chaves: "Keys", p2Links: "Links", p2Filtros: "Filters", p2Valor: "Key or value", p2Url: "Address (URL)", p2Texto: "Text or regex", p2Ok: "Applied on TV", p2Ruim: "The TV didn’t accept this value.",
    stalker: "Stalker", portal: "Stalker portal", mac: "MAC address", stalkerOk: "Stalker portal saved on TV",
    registro: "TV log", registroSub: "What happened, for support", recibo: "Get help", reciboSub: "Sends the log and gives you a code", outra: "Connect to another TV", outraSub: "Scan the QR or type the code",
    antiga: "Update Nuvio on the TV", antigaSub: "Its version cannot take typing, channels or sources from the phone yet.", semResp: "The TV did not answer. Try again.", semLib: "Could not set up the secure connection. Check your internet.",
    semCampo: "No open field", semCampoSub: "Pick a text field on the TV. It shows up here right away.", campoSub: "What you write goes encrypted to the TV.", escreva: "Write or paste here", colar: "Paste", limpar: "Clear",
    enviarTv: "Send to TV", enviado: "Sent. Look at the TV", campoFoi: "The TV did not take it. Check that the field is still open.", semColar: "Touch and hold the field to paste.", mostrar: "Show password", esconder: "Hide password",
    canaisSub: "Drag to change the order. Tap the eye to hide.", lendo: "Reading the TV channels", semCanais: "No channels on this TV", semCanaisSub: "Add a live TV source to get started.", filtrar: "Filter channels", canalN: "Channel {n}", oculto: "Hidden on TV",
    mais: "Show more", nenhum: "Nothing matches", nomeCanal: "Name in the Guide", topo: "Move to top", ocultar: "Hide on TV", mostrarC: "Show on TV", mover: "Move {n}", descartar: "Discard", mudar1: "Send 1 change", mudarN: "Send {n} changes", guiaOk: "Guide updated on the TV", guiaErro: "The TV did not apply the changes.",
    fonteTit: "Where do your channels come from?", fonteDet: "The TV saves the source and tests the connection.", lista: "M3U playlist", nome: "Name (optional)", servidor: "Server", usuario: "Username", senha: "Password", urlLista: "Playlist address", epg: "XMLTV guide (optional)", conectar: "Connect", testando: "Testing connection", falta: "Fill in the required fields.",
    fonteOk: "Connected: {n} channels", f1: "The server did not answer.", f2: "The server refused the username or password.", f3: "The address returned a web page, not a playlist.", f4: "The server answered with error {n}.", fonteSalva: "The source was saved on the TV. To fix it, open sources in its Settings.", fonteDemora: "The TV is still loading. Channels show up when it finishes.", fonteRuim: "The TV did not accept these details. Check the address.",
    aioTit: "Connect your instance", aioDet: "Paste your install link or use your UUID and password. For a custom instance, include its address.", aioId: "UUID or AIOStreams link", aioOrigem: "Instance address (optional)", aioOk: "AIOStreams synced", aioAcesso: "Access denied. Check the instance address, UUID, and password.", aioRuim: "The TV could not connect. Check the details.", aioPlayer: "Close the video on the TV before connecting.", aioFaz: "The TV is syncing", aioDemora: "The TV is still syncing. Follow it there.",
    trilhaVazia: "Open a movie or series on the TV to see its soundtrack.", trilhaNada: "We found no soundtrack for this title.", trilhaErro: "The soundtrack search failed.", ouvir: "Listen on", procura: "Looking for the soundtrack", deNovo: "Try again",
    tudo: "All", avisosL: "Warnings", erros: "Failures", filtraL: "Filter lines", semLinhas: "No lines match", semReg: "The log is not available on this TV.", copiar: "Copy", copiado: "Copied", baixar: "Download .txt",
    recTit: "Send the log to support", recDet: "The TV sends what happened on it, without passwords, and returns a code. Include the code when you ask for help.", recBtn: "Send log", recFaz: "The TV is sending", recOk: "Report received", recOkSub: "Include this code when you ask for help. Valid for 30 days.", recCod: "Copy code", recErro: "Sending failed. Try again in a moment.", recRede: "The TV is offline. It will send by itself when the network returns.", recConta: "Sign in on the TV to send.",
    lerQr: "Scan the TV QR", qrSub: "Point at the QR shown on the TV.", qrOu: "Or type the 6 numbers", qrNega: "The camera is blocked. Allow it in the browser settings or type the code.", qrSem: "This device could not open the camera. Type the code.", qrOutro: "That QR is not from Nuvio.", cam: "Camera view",
    tvsTitulo: "My TVs", tvsSub: "Choose which TV this phone controls.", tvsSubUma: "This TV is saved on this phone.",
    nesteCelular: "On this phone", naSuaConta: "In your account", controlandoAgora: "Controlling now", salvaNesteCelular: "Saved on this phone", tvAtiva: "Active", tvAtivaAgora: "Active TV",
    perfilTv: "Profile {n}", umaTvDisponivel: "1 available", tvsDisponiveis: "{n} available",
    adicionarTv: "Add another TV", adicionarTvSub: "The current TV stays saved.", adicionarTitulo: "Add TV", adicionarSub: "Choose a TV from your account or pair with a code.", adicionarSubSemConta: "Pair with the TV’s QR code or code.",
    contaMesma: "Same Nuvio account", contaCarregando: "Looking for TVs in your account…", contaErro: "Could not load the TVs in your account.", contaErroSub: "Check your connection and try again.",
    contaVazia: "No TVs found in this account.", contaTudo: "All TVs in the account are already on this phone.", contaSemAcesso: "Could not confirm your account.", contaSemAcessoSub: "Reconnect the current TV and try again.",
    pareamentoAberto: "Ready to connect", abrirPareamento: "Open Connect phone on TV", indisponivelVincular: "Unavailable to link right now", perfilInfantilTv: "Kids profile active on TV — switch to an adult profile",
    vincular: "Link", comoVincular: "How to link", salva: "Saved", ouCodigo: "Or pair with a code", digitarCodigo: "Type the 6 digits",
    segurancaTv: "The destination TV must approve the connection. It shows this phone’s name before you allow it.",
    menuDaTv: "Menu · {n}", avisosDaTv: "Alerts · {n}", ajustes: "Settings", ajudaSuporte: "Help & support", atualizarTvs: "Refresh TVs",
    removerTv: "Remove {n} from this phone", removerTitulo: "Remove {n}?", removerSub: "The other TVs stay saved. To use {n} again, you will need to pair it again.", removerAtivaSub: "The other TVs stay saved. {f} becomes the active TV. To use {n} again, you will need to pair it again.", removerUnicaSub: "This is the only saved TV. This phone will stop controlling it and receiving its alerts. To use it again, you will need to pair it again.", removerSoEsta: "Only this TV will be removed.", removerUnicaDetalhe: "No TV stays saved on this phone.", removerConfirm: "Remove this TV", tvRemovida: "{n} was removed from this phone.", tvRemovidaUltima: "{n} was removed. No TV is saved on this phone.",
    vincularTitulo: "Link {n}", vincularCodigoSub: "Type the 6 digits shown on the TV.", vincularCodigoSubAberto: "Pairing is open. Type the 6 digits shown on the TV.", vincularAgora: "Link to TV",
    vinculando: "Linking…", vinculandoTitulo: "Connecting to TV", vinculandoSub: "We’re sending the request to {n}.", vinculandoDica: "The current TV stays saved even after the new TV approves.",
    codigoInvalido: "Code not found or expired. Check the digits on the TV.", tvIndisponivel: "This TV is unavailable to link right now.", erroVincular: "Could not link. Check the code and try again.",
    abrirNaTvTitulo: "Open Phones on the TV", abrirNaTvSub: "On {n}, open Profile and Stats › Phones › Connect phone. Then come back here with the 6 digits.", jaAbri: "I opened it, type the code", tentarNovamente: "Try again" },
  es: { digitar: "Escribir", canais: "Canales", trilha: "Banda sonora", fonte: "Fuente de TV en vivo", fonteSub: "Xtream, lista M3U o Stalker", aio: "AIOStreams", aioSub: "Conectar tu instancia",
    debrid: "Servicios de Debrid", debridSub: "Real-Debrid, TorBox, Premiumize y AllDebrid", debridTit: "Claves de Debrid", debridDet: "La clave viaja cifrada y queda solo en esta TV.", debridChave: "Clave de API", debridOk: "Clave guardada y probando en la TV", debridRuim: "La TV no aceptó esta clave.", debridAtivo: "Configurada", debridVazio: "Sin clave", salvar: "Guardar en la TV", salvando: "Guardando",
    srv: "Servidores personales", srvSub: "Jellyfin, Emby y carpeta en red", srvTit: "Conectar servidor", srvDet: "Envía dirección, usuario y contraseña juntos a la TV.", srvUrl: "Dirección del servidor", srvPasta: "Carpeta en red", srvOk: "Servidor enviado a la TV", srvRuim: "La TV no aceptó los datos del servidor.",
    p2: "Claves de API y enlaces", p2Sub: "Gemini, RPDB, fuentes, kits y filtros", p2Tit: "Claves, enlaces y filtros", p2Det: "Pega tokens, URLs largas o regex en el teléfono y envíalos a la TV.", p2Chaves: "Claves", p2Links: "Enlaces", p2Filtros: "Filtros", p2Valor: "Clave o valor", p2Url: "Dirección (URL)", p2Texto: "Texto o regex", p2Ok: "Aplicado en la TV", p2Ruim: "La TV no aceptó este valor.",
    stalker: "Stalker", portal: "Portal Stalker", mac: "Dirección MAC", stalkerOk: "Portal Stalker guardado en la TV",
    registro: "Registro de la TV", registroSub: "Lo que pasó, para soporte", recibo: "Pedir ayuda", reciboSub: "Envía el registro y genera un código", outra: "Conectar a otra TV", outraSub: "Lee el QR o escribe el código",
    antiga: "Actualiza Nuvio en la TV", antigaSub: "Su versión aún no permite escribir, canales ni fuentes desde el teléfono.", semResp: "La TV no respondió. Inténtalo de nuevo.", semLib: "No se pudo preparar la conexión segura. Revisa internet.",
    semCampo: "Ningún campo abierto", semCampoSub: "Elige un campo de texto en la TV. Aparece aquí al instante.", campoSub: "Lo que escribas va cifrado a la TV.", escreva: "Escribe o pega aquí", colar: "Pegar", limpar: "Borrar",
    enviarTv: "Enviar a la TV", enviado: "Enviado. Mira la TV", campoFoi: "La TV no lo aceptó. Revisa que el campo siga abierto.", semColar: "Mantén pulsado el campo para pegar.", mostrar: "Mostrar contraseña", esconder: "Ocultar contraseña",
    canaisSub: "Arrastra para cambiar el orden. Toca el ojo para ocultar.", lendo: "Leyendo los canales de la TV", semCanais: "No hay canales en esta TV", semCanaisSub: "Agrega una fuente de TV en vivo para empezar.", filtrar: "Filtrar canales", canalN: "Canal {n}", oculto: "Oculto en la TV",
    mais: "Mostrar más", nenhum: "Nada con ese filtro", nomeCanal: "Nombre en la Guía", topo: "Llevar arriba", ocultar: "Ocultar de la TV", mostrarC: "Mostrar en la TV", mover: "Mover {n}", descartar: "Descartar", mudar1: "Enviar 1 cambio", mudarN: "Enviar {n} cambios", guiaOk: "Guía actualizada en la TV", guiaErro: "La TV no aplicó los cambios.",
    fonteTit: "¿De dónde vienen tus canales?", fonteDet: "La TV guarda la fuente y prueba la conexión.", lista: "Lista M3U", nome: "Nombre (opcional)", servidor: "Servidor", usuario: "Usuario", senha: "Contraseña", urlLista: "Dirección de la lista", epg: "Guía XMLTV (opcional)", conectar: "Conectar", testando: "Probando conexión", falta: "Completa los campos obligatorios.",
    fonteOk: "Conectado: {n} canales", f1: "El servidor no respondió.", f2: "El servidor rechazó el usuario o la contraseña.", f3: "La dirección devolvió una página, no la lista.", f4: "El servidor respondió con error {n}.", fonteSalva: "La fuente quedó guardada en la TV. Para corregirla, abre las fuentes en sus Ajustes.", fonteDemora: "La TV sigue cargando. Los canales aparecen al terminar.", fonteRuim: "La TV no aceptó esos datos. Revisa la dirección.",
    aioTit: "Conecta tu instancia", aioDet: "Pega el enlace de instalación o usa el UUID y la contraseña. Si usas otra instancia, indica también su dirección.", aioId: "UUID o enlace de AIOStreams", aioOrigem: "Dirección de la instancia (opcional)", aioOk: "AIOStreams sincronizado", aioAcesso: "Acceso denegado. Revisa la dirección de la instancia, el UUID y la contraseña.", aioRuim: "La TV no pudo conectar. Revisa los datos.", aioPlayer: "Cierra el video en la TV antes de conectar.", aioFaz: "La TV está sincronizando", aioDemora: "La TV sigue sincronizando. Síguelo allí.",
    trilhaVazia: "Abre una película o serie en la TV para ver su banda sonora.", trilhaNada: "No encontramos la banda sonora de este título.", trilhaErro: "Falló la búsqueda de la banda sonora.", ouvir: "Escuchar en", procura: "Buscando la banda sonora", deNovo: "Intentar de nuevo",
    tudo: "Todo", avisosL: "Avisos", erros: "Fallos", filtraL: "Filtrar líneas", semLinhas: "Ninguna línea con ese filtro", semReg: "El registro no está disponible en esta TV.", copiar: "Copiar", copiado: "Copiado", baixar: "Descargar .txt",
    recTit: "Envía el registro a soporte", recDet: "La TV envía lo que pasó en ella, sin contraseñas, y devuelve un código. Incluye el código en tu pedido de ayuda.", recBtn: "Enviar registro", recFaz: "La TV está enviando", recOk: "Informe recibido", recOkSub: "Incluye este código en tu pedido de ayuda. Vale 30 días.", recCod: "Copiar código", recErro: "El envío falló. Inténtalo en un momento.", recRede: "La TV no tiene internet. Lo enviará sola cuando vuelva la red.", recConta: "Inicia sesión en la TV para enviar.",
    lerQr: "Leer el QR de la TV", qrSub: "Apunta al QR que aparece en la TV.", qrOu: "O escribe los 6 números", qrNega: "La cámara está bloqueada. Permítela en los ajustes del navegador o escribe el código.", qrSem: "Este dispositivo no abrió la cámara. Escribe el código.", qrOutro: "Ese QR no es de Nuvio.", cam: "Imagen de la cámara",
    tvsTitulo: "Mis TVs", tvsSub: "Elige qué TV controla este teléfono.", tvsSubUma: "Esta TV está guardada en este teléfono.",
    nesteCelular: "En este teléfono", naSuaConta: "En tu cuenta", controlandoAgora: "Controlando ahora", salvaNesteCelular: "Guardada en este teléfono", tvAtiva: "Activa", tvAtivaAgora: "TV activa",
    perfilTv: "Perfil {n}", umaTvDisponivel: "1 disponible", tvsDisponiveis: "{n} disponibles",
    adicionarTv: "Añadir otra TV", adicionarTvSub: "La TV actual sigue guardada.", adicionarTitulo: "Añadir TV", adicionarSub: "Elige una TV de la cuenta o vincula con un código.", adicionarSubSemConta: "Vincula con el QR o con el código de la TV.",
    contaMesma: "Misma cuenta Nuvio", contaCarregando: "Buscando TVs en tu cuenta…", contaErro: "No se pudieron cargar las TVs de la cuenta.", contaErroSub: "Comprueba la conexión e inténtalo de nuevo.",
    contaVazia: "No hay TVs en esta cuenta.", contaTudo: "Todas las TVs de la cuenta ya están en este teléfono.", contaSemAcesso: "No se pudo confirmar tu cuenta.", contaSemAcessoSub: "Reconecta la TV actual e inténtalo de nuevo.",
    pareamentoAberto: "Lista para conectar", abrirPareamento: "Abre Conectar teléfono en la TV", indisponivelVincular: "No disponible para vincular ahora", perfilInfantilTv: "Perfil infantil activo en la TV — cambia a un perfil adulto",
    vincular: "Vincular", comoVincular: "Cómo vincular", salva: "Guardada", ouCodigo: "O vincula con un código", digitarCodigo: "Escribir los 6 números",
    segurancaTv: "La TV de destino debe aprobar la conexión. Antes de permitirla, muestra el nombre de este teléfono.",
    menuDaTv: "Menú · {n}", avisosDaTv: "Avisos · {n}", ajustes: "Ajustes", ajudaSuporte: "Ayuda y soporte", atualizarTvs: "Actualizar TVs",
    removerTv: "Quitar {n} de este teléfono", removerTitulo: "¿Quitar {n}?", removerSub: "Las demás TVs siguen guardadas. Para volver a usar {n}, tendrás que vincularla otra vez.", removerAtivaSub: "Las demás TVs siguen guardadas. {f} pasa a ser la TV activa. Para volver a usar {n}, tendrás que vincularla otra vez.", removerUnicaSub: "Esta es la única TV guardada. El teléfono dejará de controlarla y de recibir sus avisos. Para volver a usarla, tendrás que vincularla otra vez.", removerSoEsta: "Solo se quitará esta TV.", removerUnicaDetalhe: "No queda ninguna TV guardada en este teléfono.", removerConfirm: "Quitar esta TV", tvRemovida: "{n} se quitó de este teléfono.", tvRemovidaUltima: "{n} se quitó. No quedó ninguna TV guardada en este teléfono.",
    vincularTitulo: "Vincular {n}", vincularCodigoSub: "Escribe los 6 números que aparecen en la TV.", vincularCodigoSubAberto: "La vinculación está abierta. Escribe los 6 números que aparecen en la TV.", vincularAgora: "Vincular a la TV",
    vinculando: "Vinculando…", vinculandoTitulo: "Conectando a la TV", vinculandoSub: "Estamos enviando la solicitud a {n}.", vinculandoDica: "La TV actual sigue guardada incluso después de la aprobación.",
    codigoInvalido: "Código incorrecto o caducado. Comprueba los números en la TV.", tvIndisponivel: "Esta TV no está disponible para vincular ahora.", erroVincular: "No se pudo vincular. Comprueba el código e inténtalo de nuevo.",
    abrirNaTvTitulo: "Abre Teléfonos en la TV", abrirNaTvSub: "En {n}, abre Perfil y estadísticas › Teléfonos › Conectar teléfono. Después vuelve aquí con los 6 números.", jaAbri: "Ya lo abrí, escribir el código", tentarNovamente: "Intentar de nuevo" },
};
for (const l of Object.keys(X_TEXTOS)) Object.assign(N_TEXTOS[l], X_TEXTOS[l]);

// ---- Cofre: pedidos cifrados que o servidor repassa sem ler -------------------
const nScripts = {};
const nScript = (src) => (nScripts[src] ||= new Promise((ok, erro) => {
  const s = document.createElement("script");
  s.src = src; s.onload = ok;
  s.onerror = () => { delete nScripts[src]; s.remove(); erro(new Error(src)); };
  document.head.append(s);
}));
const n64 = (u) => { let s = ""; for (const b of u) s += String.fromCharCode(b); return btoa(s); };
const nDe64 = (t) => Uint8Array.from(atob(t), (c) => c.charCodeAt(0));
const nEspera = (ms) => new Promise((r) => setTimeout(r, ms));
let nPar = null, nSeq = 0, nVez = Promise.resolve(), nSessao = 0;
const nPedidos = new Map();
const nChave = () => nEstado().chave || "";
// Devolve a resposta da TV, ou null se ela nao veio (ja avisado, a menos que mudo).
async function nPedir(op, dados, mudo) {
  const sessao = nSessao;
  try { if (!window.nacl) await nScript("/c/l/nacl.js"); } catch { if (!mudo) dizer(N.semLib); return null; }
  if (sessao !== nSessao) return null;
  nPar ||= window.nacl.box.keyPair();
  const antes = nVez;
  let passa; nVez = new Promise((r) => { passa = r; });
  await antes;
  setTimeout(passa, 220);                       // o servidor aceita 6 por segundo
  if (sessao !== nSessao) return null;
  const chave = nChave(), s = ++nSeq, n = window.nacl.randomBytes(24);
  if (!chave) { if (!mudo) dizer(N.antiga); return null; }
  let c;
  try { c = window.nacl.box(new TextEncoder().encode(JSON.stringify({ s, op, ...dados })), n, nDe64(chave), nPar.secretKey); } catch { return null; }
  const r = await new Promise((ok) => {
    nPedidos.set(s, ok);
    setTimeout(() => ok(null), 9000);
    if (!enviarWs({ t: "cofre", geracao: st.snap.geracao, k: n64(nPar.publicKey), n: n64(n), c: n64(c) })) ok(null);
  });
  nPedidos.delete(s);
  if (sessao !== nSessao) return null;
  if (!mudo && !r) dizer(N.semResp);
  if (!mudo && r && !r.op) dizer(N.antiga);
  return r && r.op ? r : null;
}
function nRecebeCofre(m) {
  if (!nPar || m.k !== n64(nPar.publicKey)) return;
  try {
    const t = window.nacl.box.open(nDe64(m.c), nDe64(m.n), nDe64(nChave()), nPar.secretKey);
    const r = t && JSON.parse(new TextDecoder().decode(t));
    if (r) nPedidos.get(r.r)?.(r);
  } catch {}
}

// ---- Estado das telas ---------------------------------------------------------
let nPag = "", nVezPag = 0, nOcupado = "", nRuim = "";
const nFormularios = () => ({ campo: { id: 0, texto: "", ver: "" }, fonte: { tipo: "1", nome: "", a: "", b: "", senha: "" }, aio: { uuid: "", origem: "", senha: "" }, debrid: { serv: "realdebrid", chave: "", lista: null }, srv: { tipo: "1", url: "", pasta: "", usuario: "", senha: "" }, p2: { aba: "1", item: "gemini", valor: "" } });
const nCanaisVazios = () => ({ l: null, base: new Map(), ordem: 0, filtro: "", ate: 60, edita: "" });
let nF = nFormularios(), nC = nCanaisVazios(), nR = { l: null, sev: 0, filtro: "", fora: false };
const nM = { id: "", d: null, onde: "spotify" };
let nRec = { e: 0 };
try { nM.onde = localStorage.getItem("nuvio_ouvir_v1") || nM.onde; } catch {}
const nInp = (caminho, rot, tipo, x) => { const [f, c] = caminho.split("."); return nCampo(rot, '<input data-nf="' + caminho + '" id="nf-' + f + "-" + c + '" type="' + (tipo || "text") + '" autocomplete="off" autocapitalize="none" spellcheck="false" ' + (x || "") + ' value="' + esc(nF[f][c]) + '">'); };
const nPri = (rot, rotOcupado, at, icone) => '<button class="b pri" ' + at + (nOcupado ? " disabled" : "") + '>' + ph(nOcupado ? "circle-notch" : icone, 0, nOcupado ? "gira" : "") + esc(nOcupado ? rotOcupado : rot) + '</button>';
const nChip = (rot, at, on) => '<button class="c" ' + at + (on === undefined ? "" : ' aria-pressed="' + !!on + '"') + '>' + esc(rot) + '</button>';

// Nenhum gesto, formulario ou pedido pendente pode atravessar uma troca de perfil ou TV.
function nLimpaSessao() {
  nAio = null; nAioForm = false;
  nDeve = false; nCancelarAba();
  nLimparCelular();
  nCancelarLogin();
  nSessao++; nVezPag++; nOutra = null;
  // A vinculacao em andamento precisa sobreviver a limpeza do transporte: a
  // resposta ainda vai decidir se a nova TV entra ou se a anterior volta.
  const op = nTvsUi.ocupado === "vincular" ? { alvo: nTvsUi.alvo, codigo: nTvsUi.codigo,
    ocupado: nTvsUi.ocupado, mostrarCodigo: nTvsUi.mostrarCodigo, origem: nTvsUi.origem } : null;
  nTvsUi = { conta: nConta ? nTvsUi.conta : { chave: "", lista: null, carregando: false, erro: "", sub: "", em: 0 },
    alvo: null, codigo: "", erro: "", ocupado: "", remover: "", mostrarCodigo: false, origem: "" };
  if (op) Object.assign(nTvsUi, op);
  for (const fim of nPedidos.values()) fim(null);
  nPedidos.clear(); nPar = null;
  nPega = null; nDeve = false; nUltimo = null; nTelaAnt = "";
  nFolha = ""; nPag = ""; nRuim = ""; nOcupado = ""; nSub = "agora";
  nParaCam();
  nF = nFormularios(); nC = nCanaisVazios(); nR = { l: null, sev: 0, filtro: "", fora: false };
  nM.id = ""; nM.d = null; nRec = { e: 0 };
  st.chamado = null; st.ajAvisos = false;
}

// Este código abre a página oficial de login. Não substitui o controle atual,
// não usa o segredo do Companion e não guarda o endereço de uso único.
let nOutra = null;
const nContaTitulo = nLocal("Minha conta em outra TV", "My account on another TV", "Mi cuenta en otra TV");
const nContaSub = nLocal("Login Nuvio com os seis números da tela", "Nuvio sign-in with the six digits on screen", "Acceso Nuvio con los seis números de la pantalla");
function nVerContaTv() {
  const a = nOutra;
  const aviso = nLocal("Só use o código de uma TV que você conhece. Você vai confirmar o login na próxima página.",
    "Only use a code from a TV you trust. Confirm sign-in on the next page.",
    "Usa solo el código de una TV de confianza. Confirma el acceso en la página siguiente.");
  return { k: "conta-tv", esq: nCh(nContaTitulo, nLocal("Na outra TV, abra Conta Nuvio e digite aqui os seis números do login.",
    "Open Nuvio Account on the other TV and enter the six sign-in digits here.",
    "Abre Cuenta Nuvio en la otra TV y escribe aquí los seis números de acceso.")),
    html: nDigs("nContaCod", a.d, nContaSub, a.busca) + nBl(nLin("lock-key", aviso)) + nErro(a.erro) +
      nFim(nBot(a.busca ? T.confirmandoTitulo : T.continuar,
        nFaz("abrirConta") + (a.busca || a.d.length !== 6 ? " disabled" : ""), "pri", a.busca ? "circle-notch" : "arrow-square-out")) };
}
function nEnderecoConta(link) {
  if (typeof link !== "string" || link.length > 400) return "";
  try {
    const u = new URL(link);
    return u.href === link && u.protocol === "https:" && !u.username && !u.password &&
      !link.includes("#") && /^\?code=[0-9a-f]{32}$/i.test(u.search) ? link : "";
  } catch { return ""; }
}
async function nAbrirContaTv() {
  const a = nOutra, vez = nVezPag;
  if (!a || nPag !== "conta" || !nAtivo() || a.busca || !/^\d{6}$/.test(a.d)) return;
  a.busca = true; a.erro = ""; render();
  const ped = new AbortController();
  const prazo = setTimeout(() => ped.abort(), 12000);
  let r;
  try {
    r = await postApi("/v1/parear/abrir", { codigo: a.d }, ped.signal);
  } catch {} finally { clearTimeout(prazo); }
  if (a !== nOutra || vez !== nVezPag || nPag !== "conta" || !nAtivo() || nAba() !== "tv") return;
  a.busca = false;
  const link = r?.ok && nEnderecoConta(r.dados?.url);
  if (link) {
    nAbre("");
    location.assign(link);
    return;
  }
  if (r?.status === 404 || r?.status === 400) {
    a.d = "";
    a.erro = nLocal("Código não encontrado ou vencido. Confira os números na TV.", "Code not found or expired. Check the digits on TV.", "Código incorrecto o caducado. Comprueba los números en la TV.");
  } else if (r?.status === 429) a.erro = T.muitasTentativas;
  else if (r?.status === 503) a.erro = nLocal("O login por números está indisponível. Leia o QR da outra TV com a câmera do celular.", "Sign-in by code is unavailable. Scan the other TV’s QR with your phone camera.", "El acceso por código no está disponible. Escanea el QR de la otra TV con la cámara del teléfono.");
  else a.erro = nLocal("O servidor não respondeu. Os números continuam aqui.", "The server didn’t respond. Your digits are still here.", "El servidor no respondió. Los números siguen aquí.");
  render();
  if (!a.d) $("nContaCod")?.focus();
}
function nAbre(p) {
  nSairAio();
  nOutra = p === "conta" ? { d: "", erro: "", busca: false } : null;
  nPag = p; nRuim = ""; nOcupado = ""; nFolha = ""; nVezPag++;
  st.tab = "controle"; nSub = "tv";
  if (p !== "fonte") nF.fonte.senha = "";
  if (p === "aio") nPrepararAio(true);
  if (p !== "debrid") nF.debrid.chave = "";
  if (p !== "servidor") nF.srv.senha = "";
  if (p !== "chaves") nF.p2.valor = "";
  if (p === "canais" && !nMudou()) nLeCanais();
  if (p === "debrid") nLeDebrid();
  if (p === "registro") { nR.l = null; nR.fora = false; nLeRegistro(); }
  if (p === "recibo") nRec = { e: 0 };
  if (p === "trilha") nLeTrilha();
  render();
}
const nPagina = (e) => (!nPag ? null : nPag === "conta" && nOutra ? nVerContaTv() : nPag === "trilha" ? nVerTrilha(e) : !nChave() ? null
  : { digitar: nVerCampo, canais: nVerCanais, fonte: nVerFonte, aio: nVerAio, debrid: nVerDebrid, servidor: nVerServidor, chaves: nVerP2, registro: nVerRegistro, recibo: nVerRecibo }[nPag]?.(e));
// A TV chamou por um texto: volta ao controle, onde o campo aberto aparece. Nao apaga o que ja foi escrito.
function nLargaPagina() {
  nSairAio();
  nOutra = null; nPag = ""; nFolha = ""; nRuim = ""; st.tab = "controle"; nSub = "agora";
}
// Linhas da aba TV; uma TV antiga nao tem a chave e recebe so o convite a atualizar.
function nMenuTv() {
  const quad = (icone, rot, p) => '<button class="quad" ' + nFaz("pag", p) + '>' + ph(icone) + esc(rot) + '</button>';
  if (!nAtivo()) return "";
  if (st.snap.tvOnline === 0 || st.wsStatus !== "online")
    return nTotalAio() ? nBl(nLin("stack", N.aio, nResumoAio() + " · " + nLocal("TV offline", "TV offline", "TV sin conexión"))) : "";
  if (!nChave()) return nBl(nLin("television-simple", N.antiga, N.antigaSub));
  return '<div class="lado">' + quad("keyboard", N.digitar, "digitar") + quad("list-dashes", N.canais, "canais") + quad("music-notes", N.trilha, "trilha") + '</div>' +
    nBl(nLin("broadcast", N.fonte, N.fonteSub, nFaz("pag", "fonte")), nLin("stack", N.aio, nResumoAio(), nFaz("pag", "aio")),
      nLin("lock-key", N.debrid, N.debridSub, nFaz("pag", "debrid")), nLin("plugs-connected", N.srv, N.srvSub, nFaz("pag", "servidor")),
      nLin("squares-four", N.p2, N.p2Sub, nFaz("pag", "chaves")),
      nLin("lock-key", nContaTitulo, nContaSub, nFaz("pag", "conta")));
}

// ---- Minhas TVs --------------------------------------------------------------
const nTemContaTvs = () => !!nConta || (!nOcultarConta && nAtivo() && Array.isArray(st.recursos) && st.recursos.includes("tvs_conta_v1"));
const nChaveContaTvs = () => nConta ? "conta|" + nConta.chave : st.cred ? st.cred.tvId + "|" + st.cred.celId : "";
function nPrepararTvs() {
  if (!nTemContaTvs() || nTvsUi.remocaoConta) return;
  const c = nTvsUi.conta;
  if (c.carregando && c.chave === nChaveContaTvs()) return;
  if (c.chave !== nChaveContaTvs()) { nCarregaTvsConta(false, false); return; }
  if (c.em && Date.now() - c.em >= 30000 && (!c.erro || nConta)) nCarregaTvsConta(true, false);
}
async function nCarregaTvsConta(forcar = false, pintar = true) {
  if (!nTemContaTvs()) return;
  const chave = nChaveContaTvs(), c = nTvsUi.conta;
  if (c.chave === chave && (c.carregando || (!forcar && c.lista))) return;
  const mesmaConta = c.chave === chave;
  const pedido = { chave, lista: mesmaConta ? c.lista : null, carregando: true, erro: "", sub: "", em: mesmaConta ? c.em : 0 };
  nTvsUi.conta = pedido;
  if (pintar) render();
  let res;
  try { res = await listarTvsConta(); }
  catch { res = { ok: false, status: 0, tvs: [] }; }
  if (nTvsUi.conta !== pedido || nChaveContaTvs() !== chave) return;
  if (res.ok) {
    pedido.lista = res.tvs; pedido.em = Date.now();
  }
  else if (res.status === 401 || res.status === 403) {
    pedido.lista = null; pedido.erro = N.contaSemAcesso; pedido.sub = nConta ? A.renovar : N.contaSemAcessoSub;
    pedido.icone = "lock-key"; pedido.em = Date.now();
  }
  else if (res.status === 429) { pedido.erro = T.muitasTentativas; pedido.sub = ""; pedido.icone = "circle-notch"; pedido.em = Date.now(); }
  else { pedido.erro = N.contaErro; pedido.sub = N.contaErroSub; pedido.icone = "wifi-slash"; pedido.em = Date.now(); }
  pedido.carregando = false;
  if (nConta && res.status !== 401 && res.status !== 403 && (res.ok || nConta.expira >= Date.now() + 60000))
    nLerPerfisConta(nConta, pedido, forcar && pintar);
  render();
}
function nStatusTvAtual() {
  const online = nAtivo() && st.wsStatus === "online" && st.snap?.tvOnline !== 0;
  const info = statusCabecalho();
  if (online) return { online: true, cls: "ok", rotulo: N.tvAtiva, detalhe: [info.txt, N.controlandoAgora].filter(Boolean).join(" · ") };
  let detalhe = info.txt || T.statusReconectando;
  if (!st.snap) detalhe = T.statusReconectando;
  else if (st.wsStatus === "substituido") detalhe = T.statusOutraAba;
  else if (st.snap.status === "restrito" || st.snap.status === "pausado_perfil") detalhe = T.statusPausado;
  else if (st.snap.tvOnline === 0) detalhe = T.tvDesconectadaTitulo;
  return { online: false, cls: info.cls === "warn" ? "warn" : "", rotulo: N.tvAtiva, detalhe };
}
function nTvsLocaisHtml() {
  const tvs = listarTvsLocais().sort((a, b) => (b.ativa ? 1 : 0) - (a.ativa ? 1 : 0));
  const linhas = tvs.map((t) => {
    const nome = t.nomeTv || T.tvPadrao;
    if (t.ativa) {
      const status = nStatusTvAtual();
      const perfil = nAtivo() ? st.snap?.perfilNome : "";
      const detalhe = status.detalhe + (perfil ? " · " + fmt(N.perfilTv, { n: perfil }) : "");
      return '<div class="li nTvAtiva">' + ph("television-simple") +
        '<div><b>' + esc(nome) + '</b><small id="nTvStatusAtual">' + esc(detalhe) + '</small></div>' +
        '<span class="nTag ' + status.cls + '" id="nTvStatusTag">' + esc(status.rotulo) + '</span></div>';
    }
    const detalhe = N.salvaNesteCelular + (t.perfilNome ? " · " + fmt(N.perfilTv, { n: t.perfilNome }) : "");
    return '<div class="li">' + ph("television-simple") +
      '<button class="nTvEscolher" ' + nFaz("usarTv", t.tvId) + '><div><b>' + esc(nome) + '</b><small>' + esc(detalhe) + '</small></div></button>' +
      '<button class="r pq nTira" ' + nFaz("removerTv", t.tvId) + ' aria-label="' + esc(fmt(N.removerTv, { n: nome })) + '">' + ph("sign-out") + '</button></div>';
  });
  return nBl(...linhas);
}
function nNomeTvConta(tv) {
  const nome = tv.nomeTv || T.tvPadrao;
  const iguais = (nTvsUi.conta.lista || []).filter(t => (t.nomeTv || T.tvPadrao) === nome);
  return iguais.length > 1 ? nome + " " + (1 + iguais.findIndex(t => t.tvId === tv.tvId)) : nome;
}
function nDataTvConta(tv) {
  const d = new Date(tv.atualizado * 1000);
  if (!tv.atualizado || !Number.isFinite(d.getTime())) return "";
  return d.toLocaleString(document.documentElement.lang || "pt", {
    year:"numeric", month:"2-digit", day:"2-digit", hour:"2-digit", minute:"2-digit"
  });
}
function nTvContaItem(tv, locais) {
  const nome = nNomeTvConta(tv), local = locais.has(tv.tvId);
  const atual = local && tv.tvId === st.cred?.tvId;
  const base = local ? (atual ? nStatusTvAtual().detalhe : N.salvaNesteCelular)
    : !tv.podeVincular ? (tv.inf ? N.perfilInfantilTv : N.indisponivelVincular)
    : tv.pareamentoAberto ? N.pareamentoAberto : N.abrirPareamento;
  const detalhe = base + (tv.perfilNome ? " · " + fmt(N.perfilTv, { n: tv.perfilNome }) : "");
  if (!local && nConta && tv.atualizado) {
    const rotulo = tv.pareamentoAberto ? N.vincular : N.comoVincular;
    const info = [tv.perfilNome && fmt(N.perfilTv, { n: tv.perfilNome }), nDataTvConta(tv)].filter(Boolean).join(" · ");
    const corpo = '<div><b>' + esc(nome) + '</b><small>' + esc(info) + '</small><small>' +
      esc(tv.podeVincular ? rotulo : base) + '</small></div>';
    const item = tv.podeVincular ? '<button class="nTvEscolher" ' +
      nFaz(tv.pareamentoAberto ? "vincularTv" : "abrirVincularTv", tv.tvId) + '>' + corpo + ph("caret-right") + '</button>' : corpo;
    const remover = nLocal("Remover da lista", "Remove from list", "Quitar de la lista") + " · " + nome + " · " + info;
    return '<div class="li">' + ph("television-simple") + item +
      '<button class="r pq nTira" ' + nFaz("removerTvConta", tv.tvId) + ' aria-label="' + esc(remover) + '" title="' +
      esc(remover) + '">' + ph("x") + '</button></div>';
  }
  let acao = "";
  if (local && tv.tvId === st.cred?.tvId) {
    const status = nStatusTvAtual();
    acao = '<span class="nTag ' + status.cls + '">' + esc(status.rotulo) + '</span>';
  } else if (local) acao = '<span class="nTag">' + esc(N.salva) + '</span>';
  else if (tv.podeVincular) {
    const rotulo = tv.pareamentoAberto ? N.vincular : N.comoVincular;
    acao = '<button class="c nMini" ' + nFaz(tv.pareamentoAberto ? "vincularTv" : "abrirVincularTv", tv.tvId) +
      ' aria-label="' + esc(rotulo + ": " + nome) + '">' + esc(rotulo) + '</button>';
  }
  return '<div class="li">' + ph("television-simple") + '<div><b>' + esc(nome) + '</b><small>' +
    esc(detalhe) + '</small></div>' + acao + '</div>';
}
function nTvsContaHtml(naFolha) {
  if (!nTemContaTvs()) return "";
  const c = nTvsUi.conta, locais = new Set(listarTvsLocais().map((x) => x.tvId));
  const acao = '<button class="r pq nAtualiza" ' + nFaz("recarregarTvs") + (c.carregando ? " disabled" : "") +
    ' aria-label="' + esc(N.atualizarTvs) + '">' + ph("arrow-clockwise", 0, c.carregando ? "gira" : "") + '</button>';
  if (!c.lista && !c.erro) {
    return nSecao(N.naSuaConta, "", nBl('<div class="li" role="status">' + ph("circle-notch", 0, "gira") +
      '<div><b>' + esc(N.contaCarregando) + '</b></div></div>'), acao);
  }
  if (c.erro && (!c.lista || nConta)) {
    return nSecao(N.naSuaConta, "", nBl(
      '<div class="li" role="alert">' + ph(c.icone || "wifi-slash") + '<div><b>' + esc(c.erro) + '</b>' +
        (c.sub ? '<small>' + esc(c.sub) + '</small>' : "") + '</div></div>',
      nLin("arrow-clockwise", N.tentarNovamente, "", nFaz("recarregarTvs"))), acao);
  }
  const disponiveis = (c.lista || []).filter((tv) => !locais.has(tv.tvId));
  const lista = naFolha ? (c.lista || []) : disponiveis;
  if (!lista.length) {
    const msg = !naFolha && c.lista?.length ? N.contaTudo : N.contaVazia;
    return nSecao(N.naSuaConta, naFolha && c.lista?.length ? N.contaMesma : "",
      nBl(nLin(msg === N.contaVazia ? "television-simple" : "check-circle", msg)), acao);
  }
  const n = disponiveis.length;
  const contagem = naFolha ? N.contaMesma : n === 1 ? N.umaTvDisponivel : fmt(N.tvsDisponiveis, { n });
  return nSecao(N.naSuaConta, contagem, nBl(...lista.map((tv) => nTvContaItem(tv, locais))), acao);
}
function nAbrirAdicionarTv() {
  nTvsUi.alvo = null; nTvsUi.codigo = ""; nTvsUi.erro = ""; nTvsUi.mostrarCodigo = false;
  nTvsUi.origem = "folha";
  nFolha = "tvs-add";
  nCarregaTvsConta(true, false);
  render();
}
function nVerTvsAdicionar() {
  if (nTvsUi.alvo) return nVerVincularTv();
  const temConta = nTemContaTvs();
  return nFolhaHtml("tvs-add", N.adicionarTitulo, nVoltaTopo(nFaz("fecha")) +
    '<div class="ch"><h2>' + esc(N.adicionarTitulo) + '</h2><p>' + esc(temConta ? N.adicionarSub : N.adicionarSubSemConta) + '</p></div>' +
    nTvsContaHtml(true) +
    (temConta ? '<div class="nDivisor"><span>' + esc(N.ouCodigo) + '</span></div>' : "") +
    nBot(N.lerQr, nFaz("qr"), "pri", "qr-code") +
    nBot(N.digitarCodigo, nFaz("qrManual"), "", "keyboard") +
    nBl(nLin("lock-key", N.segurancaTv)));
}
function nPrepararVincularTv(tvId, jaAberto) {
  const tv = nTvsUi.conta.lista?.find((x) => x.tvId === tvId);
  if (!tv) return;
  nTvsUi.origem = nFolha === "tvs-add" ? "folha" : "aba";
  nTvsUi.alvo = tv; nTvsUi.codigo = ""; nTvsUi.erro = "";
  nTvsUi.mostrarCodigo = !!jaAberto || !!tv.pareamentoAberto;
  nFolha = "tvs-add";
  render();
  if (nTvsUi.mostrarCodigo) $("nTvCod")?.focus();
}
function nVerVincularTv() {
  const tv = nTvsUi.alvo, nome = tv.nomeTv || T.tvPadrao;
  if (!nTvsUi.mostrarCodigo) {
    return nFolhaHtml("tvs-add", N.adicionarTitulo, nVoltaTopo(nFaz("voltarAdicionar")) +
      '<div class="ch"><h2>' + esc(N.abrirNaTvTitulo) + '</h2><p>' + esc(fmt(N.abrirNaTvSub, { n: nome })) + '</p></div>' +
      nBl(nLin("television-simple", nome, N.abrirPareamento)) +
      nFim(nBot(N.jaAbri, nFaz("mostrarCodigoTv"), "pri", "keyboard"), nBot(N.voltar, nFaz("voltarAdicionar"))));
  }
  const ocupado = nTvsUi.ocupado === "vincular";
  return nFolhaHtml("tvs-add", N.adicionarTitulo, nVoltaTopo(nFaz("voltarAdicionar")) +
    '<div class="ch"><h2>' + esc(fmt(N.vincularTitulo, { n: nome })) + '</h2><p>' +
    esc(tv.pareamentoAberto ? N.vincularCodigoSubAberto : N.vincularCodigoSub) + '</p></div>' +
    nDigs("nTvCod", nTvsUi.codigo, T.codLabel, ocupado) + nErro(nTvsUi.erro) +
    nFim(nBot(ocupado ? N.vinculando : N.vincularAgora, nFaz("vincularTvCodigo") +
      (ocupado || nTvsUi.codigo.length !== 6 ? " disabled" : ""), "pri", ocupado ? "circle-notch" : "television-simple"),
      nBot(N.voltar, nFaz("voltarAdicionar"))));
}
function nVincularEspera() {
  const nome = nTvsUi.alvo?.nomeTv || T.tvPadrao;
  const espera = nGuarda("vincular-tv", "television-simple", N.vinculandoTitulo, fmt(N.vinculandoSub, { n: nome }),
    '<div class="meio" role="status">' + ph("circle-notch", 0, "gira") + '</div>' + nBl(nLin("television-simple", N.vinculandoDica)) +
    nFim(nBot(T.cancelar, nFaz("cancelarVincular"), "", "x")));
  espera.semAbas = true;
  return espera;
}
// Cada tentativa tem um numero: a resposta atrasada de uma cancelada nao mexe na nova.
let nVezVinculo = 0;
function nCancelarVincularTv() {
  if (nTvsUi.ocupado !== "vincular") return;
  nVezVinculo++;
  pedidoPar++;
  st.pareando = false;
  if (restaurarTvAnterior()) retomarTv();
  nTvsUi.ocupado = ""; nTvsUi.alvo = null; nTvsUi.codigo = ""; nTvsUi.erro = ""; nTvsUi.origem = "";
  nFolha = ""; st.tab = "controle"; nSub = "tv";
  render();
}
async function nVincularTvCodigo() {
  const tv = nTvsUi.alvo;
  if (!tv || nTvsUi.ocupado || nTvsUi.codigo.length !== 6) return;
  const origem = st.cred?.tvId || "", contaAnterior = nTvsUi.conta, recursosAnteriores = st.recursos;
  const vez = ++nVezVinculo;
  nTvsUi.ocupado = "vincular"; nTvsUi.erro = ""; st.tab = "controle"; nSub = "tv"; nFolha = ""; render();
  const res = await vincularTvConta(tv.tvId, nTvsUi.codigo);
  if (vez !== nVezVinculo) return;
  if (nTvsUi.alvo !== tv) { if (nTvsUi.ocupado === "vincular") nTvsUi.ocupado = ""; return; }
  if (!res.ok && res.status === 0 && (st.cred?.tvId || "") !== origem) {
    nTvsUi.ocupado = ""; nTvsUi.alvo = null; nTvsUi.codigo = ""; nTvsUi.erro = "";
    render();
    return;
  }
  nTvsUi.ocupado = "";
  st.tab = "controle"; nSub = "tv";
  if (res.ok) { nFolha = ""; nTvsUi.alvo = null; nTvsUi.codigo = ""; nTvsUi.origem = ""; render(); return; }
  // A tentativa nao troca a sessao ativa quando falha. Restaura a lista e os
  // recursos que ja estavam na tela para a pessoa corrigir o codigo sem recarregar.
  if ((st.cred?.tvId || "") === origem) { nTvsUi.conta = contaAnterior; st.recursos = recursosAnteriores; }
  nTvsUi.erro = res.status === 404 ? N.codigoInvalido : res.status === 409 ? N.tvIndisponivel
    : res.status === 403 ? N.contaSemAcesso : res.status === 429 ? T.muitasTentativas : N.erroVincular;
  nTvsUi.mostrarCodigo = true; nFolha = "tvs-add";
  render();
}
function nUsarTv(tvId) {
  if (!tvId || tvId === st.cred?.tvId) return;
  if (!ativarTv(tvId)) { dizer(N.tvIndisponivel); return; }
  nSub = "tv"; st.tab = "controle";
  nFolha = "";
  render();
}
function nAbrirRemoverTvConta(tvId) {
  const c = nTvsUi.conta, tv = c.lista?.find(t => t.tvId === tvId);
  if (!nConta || c.chave !== nChaveContaTvs() || !tv?.atualizado || estadoTvs.vinculos[tvId] || nTvsUi.remocaoConta) return;
  nTvsUi.remocaoConta = { tv, chave: c.chave, nome: nNomeTvConta(tv), volta: nFolha, erro: "", enviando: false };
  nFolha = "tv-remover-conta"; render();
}
function nVerRemoverTvConta() {
  const p = nTvsUi.remocaoConta;
  if (!p || !nConta || p.chave !== nChaveContaTvs()) return "";
  const titulo = nLocal("Remover da lista da conta?", "Remove from your account list?", "¿Quitar de la lista de tu cuenta?");
  const sub = nLocal("Os celulares já vinculados continuam funcionando. Para a TV voltar à lista, abra Conectar celular nela.",
    "Paired phones will keep working. To list this TV again, open Connect phone on it.",
    "Los teléfonos vinculados seguirán funcionando. Para volver a mostrar esta TV, abre Conectar teléfono en ella.");
  const detalhe = [p.tv.perfilNome, nLocal("Última atualização", "Last update", "Última actualización") + " · " + nDataTvConta(p.tv)].filter(Boolean).join(" · ");
  const confirmar = nLocal("Remover da lista", "Remove from list", "Quitar de la lista");
  return nFolhaHtml("tv-remover-conta", titulo,
    '<div class="ch"><h2>' + esc(titulo) + '</h2><p>' + esc(sub) + '</p></div>' +
    nBl(nLin("television-simple", p.nome, detalhe)) + nErro(p.erro) +
    nFim(nBot(confirmar, nFaz("removerTvContaConfirmar") + (p.enviando ? " disabled" : ""), "per", p.enviando ? "circle-notch" : "x"),
      nBot(T.cancelar, nFaz("fecha") + (p.enviando ? " disabled" : ""))));
}
async function nConfirmarRemoverTvConta() {
  const p = nTvsUi.remocaoConta;
  if (!p || p.enviando || nFolha !== "tv-remover-conta" || !nConta || p.chave !== nChaveContaTvs()) return;
  const { tvId, atualizado } = p.tv;
  const mudou = nLocal("A lista mudou. Confira a TV antes de remover.", "The list changed. Check the TV before removing it.",
    "La lista cambió. Revisa la TV antes de quitarla.");
  const atualizar = () => { nFecha(); dizer(mudou); nCarregaTvsConta(true); };
  if (estadoTvs.vinculos[tvId] || !nTvsUi.conta.lista?.some(t => t.tvId === tvId && t.atualizado === atualizado)) return atualizar();
  p.enviando = true; p.erro = ""; render();
  let r;
  try { r = await nApiTvsConta(nConta, "remover", { tvId, atualizado }); } catch {}
  if (p !== nTvsUi.remocaoConta || p.chave !== nChaveContaTvs()) return;
  p.enviando = false;
  if (r?.status === 409) return atualizar();
  if (!r?.ok || r.dados?.ok !== 1) {
    p.erro = r?.status === 429 ? T.muitasTentativas :
      nLocal("Não foi possível remover. Tente de novo.", "Could not remove. Try again.", "No se pudo quitar. Inténtalo de nuevo.");
    render(); return;
  }
  const c = nTvsUi.conta;
  // Invalida leituras iniciadas antes da remocao, inclusive em outra folha.
  nTvsUi.conta = { ...c, lista: c.lista?.filter(t => t.tvId !== tvId) || [], em: Date.now(), carregando: false };
  nFecha();
  dizer(nLocal("TV removida da lista", "TV removed from list", "TV eliminada de la lista"));
}
function nAbrirRemoverTv(tvId) {
  if (!estadoTvs.vinculos[tvId]) return;
  nTvsUi.remover = tvId;
  nFolha = "sair";
  render();
}
function nVerRemoverTv() {
  const c = estadoTvs.vinculos[nTvsUi.remover];
  if (!c) return "";
  const nome = c.nomeTv || T.tvPadrao;
  const tvs = listarTvsLocais(), uma = tvs.length <= 1, ativa = st.cred?.tvId === nTvsUi.remover;
  const fallback = tvs.find((t) => t.tvId !== nTvsUi.remover);
  const sub = uma ? N.removerUnicaSub : ativa && fallback
    ? fmt(N.removerAtivaSub, { n: nome, f: fallback.nomeTv || T.tvPadrao })
    : fmt(N.removerSub, { n: nome });
  return nFolhaHtml("sair", N.removerConfirm, nVoltaTopo(nFaz("fecha")) +
    '<div class="ch"><h2>' + esc(fmt(N.removerTitulo, { n: nome })) + '</h2><p>' +
    esc(sub) + '</p></div>' +
    nBl(nLin("television-simple", nome, uma ? N.removerUnicaDetalhe : N.removerSoEsta)) +
    nFim(nBot(N.removerConfirm, nFaz("removerTvConfirmar"), "per", "sign-out"), nBot(N.voltar, nFaz("fecha"))));
}
function nConfirmarRemoverTv() {
  const tvId = nTvsUi.remover, c = estadoTvs.vinculos[tvId];
  if (!c) { nFolha = ""; nTvsUi.remover = ""; render(); return; }
  const nome = c.nomeTv || T.tvPadrao, ativa = st.cred?.tvId === tvId;
  const tinhaOutra = listarTvsLocais().length > 1;
  nFolha = ""; nTvsUi.remover = "";
  if (ativa) {
    sairDaTv();
    st.tab = "controle"; nSub = "tv";
    render();
    dizer(fmt(tinhaOutra ? N.tvRemovida : N.tvRemovidaUltima, { n: nome }));
    return;
  }
  removerVinculoLocal(tvId);
  atualizarCachePush({ remover: tvId });
  if (!credenciaisPushLocais().length) cancelarAssinaturaPushLocal();
  encerrarVinculo(c).catch(() => {});
  dizer(fmt(N.tvRemovida, { n: nome }));
  render();
}
const nMenuSuporte = () => (nAtivo() && nChave() && st.snap.tvOnline !== 0 ? nLin("terminal-window", N.registro, N.registroSub, nFaz("pag", "registro")) + nLin("receipt", N.recibo, N.reciboSub, nFaz("pag", "recibo")) : "");

// ---- Digitar --------------------------------------------------------------------
function nVerCampo(e) {
  const c = nF.campo, id = Number(e.campoId) || 0;
  if (c.id !== id) Object.assign(c, { id, texto: "", ver: "" });
  if (!id) return { k: "digitar-fora", esq: nCh(N.semCampo, N.semCampoSub), html: "" };
  const tam = Math.max(1, Math.min(2000, Number(e.campoMax) || 500)), comum = ' data-nf="campo.texto" id="nTexto" maxlength="' + tam + '" autocomplete="off" autocapitalize="none" autocorrect="off" spellcheck="false" aria-label="' + esc(e.campoTitulo || N.digitar) + '" placeholder="' + esc(e.campoDica || N.escreva) + '"';
  const senha = e.campoSenha && !c.ver;
  return { k: "digitar", tv: nTvLisa("campo", '<small>' + esc(e.campoTitulo || N.digitar) + '</small><div class="tvcampo" id="nEcoCampo">' + esc(nEcoCampo()) + '</div>', false),
    esq: nCh(e.campoTitulo || N.digitar, N.campoSub), html: '<div class="area nEscreve">' +
      (senha ? '<input type="password"' + comum + ' value="' + esc(c.texto) + '">' : '<textarea' + comum + '>' + esc(c.texto) + '</textarea>') +
      '<div class="chips">' + nChip(N.colar, nFaz("colar")) + nChip(N.limpar, nFaz("limpar")) + (e.campoSenha ? nChip(c.ver ? N.esconder : N.mostrar, nFaz("ver")) : "") + '</div></div>' + nErro(nRuim) +
      nFim(nPri(N.enviarTv, N.enviarTv, nFaz("campo"), "paper-plane-right")) };
}
function nEcoCampo() { const t = nF.campo.texto; return nEstado().campoSenha ? "•".repeat(Math.min(24, t.length)) : t.slice(-60); }
async function nMandaCampo() {
  const c = nF.campo, id = c.id, vez = nVezPag;
  if (nOcupado || !c.texto) { $("nTexto")?.focus(); return; }
  nOcupado = "campo"; nRuim = ""; render();
  const r = await nPedir("campo", { id, texto: c.texto.replace(/[\r\n]+/g, " "), pronto: 1 });
  if (vez !== nVezPag || c !== nF.campo || c.id !== id) return;
  nOcupado = "";
  if (r && r.ok) { c.texto = ""; c.ver = ""; if (nPag === "digitar") nPag = ""; dizer(N.enviado); }
  else if (r) nRuim = N.campoFoi;
  render();
}

// ---- Canais ---------------------------------------------------------------------
// A TV guarda ordem propria para 64 canais: a posicao so se escolhe entre os primeiros.
const N_ORDEM = 60;
const nIgual = (c) => { const b = nC.base.get(c.id); return b && b.nome === c.nome && b.oculto === c.oculto; };
const nMudou = () => (nC.l ? nC.l.filter((c) => !nIgual(c)).length : 0) + (nC.ordem ? 1 : 0);
async function nLeCanais() {
  const vez = nVezPag;
  nC.l = null; nC.ordem = 0; nC.base = new Map(); nC.ate = N_ORDEM; nC.filtro = "";
  const l = [], vistos = new Set();
  for (;;) {
    const r = await nPedir("canais", { de: l.length });
    if (vez !== nVezPag) return;
    if (!r || !r.ok) { nRuim = N.semResp; render(); return; }
    for (const x of r.c || []) l.push({ id: String(x[0]), nome: String(x[1]), oculto: x[2] ? 1 : 0, num: x[3] });
    if (!(r.c || []).length || l.length >= r.n || l.length > 5000) break;
  }
  nC.l = l.filter((c) => !vistos.has(c.id) && vistos.add(c.id));
  nC.base = new Map(nC.l.map((c) => [c.id, { nome: c.nome, oculto: c.oculto }]));
  render();
}
const nAcha = (t) => String(t).normalize("NFD").replace(/[\u0300-\u036f]/g, "").toLowerCase();
function nVerCanais() {
  if (!nC.l) return { k: "canais-lendo", esq: nCh(N.canais, nRuim ? "" : N.lendo), html: (nRuim ? nErro(nRuim) + nBot(N.deNovo, nFaz("pag", "canais"), "pri", "arrow-clockwise") : '<div class="meio">' + ph("circle-notch", 0, "gira") + '</div>') };
  if (!nC.l.length) return { k: "canais-vazio", esq: nCh(N.semCanais, N.semCanaisSub), html: nFim(nBot(N.fonte, nFaz("pag", "fonte"), "pri", "broadcast")) };
  const q = nAcha(nC.filtro.trim()), l = q ? nC.l.filter((c) => nAcha(c.nome).includes(q) || String(c.num) === q) : nC.l, n = nMudou();
  return { k: "canais", esq: nCh(N.canais, N.canaisSub), html:
    '<div class="busca" style="height:48px">' + ph("magnifying-glass") + '<input id="nFiltroC" type="search" autocomplete="off" aria-label="' + esc(N.filtrar) + '" placeholder="' + esc(N.filtrar) + '" value="' + esc(nC.filtro) + '"></div>' +
    (l.length ? '<div class="bl" id="nCanais">' + l.slice(0, nC.ate).map((c, i) => '<div class="li canal ' + (c.oculto ? "oculto" : "") + '" id="cn-' + esc(c.id) + '" data-c="' + esc(c.id) + '">' +
      (!q && i < N_ORDEM ? '<button type="button" class="alca" aria-label="' + esc(fmt(N.mover, { n: c.nome })) + '">' + ph("dots-six-vertical") + '</button>' : "") +
      '<button class="nome" ' + nFaz("editar", c.id) + '><b>' + esc(c.nome) + '</b><small>' + esc(c.oculto ? N.oculto : fmt(N.canalN, { n: c.num })) + '</small></button>' +
      nTecla(c.oculto ? "eye-slash" : "eye", (c.oculto ? N.mostrarC : N.ocultar) + ": " + c.nome, nFaz("olho", c.id) + ' aria-pressed="' + !!c.oculto + '"', "pq") + '</div>').join("") + '</div>' : '<small>' + esc(N.nenhum) + '</small>') +
    (l.length > nC.ate ? nBot(N.mais, nFaz("mais")) : "") + nErro(nRuim) +
    '<div class="fim nPreso">' + (n ? '<div class="lado">' + nBot(N.descartar, nFaz("descartar")) + nPri(n === 1 ? N.mudar1 : fmt(N.mudarN, { n }), N.enviarTv, nFaz("canais"), "check") + '</div>' : "") + '</div>' };
}
function nLeva(id, para) {
  const de = nC.l.findIndex((c) => c.id === id);
  para = Math.max(0, Math.min(N_ORDEM - 1, nC.l.length - 1, para));
  if (de < 0 || de === para) return;
  nC.l.splice(para, 0, nC.l.splice(de, 1)[0]);
  nC.ordem = Math.min(N_ORDEM, Math.max(nC.ordem, para + 1, de + 1));
}
async function nMandaCanais() {
  if (nOcupado) return;
  const vez = nVezPag;
  nOcupado = "canais"; nRuim = ""; render();
  const muda = nC.l.filter((c) => !nIgual(c)).map((c) => ({ id: c.id, nome: c.nome, oculto: c.oculto })), lotes = [];
  let lote = [], tam = 0;
  for (const m of muda) {
    const t = new TextEncoder().encode(JSON.stringify(m)).length + 1;
    if (lote.length && tam + t > 4600) { lotes.push({ edits: lote }); lote = []; tam = 0; }
    lote.push(m); tam += t;
  }
  if (lote.length) lotes.push({ edits: lote });
  if (nC.ordem) {
    const ordem = []; tam = 0;
    for (const c of nC.l.slice(0, nC.ordem)) { tam += new TextEncoder().encode(c.id).length + 3; if (tam > 5200) break; ordem.push(c.id); }
    lotes.push({ ordem });
  }
  let certo = true;
  for (const x of lotes) {
    const r = await nPedir("canais_mudar", x);
    if (vez !== nVezPag) return;
    if (!r || !r.ok) { certo = false; if (r) nRuim = N.guiaErro; break; }
  }
  nOcupado = "";
  if (certo) { nC.base = new Map(nC.l.map((c) => [c.id, { nome: c.nome, oculto: c.oculto }])); nC.ordem = 0; dizer(N.guiaOk); }
  render();
}

// ---- Fonte de TV ao vivo ----------------------------------------------------------
function nVerFonte() {
  const t = nF.fonte.tipo, m3u = t === "2", stk = t === "3";
  const cls = "segm tres" + (m3u ? " p2" : stk ? " p3" : "");
  const campos = m3u
    ? nInp("fonte.a", N.urlLista, "url", 'placeholder="http://"') + nInp("fonte.b", N.epg, "url")
    : stk
    ? nInp("fonte.a", N.portal, "url", 'placeholder="portal.exemplo.tv:8080/c/"') + nInp("fonte.b", N.mac, "text", 'placeholder="00:1a:79:xx:xx:xx" maxlength="17"')
    : nInp("fonte.a", N.servidor, "url", 'placeholder="http://"') + nInp("fonte.b", N.usuario) + nInp("fonte.senha", N.senha, "password");
  return { k: "fonte", esq: nCh(N.fonteTit, N.fonteDet), html:
    '<div class="' + cls + '"><i></i><button class="' + (!m3u && !stk ? "on" : "") + '" ' + nFaz("tipo", 1) + ' aria-pressed="' + (!m3u && !stk) + '">Xtream</button><button class="' + (m3u ? "on" : "") + '" ' + nFaz("tipo", 2) + ' aria-pressed="' + m3u + '">' + esc(N.lista) + '</button><button class="' + (stk ? "on" : "") + '" ' + nFaz("tipo", 3) + ' aria-pressed="' + stk + '">' + esc(N.stalker) + '</button></div>' +
    '<div class="campos">' + campos + nInp("fonte.nome", N.nome, "text", 'maxlength="40"') + '</div>' + nErro(nRuim) +
    nFim(nPri(N.conectar, N.testando, nFaz("fonte"), "plugs-connected")) };
}
async function nMandaFonte() {
  const f = nF.fonte, m3u = f.tipo === "2", stk = f.tipo === "3", vez = nVezPag, url = (u) => { u = u.trim(); return u && !/^https?:\/\//i.test(u) ? "http://" + u : u; };
  if (nOcupado) return;
  if (!f.a.trim() || (stk && f.b.trim().length !== 17) || (!m3u && !stk && (!f.b.trim() || !f.senha))) { nRuim = N.falta; render(); return; }
  nOcupado = "fonte"; nRuim = ""; render();
  const tipoNum = stk ? 3 : m3u ? 2 : 1;
  const r = await nPedir("fonte", { tipo: tipoNum, nome: f.nome.trim(), a: stk ? f.a.trim().replace(/^https?:\/\//i, "") : url(f.a), b: m3u ? url(f.b) : f.b.trim(), senha: m3u || stk ? "" : f.senha });
  let fim = "";
  if (r && !r.ok) fim = N.fonteRuim;
  if (r && r.ok && stk) {
    Object.assign(f, { nome: "", a: "", b: "", senha: "" });
    dizer(N.stalkerOk);
    if (vez === nVezPag) { nOcupado = ""; nC.l = null; nC.ordem = 0; nAbre("canais"); }
    return;
  }
  if (r && r.ok) {
    for (let i = 0; i < 25 && !fim && vez === nVezPag; i++) {
      await nEspera(1500);
      if (vez !== nVezPag) return;
      const e = await nPedir("fonte_estado", { id: r.id, tipo: tipoNum }, true);
      if (vez !== nVezPag) return;
      if (e && e.total > 0) {
        Object.assign(f, { nome: "", a: "", b: "", senha: "" });
        dizer(fmt(N.fonteOk, { n: e.total }));
        if (vez === nVezPag) { nOcupado = ""; nC.l = null; nC.ordem = 0; nAbre("canais"); }
        return;
      }
      if (e && e.falha > 0) fim = (e.falha === 4 ? fmt(N.f4, { n: e.http }) : N["f" + e.falha] || N.f1) + " " + N.fonteSalva;
    }
    fim ||= N.fonteDemora;
  }
  if (vez !== nVezPag) return;
  nOcupado = ""; nRuim = fim; render();
}

// ---- Servicos de Debrid -----------------------------------------------------------
const nDebProvs = [["realdebrid", "Real-Debrid", "real-debrid.com/apitoken"], ["torbox", "TorBox", "torbox.app/settings"], ["premiumize", "Premiumize", "premiumize.me/account"], ["alldebrid", "AllDebrid", "alldebrid.com/apikeys"]];
async function nLeDebrid() {
  const vez = nVezPag;
  const r = await nPedir("debrid_lista", {}, true);
  if (vez !== nVezPag) return;
  if (r && r.ok && Array.isArray(r.l)) { nF.debrid.lista = r.l; render(); }
}
function nVerDebrid() {
  const d = nF.debrid, mapa = new Map((d.lista || []).map((x) => [x.id, x]));
  const atual = nDebProvs.find((p) => p[0] === d.serv) || nDebProvs[0];
  const linhas = nDebProvs.map(([id, nome]) => {
    const it = mapa.get(id), sub = it && it.orig > 0 ? N.debridAtivo + (it.m ? " · " + it.m : "") : N.debridVazio;
    return nLin("lock-key", nome, sub, nFaz("debServ", id), id === d.serv ? '<span class="nTag ok">' + esc(nome) + '</span>' : "");
  });
  return { k: "debrid", esq: nCh(N.debridTit, N.debridDet), html:
    nBl(...linhas) +
    '<div class="campos">' + nInp("debrid.chave", atual[1] + " · " + N.debridChave, "password", 'placeholder="' + esc(atual[2]) + '"') + '</div>' + nErro(nRuim) +
    nFim(nPri(N.salvar, N.salvando, nFaz("debrid"), "lock-key")) };
}
async function nMandaDebrid() {
  const d = nF.debrid, vez = nVezPag;
  if (nOcupado) return;
  if (!d.chave.trim()) { nRuim = N.falta; render(); return; }
  nOcupado = "debrid"; nRuim = ""; render();
  const r = await nPedir("debrid_salvar", { servico: d.serv, chave: d.chave.trim() });
  if (vez !== nVezPag) return;
  nOcupado = "";
  if (r && r.ok) { d.chave = ""; dizer(N.debridOk); nLeDebrid(); }
  else nRuim = N.debridRuim;
  render();
}

// ---- Servidores pessoais (Jellyfin, Emby e WebDAV) --------------------------------
function nVerServidor() {
  const s = nF.srv, t = s.tipo, emby = t === "2", webdav = t === "3";
  const cls = "segm tres" + (emby ? " p2" : webdav ? " p3" : "");
  const phUrl = webdav ? "https://192.168.1.10:5006" : "http://192.168.1.5:8096";
  return { k: "servidor", esq: nCh(N.srvTit, N.srvDet), html:
    '<div class="' + cls + '"><i></i><button class="' + (!emby && !webdav ? "on" : "") + '" ' + nFaz("srvTipo", 1) + ' aria-pressed="' + (!emby && !webdav) + '">Jellyfin</button><button class="' + (emby ? "on" : "") + '" ' + nFaz("srvTipo", 2) + ' aria-pressed="' + emby + '">Emby</button><button class="' + (webdav ? "on" : "") + '" ' + nFaz("srvTipo", 3) + ' aria-pressed="' + webdav + '">WebDAV</button></div>' +
    '<div class="campos">' + nInp("srv.url", N.srvUrl, "url", 'placeholder="' + phUrl + '"') +
    (webdav ? nInp("srv.pasta", N.srvPasta, "text", 'placeholder="Gravacoes/Nuvio"') : "") +
    nInp("srv.usuario", N.usuario) + nInp("srv.senha", N.senha, "password") + '</div>' + nErro(nRuim) +
    nFim(nPri(N.conectar, N.salvando, nFaz("servidor"), "plugs-connected")) };
}
async function nMandaServidor() {
  const s = nF.srv, vez = nVezPag, t = Number(s.tipo) || 1;
  if (nOcupado) return;
  if (!s.url.trim()) { nRuim = N.falta; render(); return; }
  nOcupado = "servidor"; nRuim = ""; render();
  const r = await nPedir("servidor_salvar", { tipo: t, url: s.url.trim(), pasta: t === 3 ? s.pasta.trim() : "", usuario: s.usuario.trim(), senha: s.senha });
  if (vez !== nVezPag) return;
  nOcupado = "";
  if (r && r.ok) { Object.assign(s, { url: "", pasta: "", usuario: "", senha: "" }); dizer(N.srvOk); nPag = ""; }
  else nRuim = N.srvRuim;
  render();
}

// ---- Chaves de API, links e filtros (P2) ------------------------------------------
const nP2Itens = {
  "1": [
    ["gemini", "Gemini", "aistudio.google.com/apikey", "password"],
    ["rpdb", "RPDB", "ratingposterdb.com", "password"],
    ["sp_token", "SpatialPosters · Token", "Token ou manifest", "password"],
    ["sp_url", "SpatialPosters · Servidor", "posters.meudominio.com", "url"],
    ["sp_params", "SpatialPosters · Parâmetros", "bs=vetro&side=right", "text"],
    ["fanart", "fanart.tv", "fanart.tv/get-an-api-key", "password"],
    ["introdb", "TheIntroDB", "theintrodb.org", "password"],
    ["animeskip", "Anime-Skip", "anime-skip.com", "text"],
    ["seekr", "Seekr", "seekr.tv", "password"],
    ["openseek_url", "OpenSeek · Servidor", "192.168.1.5:8787", "url"],
    ["openseek_codigo", "OpenSeek · Parear", "XXXX-XXXX", "text"]
  ],
  "2": [
    ["fonte_ttf", "Fonte TTF/OTF", "https://…/fonte.ttf", "url"],
    ["kit_home", "Kit de Home", "https://…/kit.json", "url"],
    ["selos", "Pacote de selos", "https://…/selos.json", "url"],
    ["curadoria", "Curadoria", "https://…/curadoria.json", "url"],
    ["plugin_repo", "Repositório de plugins", "https://…/manifest.json", "url"],
    ["p2p", "Servidor P2P", "192.168.1.5:11470", "url"],
    ["nuvio_url", "Servidor Nuvio", "https://seu-servidor", "url"]
  ],
  "3": [
    ["regex", "Padrão de regex", "ESP|Latino|Castellano", "text"],
    ["grupos", "Grupos excluídos", "YTS, EZTV, RARBG", "text"],
    ["sense_regra", "Regra do Sense", "Sem terror depois das 22h", "text"]
  ]
};
function nVerP2() {
  const p = nF.p2, aba = p.aba, itens = nP2Itens[aba] || nP2Itens["1"];
  const atual = itens.find((x) => x[0] === p.item) || itens[0];
  const cls = "segm tres" + (aba === "2" ? " p2" : aba === "3" ? " p3" : "");
  const rot = aba === "2" ? N.p2Url : aba === "3" ? N.p2Texto : N.p2Valor;
  return { k: "chaves", esq: nCh(N.p2Tit, N.p2Det), html:
    '<div class="' + cls + '"><i></i><button class="' + (aba === "1" ? "on" : "") + '" ' + nFaz("p2Aba", 1) + ' aria-pressed="' + (aba === "1") + '">' + esc(N.p2Chaves) + '</button><button class="' + (aba === "2" ? "on" : "") + '" ' + nFaz("p2Aba", 2) + ' aria-pressed="' + (aba === "2") + '">' + esc(N.p2Links) + '</button><button class="' + (aba === "3" ? "on" : "") + '" ' + nFaz("p2Aba", 3) + ' aria-pressed="' + (aba === "3") + '">' + esc(N.p2Filtros) + '</button></div>' +
    '<div class="chips">' + itens.map((x) => nChip(x[1], nFaz("p2Item", x[0]), x[0] === atual[0])).join("") + '</div>' +
    '<div class="campos">' + nInp("p2.valor", atual[1] + " · " + rot, atual[3], 'placeholder="' + esc(atual[2]) + '"') + '</div>' + nErro(nRuim) +
    nFim(nPri(N.salvar, N.salvando, nFaz("p2Salvar"), "plugs-connected")) };
}
async function nMandaP2() {
  const p = nF.p2, aba = p.aba, itens = nP2Itens[aba] || nP2Itens["1"];
  const atual = itens.find((x) => x[0] === p.item) || itens[0], vez = nVezPag;
  if (nOcupado) return;
  nOcupado = "p2"; nRuim = ""; render();
  const op = aba === "2" ? "link_salvar" : aba === "3" ? "filtro_salvar" : "chave_api";
  const corpo = aba === "2" ? { id: atual[0], url: p.valor.trim() } : { id: atual[0], valor: p.valor.trim() };
  const r = await nPedir(op, corpo);
  if (vez !== nVezPag) return;
  nOcupado = "";
  if (r && r.ok) { p.valor = ""; dizer(N.p2Ok); }
  else nRuim = N.p2Ruim;
  render();
}

// ---- AIOStreams -------------------------------------------------------------------
let nAio = null, nAioForm = false;
function nSairAio() {
  if (nPag === "aio") { nVezPag++; nOcupado = ""; }
  nF.aio = nFormularios().aio;
  nAioForm = false;
}
const nEscopoAio = () => [nSessao, st.cred?.tvId, st.cred?.celId, st.snap?.perfil, nChave()].join("|");
const nListaAio = () => nAio?.escopo === nEscopoAio() ? nAio.lista : null;
function nTotalAio() {
  const l = nListaAio();
  if (l) return l.length;
  return st.cred?.aioPerfil && st.cred.aioPerfil === st.snap?.perfil ? st.cred.aioTotal : 0;
}
function nResumoAio() {
  const n = nTotalAio();
  if (!n) return N.aioSub;
  if (n === 1) return nLocal("1 instância neste perfil", "1 instance on this profile", "1 instancia en este perfil");
  return n + nLocal(" instâncias neste perfil", " instances on this profile", " instancias en este perfil");
}
// A lista sempre vem da TV. Uma resposta tardia nunca substitui a de outra TV,
// perfil ou tentativa. TVs anteriores a aio_lista ainda aceitam o formulario.
async function nPrepararAio(forcar = false) {
  if (!nAtivo() || st.wsStatus !== "online" || st.snap.tvOnline === 0 || !nChave()) return;
  const escopo = nEscopoAio(), anterior = nAio?.escopo === escopo ? nAio : null;
  if (!forcar && anterior && (anterior.lendo || Date.now() - anterior.em < 30000)) return;
  const a = nAio = { ...anterior, escopo, lendo: true, em: Date.now() };
  const r = await nPedir("aio_lista", {}, true);
  if (nAio !== a || nEscopoAio() !== escopo) return;
  a.lendo = false;
  if (!nAtivo() || !r?.ok || !Array.isArray(r.l) || r.l.length > 128 || !Number.isInteger(r.v) ||
      !Number.isInteger(r.perfil) || r.perfil < 1 || r.perfil > 32 || r.perfil !== st.snap.perfil ||
      !r.l.every(x => Number.isInteger(x?.i) && x.i >= 0 && x.i < 128)) return;
  a.lista = r.l.map(x => ({ i: x.i, ativa: x.a === 1 }));
  a.perfil = r.perfil; a.v = r.v; a.aberta = r.aberta;
  if (st.cred.aioPerfil !== r.perfil || st.cred.aioTotal !== a.lista.length) {
    Object.assign(st.cred, { aioPerfil: r.perfil, aioTotal: a.lista.length });
    salvarCredencial(st.cred);
  }
  if (nAba() === "tv" && (!nPag || nPag === "aio")) render();
}
function nVerAio() {
  const lista = nListaAio() || [], tem = lista.length > 0;
  const soLink = nF.aio.soLink;
  const form = soLink || !tem || nAioForm || nF.aio.uuid || nF.aio.origem || nF.aio.senha || nOcupado === "aio";
  const perfil = [st.cred?.nomeTv || T.tvPadrao, st.snap?.perfilNome].filter(Boolean).join(" · ");
  const link = /\/manifest\.json(?:\?|$)/.test(nF.aio.uuid.trim());
  const abrir = nLocal("Abrir na TV", "Open on TV", "Abrir en la TV");
  const linhas = tem && !form ? nBl(...lista.map((x, k) => {
    const tit = N.aio + (lista.length > 1 ? " " + (k + 1) : "");
    const sub = x.ativa ? nLocal("Ativa", "Enabled", "Activa") : nLocal("Desativada", "Disabled", "Desactivada");
    const aberta = nAio.aberta === x.i;
    const rotulo = aberta ? nLocal("Aberta na TV", "Open on TV", "Abierta en la TV") : abrir;
    const acao = nFaz("aioAbrir", x.i) + (aberta ? ' aria-current="true"' : "") + (nOcupado ? " disabled" : "");
    return nLin("stack", tit, sub, acao, '<span class="nTag' + (aberta ? " ok" : "") + '">' + esc(rotulo) + '</span>');
  })) : "";
  const titulo = soLink ? nLocal("Login aceito", "Signed in", "Acceso aceptado") : N.aioTit;
  const instrucao = soLink ? nLocal("Cole o link de instalação para salvar a instância na TV.",
    "Paste the installation link to save the instance on the TV.", "Pega el enlace de instalación para guardar la instancia en la TV.") : N.aioDet;
  const conectar = soLink ? nLocal("Salvar instância", "Save instance", "Guardar instancia") : N.conectar;
  const id = soLink ? nLocal("Link de instalação", "Installation link", "Enlace de instalación") : N.aioId;
  const campos = '<div class="campos">' + nInp("aio.uuid", id, soLink ? "url" : "text") + (soLink || link ? "" :
    nInp("aio.senha", N.senha, "password") + nInp("aio.origem", N.aioOrigem, "url")) + '</div>';
  const outra = nLocal("Conectar outra instância", "Connect another instance", "Conectar otra instancia");
  return { k: "aio", esq: nCh(form ? titulo : N.aio, perfil) + (form ? nBl(nLin("stack", N.aio, instrucao)) : ""),
    html: linhas + (form ? campos : "") + nErro(nRuim) + nFim(form ?
      nPri(conectar, N.aioFaz, nFaz("aio"), "plugs-connected") : nBot(outra, nFaz("aioOutra", "nova"), "pri", "plus-square"),
      tem && form && !nOcupado ? nBot(T.cancelar, nFaz("aioOutra", "cancelar")) : "") };
}
async function nAbrirAio(i) {
  if (nOcupado || !nListaAio()?.some(x => x.i === i)) return;
  const vez = nVezPag, { escopo, v, perfil } = nAio;
  nOcupado = "aioAbrir"; nRuim = ""; render();
  const r = await nPedir("aio_abrir", { i, v, perfil });
  if (vez !== nVezPag || escopo !== nEscopoAio()) return;
  nOcupado = "";
  if (!r?.ok) nRuim = r?.player ? N.aioPlayer : nLocal("Não foi possível abrir. Confira a lista e tente de novo.",
    "Could not open. Check the list and try again.", "No se pudo abrir. Revisa la lista e inténtalo de nuevo.");
  else nAio.aberta = i;
  nPrepararAio(true); render();
}
// O caminho antes de /stremio ou /configure faz parte da instancia.
function nDadosAio(f) {
  let uuid = f.uuid.trim().replace(/^stremio:\/\//i, "https://");
  let origem = f.origem.trim().replace(/\/+$/, "");
  const valido = u => u.protocol === "https:" && !u.username && !u.password;
  const id = /^[a-z0-9_-]{1,127}$/i;
  try {
    if (/^https:\/\//i.test(uuid)) {
      const u = new URL(uuid);
      if (!valido(u)) return null;
      if (u.pathname.endsWith("/manifest.json") && !u.hash)
        return { origem: "", uuid: u.href, senha: "" };
      const achou = /\/(?:stremio\/|configure\/|u\/)?([0-9a-f]{8}-(?:[0-9a-f]{4}-){3}[0-9a-f]{12})(?:\/|$)/i.exec(u.pathname);
      uuid = achou?.[1] || u.searchParams.get("uuid") || u.hash.slice(1);
      const prefixo = (achou ? u.pathname.slice(0, achou.index) : u.pathname).replace(/\/(?:stremio\/)?configure\/?$/, "").replace(/\/+$/, "");
      const base = u.origin + prefixo;
      if (origem && new URL(origem).href.replace(/\/+$/, "") !== base) return null;
      origem = base;
    }
    if (origem) {
      const u = new URL(origem);
      if (!valido(u) || u.search || u.hash) return null;
      origem = u.href.replace(/\/+$/, "");
    }
    if (f.soLink || !id.test(uuid) || !f.senha || /[\u0000-\u001f]/.test(f.senha)) return null;
    return { origem, uuid, senha: f.senha };
  } catch { return null; }
}
async function nMandaAio() {
  if (nOcupado) return;
  const f = nF.aio, vez = nVezPag, escopo = nEscopoAio();
  const dados = nDadosAio(f);
  if (!dados) {
    nRuim = f.soLink ? nLocal("Cole um link de instalação válido.", "Paste a valid installation link.", "Pega un enlace de instalación válido.") :
      !f.uuid.trim() || !f.senha && !f.uuid.includes("/manifest.json") ? N.falta :
      nLocal("Confira o UUID, o link e o endereço HTTPS da instância.", "Check the UUID, link and HTTPS instance address.", "Revisa el UUID, el enlace y la dirección HTTPS de la instancia.");
    render(); return;
  }
  const atual = () => vez === nVezPag && escopo === nEscopoAio() && f === nF.aio;
  nOcupado = "aio"; nRuim = ""; render();
  const r = await nPedir("aio", dados);
  if (!atual()) return;
  let fim = "", feito = r?.ok === 2, salvo = 0, pedirLink = false;
  if (r && !r.ok) fim = r.player ? N.aioPlayer : N.aioRuim;
  if (r?.ok === 1) {
    for (let i = 0; i < 30 && !fim && !feito; i++) {
      await nEspera(1200);
      if (!atual()) return;
      const e = await nPedir("aio_estado", {}, true);
      if (!atual()) return;
      if (e && r.tentativa && e.tentativa !== r.tentativa) fim = N.aioRuim;
      // TVs sem o resultado da tentativa deduziam 2 ou 3 a partir da senha
      // em memória, que também é apagada quando a sessão foi aceita.
      else if (!r.tentativa && e?.salvo == null && (e?.e === 2 || e?.e === 3)) {
        f.senha = "";
        if (!dados.senha) f.uuid = "";
        fim = nLocal("Confira se a configuração abriu na TV. Atualize o app da TV para ver suas instâncias aqui.",
          "Check whether settings opened on the TV. Update the TV app to see your instances here.",
          "Comprueba si se abrió la configuración en la TV. Actualiza la app de la TV para ver tus instancias aquí.");
      } else if (e?.e === 2) { feito = true; salvo = e.salvo; }
      else if (e?.e === 3) fim = N.aioAcesso;
      else if (e?.http === 429 && e.e !== 1) fim = nLocal("A instância pediu uma pausa. Tente de novo em alguns minutos.",
        "Too many requests. Try again in a few minutes.", "La instancia pidió una pausa. Inténtalo en unos minutos.");
      else if (e?.e === 4) { pedirLink = true; break; }
      else if (e?.e === 0 && (r.tentativa || i > 1)) fim = N.aioRuim;
    }
    if (!feito && !pedirLink) fim ||= N.aioDemora;
  }
  if (!atual()) return;
  nOcupado = ""; nRuim = fim;
  if (pedirLink) {
    nF.aio = { ...nFormularios().aio, soLink: true };
  } else if (feito) {
    nSairAio();
    dizer(salvo === 3 ? N.aioOk : salvo === 2 ?
      nLocal("Salvo na TV. A conta não sincronizou.", "Saved on TV. Account sync failed.", "Guardado en la TV. La cuenta no se sincronizó.") :
      salvo === 5 ? nLocal("Aberto só nesta sessão. Não foi possível salvar.", "Open for this session only. Could not save.", "Solo en esta sesión. No se pudo guardar.") :
      nLocal("AIOStreams conectado na TV", "AIOStreams connected on TV", "AIOStreams conectado en la TV"));
    nPag = "";
    nPrepararAio(true);
  }
  render();
}

// ---- Trilha -----------------------------------------------------------------------
const nOuvir = [["spotify", "Spotify", "https://open.spotify.com/search/"], ["apple", "Apple Music", "https://music.apple.com/search?term="], ["youtube", "YouTube Music", "https://music.youtube.com/search?q="]];
const nTituloTrilha = () => { const e = nEstado(); return nImdb(e.imdb) ? { imdb: e.imdb, titulo: e.titulo || "", serie: e.tela === "serie" || !!e.ep, t: Number((/^T(\d+)/.exec(e.ep || "") || [])[1]) || 1 } : null; };
async function nLeTrilha() {
  const x = nTituloTrilha();
  if (!x || !x.titulo) { nM.id = ""; nM.d = null; return; }
  const id = x.imdb + (x.serie ? ":" + x.t : "");
  if (nM.id === id && nM.d && !nM.d.falhou) return;
  nM.id = id; nM.d = null;
  let d;
  try {
    const r = await fetch(API_BASE + "/musica/v1/" + x.imdb + "?t=" + encodeURIComponent(x.titulo.slice(0, 110)) + (x.serie ? "&s=" + x.t : ""));
    d = r.ok ? await r.json() : { falhou: 1 };
  } catch { d = { falhou: 1 }; }
  if (nM.id !== id) return;
  nM.d = d;
  if (nPag === "trilha") render();
}
function nVerTrilha(e) {
  const x = nTituloTrilha(), d = nM.d;
  if (!x || !x.titulo) return { k: "trilha-vazia", esq: nCh(N.trilha, N.trilhaVazia), html: "" };
  if (nM.id !== x.imdb + (x.serie ? ":" + x.t : "")) setTimeout(nLeTrilha, 0);
  if (!d) return { k: "trilha-lendo", luz: e, esq: nCh(e.titulo, N.procura), html: '<div class="meio">' + ph("circle-notch", 0, "gira") + '</div>' };
  if (d.falhou || !Array.isArray(d.faixas) || !d.faixas.length) return { k: "trilha-nada", luz: e, esq: nCh(e.titulo, d.falhou ? N.trilhaErro : N.trilhaNada), html: (d.falhou ? nBot(N.deNovo, nFaz("pag", "trilha"), "pri", "arrow-clockwise") : "") };
  const a = d.album || {}, onde = nOuvir.find((o) => o[0] === nM.onde) || nOuvir[0];
  return { k: "trilha", luz: e, esq: '<div class="lado" style="gap:16px;align-items:flex-end">' + (/^https:\/\//.test(a.capa || "") ? '<img class="disco" src="' + esc(a.capa) + '" alt="">' : "") + '<div style="min-width:0"><h2>' + esc(a.titulo || e.titulo) + '</h2><p>' + esc(a.artista || "") + '</p></div></div>' +
      '<small>' + esc(N.ouvir) + '</small><div class="chips">' + nOuvir.map((o) => nChip(o[1], nFaz("ouvir", o[0]), o[0] === onde[0])).join("") + '</div>', html:
    nBl(...d.faixas.map((f) => '<a class="li" target="_blank" rel="noopener noreferrer" href="' + esc(onde[2] + encodeURIComponent(f.titulo + " " + (f.artista || ""))) + '">' + ph("music-notes") + '<div><b>' + esc(f.titulo) + '</b><small>' + esc([f.artista, f.dur ? fmtTempo(f.dur) : ""].filter(Boolean).join(", ")) + '</small></div>' + ph("arrow-square-out", 0, "seta") + '</a>')) };
}

// ---- Registro e comprovante ---------------------------------------------------------
async function nLeRegistro() {
  const vez = nVezPag;
  while (nPag === "registro" && vez === nVezPag) {
    if (document.visibilityState === "visible") {
      const sev = nR.sev, r = await nPedir("registro", { sev }, true);
      if (vez !== nVezPag) return;
      if (sev === nR.sev) { if (r) { nR.l = r.ok ? r.l || [] : []; nR.fora = !r.ok; nRuim = ""; } else if (!nR.l) nRuim = N.semResp; render(); }
    }
    await nEspera(2500);
  }
}
const nLinhas = () => { const q = nAcha(nR.filtro.trim()); return (nR.l || []).filter((l) => !q || nAcha(l.join(" ")).includes(q)); };
const nTextoReg = () => nLinhas().map((l) => l[0] + " [" + l[1] + "] " + l[2]).join("\n");
function nVerRegistro() {
  const l = nLinhas();
  return { k: "registro", esq: nCh(N.registro), html:
    '<div class="busca" style="height:48px">' + ph("magnifying-glass") + '<input id="nFiltroR" type="search" autocomplete="off" aria-label="' + esc(N.filtraL) + '" placeholder="' + esc(N.filtraL) + '" value="' + esc(nR.filtro) + '"></div>' +
    '<div class="chips">' + [N.tudo, N.avisosL, N.erros].map((t, i) => nChip(t, nFaz("sev", i), nR.sev === i)).join("") + '</div>' + nErro(nRuim) +
    (!nR.l && !nRuim ? '<div class="meio">' + ph("circle-notch", 0, "gira") + '</div>' : l.length ? '<div class="bl reg">' + l.map((x) => '<div class="li"><span class="sev" style="background:var(--' + (x[3] === 2 ? "crit" : x[3] === 1 ? "warn" : "fg45") + ')"></span><div><b>' + esc(x[2]) + '</b><small>' + esc(x[0] + ", " + x[1]) + '</small></div></div>').join("") + '</div>' : nR.l ? '<small>' + esc(nR.fora ? N.semReg : N.semLinhas) + '</small>' : "") +
    '<div class="fim nPreso"><div class="lado">' + nBot(N.copiar, nFaz("copiaReg") + (l.length ? "" : " disabled"), "", "copy") + nBot(N.baixar, nFaz("baixaReg") + (l.length ? "" : " disabled"), "pri", "download-simple") + '</div>' + '</div>' };
}
async function nCopia(t) {
  try { await navigator.clipboard.writeText(t); dizer(N.copiado); }
  catch {
    const campo = document.querySelector(".nRecibo .metrica");
    if (!campo || campo.textContent !== t) { dizer(t.slice(0, 60)); return; }
    const r = document.createRange();
    r.selectNodeContents(campo);
    const s = window.getSelection();
    if (s) { s.removeAllRanges(); s.addRange(r); }
    dizer(nLocal("Segure o código e escolha Copiar.", "Hold the code and choose Copy.", "Mantén pulsado el código y elige Copiar."));
  }
}
async function nBaixa() {
  const arq = new File([nTextoReg()], "nuvio-registro.txt", { type: "text/plain" });
  // No iPhone instalado nao ha pasta de downloads: a folha de compartilhar salva em Arquivos.
  if (EH_IOS && navigator.canShare?.({ files: [arq] })) { await navigator.share({ files: [arq] }).catch(() => {}); return; }
  const a = document.createElement("a");
  a.href = URL.createObjectURL(arq); a.download = arq.name; a.click();
  setTimeout(() => URL.revokeObjectURL(a.href), 5000);
}
function nVerRecibo() {
  const r = nRec, feito = r.e === 2;
  // Os links abrem o suporte. Só a pessoa decide se envia o código.
  const apoio = feito ? '<div class="nSuporte">' +
    '<a class="b" target="_blank" rel="noopener noreferrer" href="https://discord.gg/9NWr6SHyzJ">' +
      nLocal("Abrir Discord", "Open Discord", "Abrir Discord") + '</a>' +
    '<a class="b" target="_blank" rel="noopener noreferrer" href="https://github.com/iqui27/nuvio-native-legacy/issues/new">' +
      nLocal("Relatar no GitHub", "Report on GitHub", "Informar en GitHub") + '</a></div>' : "";
  return { k: feito ? "recibo-ok" : "recibo", esq: feito ? nCh(N.recOk, N.recOkSub) : nCh(N.recTit, N.recDet), html:
    (feito ? '<div class="area meio nRecibo"><div class="metrica">' + esc(r.codigo || "") + '</div></div>' : "") + nErro(nRuim) +
    nFim(feito ? nBot(N.recCod, nFaz("copiaRec"), "pri", "copy") : nPri(N.recBtn, N.recFaz, nFaz("recibo"), "paper-plane-right"), apoio) };
}
async function nMandaRecibo() {
  const vez = nVezPag;
  if (nOcupado) return;
  nOcupado = "recibo"; nRuim = ""; render();
  let r = await nPedir("recibo", {});
  for (let i = 0; i < 30 && r && r.e === 1 && vez === nVezPag; i++) {
    await nEspera(1200);
    if (vez !== nVezPag) return;
    r = (await nPedir("recibo_estado", {}, true)) || r;
  }
  if (vez !== nVezPag) return;
  nOcupado = "";
  if (r && r.e === 2 && r.codigo) nRec = r;
  else if (r) nRuim = r.motivo === 3 ? N.recRede : r.motivo === 6 ? N.recConta : N.recErro;
  render();
}

// ---- Leitor de QR --------------------------------------------------------------------
let nCam = null, nQr = { erro: "", cod: "" };
function nVerQr() {
  const manual = nQr.manual;
  const corpo = manual ?
    nDigs("nQrCod", nQr.cod, T.codLabel) +
    (!st.cred ? nNomeAparelho("nQrNome") : "") + (nQr.erro ? nBl(nLin("device-mobile", nQr.erro)) : "") +
    nFim(nBot(G.conectar, nFaz("qrEntrar") + (nQr.cod.length === 6 ? "" : " disabled"), "pri", "television-simple"),
      nBot(G.camera, nFaz("qr"), "", "qr-code")) :
    '<div class="visor"><video id="nVideo" playsinline muted aria-label="' + esc(N.cam) + '"></video></div>' +
    nErro(nQr.erro) + nFim(nBot(G.digitar, nFaz("qrManual"), "", "keyboard"));
  return nFolhaHtml("qr", N.lerQr, nVoltaTopo(nFaz("fecha")) +
    '<div class="ch"><h2>' + esc(manual ? G.codigo : G.mirar) + '</h2><p>' +
    esc(manual ? G.codigoSub : G.depois) + '</p></div>' + corpo);
}
function nDigitarQr(erro = "") {
  nParaCam();
  nQr = { erro, cod: "", manual: true };
  nFolha = "qr";
  render();
  if (!erro) $("nQrCod")?.focus();
}
async function nAbreQr() {
  nParaCam();
  const pedido = nQr = { erro: "", cod: "" }; nFolha = "qr"; render();
  try {
    if (!navigator.mediaDevices?.getUserMedia) throw new Error("sem");
    const cam = await navigator.mediaDevices.getUserMedia({ video: { facingMode: "environment" }, audio: false });
    if (nFolha !== "qr" || nQr !== pedido) { cam.getTracks().forEach((t) => t.stop()); return; }
    nCam = cam;
    const v = $("nVideo");
    v.srcObject = cam; v.muted = true;
    await v.play();
    await nScript("/c/l/qr.js");
    const c = document.createElement("canvas"), x = c.getContext("2d", { willReadFrequently: true });
    while (nCam === cam && nFolha === "qr") {
      if (v.videoWidth) {
        const k = Math.min(1, 640 / Math.max(v.videoWidth, v.videoHeight));
        c.width = v.videoWidth * k; c.height = v.videoHeight * k;
        x.drawImage(v, 0, 0, c.width, c.height);
        const lido = window.jsQR(x.getImageData(0, 0, c.width, c.height).data, c.width, c.height);
        if (lido && lido.data && nLeu(lido.data)) return;
      }
      await nEspera(180);
    }
  } catch (e) {
    if (nFolha !== "qr" || nQr !== pedido) return;
    nDigitarQr(e && e.name === "NotAllowedError" ? N.qrNega : N.qrSem);
  }
}
function nParaCam() { nCam?.getTracks().forEach((t) => t.stop()); nCam = null; }
// So aceita o que a TV mostra: codigo do companion, da votacao, ou endereco dela na rede da casa.
function nLeu(t) {
  t = String(t).trim();
  const cod = /^(?:https?:\/\/[^\/]+)?\/(c|g)(?:\/novo)?\/(\d{3}-?\d{3})\/?$/.exec(t), d = cod ? cod[2].replace("-", "") : "";
  if (cod) { if (cod[1] === "c") nUsaCodigo(d); else { nFecha(); st.tab = "grupo"; st.grupo.codForm = fmtCod(d); render(); } nVibra(20); return true; }
  if (/^http:\/\/(10|127|192\.168|172\.(1[6-9]|2\d|3[01]))\.[\d.]+:\d+\/[\w\/-]*$/.test(t)) { nFecha(); location.href = t; return true; }
  if (nQr.erro !== N.qrOutro) { nQr.erro = N.qrOutro; render(); }
  return false;
}
function nUsaCodigo(d) {
  nFolha = ""; nParaCam();
  st.erroParear = "";
  st.tab = "controle"; nSub = "agora"; nPag = "";
  if (st.cred) { st.codigoUrl = d; st.substituirConfirmado = false; render(); return; }
  st.codigoForm = fmtCod(d);
  resgatarCodigo();
}

// ---- Toques ----------------------------------------------------------------------------
function nFuncao(f, v) {
  const c = nC.l && nC.l.find((x) => x.id === v);
  if (f === "pag") nAbre(v);
  else if (f === "abrirConta") nAbrirContaTv();
  else if (f === "entrarNuvio") nEntrarConta();
  else if (f === "sairNuvio") nSairConta();
  else if (f === "chamadoCanais") { st.chamado = null; nAbre("canais"); }
  else if (f === "campo") nMandaCampo();
  else if (f === "limpar") { nF.campo.texto = ""; render(); $("nTexto")?.focus(); }
  else if (f === "ver") { nF.campo.ver = nF.campo.ver ? "" : "1"; render(); }
  else if (f === "colar") {
    if (!navigator.clipboard?.readText) return dizer(N.semColar);
    const campo = nF.campo;
    navigator.clipboard.readText().then((t) => {
      if (campo !== nF.campo || campo.id !== nEstado().campoId) return;
      campo.texto = t.replace(/[\r\n]+/g, " ").trim().slice(0, Number(nEstado().campoMax) || 500);
      render();
    }).catch(() => dizer(N.semColar));
  }
  else if (f === "tipo") { Object.assign(nF.fonte, { tipo: v, b: "", senha: "" }); nRuim = ""; render(); }
  else if (f === "fonte") nMandaFonte();
  else if (f === "aio") nMandaAio();
  else if (f === "aioAbrir") nAbrirAio(Number(v));
  else if (f === "aioOutra" && !nOcupado) {
    nAioForm = v === "nova";
    nF.aio = nFormularios().aio; nRuim = ""; render();
  }
  else if (f === "debServ") { nF.debrid.serv = v; nF.debrid.chave = ""; nRuim = ""; render(); }
  else if (f === "debrid") nMandaDebrid();
  else if (f === "srvTipo") { Object.assign(nF.srv, { tipo: v, pasta: "", senha: "" }); nRuim = ""; render(); }
  else if (f === "servidor") nMandaServidor();
  else if (f === "p2Aba") { const l = nP2Itens[v] || nP2Itens["1"]; Object.assign(nF.p2, { aba: v, item: l[0][0], valor: "" }); nRuim = ""; render(); }
  else if (f === "p2Item") { nF.p2.item = v; nF.p2.valor = ""; nRuim = ""; render(); }
  else if (f === "p2Salvar") nMandaP2();
  else if (f === "olho" && c) { c.oculto = c.oculto ? 0 : 1; render(); }
  else if (f === "editar" && c) { nC.edita = v; nFolha = "canal"; render(); }
  else if (f === "topo" && c) { nLeva(v, 0); nFolha = ""; render(); }
  else if (f === "mais") { nC.ate += 100; render(); }
  else if (f === "descartar") { nRuim = ""; nVezPag++; nLeCanais(); render(); }
  else if (f === "canais") nMandaCanais();
  else if (f === "ouvir") { nM.onde = v; try { localStorage.setItem("nuvio_ouvir_v1", v); } catch {} render(); }
  else if (f === "sev") { nR.sev = Number(v); nR.l = null; nVezPag++; render(); nLeRegistro(); }
  else if (f === "copiaReg") nCopia(nTextoReg());
  else if (f === "baixaReg") nBaixa();
  else if (f === "recibo") nMandaRecibo();
  else if (f === "copiaRec") nCopia(nRec.codigo);
  else if (f === "qr") nAbreQr();
  else if (f === "qrManual") nDigitarQr();
  else if (f === "qrEntrar" && nQr.cod.length === 6) nUsaCodigo(nQr.cod);
  else if (f === "adicionarTv") nAbrirAdicionarTv();
  else if (f === "usarTv") nUsarTv(v);
  else if (f === "recarregarTvs") nCarregaTvsConta(true);
  else if (f === "vincularTv") nPrepararVincularTv(v, true);
  else if (f === "abrirVincularTv") nPrepararVincularTv(v, false);
  else if (f === "mostrarCodigoTv") { nTvsUi.mostrarCodigo = true; nTvsUi.codigo = ""; nTvsUi.erro = ""; render(); $("nTvCod")?.focus(); }
  else if (f === "voltarAdicionar") {
    nTvsUi.alvo = null; nTvsUi.codigo = ""; nTvsUi.erro = ""; nTvsUi.mostrarCodigo = false;
    if (nTvsUi.origem === "aba") { nTvsUi.origem = ""; nFecha(); return; }
    render();
  }
  else if (f === "vincularTvCodigo") nVincularTvCodigo();
  else if (f === "cancelarVincular") nCancelarVincularTv();
  else if (f === "removerTv") nAbrirRemoverTv(v);
  else if (f === "removerTvConta") nAbrirRemoverTvConta(v);
  else if (f === "removerTvContaConfirmar") nConfirmarRemoverTvConta();
  else if (f === "removerTvConfirmar") nConfirmarRemoverTv();
}
function nFolhaCanal() {
  const c = nC.l && nC.l.find((x) => x.id === nC.edita);
  if (!c) return "";
  return nFolhaHtml("canal", c.nome, '<h2>' + esc(fmt(N.canalN, { n: c.num })) + '</h2>' + nCampo(N.nomeCanal, '<input id="nNomeCanal" maxlength="60" autocomplete="off" value="' + esc(c.nome) + '">') +
    nBl(nLin("arrow-line-up", N.topo, "", nFaz("topo", c.id), " "), nLin(c.oculto ? "eye" : "eye-slash", c.oculto ? N.mostrarC : N.ocultar, "", nFaz("olho", c.id), " ")) + nBot(T.pronto, nFaz("fecha"), "pri"));
}
document.addEventListener("input", (ev) => {
  const a = ev.target, m = (a.dataset?.nf || "").split(".");
  if (m[1] && nF[m[0]]) { nF[m[0]][m[1]] = a.value; if (a.id === "nTexto" && $("nEcoCampo")) $("nEcoCampo").textContent = nEcoCampo(); if (a.id === "nf-aio-uuid") render(); }
  else if (a.id === "nFiltroC") { nC.filtro = a.value; nC.ate = N_ORDEM; render(); }
  else if (a.id === "nFiltroR") { nR.filtro = a.value; render(); }
  else if (a.id === "nNomeCanal") { const c = nC.l.find((x) => x.id === nC.edita); if (c) c.nome = a.value.trim() || nC.base.get(c.id).nome; }
  else if (a.id === "nContaCod" && nOutra && !nOutra.busca) {
    nOutra.d = a.value.replace(/\D/g, "").slice(0, 6);
    a.value = fmtCod(nOutra.d);
    const b = nq('[data-n="abrirConta"]');
    if (b) b.disabled = nOutra.d.length !== 6;
    if (nOutra.erro) { nOutra.erro = ""; render(); }
  }
  else if (a.id === "nQrCod") { nQr.cod = a.value.replace(/\D/g, "").slice(0, 6); const b = nq('[data-n="qrEntrar"]'); if (b) b.disabled = nQr.cod.length !== 6; }
  else if (a.id === "nTvCod") {
    nTvsUi.codigo = a.value.replace(/\D/g, "").slice(0, 6);
    a.value = fmtCod(nTvsUi.codigo);
    const b = nq('[data-n="vincularTvCodigo"]');
    if (b) b.disabled = nTvsUi.codigo.length !== 6 || nTvsUi.ocupado === "vincular";
    if (nTvsUi.erro) { nTvsUi.erro = ""; render(); }
  }
});
document.addEventListener("keydown", (ev) => {
  if (ev.key === "Enter" && ev.target.id === "nContaCod") { ev.preventDefault(); nAbrirContaTv(); }
  if (ev.key === "Enter" && ev.target.id === "nTexto") { ev.preventDefault(); nMandaCampo(); }
  const id = ev.target.closest?.(".alca")?.parentNode.dataset.c;
  if (id && (ev.key === "ArrowUp" || ev.key === "ArrowDown")) {
    ev.preventDefault();
    nLeva(id, nC.l.findIndex((c) => c.id === id) + (ev.key === "ArrowUp" ? -1 : 1));
    render();
    nq(".alca", $("cn-" + id))?.focus();
  }
});
// Arrastar um canal: as linhas trocam de lugar na tela e o estado muda ao soltar.
function nMoveCanal(p, ev) {
  const c = p.el, pai = c.parentNode, rola = c.closest(".v"), r = rola.getBoundingClientRect(), h = c.offsetHeight;
  const anda = ev.clientY < r.top + 90 ? -10 : ev.clientY > r.bottom - 190 ? 10 : 0;
  if (anda) { const antes = rola.scrollTop; rola.scrollTop += anda; p.y -= rola.scrollTop - antes; }
  let d = ev.clientY - p.y;
  const viz = d > 0 ? c.nextElementSibling : c.previousElementSibling;
  if (viz && nq(".alca", viz) && Math.abs(d) > h * 0.55) {
    if (d > 0) viz.after(c); else viz.before(c);
    p.y += d > 0 ? h : -h;
    viz.animate([{ transform: "translateY(" + (d > 0 ? h : -h) + "px)" }, { transform: "none" }], { duration: 260, easing: "cubic-bezier(.2,1.2,.4,1)" });
    d = ev.clientY - p.y; p.i = [...pai.children].indexOf(c);
    nVibra();
  }
  c.style.transform = "translateY(" + d + "px) scale(1.02)";
}
function nSoltaCanal(p) {
  p.el.classList.remove("leva"); p.el.style.transform = "";
  if (p.i !== undefined) nLeva(p.el.dataset.c, p.i);
  nDeve = true;
}
`;
