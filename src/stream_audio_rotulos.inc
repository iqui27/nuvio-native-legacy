// Follow-up to #532: add-ons often put audio hints in release labels instead
// of audioLanguages. Keep these separate from declared tracks and parse once.
static int audioRotuloPalavra(unsigned char c) { return isalnum(c) || c>=0x80; }
static size_t audioRotuloSepUtf8(const char *p,const char *fim) {
  if(fim-p>=2 && (unsigned char)p[0]==0xC2 && ((unsigned char)p[1]==0xB7 || (unsigned char)p[1]==0xA0))return 2;
  if(fim-p>=3 && (unsigned char)p[0]==0xE2 && (unsigned char)p[1]==0x80 &&
     ((unsigned char)p[2]==0xA2 || (unsigned char)p[2]==0x93 || (unsigned char)p[2]==0x94))return 3;
  return 0;
}
static size_t audioRotuloDancar(const char *p,const char *fim) {
  if(fim-p<4 || memcmp(p,"\xF0\x9F\x92\x83",4))return 0;
  if(fim-p>=8 && !memcmp(p+4,"\xF0\x9F\x8F",3) &&
     (unsigned char)p[7]>=0xBB && (unsigned char)p[7]<=0xBF)return 8;
  return 4;
}
static const char *audioRotuloIdioma(const char *p,const char *fim,char token[128],int aceitarConhecido) {
  size_t n=(size_t)(fim-p);if(!n || n>=128)return NULL;
  (void)copiarDobradoLatin1(p,n,token,128);
  static const struct {const char *nome,*codigo;} aliases[]={
    {"Türkçe","tr"},{"TÜRKÇE","tr"},{"Turkce","tr"},{"Dublaj","tr"},{"Dublajlı","tr"},
    {"Deutsch","de"},{"Polski","pl"},{"Français","fr"},{"Francais","fr"},
    {"VFF","fr"},{"VFQ","fr"},{"TrueFrench","fr"},{"Castellano","es"},
    {"Espanol","es"},{"ESP","es"},{"Latino","es"},{"LATAM","es"},{"LAT","es"},{"💃🏻","es"},
    {"CHS","zh"},{"CHT","zh"},{"JP","ja"},{"Nederlands","nl"},{"Svenska","sv"},{"Dansk","da"},
    {"Norsk","no"},{"Suomi","fi"},{"Magyar","hu"}
  };
  for(size_t i=0;i<sizeof aliases/sizeof *aliases;i++)
    if(!strcasecmp(token,aliases[i].nome))return aliases[i].codigo;
  return aceitarConhecido && faixaIdiomaTextoConhecido(p,fim)?token:NULL;
}
static size_t audioRotuloBandeira(const char *p,const char *fim) {
  if(fim-p<8 || memcmp(p,"\xF0\x9F\x87",3) || memcmp(p+4,"\xF0\x9F\x87",3))return 0;
  return (unsigned char)p[3]>=0xA6 && (unsigned char)p[3]<=0xBF &&
    (unsigned char)p[7]>=0xA6 && (unsigned char)p[7]<=0xBF?8:0;
}
static int audioRotuloSubs(const char *p,const char *fim) {
  static const char *const nomes[]={"sub","subs","subtitle","subtitles","subbed","softsub","softsubs",
    "hardsub","hardsubs","leg","legenda","legendas","legendado","altyazi","altyazı","altyazılı",
    "vostfr","subtitulo","subtitulos"};
  char buf[32];
  size_t lim=(size_t)(fim-p);
  if(lim>=sizeof buf)lim=sizeof buf-1;
  size_t flim=copiarDobradoLatin1(p,lim,buf,sizeof buf);
  for(size_t i=0;i<sizeof nomes/sizeof *nomes;i++) {
    size_t n=strlen(nomes[i]);
    if(flim>=n && !strncasecmp(buf,nomes[i],n)) {
      size_t raw=0,fold=0;
      while(raw<lim && fold<n) {
        if((unsigned char)p[raw]==0xC3 && raw+1<lim && dobrarLatin1((unsigned char)p[raw+1]))raw+=2;
        else raw+=1;
        fold++;
      }
      if(p+raw==fim || !audioRotuloPalavra((unsigned char)p[raw]) ||
         audioRotuloBandeira(p+raw,fim) || audioRotuloDancar(p+raw,fim) ||
         audioRotuloSepUtf8(p+raw,fim))return 1;
    }
  }
  return 0;
}
// Flags and formatter icons delimit words even without a space (1080p🇹🇷).
// Keep UTF-8 letters together so Türkçe remains a complete language token.
static const char *audioRotuloFimPalavra(const char *p,const char *fim) {
  while(p<fim && audioRotuloPalavra((unsigned char)*p)) {
    int tipo;
    if(audioRotuloBandeira(p,fim) || audioRotuloDancar(p,fim) ||
       audioRotuloSepUtf8(p,fim) || faixasMarcadorTexto(p,fim,&tipo))break;
    p++;
  }
  return p;
}
static const char *audioRotuloSeparadores(const char *p,const char *fim) {
  while(p<fim) {
    if(isspace((unsigned char)*p) || strchr(".,/|;_+-[]()",*p)){p++;continue;}
    size_t sep=audioRotuloSepUtf8(p,fim);
    if(sep){p+=sep;continue;}
    break;
  }
  return p;
}
// A suffix such as ENG/TR SUBS labels the preceding languages as subtitles.
// Torrentio's separate "...flags... Subs / ..." starts a new section instead.
static int audioRotuloSufixoSubs(const char *p,const char *fim) {
  for(int i=0;i<16;i++) {
    p=audioRotuloSeparadores(p,fim);if(p==fim)return 0;
    if(audioRotuloSubs(p,fim)) {
      const char *q=audioRotuloFimPalavra(p,fim);
      q=faixasEspacos(q,fim);return q==fim || *q!='/';
    }
    size_t flag=audioRotuloBandeira(p,fim);if(flag){p+=flag;continue;}
    size_t dancar=audioRotuloDancar(p,fim);if(dancar){p+=dancar;continue;}
    const char *q=audioRotuloFimPalavra(p,fim);
    char token[128];if(q==p || !audioRotuloIdioma(p,q,token,1))return 0;
    p=q;
  }
  return 0;
}
static void audioRotulosTexto(const char *texto,char *dst,unsigned tam) {
  if(!texto || !faixasUtf8((const unsigned char *)texto))return;
  int blocoSubs=0;
  for(const char *linha=texto;*linha;) {
    const char *fim=linha+strcspn(linha,"\r\n");
    int tipo=blocoSubs?2:1;
    for(const char *p=linha;p<fim;) {
      int rotulo=tipo;
      const char *q=faixasRotuloTexto(p,fim,&rotulo);
      if(q!=p){tipo=rotulo;blocoSubs=(rotulo==2 && faixasEspacos(q,fim)==fim);p=q;continue;}
      if(audioRotuloSubs(p,fim)){tipo=2;p=audioRotuloFimPalavra(p,fim);continue;}
      size_t n=audioRotuloBandeira(p,fim);
      if(n) {
        const char *idioma=faixaIdiomaEmoji(p,p+n);
        if(!idioma && !memcmp(p,"🇺🇸",n))idioma="English";
        if(!idioma && !memcmp(p,"🇲🇽",n))idioma="Spanish";
        if(tipo!=2 && idioma && !audioRotuloSufixoSubs(p+n,fim))
          faixaIdiomaAdicionar(dst,tam,idioma,idioma+strlen(idioma));
        p+=n;continue;
      }
      n=audioRotuloDancar(p,fim);
      if(n) {
        if(tipo!=2 && !audioRotuloSufixoSubs(p+n,fim)) {
          static const char es[]="es";
          faixaIdiomaAdicionar(dst,tam,es,es+2);
        }
        p+=n;continue;
      }
      n=faixasMarcadorTexto(p,fim,&rotulo);
      if(n){
        if(rotulo==2){tipo=2;if(faixasEspacos(p+n,fim)==fim)blocoSubs=1;}
        else if(rotulo){tipo=1;blocoSubs=0;}
        p+=n;continue;
      }
      n=audioRotuloSepUtf8(p,fim);
      if(n){p+=n;continue;}
      // Separators and line breaks do not turn a subtitle list into audio.
      // A following explicit audio label/icon can start a new audio section.
      if(*p=='|' || *p==';'){p++;continue;}
      if(!audioRotuloPalavra((unsigned char)*p)){p++;continue;}
      q=audioRotuloFimPalavra(p,fim);
      // URLs are transport details, not language tags, even inside a title.
      if(fim-q>=3 && !memcmp(q,"://",3)) {
        while(q<fim && !isspace((unsigned char)*q) && *q!='|')q++;
        p=q;continue;
      }
      char token[128];const char *idioma=audioRotuloIdioma(p,q,token,0);
      // Plain names/ISO codes (Turkish, It, DTS-ES) stay with the guarded
      // release classifier; only flags and release aliases become labels.
      if(idioma==token)idioma=NULL;
      // Avoid treating ordinary lowercase words (it/is/as/hi/lat) as ISO codes.
      int curto=q-p==2 && !(isupper((unsigned char)p[0]) && isupper((unsigned char)p[1]));
      int lat=q-p==3 && !strncasecmp(p,"lat",3) &&
        !(isupper((unsigned char)p[0]) && isupper((unsigned char)p[1]) && isupper((unsigned char)p[2]));
      int sepAntes=(p>linha && strchr("._[(/+-|",p[-1])) ||
        (p-linha>=2 && (unsigned char)p[-2]==0xC2 && ((unsigned char)p[-1]==0xB7 || (unsigned char)p[-1]==0xA0)) ||
        (p-linha>=3 && (unsigned char)p[-3]==0xE2 && (unsigned char)p[-2]==0x80 &&
         ((unsigned char)p[-1]==0xA2 || (unsigned char)p[-1]==0x93 || (unsigned char)p[-1]==0x94));
      int sepDepois=(q<fim && strchr("._])/+-|",*q)) || audioRotuloSepUtf8(q,fim)>0;
      int isolado=(p==linha && q==fim) || sepAntes || sepDepois;
      if(tipo!=2 && idioma && ((!curto && !lat) || isolado) && !audioRotuloSufixoSubs(q,fim))
        faixaIdiomaAdicionar(dst,tam,idioma,idioma+strlen(idioma));
      p=q;
    }
    linha=*fim?fim+1:fim;
  }
}
