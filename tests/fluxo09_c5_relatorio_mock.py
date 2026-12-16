"""Valores sintéticos das pranchas, com o servidor loopback do teste de envio."""
import farol_envio_server as mock


class Handler(mock.Handler):
    def _json(self, status, obj):
        conhecido = obj.get("conhecido")
        if conhecido and conhecido.get("estado") == "corrigido":
            conhecido.update(versao="2.1.4", nota_pt="Corrigido na versão 2.1.4",
                             nota_en="Fixed in version 2.1.4")
        super()._json(status, obj)


if __name__ == "__main__":
    mock.CODIGO = "7K2Q4M"
    mock.Handler = Handler
    mock.main()
