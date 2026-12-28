// Os clientes da interface dividem o driver SDL. O fio que termina a saída
// devolve a reserva somente depois de fechar o dispositivo e o driver.
// No Tizen, um segundo SDL_AudioInit encerraria a saída que ainda toca.
#ifndef NV_SOM_INTERFACE_H
#define NV_SOM_INTERFACE_H
#include <stdatomic.h>
extern atomic_int nvSomInterfaceReservado;
static inline int som_interface_reservar(void) {
  int livre = 0;
  return atomic_compare_exchange_strong(&nvSomInterfaceReservado, &livre, 1);
}
static inline void som_interface_devolver(void) {
  atomic_store(&nvSomInterfaceReservado, 0);
}
#endif
