// Transparencia sobre o video no Nuvio .tpk (src/tpkborda.c): o C pede, pela
// funcao registrada em nv_tpk_premult_registrar, que o GLView diga ao DALi que
// o nosso RGB ja vem multiplicado pelo alfa, com o player aberto. Ver
// Premult. So no host Tizen 6+ (Program.cs); o GLView so existe no pacote do
// 8/9.
using System;
using System.Reflection;
using System.Runtime.InteropServices;

namespace NuvioTpk
{
    static class Exibe
    {
        [DllImport("libnuvio.so")] static extern void nv_tpk_premult_registrar(IntPtr premult);

        [UnmanagedFunctionPointer(CallingConvention.Cdecl)] delegate void FnInt(int v);

        // Referencia viva: o C guarda o ponteiro, o GC nao pode recolher.
        static FnInt fPremult;
        static Func<object[]> janelas;

        public static void Registrar(Action<Action> post, Func<object[]> windows)
        {
            janelas = windows;
            fPremult = v => post(() => Premult(v != 0));
            // Lib encenada mais velha que o host: sem o export, sem o conserto (nada quebra).
            try { nv_tpk_premult_registrar(Marshal.GetFunctionPointerForDelegate(fPremult)); }
            catch (EntryPointNotFoundException) { }
        }

        // Thread principal (post). ALFA EM DOBRO (24/10): o nosso GL escreve sobre o
        // furo transparente com blend SRC_ALPHA, entao o RGB ja sai multiplicado
        // pelo alfa; o DALi compoe o GLView como alfa "reto" e multiplica de novo:
        // borda de legenda, vidro e veu escureciam sobre o video.
        // BlendPreMultipliedAlpha no Renderer do GLView conserta (S95C; medido na
        // QN80F, Tizen 9, em 02/01/2027). Off devolve o valor que o renderer
        // tinha. Reflexao: TizenFX sem a propriedade = nao faz nada.
        // O Renderer pode ainda nao existir no primeiro pedido, que chega no
        // arranque: a procura so se da por encerrada quando ele aparece, senao a
        // correcao ficaria desligada a sessao inteira.
        static object premRend, premOrig;
        static PropertyInfo premProp;
        static bool premProcurado, premLigado;
        static void Premult(bool on)
        {
            try
            {
                if (!premProcurado)
                {
                    object view = null;
                    foreach (var w in janelas != null ? janelas() : new object[0])
                        if (w != null && w.GetType().Name == "GLView") view = w;
                    if (view == null) return;   // only the Tizen 8/9 package draws in a GLView
                    var t = view.GetType();
                    var cnt = t.GetProperty("RendererCount");
                    var get = t.GetMethod("GetRendererAt", new[] { typeof(uint) });
                    if (cnt == null || get == null || Convert.ToUInt32(cnt.GetValue(view)) == 0)
                        return;
                    object r = get.Invoke(view, new object[] { 0u });
                    if (r == null) return;
                    premProcurado = true;
                    var prop = r.GetType().GetProperty("BlendPreMultipliedAlpha");
                    if (prop == null || !prop.CanWrite) return;
                    premRend = r; premProp = prop; premOrig = prop.GetValue(r);
                }
                if (premProp == null || on == premLigado) return;
                premProp.SetValue(premRend, on ? (object)true : premOrig);
                premLigado = on;
            }
            catch { premProp = null; }
        }
    }
}
