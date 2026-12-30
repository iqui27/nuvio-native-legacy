"""Verifica a construção do DataSpec no cache e muda só a cópia do adaptador Java."""
from pathlib import Path
import re
import subprocess
import sys


def bytecode(classe):
    return subprocess.check_output(
        ["javap", "-J-XX:ActiveProcessorCount=1", "-classpath",
         "jars/media3-exoplayer-1.8.0.jar:jars/media3-datasource-1.8.0.jar",
         "-p", "-c", "-constants", "androidx.media3." + classe], text=True)


periodo = "exoplayer.source.ProgressiveMediaPeriod"
builder = bytecode(periodo + "$ExtractingLoadable").split("DataSpec buildDataSpec(long);")[1].split("areturn")[0]
assert re.findall(r"Builder\.(set\w+|build):", builder) == [
    "setUri", "setPosition", "setKey", "setFlags", "setHttpRequestHeaders", "build"]
assert re.search(r"bipush\s+6\b", builder)
cabecalhos = bytecode(periodo).split("createIcyMetadataHeaders();")[1].split("areturn")[0]
assert re.findall(r"// String (.*)", cabecalhos) == ["Icy-MetaData", "1"]
flags = bytecode("datasource.DataSpec")
assert "FLAG_DONT_CACHE_IF_LENGTH_UNKNOWN = 2;" in flags
assert "FLAG_ALLOW_CACHE_FRAGMENTATION = 4;" in flags

fonte = Path("Extracao.java").read_text()
de = "new DataSpec.Builder().setUri(uri).setPosition(pos).build()"
para = """new DataSpec.Builder().setUri(uri).setPosition(pos).setKey(null)
                            .setFlags(DataSpec.FLAG_DONT_CACHE_IF_LENGTH_UNKNOWN
                                    | DataSpec.FLAG_ALLOW_CACHE_FRAGMENTATION)
                            .setHttpRequestHeaders(Map.of("Icy-MetaData", "1")).build()"""
assert fonte.count(de) == 1
Path(sys.argv[1], "Extracao.java").write_text(fonte.replace(de, para))
print("DataSpec progressivo conferido no bytecode da versão 1.8.0")
