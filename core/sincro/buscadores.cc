// Los buscadores que añade la persona, cada uno con su palabra clave por
// identificador, y cuál es el predeterminado. Los que trae Rumba de serie no
// viajan: están ya en todos los equipos.

#include "rumba/sincro/buscadores.h"

#include <algorithm>
#include <memory>
#include <optional>
#include <string>
#include <utility>

#include "base/json/json_reader.h"
#include "base/json/json_writer.h"
#include "base/strings/utf_string_conversions.h"
#include "base/values.h"
#include "chrome/browser/profiles/profile.h"
#include "chrome/browser/search_engines/template_url_service_factory.h"
#include "components/search_engines/template_url.h"
#include "components/search_engines/template_url_data.h"
#include "components/search_engines/template_url_service.h"
#include "url/gurl.h"

namespace rumba::sincro::buscadores {
namespace {

// Ninguna palabra clave lleva espacios.
constexpr char kPredeterminado[] = "el predeterminado";

TemplateURLService* Servicio(Profile* perfil) {
  return TemplateURLServiceFactory::GetForProfile(perfil);
}

bool EsDeLaPersona(const TemplateURL* buscador) {
  return buscador->type() == TemplateURL::NORMAL &&
         buscador->prepopulate_id() == 0 &&
         buscador->data().starter_pack_id == 0 &&
         !buscador->safe_for_autoreplace();
}

std::string TextoDe(const base::DictValue& valor) {
  return base::WriteJson(valor).value_or(std::string());
}

base::DictValue ValorDe(const TemplateURLData& datos) {
  base::DictValue valor;
  valor.Set("n", datos.short_name());
  valor.Set("u", datos.url());
  valor.Set("s", datos.suggestions_url);
  valor.Set("i", datos.favicon_url.is_valid() ? datos.favicon_url.spec()
                                              : std::string());
  valor.Set("a", datos.is_active == TemplateURLData::ActiveStatus::kTrue);
  return valor;
}

void PonerPredeterminado(TemplateURLService* servicio,
                         const base::DictValue& valor) {
  TemplateURL* elegido = nullptr;
  if (const std::optional<int> id = valor.FindInt("p")) {
    for (TemplateURL* buscador : servicio->GetTemplateURLs()) {
      if (buscador->prepopulate_id() == *id) {
        elegido = buscador;
        break;
      }
    }
  } else if (const std::string* palabra = valor.FindString("k")) {
    elegido = servicio->GetTemplateURLForKeyword(base::UTF8ToUTF16(*palabra));
  }
  if (elegido && elegido != servicio->GetDefaultSearchProvider() &&
      servicio->CanMakeDefault(elegido)) {
    servicio->SetUserSelectedDefaultSearchProvider(elegido);
  }
}

}  // namespace

bool Listos(Profile* perfil) {
  TemplateURLService* const servicio = Servicio(perfil);
  return servicio && servicio->loaded();
}

void Hacer(Profile* perfil, lateral::Foto& foto) {
  TemplateURLService* const servicio = Servicio(perfil);
  for (const TemplateURL* buscador : servicio->GetTemplateURLs()) {
    if (!EsDeLaPersona(buscador)) {
      continue;
    }
    foto[{kTipo, base::UTF16ToUTF8(buscador->keyword())}] =
        TextoDe(ValorDe(buscador->data()));
  }
  // El de serie no se dice: así no pisa el que se haya elegido en otro equipo.
  const TemplateURL* const elegido = servicio->GetDefaultSearchProvider();
  if (elegido && servicio->default_search_provider_source() ==
                     DefaultSearchManager::FROM_USER) {
    base::DictValue valor;
    if (elegido->prepopulate_id() > 0) {
      valor.Set("p", elegido->prepopulate_id());
    } else {
      valor.Set("k", elegido->keyword());
    }
    foto[{kTipo, kPredeterminado}] = TextoDe(valor);
  }
}

void Aplicar(Profile* perfil, const Registro& registro) {
  TemplateURLService* const servicio = Servicio(perfil);
  if (!servicio || !servicio->loaded() || registro.tipo != kTipo) {
    return;
  }
  std::optional<base::DictValue> valor;
  if (registro.valor) {
    valor = base::JSONReader::ReadDict(*registro.valor, base::JSON_PARSE_RFC);
    if (!valor) {
      return;
    }
  }
  if (registro.id == kPredeterminado) {
    if (valor) {
      PonerPredeterminado(servicio, *valor);
    }
    return;
  }
  const std::u16string palabra = base::UTF8ToUTF16(registro.id);
  TemplateURL* const actual = servicio->GetTemplateURLForKeyword(palabra);
  if (actual && !EsDeLaPersona(actual)) {
    return;
  }
  if (!valor) {
    if (actual && actual != servicio->GetDefaultSearchProvider()) {
      servicio->Remove(actual);
    }
    return;
  }
  const std::string* const nombre = valor->FindString("n");
  const std::string* const direccion = valor->FindString("u");
  if (palabra.empty() || !nombre || nombre->empty() || !direccion ||
      direccion->empty()) {
    return;
  }
  if (actual && ValorDe(actual->data()) == *valor) {
    return;
  }
  TemplateURLData datos;
  datos.SetShortName(base::UTF8ToUTF16(*nombre));
  datos.SetKeyword(palabra);
  datos.SetURL(*direccion);
  const std::string* const sugerencias = valor->FindString("s");
  datos.suggestions_url = sugerencias ? *sugerencias : std::string();
  const std::string* const icono = valor->FindString("i");
  datos.favicon_url = icono ? GURL(*icono) : GURL();
  datos.safe_for_autoreplace = false;
  datos.is_active = valor->FindBool("a").value_or(true)
                        ? TemplateURLData::ActiveStatus::kTrue
                        : TemplateURLData::ActiveStatus::kFalse;
  // Solo direcciones de web: nada de javascript: ni archivos del equipo.
  auto nuevo = std::make_unique<TemplateURL>(datos);
  const GURL prueba = nuevo->GenerateSearchURL(servicio->search_terms_data());
  if (!prueba.SchemeIsHTTPOrHTTPS()) {
    return;
  }
  if (actual) {
    if (actual == servicio->GetDefaultSearchProvider()) {
      servicio->ResetTemplateURL(actual, datos.short_name(), palabra,
                                 *direccion);
      return;
    }
    servicio->Remove(actual);
  }
  servicio->Add(std::move(nuevo));
}

}  // namespace rumba::sincro::buscadores
