#include "rumba/buscadores_web/buscadores_web.h"

#include <map>
#include <memory>
#include <string>

#include "base/callback_list.h"
#include "base/functional/bind.h"
#include "base/no_destructor.h"
#include "chrome/browser/profiles/profile.h"
#include "chrome/browser/search_engines/template_url_service_factory.h"
#include "components/prefs/pref_service.h"
#include "components/search_engines/template_url.h"
#include "components/search_engines/template_url_data.h"
#include "components/search_engines/template_url_service.h"
#include "rumba/idioma/idioma.h"
#include "rumba/preferencias/preferencias.h"

namespace rumba::buscadores_web {
namespace {

// Súbelo al añadir webs nuevas: se ponen las que falten.
constexpr int kVersion = 2;

struct Web {
  const char16_t* nombre;
  const char16_t* palabra;
  const char* direccion;
  const char* icono;
  // En qué versión se añadió: las de antes, si faltan, es que se quitaron.
  int desde = 1;
};

std::vector<Web> Webs() {
  const bool espanol = idioma::EnEspanol();
  return {
      {u"Wikipedia", u"wikipedia",
       espanol ? "https://es.wikipedia.org/w/index.php?search={searchTerms}"
               : "https://en.wikipedia.org/w/index.php?search={searchTerms}",
       espanol ? "https://es.wikipedia.org/static/favicon/wikipedia.ico"
               : "https://en.wikipedia.org/static/favicon/wikipedia.ico"},
      {u"Amazon.es", u"amazon", "https://www.amazon.es/s?k={searchTerms}",
       "https://www.amazon.es/favicon.ico"},
      {u"Diccionario de la RAE", u"rae", "https://dle.rae.es/{searchTerms}",
       "https://dle.rae.es/favicon.ico"},
      {u"BOE", u"boe",
       // Tal cual lo manda el formulario del BOE: con menos campos lo rechaza.
       "https://www.boe.es/buscar/boe.php?campo%5B0%5D=ORIS&dato%5B0%5D%5B1%5D=1"
       "&dato%5B0%5D%5B2%5D=2&dato%5B0%5D%5B3%5D=3&dato%5B0%5D%5B4%5D=4"
       "&dato%5B0%5D%5B5%5D=5&dato%5B0%5D%5BT%5D=T&operador%5B0%5D=and"
       "&campo%5B1%5D=TITULOS&dato%5B1%5D={searchTerms}&operador%5B1%5D=and"
       "&campo%5B2%5D=DEM&dato%5B2%5D=&operador%5B2%5D=and&campo%5B3%5D=DOC"
       "&dato%5B3%5D=&operador%5B3%5D=and&campo%5B4%5D=NBOS&dato%5B4%5D="
       "&operador%5B4%5D=and&campo%5B5%5D=NOF&dato%5B5%5D=&operador%5B5%5D=and"
       "&operador%5B6%5D=and&campo%5B6%5D=FPU&dato%5B6%5D%5B0%5D="
       "&dato%5B6%5D%5B1%5D=&page_hits=50&sort_field%5B0%5D=FPU"
       "&sort_order%5B0%5D=desc&sort_field%5B1%5D=ORI&sort_order%5B1%5D=asc"
       "&sort_field%5B2%5D=REF&sort_order%5B2%5D=asc&accion=Buscar",
       "https://www.boe.es/favicon.ico"},
      {u"Idealista", u"idealista",
       "https://www.idealista.com/buscar/venta-viviendas/{searchTerms}/",
       "https://www.idealista.com/favicon.ico"},
      {u"YouTube", u"youtube",
       "https://www.youtube.com/results?search_query={searchTerms}",
       "https://www.youtube.com/favicon.ico"},
      {u"GitHub", u"github", "https://github.com/search?q={searchTerms}",
       "https://github.com/favicon.ico"},
      {u"Reddit", u"reddit", "https://www.reddit.com/search/?q={searchTerms}",
       "https://www.reddit.com/favicon.ico"},
      {u"Google Maps", u"maps",
       "https://www.google.com/maps/search/{searchTerms}",
       "https://www.google.com/images/branding/product/ico/maps15_bnuw3a_32dp.ico",
       2},
      {u"X", u"x.com", "https://x.com/search?q={searchTerms}",
       "https://x.com/favicon.ico", 2},
      {u"Twitch", u"twitch", "https://www.twitch.tv/search?term={searchTerms}",
       "https://www.twitch.tv/favicon.ico", 2},
      {u"Spotify", u"spotify", "https://open.spotify.com/search/{searchTerms}",
       "https://open.spotify.com/favicon.ico", 2},
      {u"Netflix", u"netflix",
       "https://www.netflix.com/search?q={searchTerms}",
       "https://www.netflix.com/favicon.ico", 2},
      {u"LinkedIn", u"linkedin",
       "https://www.linkedin.com/search/results/all/?keywords={searchTerms}",
       "https://www.linkedin.com/favicon.ico", 2},
      {u"Pinterest", u"pinterest",
       "https://www.pinterest.com/search/pins/?q={searchTerms}",
       "https://www.pinterest.com/favicon.ico", 2},
      {u"eBay", u"ebay", "https://www.ebay.es/sch/i.html?_nkw={searchTerms}",
       "https://www.ebay.es/favicon.ico", 2},
      {u"AliExpress", u"aliexpress",
       "https://es.aliexpress.com/w/wholesale.html?SearchText={searchTerms}",
       "https://es.aliexpress.com/favicon.ico", 2},
      {u"Wallapop", u"wallapop",
       "https://es.wallapop.com/search?keywords={searchTerms}",
       "https://es.wallapop.com/favicon.ico", 2},
      {u"PcComponentes", u"pccomponentes",
       "https://www.pccomponentes.com/search/?query={searchTerms}",
       "https://www.pccomponentes.com/favicon.ico", 2},
      {u"FilmAffinity", u"filmaffinity",
       "https://www.filmaffinity.com/es/search.php?stext={searchTerms}",
       "https://www.filmaffinity.com/favicon.ico", 2},
      {u"IMDb", u"imdb", "https://www.imdb.com/find/?q={searchTerms}",
       "https://www.imdb.com/favicon.ico", 2},
      {u"Stack Overflow", u"stackoverflow",
       "https://stackoverflow.com/search?q={searchTerms}",
       "https://stackoverflow.com/favicon.ico", 2},
  };
}

std::map<Profile*, base::CallbackListSubscription>& Esperas() {
  static base::NoDestructor<std::map<Profile*, base::CallbackListSubscription>>
      esperas;
  return *esperas;
}

void Anadir(Profile* perfil) {
  Esperas().erase(perfil);
  PrefService* preferencias = perfil->GetPrefs();
  const int puestos = preferencias->GetInteger(kBuscadoresWebPuestos);
  if (puestos >= kVersion) {
    return;
  }
  TemplateURLService* servicio =
      TemplateURLServiceFactory::GetForProfile(perfil);
  if (!servicio || !servicio->loaded()) {
    return;
  }
  for (const Web& web : Webs()) {
    if (web.desde <= puestos ||
        servicio->GetTemplateURLForKeyword(web.palabra)) {
      continue;  // Ya hay uno (de la persona o de antes): no se toca.
    }
    TemplateURLData datos;
    datos.SetShortName(web.nombre);
    datos.SetKeyword(web.palabra);
    datos.SetURL(web.direccion);
    datos.favicon_url = GURL(web.icono);
    datos.safe_for_autoreplace = false;
    datos.is_active = TemplateURLData::ActiveStatus::kTrue;
    servicio->Add(std::make_unique<TemplateURL>(datos));
  }
  preferencias->SetInteger(kBuscadoresWebPuestos, kVersion);
}

}  // namespace

void Poner(Profile* perfil) {
  if (!perfil || perfil->IsOffTheRecord() ||
      perfil->GetPrefs()->GetInteger(kBuscadoresWebPuestos) >= kVersion ||
      Esperas().contains(perfil)) {
    return;
  }
  TemplateURLService* servicio =
      TemplateURLServiceFactory::GetForProfile(perfil);
  if (!servicio) {
    return;
  }
  if (servicio->loaded()) {
    Anadir(perfil);
    return;
  }
  Esperas()[perfil] = servicio->RegisterOnLoadedCallback(
      base::BindOnce(&Anadir, perfil));
  servicio->Load();
}

}  // namespace rumba::buscadores_web
