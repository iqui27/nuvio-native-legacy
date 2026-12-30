// A apresentação é da instalação. O vínculo continua condicionado à confirmação
// na TV e a apresentação jamais pede um código por conta própria.
#ifndef NV_TOUCH_UI
static void companionOferecerNaHome(Uint32 agora) {
  static int decidido, esperando;
  static Uint32 desde;
  static NvPerfilSessao perfil;
  if (decidido) return;
  // A fila de primeira abertura, o PIN e as folhas abertas têm precedência.
  if (homeTrailerBloqueio() || !celularesPermitidos() || central_aberta() ||
      comecar_visivel() || diagnostico_intro_aberto() || home_sair_modal_aberto() ||
      spot_aberto() || companionui_folha_fechando() || tecladocel_aberta()) {
    esperando = 0;
    return;
  }
  NvPerfilSessao atual = nv_perfil_sessao_ler();
  if (!esperando || perfil != atual) {
    desde = agora;
    perfil = atual;
    esperando = 1;
    return;
  }
  // Uma TV atualizada pode recuperar vínculos da conta depois da primeira pintura.
  if ((Uint32)(agora - desde) < 850u || companion_carregando_dispositivos()) return;
  decidido = 1;
  const char *marca = "companion-convite-21.txt";
  char *visto = dados_ler(marca);
  int jaViu = visto && visto[0] == '1';
  free(visto);
  if (jaViu || !companion_disponivel()) return;
  if (!companion_tem_vinculo()) {
    companionui_abrir_convite();
    if (!companionui_aberta()) return;
  }
  if (dados_gravar(marca, "1")) dados_sincronizar_logo();
}
#endif
