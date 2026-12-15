#include "rumba/archivo/archivo.h"

#include <algorithm>
#include <utility>

#include "base/functional/bind.h"
#include "base/json/values_util.h"
#include "base/strings/utf_string_conversions.h"
#include "base/uuid.h"
#include "base/values.h"
#include "components/prefs/pref_registry_simple.h"
#include "rumba/datos/almacen.h"
#include "url/gurl.h"

namespace rumba::archivo {
namespace {

constexpr char kAlmacen[] = "Archivo";
// Las más antiguas se van quitando.
constexpr size_t kMaximo = 1000;

std::string Texto(const base::DictValue& datos, const char* clave) {
  const std::string* texto = datos.FindString(clave);
  return texto ? *texto : std::string();
}

base::Time FechaDe(const base::DictValue& datos) {
  return base::ValueToTime(datos.Find("fecha")).value_or(base::Time());
}

}  // namespace

void RegistrarPreferencias(PrefRegistrySimple* registro) {
  registro->RegisterIntegerPref(kPrefHoras, 24);
  registro->RegisterTimePref(kPrefDesde, base::Time());
}

void Anadir(content::BrowserContext* contexto,
            const std::u16string& titulo,
            const GURL& url,
            const std::u16string& espacio) {
  Almacen* const almacen = Almacen::Para(contexto, kAlmacen);
  if (!almacen || !url.SchemeIsHTTPOrHTTPS()) {
    return;
  }
  base::DictValue nueva;
  nueva.Set("id", base::Uuid::GenerateRandomV4().AsLowercaseString());
  nueva.Set("titulo", base::UTF16ToUTF8(titulo));
  nueva.Set("url", url.spec());
  nueva.Set("espacio", base::UTF16ToUTF8(espacio));
  nueva.Set("fecha", base::TimeToValue(base::Time::Now()));
  almacen->Cambiar(base::BindOnce(
      [](base::DictValue nueva, base::ListValue& lista) {
        // La misma página en el mismo espacio, una sola vez: la última.
        const std::string url = Texto(nueva, "url");
        const std::string espacio = Texto(nueva, "espacio");
        lista.EraseIf([&](const base::Value& v) {
          return Texto(v.GetDict(), "url") == url &&
                 Texto(v.GetDict(), "espacio") == espacio;
        });
        lista.Append(std::move(nueva));
        while (lista.size() > kMaximo) {
          lista.erase(lista.begin());
        }
      },
      std::move(nueva)));
}

void Obtener(content::BrowserContext* contexto,
             base::OnceCallback<void(std::vector<Archivada>)> listo) {
  Almacen* const almacen = Almacen::Para(contexto, kAlmacen);
  if (!almacen) {
    std::move(listo).Run({});
    return;
  }
  almacen->AlCargar(base::BindOnce(
      [](Almacen* almacen,
         base::OnceCallback<void(std::vector<Archivada>)> listo) {
        std::vector<Archivada> todas;
        for (const base::Value& v : almacen->lista()) {
          const base::DictValue& datos = v.GetDict();
          todas.push_back({Texto(datos, "id"), Texto(datos, "titulo"),
                           Texto(datos, "url"), Texto(datos, "espacio"),
                           FechaDe(datos)});
        }
        std::ranges::reverse(todas);
        std::move(listo).Run(std::move(todas));
      },
      base::Unretained(almacen), std::move(listo)));
}

void Quitar(content::BrowserContext* contexto,
            const std::vector<std::string>& ids) {
  if (Almacen* almacen = Almacen::Para(contexto, kAlmacen)) {
    almacen->Cambiar(base::BindOnce(
        [](const std::vector<std::string>& ids, base::ListValue& lista) {
          lista.EraseIf([&](const base::Value& v) {
            return std::ranges::contains(ids, Texto(v.GetDict(), "id"));
          });
        },
        ids));
  }
}

void Vaciar(content::BrowserContext* contexto) {
  if (Almacen* almacen = Almacen::Para(contexto, kAlmacen)) {
    almacen->Cambiar(
        base::BindOnce([](base::ListValue& lista) { lista.clear(); }));
  }
}

void BorrarEntre(content::BrowserContext* contexto,
                 base::Time desde,
                 base::Time hasta) {
  if (Almacen* almacen = Almacen::Para(contexto, kAlmacen)) {
    almacen->Cambiar(base::BindOnce(
        [](base::Time desde, base::Time hasta, base::ListValue& lista) {
          lista.EraseIf([&](const base::Value& v) {
            const base::Time fecha = FechaDe(v.GetDict());
            return fecha >= desde && fecha <= hasta;
          });
        },
        desde, hasta));
  }
}

base::CallbackListSubscription AlCambiar(content::BrowserContext* contexto,
                                         base::RepeatingClosure aviso) {
  Almacen* const almacen = Almacen::Para(contexto, kAlmacen);
  return almacen ? almacen->AlCambiar(std::move(aviso))
                 : base::CallbackListSubscription();
}

}  // namespace rumba::archivo
