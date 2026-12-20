#include "rumba/notas/notas.h"

#include <algorithm>
#include <utility>

#include "base/functional/bind.h"
#include "base/json/values_util.h"
#include "base/uuid.h"
#include "base/values.h"
#include "rumba/datos/almacen.h"

namespace rumba::notas {
namespace {

constexpr char kAlmacen[] = "Notas";

std::string Texto(const base::DictValue& datos, const char* clave) {
  const std::string* texto = datos.FindString(clave);
  return texto ? *texto : std::string();
}

}  // namespace

void Obtener(content::BrowserContext* contexto,
             base::OnceCallback<void(std::vector<Nota>)> listo) {
  Almacen* const almacen = Almacen::Para(contexto, kAlmacen);
  if (!almacen) {
    std::move(listo).Run({});
    return;
  }
  almacen->AlCargar(base::BindOnce(
      [](Almacen* almacen,
         base::OnceCallback<void(std::vector<Nota>)> listo) {
        std::vector<Nota> todas;
        for (const base::Value& v : almacen->lista()) {
          const base::DictValue& datos = v.GetDict();
          todas.push_back(
              {Texto(datos, "id"), Texto(datos, "titulo"),
               Texto(datos, "texto"), Texto(datos, "url"),
               base::ValueToTime(datos.Find("fecha")).value_or(base::Time()),
               Texto(datos, "imagen")});
        }
        std::ranges::stable_sort(todas, std::ranges::greater(), &Nota::fecha);
        std::move(listo).Run(std::move(todas));
      },
      base::Unretained(almacen), std::move(listo)));
}

std::string Guardar(content::BrowserContext* contexto, Nota nota) {
  Almacen* const almacen = Almacen::Para(contexto, kAlmacen);
  if (!almacen) {
    return std::string();
  }
  if (nota.id.empty()) {
    nota.id = base::Uuid::GenerateRandomV4().AsLowercaseString();
  }
  const std::string id = nota.id;
  base::DictValue datos;
  datos.Set("id", nota.id);
  datos.Set("titulo", nota.titulo);
  datos.Set("texto", nota.texto);
  datos.Set("url", nota.url);
  if (!nota.imagen.empty()) {
    datos.Set("imagen", nota.imagen);
  }
  datos.Set("fecha", base::TimeToValue(base::Time::Now()));
  almacen->Cambiar(base::BindOnce(
      [](base::DictValue datos, base::ListValue& lista) {
        const std::string id = Texto(datos, "id");
        for (base::Value& v : lista) {
          if (Texto(v.GetDict(), "id") == id) {
            v = base::Value(std::move(datos));
            return;
          }
        }
        lista.Append(std::move(datos));
      },
      std::move(datos)));
  return id;
}

void Borrar(content::BrowserContext* contexto, const std::string& id) {
  if (Almacen* almacen = Almacen::Para(contexto, kAlmacen)) {
    almacen->Cambiar(base::BindOnce(
        [](const std::string& id, base::ListValue& lista) {
          lista.EraseIf([&](const base::Value& v) {
            return Texto(v.GetDict(), "id") == id;
          });
        },
        id));
  }
}

base::CallbackListSubscription AlCambiar(content::BrowserContext* contexto,
                                         base::RepeatingClosure aviso) {
  Almacen* const almacen = Almacen::Para(contexto, kAlmacen);
  return almacen ? almacen->AlCambiar(std::move(aviso))
                 : base::CallbackListSubscription();
}

}  // namespace rumba::notas
