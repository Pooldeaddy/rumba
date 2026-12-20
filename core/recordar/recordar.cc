#include "rumba/recordar/recordar.h"

#include <algorithm>
#include <map>
#include <memory>
#include <optional>
#include <utility>

#include "base/functional/bind.h"
#include "base/json/json_reader.h"
#include "base/strings/string_number_conversions.h"
#include "base/strings/string_util.h"
#include "base/strings/utf_string_conversions.h"
#include "base/task/cancelable_task_tracker.h"
#include "chrome/browser/browser_process.h"
#include "chrome/browser/history/history_service_factory.h"
#include "chrome/browser/profiles/profile.h"
#include "components/history/core/browser/history_service.h"
#include "components/history/core/browser/history_types.h"
#include "components/keyed_service/core/service_access_type.h"
#include "rumba/asistente/preguntar.h"
#include "rumba/idioma/idioma.h"

namespace rumba::recordar {
namespace {

constexpr size_t kMaxCandidatas = 80;
constexpr size_t kMaxElegidas = 8;
constexpr int kDiasPorDefecto = 90;

constexpr char kPalabras[] =
    "Buscas en el historial del navegador de una persona lo que describe de "
    "memoria. Saca las palabras que es probable que estén en el título o la "
    "dirección de esa página: sustantivos clave, nombres de webs, sinónimos y "
    "su traducción al inglés si ayuda (de 3 a 10, cada una de una o dos "
    "palabras, en minúsculas). Y cuántos días atrás buscar: «ayer» 2, «esta "
    "semana» 8, «la semana pasada» 15, «el mes pasado» 62, «hace poco» 30; si "
    "no dice cuándo, 90. Contesta solo con JSON: "
    "{\"palabras\": [\"...\"], \"dias\": 90}";

constexpr char kElegir[] =
    "Eliges, de una lista numerada de páginas del historial (título, web y "
    "cuándo se vio), las que encajan con lo que la persona recuerda. Pon "
    "primero la que mejor encaja. Como mucho 8; si ninguna encaja, lista "
    "vacía. Contesta solo con JSON: {\"elegidas\": [números]}";

std::u16string Hace(base::Time cuando) {
  const int dias = (base::Time::Now() - cuando).InDays();
  if (dias <= 0) {
    return idioma::Texto(u"hoy", u"today");
  }
  if (dias == 1) {
    return idioma::Texto(u"ayer", u"yesterday");
  }
  std::u16string texto = idioma::Texto(u"hace $1 días", u"$1 days ago");
  base::ReplaceFirstSubstringAfterOffset(&texto, 0, u"$1",
                                         base::NumberToString16(dias));
  return texto;
}

std::optional<base::DictValue> Json(const asistente::Respuesta& respuesta) {
  if (respuesta.fallo != asistente::Fallo::kNinguno) {
    return std::nullopt;
  }
  // Algunos modelos lo envuelven en ```json … ```.
  std::string texto = respuesta.texto;
  const size_t a = texto.find('{');
  const size_t b = texto.rfind('}');
  if (a == std::string::npos || b == std::string::npos || b < a) {
    return std::nullopt;
  }
  return base::JSONReader::ReadDict(texto.substr(a, b - a + 1),
                                    base::JSON_PARSE_CHROMIUM_EXTENSIONS);
}

// Una búsqueda en curso: vive hasta que contesta.
class Busqueda {
 public:
  Busqueda(Profile* perfil,
           std::string descripcion,
           base::OnceCallback<void(Recuerdo)> listo)
      : perfil_(perfil->GetWeakPtr()),
        descripcion_(std::move(descripcion)),
        listo_(std::move(listo)) {}

  static void Empezar(std::unique_ptr<Busqueda> yo) {
    Profile* perfil = yo->perfil_.get();
    const std::string descripcion = yo->descripcion_;
    asistente::Preguntar(perfil, kPalabras, descripcion, /*json=*/true,
                         base::BindOnce(&Busqueda::AlTenerPalabras,
                                        std::move(yo)));
  }

 private:
  static void AlTenerPalabras(std::unique_ptr<Busqueda> yo,
                              asistente::Respuesta respuesta) {
    std::optional<base::DictValue> datos = Json(respuesta);
    if (!datos) {
      yo->Terminar(respuesta.fallo == asistente::Fallo::kNinguno
                       ? "La IA no ha contestado bien. Prueba otra vez."
                       : "No se ha podido hablar con la IA de este equipo.");
      return;
    }
    if (const base::ListValue* lista = datos->FindList("palabras")) {
      for (const base::Value& v : *lista) {
        if (v.is_string() && v.GetString().size() >= 2 &&
            yo->palabras_.size() < 10) {
          yo->palabras_.push_back(base::UTF8ToUTF16(v.GetString()));
        }
      }
    }
    // Y lo escrito, tal cual, por si acaso.
    yo->palabras_.push_back(base::UTF8ToUTF16(yo->descripcion_));
    yo->dias_ = std::clamp(datos->FindInt("dias").value_or(kDiasPorDefecto), 1,
                           3650);
    Consultar(std::move(yo));
  }

  // Una consulta por palabra, de una en una.
  static void Consultar(std::unique_ptr<Busqueda> yo) {
    history::HistoryService* historial =
        yo->perfil_ ? HistoryServiceFactory::GetForProfile(
                          yo->perfil_.get(), ServiceAccessType::EXPLICIT_ACCESS)
                    : nullptr;
    if (!historial) {
      yo->Terminar("No se puede leer el historial.");
      return;
    }
    if (yo->siguiente_ >= yo->palabras_.size() ||
        yo->candidatas_.size() >= kMaxCandidatas) {
      Elegir(std::move(yo));
      return;
    }
    history::QueryOptions opciones;
    opciones.begin_time = base::Time::Now() - base::Days(yo->dias_ + 1);
    opciones.max_count = 40;
    opciones.duplicate_policy = history::QueryOptions::REMOVE_ALL_DUPLICATES;
    const std::u16string palabra = yo->palabras_[yo->siguiente_++];
    base::CancelableTaskTracker* tareas = &yo->tareas_;
    historial->QueryHistory(
        palabra, opciones,
        base::BindOnce(
            [](std::unique_ptr<Busqueda> yo, history::QueryResults resultados) {
              for (const history::URLResult& r : resultados) {
                if (yo->candidatas_.size() >= kMaxCandidatas) {
                  break;
                }
                auto& existente = yo->vistas_[r.url()];
                if (existente == 0) {
                  yo->candidatas_.push_back({r.title(), r.url(), r.visit_time()});
                  existente = yo->candidatas_.size();
                }
              }
              Consultar(std::move(yo));
            },
            std::move(yo)),
        tareas);
  }

  static void Elegir(std::unique_ptr<Busqueda> yo) {
    if (yo->candidatas_.empty()) {
      yo->Terminar("No hay nada en el historial que se parezca.");
      return;
    }
    std::string lista = "Lo que recuerda: " + yo->descripcion_ +
                        "\n\nPáginas del historial:\n";
    for (size_t i = 0; i < yo->candidatas_.size(); ++i) {
      const Pagina& p = yo->candidatas_[i];
      lista += base::NumberToString(i + 1) + ". " +
               base::UTF16ToUTF8(p.titulo.substr(0, 140)) + " — " +
               std::string(p.url.host()) + " — " +
               base::UTF16ToUTF8(Hace(p.cuando)) + "\n";
    }
    Profile* perfil = yo->perfil_.get();
    if (!perfil) {
      return;
    }
    asistente::Preguntar(perfil, kElegir, lista, /*json=*/true,
                         base::BindOnce(&Busqueda::AlElegir, std::move(yo)));
  }

  static void AlElegir(std::unique_ptr<Busqueda> yo,
                       asistente::Respuesta respuesta) {
    std::optional<base::DictValue> datos = Json(respuesta);
    const base::ListValue* elegidas =
        datos ? datos->FindList("elegidas") : nullptr;
    Recuerdo recuerdo;
    if (elegidas) {
      for (const base::Value& v : *elegidas) {
        const int n = v.is_int() ? v.GetInt() : 0;
        if (n >= 1 && static_cast<size_t>(n) <= yo->candidatas_.size() &&
            recuerdo.paginas.size() < kMaxElegidas &&
            std::ranges::none_of(recuerdo.paginas, [&](const Pagina& p) {
              return p.url == yo->candidatas_[n - 1].url;
            })) {
          recuerdo.paginas.push_back(yo->candidatas_[n - 1]);
        }
      }
    }
    if (recuerdo.paginas.empty()) {
      recuerdo.aviso = elegidas ? "Ninguna página del historial encaja."
                                : "La IA no ha contestado bien. Prueba otra vez.";
    }
    std::move(yo->listo_).Run(std::move(recuerdo));
  }

  void Terminar(const std::string& aviso) {
    Recuerdo recuerdo;
    recuerdo.aviso = aviso;
    std::move(listo_).Run(std::move(recuerdo));
  }

  base::WeakPtr<Profile> perfil_;
  std::string descripcion_;
  base::OnceCallback<void(Recuerdo)> listo_;
  std::vector<std::u16string> palabras_;
  size_t siguiente_ = 0;
  int dias_ = kDiasPorDefecto;
  std::vector<Pagina> candidatas_;
  std::map<GURL, size_t> vistas_;
  base::CancelableTaskTracker tareas_;
};

}  // namespace

void Buscar(Profile* perfil,
            const std::string& descripcion,
            base::OnceCallback<void(Recuerdo)> listo) {
  if (!perfil || perfil->IsOffTheRecord()) {
    std::move(listo).Run({"En incógnito no hay historial.", {}});
    return;
  }
  if (!asistente::HayModeloLocal(perfil)) {
    std::move(listo).Run(
        {"Hace falta una IA de este equipo: elige un modelo local en el "
         "asistente.",
         {}});
    return;
  }
  Busqueda::Empezar(
      std::make_unique<Busqueda>(perfil, descripcion, std::move(listo)));
}

}  // namespace rumba::recordar
