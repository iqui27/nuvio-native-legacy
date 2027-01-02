// Fluxo 11: a leitura acompanha as duas escolhas, inclusive antes de confirmar.
PECA.revela = (v,x,z) => {
  const esq = v('PLR_BOTOES_LADO') > .5, acima = v('PLR_INFO_POS') > .5;
  const inicio = esq ? 20 : 172, texto = esq ? 162 : 20;
  const botoes = ['settings-2','layers','list-video','captions','audio-lines','skip-forward'];
  return [
    I(0,0,320,200,0,0), R(0,0,320,200,0,K,.61),
    R(20,14,91,18,9,K,.5), T(20,17,91,'4K · Dolby Vision',9,L,1,600,'center'),
    R(254,14,46,18,9,K,.5), T(254,17,46,'21:20',9,L,1,600,'center'),
    I(20,111,120,19,0,9,1,1),
    T(16,139,32,'18:42',9,L,.9,500), p(50,143,215,3,1.5,.35),
    p(50,143,70,3,1.5,1), C(120,144.5,3,L), T(267,139,37,'−38:28',9,L,.9,500,'right'),
    botoes.map((nome,i) => {
      const cx = inicio + 9 + (esq ? 5-i : i)*22;
      return [C(cx,172,9,L,i==3?1:.16), g(nome,cx-5.5,166.5,11,1,i==3?K:L),
              i==3 ? z('PLR_BOTOES_LADO',cx-9,163,18,18,9) : []];
    }),
    acima ? [
      T(154,116,66,'Legendas',9,L,.8,500,'right'), p(226,115,1,13,.5,.4),
      T(233,115,67,'Português',10,L,1,700), z('PLR_INFO_POS',154,115,146,14)
    ] : [
      esq ? [T(texto,159,138,'Legendas',9,L,.8,500), T(texto,170,138,'Português',11,L,1,700)]
          : [T(texto,159,138,'Legendas',9,L,.8,500,'right'), T(texto,170,138,'Português',11,L,1,700,'right')],
      z('PLR_INFO_POS',texto,159,138,24)
    ]
  ];
};
