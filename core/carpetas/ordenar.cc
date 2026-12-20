#include "rumba/carpetas/ordenar.h"

#include <map>
#include <set>
#include <utility>
#include <vector>

#include "base/functional/bind.h"
#include "base/json/json_reader.h"
#include "base/no_destructor.h"
#include "base/strings/strcat.h"
#include "base/strings/string_number_conversions.h"
#include "base/strings/utf_string_conversions.h"
#include "base/task/single_thread_task_runner.h"
#include "base/time/time.h"
#include "base/values.h"
#include "chrome/browser/profiles/profile.h"
#include "chrome/browser/ui/browser_window/public/browser_window_interface.h"
#include "chrome/browser/ui/tabs/tab_group_model.h"
#include "chrome/browser/ui/tabs/tab_strip_model.h"
#include "chrome/browser/ui/tabs/tab_strip_model_delegate.h"
#include "components/tabs/public/tab_interface.h"
#include "content/public/browser/web_contents.h"
#include "rumba/asistente/abrir.h"
#include "rumba/asistente/preguntar.h"
#include "rumba/carpetas/carpetas.h"
#include "rumba/idioma/idioma.h"

namespace rumba::carpetas {
namespace {

constexpr int kMinimo = 3;
constexpr int kMaximo = 60;
constexpr base::TimeDelta kParaDeshacer = base::Seconds(30);
constexpr base::TimeDelta kAviso = base::Seconds(4);

struct Orden {
  EstadoOrden estado = EstadoOrden::kNada;
  std::vector<std::string> carpetas;
  std::vector<tabs::TabHandle> pestanas;
  int turno = 0;
};

std::map<tab_groups::TabGroupId, Orden>& Ordenes() {
  static base::NoDestructor<std::map<tab_groups::TabGroupId, Orden>> o;
  return *o;
}

base::RepeatingClosureList& Avisos() {
  static base::NoDestructor<base::RepeatingClosureList> a;
  return *a;
}

void PonerEstado(const tab_groups::TabGroupId& espacio, EstadoOrden estado) {
  Orden& orden = Ordenes()[espacio];
  orden.estado = estado;
  const int turno = ++orden.turno;
  Avisos().Notify();
  if (estado == EstadoOrden::kNada || estado == EstadoOrden::kPensando) {
    return;
  }
  // Los avisos y «Deshacer» se van solos.
  base::SingleThreadTaskRunner::GetCurrentDefault()->PostDelayedTask(
      FROM_HERE,
      base::BindOnce(
          [](tab_groups::TabGroupId espacio, int turno) {
            auto it = Ordenes().find(espacio);
            if (it != Ordenes().end() && it->second.turno == turno) {
              Ordenes().erase(it);
              Avisos().Notify();
            }
          },
          espacio, turno),
      estado == EstadoOrden::kHecho ? kParaDeshacer : kAviso);
}

TabStripModel* ModeloDe(const base::WeakPtr<BrowserWindowInterface>& ventana) {
  return ventana ? ventana->GetTabStripModel() : nullptr;
}

void AlContestar(base::WeakPtr<BrowserWindowInterface> ventana,
                 tab_groups::TabGroupId espacio,
                 std::vector<tabs::TabHandle> pestanas,
                 asistente::Respuesta respuesta) {
  TabStripModel* modelo = ModeloDe(ventana);
  if (!modelo || !modelo->group_model()->ContainsTabGroup(espacio)) {
    Ordenes().erase(espacio);
    Avisos().Notify();
    return;
  }
  if (respuesta.fallo == asistente::Fallo::kSinModeloLocal) {
    PonerEstado(espacio, EstadoOrden::kSinModelo);
    asistente::Abrir(ventana.get());
    return;
  }
  std::optional<base::Value> json = base::JSONReader::Read(
      respuesta.texto, base::JSON_PARSE_CHROMIUM_EXTENSIONS);
  const base::DictValue* raiz = json ? json->GetIfDict() : nullptr;
  const base::ListValue* lista = raiz ? raiz->FindList("carpetas") : nullptr;
  Orden& orden = Ordenes()[espacio];
  orden.carpetas.clear();
  orden.pestanas.clear();
  std::set<size_t> usadas;
  const base::ListValue vacia;
  for (const base::Value& v : lista ? *lista : vacia) {
    const base::DictValue* carpeta = v.GetIfDict();
    const std::string* nombre = carpeta ? carpeta->FindString("nombre") : nullptr;
    const base::ListValue* numeros =
        carpeta ? carpeta->FindList("pestanas") : nullptr;
    if (!nombre || nombre->empty() || !numeros) {
      continue;
    }
    std::vector<tabs::TabHandle> dentro;
    for (const base::Value& n : *numeros) {
      const std::optional<int> i = n.GetIfInt();
      if (!i || *i < 1 || static_cast<size_t>(*i) > pestanas.size() ||
          usadas.contains(*i - 1)) {
        continue;
      }
      const tabs::TabHandle pestana = pestanas[*i - 1];
      const int indice = modelo->GetIndexOfTab(pestana);
      // Sigue en el espacio y entre las del día.
      if (indice == TabStripModel::kNoTab ||
          modelo->GetTabGroupForTab(indice) != espacio ||
          FijadaEn(modelo, indice) || modelo->IsTabPinned(indice)) {
        continue;
      }
      usadas.insert(*i - 1);
      dentro.push_back(pestana);
    }
    if (dentro.size() < 2) {
      continue;
    }
    std::u16string titulo = base::UTF8ToUTF16(nombre->substr(0, 40));
    orden.carpetas.push_back(Crear(modelo, dentro, titulo));
    orden.pestanas.insert(orden.pestanas.end(), dentro.begin(), dentro.end());
  }
  PonerEstado(espacio, orden.carpetas.empty() ? EstadoOrden::kSinCambios
                                        : EstadoOrden::kHecho);
}

void DeshacerOrden(TabStripModel* modelo, const tab_groups::TabGroupId& espacio) {
  Orden orden = std::move(Ordenes()[espacio]);
  Ordenes().erase(espacio);
  for (const std::string& id : orden.carpetas) {
    carpetas::Deshacer(modelo, id);
  }
  std::vector<tabs::TabHandle> vivas;
  for (const tabs::TabHandle& pestana : orden.pestanas) {
    if (modelo->GetIndexOfTab(pestana) != TabStripModel::kNoTab) {
      vivas.push_back(pestana);
    }
  }
  Fijar(modelo, vivas, /*fijar=*/false);
  Avisos().Notify();
}

}  // namespace

void OrdenarODeshacer(TabStripModel* modelo,
                      const tab_groups::TabGroupId& espacio) {
  const EstadoOrden estado = EstadoDe(espacio);
  if (estado == EstadoOrden::kHecho) {
    DeshacerOrden(modelo, espacio);
    return;
  }
  if (estado == EstadoOrden::kPensando) {
    return;
  }
  std::vector<tabs::TabHandle> pestanas;
  std::string lista;
  for (int i = 0; i < modelo->count() && pestanas.size() < kMaximo; ++i) {
    if (modelo->GetTabGroupForTab(i) != espacio || FijadaEn(modelo, i) ||
        modelo->IsTabPinned(i)) {
      continue;
    }
    content::WebContents* web = modelo->GetWebContentsAt(i);
    pestanas.push_back(modelo->GetTabAtIndex(i)->GetHandle());
    base::StrAppend(&lista,
                    {base::NumberToString(pestanas.size()), ". ",
                     base::UTF16ToUTF8(web->GetTitle()).substr(0, 120), " — ",
                     web->GetLastCommittedURL().host(), "\n"});
  }
  if (pestanas.size() < kMinimo) {
    PonerEstado(espacio, EstadoOrden::kSinCambios);
    return;
  }
  const idioma::Idioma lengua = idioma::Actual();
  const std::string instrucciones = base::StrCat(
      {"You sort the open tabs of a web browser into folders by topic. Reply "
       "only with JSON like {\"carpetas\": [{\"nombre\": \"Viaje a Lisboa\", "
       "\"pestanas\": [1, 4]}]}. Rules: 2 to 6 folders; at least 2 tabs in "
       "each; short names of 1 to 3 words, without emojis, written in ",
       lengua == idioma::Idioma::kEspanol     ? "Spanish"
       : lengua == idioma::Idioma::kPortugues ? "Portuguese"
       : lengua == idioma::Idioma::kFrances   ? "French"
                                              : "English",
       "; each tab number in one folder at most; leave out the tabs that do "
       "not fit any folder."});
  PonerEstado(espacio, EstadoOrden::kPensando);
  Profile* perfil = modelo->profile();
  asistente::Preguntar(
      perfil, instrucciones, lista, /*json=*/true,
      base::BindOnce(&AlContestar,
                     modelo->delegate()->GetBrowserWindowInterface()->GetWeakPtr(),
                     espacio, std::move(pestanas)));
}

EstadoOrden EstadoDe(const tab_groups::TabGroupId& espacio) {
  auto it = Ordenes().find(espacio);
  return it == Ordenes().end() ? EstadoOrden::kNada : it->second.estado;
}

std::u16string TextoOrden(const tab_groups::TabGroupId& espacio) {
  switch (EstadoDe(espacio)) {
    case EstadoOrden::kNada:
      return idioma::Texto(u"Ordenar", u"Tidy");
    case EstadoOrden::kPensando:
      return idioma::Texto(u"Ordenando…", u"Tidying…");
    case EstadoOrden::kHecho:
      return idioma::Texto(u"Deshacer", u"Undo");
    case EstadoOrden::kSinModelo:
      return idioma::Texto(u"Necesita IA local", u"Needs local AI");
    case EstadoOrden::kSinCambios:
      return idioma::Texto(u"Nada que ordenar", u"Nothing to tidy");
  }
}

base::CallbackListSubscription AlCambiarOrden(base::RepeatingClosure aviso) {
  return Avisos().Add(std::move(aviso));
}

}  // namespace rumba::carpetas
