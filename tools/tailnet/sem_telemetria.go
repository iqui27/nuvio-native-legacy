package main

// Nada do que acontece na TV vai para a Tailscale. Aqui, e nao por TS_NO_LOGS_NO_SUPPORT no C:
// aberta por dlopen, a biblioteca so enxerga o ambiente de quando o processo nasceu.

import (
	"tailscale.com/envknob"
	"tailscale.com/logtail"
)

func init() {
	envknob.SetNoLogsNoSupport()
	logtail.Disable()
}
