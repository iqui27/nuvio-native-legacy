// Importação offline do material aprovado. Não lê o .pen nem usa a rede.
// node tools/avatares-studio.mjs /caminho/fluxo00-materiais/studio
// node tools/avatares-studio.mjs --somente-miniaturas
// Requer ImageMagick 7, cc, SDL2, SDL2_image e zlib.
import {copyFileSync, mkdirSync, mkdtempSync, readdirSync, readFileSync, rmSync, writeFileSync} from 'node:fs';
import {execFileSync} from 'node:child_process';
import {tmpdir} from 'node:os';
import {join, resolve} from 'node:path';
import {fileURLToPath} from 'node:url';

if (!process.argv[2]) throw Error('Informe o diretório do Studio.');
const src = resolve(process.argv[2]);
process.chdir(fileURLToPath(new URL('..', import.meta.url)));
const dst = 'deploy/app/art/avatares-v2';
if (process.argv[2] === '--somente-miniaturas') {
  miniaturas();
  process.exit(0);
}
// Esta lista corresponde ao acervo original do Fluxo 00. As folhas da
// expansão já estão no pacote e têm os encaixes em avatar_kit_3d.inc.
const faces = ['ana','rafa','leo','bia','caio','lia','clara','ren','davi','helena','iara','rui'];
const veus = ['veil-henrique','veil-jose','veil-add','veil-manage'];
const media = name => join(src, 'media', name + '.webp');
mkdirSync(dst, {recursive:true});

// Preserva os seis quadros originais de cada folha, sem uma segunda compressão.
// Só os pontos de encaixe usados em materials.js entram no executável.
const linhas = [];
for (const [id, face] of faces.entries()) {
  for (const chave of [face, face + 'x']) {
    copyFileSync(media(chave), join(dst, chave + '.webp'));
    const dados = JSON.parse(readFileSync(join(src,'tools/points',chave+'.json')));
    for (const [row, pontos] of dados.entries()) {
      const [B,,P] = pontos;
      const [lx, ly] = P.lp[0], [rx, ry] = P.rp[0];
      const cx = (lx + rx) / 2, cy = (ly + ry) / 2 + 3.6;
      const delta = pontos.slice(0, 2).map((q,i) => {
        const k = i ? .85 : .44;
        return [Math.round(P.nose[0][0] - q.nose[0][0]),
          Math.round((P.nose[0][1] - q.nose[0][1])*(1-k) + (ly - q.lp[0][1])*k)];
      });
      const [x1,x2,y] = [[135,395,327],[96,392,345],[127,393,350],[130,384,339],
        [104,395,342],[118,409,362],[135,395,329],[115,401,331],
        [99,413,303],[117,397,331],[112,401,331],[119,396,331]][id];
      const ey = y + [0,-16,-10,-32,-15,-18,0,-1,0,0,22,0][id] * row;
      const ear = id===5 && chave!==face && row ? [106,348,413,350] :
        chave!==face ? [P.oval[14][0]-14,cy+76,P.oval[2][0]+14,cy+76] : [x1,ey,x2,ey];
      const top = [242,255,254,239,253,253,234,245,240,241,244,242][id];
      const scale = Math.min(.962,233/Math.max(224,B.oval[8][1]+delta[0][1]-top),238/Math.max(225,top));
      const valores = [cx,cy,P.oval[0][0]-P.oval[16][0],rx-lx,P.inside[1][1]-cy,
        top,scale,Math.atan2(ry-ly,rx-lx)*.53,...ear];
      linhas.push('  { '+valores.map(n=>Number(n.toFixed(5))).join(', ')+', { '+
        delta.flat().join(', ')+' } }, // '+chave+' '+row);
    }
  }
}
writeFileSync('src/avatar_pontos_3d.inc',
  '// Gerado por tools/avatares-studio.mjs a partir de tools/points/*.json.\n'+linhas.join('\n')+'\n');

// As peças já entram recortadas, evitando decodificar uma folha de 6 MiB
// cada vez que o usuário experimenta um brinco ou uma armação.
const oculos = [[48,109,560,241],[645,106,550,243],[40,469,572,224],
  [36,43,696,267],[790,43,715,265],[28,377,710,282],[781,367,731,294],
  [22,760,724,200],[776,709,742,283],[639,464,583,228]];
const joias = [[125,121,262,265],[629,111,279,293],[1154,44,250,432],
  [143,543,225,450],[634,558,265,413],[1157,544,239,427]];
function reduzir(arquivo, nome, limite, recorte, qualidade) {
  const args = [arquivo];
  if (recorte) {
    const [x,y,w,h] = recorte;
    args.push('-crop',w+'x'+h+'+'+x+'+'+y,'+repage');
  }
  args.push('-resize',limite,'-strip','-quality',String(qualidade),join(dst,nome+'.webp'));
  execFileSync('magick',args);
}
for (const [i,r] of oculos.entries())
  reduzir(media(i>=3&&i<=8?'otica':'acessorios'),'oculos-'+(i+1),'404x',r,96);
for (const [i,r] of joias.entries()) reduzir(media('joias'),'brinco-'+(i+1),'x176',r,96);
for (const nome of veus) reduzir(media(nome),nome,'960x540',null,89);

if (!process.argv.includes('--sem-miniaturas')) miniaturas();

function miniaturas() {
  const tmp = mkdtempSync(join(tmpdir(),'studio-'));
  try {
    const bin = join(tmp,'mini');
    let flags;
    try {
      flags = execFileSync('pkg-config',['--cflags','--libs','sdl2','SDL2_image','zlib'],
        {encoding:'utf8'}).trim().split(/\s+/);
    } catch {
      flags = ['-I/opt/homebrew/include','-I/opt/homebrew/include/SDL2','-L/opt/homebrew/lib','-lSDL2','-lSDL2_image','-lz'];
    }
    execFileSync(process.env.CC || 'cc',['-std=c99','-O2','-Isrc','src/avatar_kit.c',
      'tools/avatares-mini.c',...flags,'-lm','-o',bin]);
    execFileSync(bin,[tmp]);
    // O compositor C percorre todo o catálogo nativo, inclusive a expansão.
    for (const nome of readdirSync(tmp)) {
      if (/^\d+\.png$/.test(nome)) reduzir(join(tmp,nome),'rosto-'+nome.slice(0,-4),'168x168',null,94);
    }
  } finally {
    rmSync(tmp,{recursive:true,force:true});
  }
}
