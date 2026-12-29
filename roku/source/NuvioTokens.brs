function nuvioTokens() as object
    tokens = ParseJson(ReadAsciiFile("pkg:/tokens.json"))
    tokens.panel = left(tokens.NV_C_GLASS_ISLAND, 8) + "E6"
    tokens.action = tokens.NV_C_HOME21_C_F4F5F7FF
    tokens.accents = [tokens.NV_C_ACCENT, tokens.NV_C_AC_AZUL_ARTICO, tokens.NV_C_AC_JADE, tokens.NV_C_AC_AMBAR]
    tokens.accentNames = ["Magenta", "Azul ártico", "Jade", "Âmbar"]
    return tokens
end function

sub applyText(label as object, size as integer, weight as integer, color as string)
    face = CreateObject("roSGNode", "Font")
    face.uri = "pkg:/fonts/Inter-" + weight.toStr() + ".ttf"
    face.size = size
    label.font = face
    label.color = color
end sub
