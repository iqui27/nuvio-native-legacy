#include "medidas.h"
#include <assert.h>
#include <stdio.h>

#ifdef NV_IOS
#include "../src/telefonecartao.h"

IosArea ios_area;

static void conferirGuia(IosArea area, float largura) {
  ios_area = area;
  float escala = ios_escala(area, largura);
  TelefoneCartao guia = {0};
  for (int quantidade = 1; quantidade <= 3; quantidade++) {
    telefonecartao_medir(&guia, largura, area.altura * escala, quantidade);
    assert(guia.corpo.h > 0 && guia.corpo.y >= area.topo * escala);
    float fim = guia.corpo.y + guia.corpo.h;
    for (int indice = 0; indice < quantidade; indice++) {
      GfxRect acao = telefonecartao_botao_r(&guia, indice);
      assert(acao.y > fim && acao.h >= NV_IOS_ALVO_PT * escala);
      assert(acao.x >= area.esquerda * escala);
      assert(acao.x + acao.w <= largura - area.direita * escala);
      fim = acao.y + acao.h;
    }
    assert(fim <= (area.altura - area.base) * escala);
  }
}
#endif

static void proximo(float valor, float esperado) {
  assert(fabsf(esperado - valor) < 0.01f);
}

static void conferir(IosArea area) {
  float topo = ios_detalhe_botao(area);
  float largura = ios_detalhe_largura(area);
  float centro = ios_area_centro(area);
  assert(topo >= area.topo + NV_IOS_LOGO_ALTURA_PT);
  assert(topo + NV_IOS_ALVO_PT <= area.altura - area.base);
  assert(centro - largura * 0.5f >= area.esquerda);
  assert(centro + largura * 0.5f <= area.largura - area.direita);
  assert(ios_detalhe_secoes(area) > topo + 228);
  assert(ios_home_fileira(area) + NV_IOS_ALVO_PT <= area.altura - area.base);
  assert(ios_home_fileira(area) > area.topo + NV_IOS_LOGO_ALTURA_PT);
}

int main(void) {
  IosArea telefone = {402, 874, 0, 62, 0, 34, 1};
  IosArea externo = {466, 678, 0, 32, 64, 14, 1};
  IosArea interno = {951, 669, 68, 20, 14, 20, 1};
  conferir(telefone);
  conferir(externo);
  conferir(interno);
  proximo(ios_home_fileira(telefone), 651.13f);
  proximo(ios_detalhe_botao(telefone), 458.85f);
  proximo(ios_detalhe_largura(telefone), 304);
  proximo(ios_detalhe_largura(externo), 232);
  proximo(ios_detalhe_botao(externo), 596);
  proximo(ios_area_centro(externo), 201);
  proximo(ios_area_centro(interno), 502.5f);
  proximo(ios_escala(telefone, 1206), 3);
  proximo(ios_escala((IosArea){0}, 466), 1);
  ios_area_dividir(&interno, 475.5f, 0, 475.5f, 669);
  proximo(ios_area_util(interno), 869);
  ios_area_dividir(&interno, 463.5f, 0, 487.5f, 669);
  proximo(ios_area_util(interno), 395.5f);
  conferir(interno);
#ifdef NV_IOS
  telefone.base = 83;
  conferirGuia(telefone, 1080);
  conferirGuia(externo, 1080);
  conferirGuia(interno, 1536);
  puts("PASS iOS: guia inicial, três painéis, uma a três ações de 44 pt ou mais");
#endif
  ios_area_dividir(&telefone, 0, 425, 402, 449);
  proximo(telefone.topo, 449);
  conferir(telefone);
  telefone.texto = 2.1f;
  proximo(ios_texto(telefone), 1.3f);
  conferir(telefone);
  proximo(ios_reposicionar(45, 60, 80, 100), 60);
  proximo(ios_reposicionar(60, 80, 60, 100), 45);
  proximo(ios_reposicionar(160, 100, 200, 210), 210);
  proximo(ios_reposicionar(-20, 0, 100, 220), 0);
  puts("PASS iOS: insets, dobra, escala, destaque, ações, seções e rolagem");
  return 0;
}
