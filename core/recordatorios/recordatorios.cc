#include "rumba/recordatorios/recordatorios.h"

#include <algorithm>
#include <utility>

#include "base/functional/bind.h"
#include "base/uuid.h"
#include "base/values.h"
#include "rumba/datos/almacen.h"

namespace rumba::recordatorios {
namespace {

std::string Texto(const base::DictValue& datos, const char* clave) {
  const std::string* texto = datos.FindString(clave);
  return texto ? *texto : std::string();
}

Recordatorio DeValor(const base::DictValue& d) {
  Recordatorio r;
  r.id = Texto(d, "id");
  r.texto = Texto(d, "texto");
  r.cuando = base::Time::FromMillisecondsSinceUnixEpoch(
      static_cast<int64_t>(d.FindDouble("cuando").value_or(0)));
  r.url = Texto(d, "url");
  r.espacio = Texto(d, "espacio");
  r.hecho = d.FindBool("hecho").value_or(false);
  r.avisado = d.FindBool("avisado").value_or(false);
  return r;
}

base::DictValue AValor(const Recordatorio& r) {
  base::DictValue d;
  d.Set("id", r.id);
  d.Set("texto", r.texto);
  d.Set("cuando", static_cast<double>(r.cuando.InMillisecondsSinceUnixEpoch()));
  if (!r.url.empty()) {
    d.Set("url", r.url);
    d.Set("espacio", r.espacio);
  }
  d.Set("hecho", r.hecho);
  d.Set("avisado", r.avisado);
  return d;
}

}  // namespace

void Obtener(content::BrowserContext* contexto,
             base::OnceCallback<void(std::vector<Recordatorio>)> listo) {
  Almacen* const almacen = Almacen::Para(contexto, kAlmacen);
  if (!almacen) {
    std::move(listo).Run({});
    return;
  }
  almacen->AlCargar(base::BindOnce(
      [](Almacen* almacen,
         base::OnceCallback<void(std::vector<Recordatorio>)> listo) {
        std::vector<Recordatorio> todos;
        for (const base::Value& v : almacen->lista()) {
          if (v.is_dict()) {
            todos.push_back(DeValor(v.GetDict()));
          }
        }
        std::ranges::stable_sort(todos, std::ranges::less(),
                                 &Recordatorio::cuando);
        std::move(listo).Run(std::move(todos));
      },
      base::Unretained(almacen), std::move(listo)));
}

std::string Guardar(content::BrowserContext* contexto, Recordatorio r) {
  Almacen* const almacen = Almacen::Para(contexto, kAlmacen);
  if (!almacen) {
    return std::string();
  }
  if (r.id.empty()) {
    r.id = base::Uuid::GenerateRandomV4().AsLowercaseString();
  }
  const std::string id = r.id;
  almacen->Cambiar(base::BindOnce(
      [](base::DictValue datos, base::ListValue& lista) {
        const std::string id = Texto(datos, "id");
        for (base::Value& v : lista) {
          if (v.is_dict() && Texto(v.GetDict(), "id") == id) {
            v = base::Value(std::move(datos));
            return;
          }
        }
        lista.Append(std::move(datos));
      },
      AValor(r)));
  return id;
}

void Borrar(content::BrowserContext* contexto, const std::string& id) {
  if (Almacen* almacen = Almacen::Para(contexto, kAlmacen)) {
    almacen->Cambiar(base::BindOnce(
        [](const std::string& id, base::ListValue& lista) {
          lista.EraseIf([&](const base::Value& v) {
            return v.is_dict() && Texto(v.GetDict(), "id") == id;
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

}  // namespace rumba::recordatorios
