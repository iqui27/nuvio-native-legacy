#pragma once
#include <stddef.h>
// #205: read-only probe. Finds the mount holding `path` in `mounts` (a
// /proc/mounts-format file) and returns its filesystem type and whether it is
// mounted ro. 0 = found, -1 = unreadable file or no match. Never writes.
int usbsonda_montagem(const char *mounts, const char *path, char *fs, size_t nfs, int *somente_leitura);

typedef enum {
  USB_TS_DESLIGADO = 0,
  USB_TS_PRONTO = 1,
  USB_TS_SEM_DISCO = 2,
  USB_TS_SOMENTE_LEITURA = 3,
  USB_TS_SEM_ESPACO = 4
} UsbTsEstado;

// Sonda o armazenamento USB configurado para timeshift sem crashar em
// caminhos ausentes, NULL ou somente leitura. `mounts` NULL usa "/proc/mounts".
int usbsonda_estado_timeshift(const char *mounts, const char *pasta,
                              char *motivo, size_t nmot, int *livreMb);
