#include "rumba/sincro/diario.h"

#include <algorithm>
#include <optional>

#include "base/containers/span.h"
#include "base/files/file_util.h"
#include "base/functional/bind.h"
#include "base/json/json_reader.h"
#include "base/strings/strcat.h"
#include "base/strings/string_number_conversions.h"
#include "base/strings/string_util.h"
#include "base/strings/stringprintf.h"
#include "base/time/time.h"
#include "base/values.h"
#include "crypto/hash.h"
#include "rumba/sincro/mezcla.h"

namespace rumba::sincro {
namespace {

constexpr int64_t kMaximo = 1024 * 1024;
constexpr int kNivelMaximo = 16;
// De un cambio muy grande bastan las primeras.
constexpr size_t kDiferencias = 60;

void Escribir(const base::FilePath& ruta, const std::string& linea) {
  if (base::GetFileSize(ruta).value_or(0) > kMaximo) {
    base::ReplaceFile(ruta,
                      ruta.InsertBeforeExtensionASCII(" anterior"), nullptr);
  }
  if (!base::PathExists(ruta)) {
    base::WriteFile(ruta, linea);
  } else {
    base::AppendToFile(ruta, linea);
  }
}

struct Web {
  std::string url;
  std::string nombre;
  std::string titulo;
  std::string padre;
};

struct Contenido {
  std::vector<Web> webs;
  std::map<std::string, std::string> carpetas;  // Su nombre.
  std::string nombre;
  int color = 0;
};

std::string Texto(const base::DictValue& dict, std::string_view clave) {
  const std::string* texto = dict.FindString(clave);
  return texto ? *texto : std::string();
}

void LeerLista(const base::ListValue& lista,
               const std::string& padre,
               Contenido& contenido,
               int nivel) {
  for (const base::Value& valor : lista) {
    const base::DictValue* dict = valor.GetIfDict();
    if (!dict) {
      continue;
    }
    if (const std::string* id = dict->FindString("id")) {
      contenido.carpetas[*id] = Texto(*dict, "n");
      if (const base::ListValue* hijos = dict->FindList("h");
          hijos && nivel < kNivelMaximo) {
        LeerLista(*hijos, *id, contenido, nivel + 1);
      }
    } else if (dict->FindString("u")) {
      contenido.webs.push_back(
          {Texto(*dict, "u"), Texto(*dict, "n"), Texto(*dict, "t"), padre});
    }
  }
}

Contenido Leer(const std::string& texto) {
  Contenido contenido;
  const std::optional<base::Value> valor =
      base::JSONReader::Read(texto, base::JSON_PARSE_RFC);
  if (!valor) {
    return contenido;
  }
  if (valor->is_list()) {
    LeerLista(valor->GetList(), std::string(), contenido, 0);
  } else if (valor->is_dict()) {
    contenido.nombre = Texto(valor->GetDict(), "n");
    contenido.color = valor->GetDict().FindInt("c").value_or(0);
    if (const base::ListValue* lista = valor->GetDict().FindList("f")) {
      LeerLista(*lista, std::string(), contenido, 0);
    }
  }
  return contenido;
}

}  // namespace

Diario::Diario(base::FilePath ruta,
               std::string sal,
               scoped_refptr<base::SequencedTaskRunner> archivo)
    : ruta_(std::move(ruta)),
      sal_(std::move(sal)),
      archivo_(std::move(archivo)) {}

Diario::~Diario() = default;

void Diario::Apuntar(std::string_view linea) {
  base::Time::Exploded hora;
  base::Time::Now().LocalExplode(&hora);
  archivo_->PostTask(
      FROM_HERE,
      base::BindOnce(
          &Escribir, ruta_,
          base::StrCat({base::StringPrintf(
                            "%04d-%02d-%02d %02d:%02d:%02d.%03d  ", hora.year,
                            hora.month, hora.day_of_month, hora.hour,
                            hora.minute, hora.second, hora.millisecond),
                        linea, "\n"})));
}

void Diario::Estado(const std::string& clave, const std::string& linea) {
  std::string& ultima = estados_[clave];
  if (ultima != linea) {
    ultima = linea;
    Apuntar(linea);
  }
}

std::string Diario::Huella(std::string_view texto) const {
  if (texto.empty()) {
    return "-";
  }
  const auto resumen = crypto::hash::Sha256(
      base::as_byte_span(base::StrCat({"registro:", sal_, ":", texto})));
  return base::HexEncodeLower(base::span(resumen).first<3u>());
}

std::string Diario::Cual(const std::string& tipo, const std::string& id) const {
  return tipo == "espacio" ? base::StrCat({"espacio ", id.substr(0, 6)}) : tipo;
}

std::vector<std::string> Diario::Diferencias(const std::string& antes,
                                             const std::string& ahora) const {
  const Contenido a = Leer(antes);
  const Contenido b = Leer(ahora);
  std::vector<std::string> lineas;
  if (a.nombre != b.nombre) {
    lineas.push_back(base::StrCat({"nombre del espacio ", Huella(a.nombre),
                                   " -> ", Huella(b.nombre)}));
  }
  if (a.color != b.color) {
    lineas.push_back(base::StrCat({"color ", base::NumberToString(a.color),
                                   " -> ", base::NumberToString(b.color)}));
  }
  for (const auto& [id, nombre] : b.carpetas) {
    const auto suya = a.carpetas.find(id);
    if (suya == a.carpetas.end()) {
      lineas.push_back(base::StrCat({"+ carpeta ", id.substr(0, 6)}));
    } else if (suya->second != nombre) {
      lineas.push_back(base::StrCat({"carpeta ", id.substr(0, 6), ": nombre ",
                                     Huella(suya->second), " -> ",
                                     Huella(nombre)}));
    }
  }
  for (const auto& [id, nombre] : a.carpetas) {
    if (!b.carpetas.contains(id)) {
      lineas.push_back(base::StrCat({"- carpeta ", id.substr(0, 6)}));
    }
  }
  // Cada web con la suya: primero la que se llama igual.
  std::vector<const Web*> libres;
  for (const Web& web : a.webs) {
    libres.push_back(&web);
  }
  std::map<const Web*, const Web*> parejas;
  for (const bool con_nombre : {true, false}) {
    for (const Web& web : b.webs) {
      if (parejas.contains(&web)) {
        continue;
      }
      const auto suya = std::ranges::find_if(libres, [&](const Web* otra) {
        return otra->url == web.url &&
               (!con_nombre || otra->nombre == web.nombre);
      });
      if (suya != libres.end()) {
        parejas[&web] = *suya;
        libres.erase(suya);
      }
    }
  }
  for (const Web& web : b.webs) {
    const std::string cual = base::StrCat({"web ", Huella(web.url)});
    const auto suya = parejas.find(&web);
    if (suya == parejas.end()) {
      lineas.push_back(
          base::StrCat({"+ ", cual, " nombre ", Huella(web.nombre)}));
      continue;
    }
    if (suya->second->nombre != web.nombre) {
      lineas.push_back(base::StrCat({cual, ": nombre ",
                                     Huella(suya->second->nombre), " -> ",
                                     Huella(web.nombre)}));
    }
    if (suya->second->titulo != web.titulo) {
      lineas.push_back(base::StrCat({cual, ": título"}));
    }
    if (suya->second->padre != web.padre) {
      lineas.push_back(base::StrCat({cual, ": carpeta ",
                                     web.padre.empty() ? "ninguna"
                                                       : web.padre.substr(0, 6)}));
    }
  }
  for (const Web* web : libres) {
    lineas.push_back(base::StrCat({"- web ", Huella(web->url)}));
  }
  return lineas;
}

void Diario::Cambio(std::string_view que, const Registro& registro) {
  std::string& ultimo = ultimos_[{registro.tipo, registro.id}];
  std::vector<std::string> lineas;
  if (!registro.valor) {
    lineas.push_back("borrado");
    ultimo.clear();
  } else {
    std::string valor = mezcla::Limpiar(*registro.valor);
    lineas = Diferencias(ultimo, valor);
    ultimo = std::move(valor);
  }
  const size_t todas = lineas.size();
  if (todas > kDiferencias) {
    lineas.resize(kDiferencias);
    lineas.push_back(base::StrCat(
        {"y ", base::NumberToString(todas - kDiferencias), " más"}));
  }
  Apuntar(base::StrCat(
      {que, " ", Cual(registro.tipo, registro.id), " [",
       base::NumberToString(registro.marca.contador), " de ",
       registro.marca.dispositivo.substr(0, 4), "]: ",
       lineas.empty() ? "sin cambios a la vista"
                      : base::JoinString(lineas, "; ")}));
}

void Diario::Partir(const Registro& registro) {
  if (!registro.valor) {
    return;
  }
  std::string valor = mezcla::Limpiar(*registro.valor);
  const Contenido contenido = Leer(valor);
  const auto con_nombre = std::ranges::count_if(
      contenido.webs, [](const Web& web) { return !web.nombre.empty(); });
  Apuntar(base::StrCat(
      {"guardado ", Cual(registro.tipo, registro.id), ": ",
       base::NumberToString(contenido.webs.size()), " webs, ",
       base::NumberToString(con_nombre), " con nombre puesto, ",
       base::NumberToString(contenido.carpetas.size()), " carpetas"}));
  ultimos_[{registro.tipo, registro.id}] = std::move(valor);
}

void Diario::Puesto(const std::string& tipo,
                    const std::string& id,
                    const std::string& pedido,
                    const std::string& visto) {
  std::vector<std::string> lineas = Diferencias(pedido, visto);
  // Las webs cambian solas de título.
  std::erase_if(lineas, [](const std::string& linea) {
    return linea.ends_with(": título");
  });
  if (lineas.size() > kDiferencias) {
    lineas.resize(kDiferencias);
  }
  Apuntar(base::StrCat({"puesto en la ventana ", Cual(tipo, id), ": ",
                        lineas.empty() ? "coincide" : "NO COINCIDE: ",
                        base::JoinString(lineas, "; ")}));
}

}  // namespace rumba::sincro
