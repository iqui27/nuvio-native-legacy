// Exercise the player's frozen target without sending anything to Trakt.
// The identity tests count the final notification, not interim progress.
int nv_identity_scrobble_alvo(int event, const TraktScrobbleAlvo *target,
                              double pos, double duration, double played, int done) {
  assert(target && target->id[0]);
  assert(event >= SCR_EV_TOCANDO && event <= SCR_EV_PONTO);
  if (event == SCR_EV_SAIU)
    nv_identity_trakt_marcar(target->id, pos, duration, played, done);
  return SCR_NADA;
}
