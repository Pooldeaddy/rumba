#include "rumba/escudos/excepciones.h"

#include "base/strings/strcat.h"
#include "base/strings/utf_string_conversions.h"
#include "components/content_settings/core/browser/host_content_settings_map.h"
#include "components/content_settings/core/common/content_settings.h"
#include "components/content_settings/core/common/content_settings_constraints.h"
#include "components/content_settings/core/common/content_settings_pattern.h"
#include "components/url_formatter/url_formatter.h"
#include "net/base/registry_controlled_domains/registry_controlled_domain.h"
#include "url/gurl.h"

namespace rumba::escudos {
namespace {

// «elpais.com» para «https://www.elpais.com/…». Vacío si es una IP o un nombre
// local.
std::string Dominio(const GURL& url) {
  return net::registry_controlled_domains::GetDomainAndRegistry(
      url, net::registry_controlled_domains::INCLUDE_PRIVATE_REGISTRIES);
}

void Cambiar(HostContentSettingsMap* mapa,
             const GURL& url,
             ContentSetting quiero,
             bool solo_sesion) {
  if (!PuedenActuar(url)) {
    return;
  }
  // Fuera todo lo que hubiera para esta web (la dirección exacta, otro
  // subdominio más general…), para que no mande sobre lo nuevo.
  for (const ContentSettingPatternSource& excepcion :
       mapa->GetSettingsForOneType(ContentSettingsType::ADS)) {
    if (excepcion.primary_pattern != ContentSettingsPattern::Wildcard() &&
        excepcion.primary_pattern.Matches(url)) {
      mapa->SetContentSettingCustomScope(
          excepcion.primary_pattern, excepcion.secondary_pattern,
          ContentSettingsType::ADS, CONTENT_SETTING_DEFAULT);
    }
  }
  if (mapa->GetContentSetting(url, GURL(), ContentSettingsType::ADS) ==
      quiero) {
    return;
  }
  const std::string dominio = Dominio(url);
  const ContentSettingsPattern patron =
      dominio.empty()
          ? ContentSettingsPattern::FromURLNoWildcard(url)
          : ContentSettingsPattern::FromString(base::StrCat({"[*.]", dominio}));
  content_settings::ContentSettingConstraints limites;
  if (solo_sesion) {
    limites.set_session_model(
        content_settings::mojom::SessionModel::USER_SESSION);
  }
  mapa->SetContentSettingCustomScope(
      patron, ContentSettingsPattern::Wildcard(), ContentSettingsType::ADS,
      quiero, limites);
}

}  // namespace

bool PuedenActuar(const GURL& url) {
  return url.SchemeIsHTTPOrHTTPS();
}

bool Quitados(const HostContentSettingsMap* mapa, const GURL& url) {
  return mapa->GetContentSetting(url, GURL(), ContentSettingsType::ADS) ==
         CONTENT_SETTING_ALLOW;
}

void Quitar(HostContentSettingsMap* mapa, const GURL& url, bool solo_sesion) {
  Cambiar(mapa, url, CONTENT_SETTING_ALLOW, solo_sesion);
}

void Poner(HostContentSettingsMap* mapa, const GURL& url) {
  Cambiar(mapa, url, CONTENT_SETTING_BLOCK, /*solo_sesion=*/false);
}

std::u16string NombreWeb(const GURL& url) {
  const std::string dominio = Dominio(url);
  return url_formatter::IDNToUnicode(dominio.empty() ? url.GetHost() : dominio);
}

}  // namespace rumba::escudos
