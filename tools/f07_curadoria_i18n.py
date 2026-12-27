#!/usr/bin/env python3
# Fluxo 07 · curadoria (cartoes, cristais e jornadas): o ingles das frases novas em
# idioma_tab.h. Idempotente. FALTAM os outros 30 idiomas: entram depois de o dono
# aprovar as frases, no formato de tools/f07_jornada_i18n.py.
import pathlib, re
F = pathlib.Path(__file__).resolve().parent.parent / "src/idioma_tab.h"
T = {
"Uma história só, em três partes. Veja na ordem.": "One story told in three parts. Watch them in order.",
"Oito filmes em dez anos. O elenco cresce junto com a história.": "Eight films in ten years. The cast grows up along with the story.",
"Comece pelo de 1977, como o público viu pela primeira vez.": "Start with the 1977 film, the way people first saw it.",
"O primeiro longa todo feito em computador, e o que veio depois.": "The first feature made entirely on computers, and what came next.",
"Três filmes, um DeLorean e a mesma cidade em épocas diferentes.": "Three films, one DeLorean and the same town in different eras.",
"Quatro filmes sobre desconfiar do que parece real.": "Four films about doubting what looks real.",
"A família Corleone, de pai para filho, em três filmes.": "The Corleone family, from father to son, in three films.",
"O Batman de Christopher Nolan, do começo ao fim, em três filmes.": "Christopher Nolan's Batman, from start to finish, in three films.",
"O melhor filme do ano, segundo a Academia, desde 1927.": "The Academy's best film of the year, since 1927.",
"O Oscar dos filmes que não são em inglês, do mundo todo.": "The Oscar for films not in English, from all over the world.",
"Os filmes mais bem avaliados por quem usa o TMDB.": "The films people rate highest on TMDB.",
"Uma história contada em vários filmes. Veja na ordem.": "One story told across several films. Watch them in order.",
"A obra inteira de quem dirige, do primeiro longa ao mais recente.": "A director's whole body of work, from the first feature to the latest.",
"A carreira inteira de quem atua, filme a filme.": "An actor's whole career, film by film.",
"Os filmes mais votados de quem compõe. Repare em como a música conduz cada um.": "The composer's most voted films. Notice how the music carries each one.",
"Os filmes mais votados de quem fotografa. Repare na luz de cada um.": "The cinematographer's most voted films. Notice the light in each one.",
"Uma lista que alguém montou porque estes filmes combinam.": "A list someone put together because these films belong together.",
"%s também dirigiu %s, que você já viu.": "%s also directed %s, which you have seen.",
"%s também fez a música de %s, que você já viu.": "%s also scored %s, which you have seen.",
"%s também fotografou %s, que você já viu.": "%s also shot %s, which you have seen.",
"O começo de qualquer jornada. Basta um filme.": "The start of any journey. One film is enough.",
"Uma saga vista inteira, do primeiro ao último filme.": "A whole saga, from the first film to the last.",
"Pessoas e Oscars. Eles têm cristais próprios.": "People and Oscars. They have crystals of their own.",
"Uma lista do Trakt que alguém montou porque os filmes combinam. Pode ser sua ou de um amigo.": "A Trakt list someone put together because the films belong together. It can be yours or a friend's.",
"Listas com menos de 10 filmes e os Oscars, que têm cristais próprios.": "Lists with fewer than 10 films, and the Oscars, which have crystals of their own.",
"Documentários e curtas, a menos que você os inclua nas opções da jornada.": "Documentaries and shorts, unless you include them in the journey options.",
"Cinco filmes da mesma pessoa, na ordem em que saíram.": "Five films by the same person, in the order they came out.",
"Três filmes seguidos da mesma pessoa, sem outro no meio.": "Three films in a row by the same person, with no other in between.",
"Cada década conta uma vez. O cinema muda muito de uma para outra.": "Each decade counts once. Cinema changes a lot from one to the next.",
"Cada país conta uma vez.": "Each country counts once.",
"Filmes de antes de 1930, quando o cinema ainda aprendia a falar.": "Films from before 1930, when cinema was still learning to talk.",
"Os mesmos filmes que um amigo, cada um no seu ritmo.": "The same films as a friend, each at your own pace.",
"Seus cristais aparecem para quem visita o seu perfil.": "Your crystals show up for people who visit your profile.",
"Por que está aqui": "Why it is here",
"Escolher uma jornada": "Choose a journey",
"Filmes que acenderam este cristal": "Films that lit this crystal",
"%s pede que você veja os filmes na sequência.": "%s asks you to watch the films in sequence.",
"Filmes vistos antes de começar também contam.": "Films you saw before starting count too.",
"O que é": "What it is",
"Onde você está": "Where you are",
"O que não conta aqui": "What does not count here",
"Você ainda não começou. Cada filme que você vê já conta.": "You have not started yet. Every film you watch counts.",
"Você ainda não começou. Os filmes que você já viu contam assim que você escolher uma jornada.": "You have not started yet. Films you have already seen count as soon as you pick a journey.",
"Uma jornada reúne filmes que valem ser vistos juntos.": "A journey is a set of films worth seeing together.",
"Sua jornada": "Your journey",
"Continuar a jornada": "Continue the journey",
"%d de %d cristais": "%d of %d crystals",
"O que você explorou": "What you explored",
"Um para cada saga, diretor, década ou prêmio que você seguir. Nunca por horas vistas.": "One for each saga, director, decade or award you follow. Never for hours watched.",
"Siga quem dirige, atua, compõe ou fotografa e veja a obra em ordem.": "Follow a director, actor, composer or cinematographer and see their work in order.",
"Ver o cristal": "See the crystal",
"Na jornada": "In this journey",
"Próximo não visto": "Next unseen",
}
P = re.compile(r'^\s*\{\s*"((?:[^"\\]|\\.)*)"')
L = F.read_text(encoding="utf-8").splitlines(keepends=True)
for k, v in T.items():
    assert re.findall(r"%[ds]", k) == re.findall(r"%[ds]", v), k
    linha = '  { "%s", "%s" },\n' % (k, v)
    ach = [(i, m.group(1).replace('\\"', '"').encode()) for i, m in ((i, P.match(l)) for i, l in enumerate(L)) if m]
    igual = [i for i, x in ach if x == k.encode()]
    if igual: L[igual[0]] = linha
    else: L.insert(next((i for i, x in ach if x > k.encode()), ach[-1][0] + 1), linha)
F.write_text("".join(L), encoding="utf-8")
print(len(T), "frases em ingles")
