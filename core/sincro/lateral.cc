#include "rumba/sincro/lateral.h"

#include <algorithm>
#include <map>
#include <utility>

#include "base/functional/bind.h"
#include "base/json/json_reader.h"
#include "base/json/json_writer.h"
#include "base/memory/raw_ptr.h"
#include "base/memory/weak_ptr.h"
#include "base/no_destructor.h"
#include "base/rand_util.h"
#include "base/strings/string_number_conversions.h"
#include "base/strings/utf_string_conversions.h"
#include "base/task/single_thread_task_runner.h"
#include "base/timer/timer.h"
#include "base/values.h"
#include "chrome/browser/profiles/profile.h"
#include "chrome/browser/sessions/session_restore.h"
#include "chrome/browser/ui/browser_tabrestore.h"
#include "chrome/browser/ui/browser_window/public/browser_window_interface.h"
#include "chrome/browser/ui/browser_window/public/browser_window_interface_iterator.h"
#include "chrome/browser/ui/tabs/tab_group_model.h"
#include "chrome/browser/ui/tabs/tab_strip_model.h"
#include "chrome/browser/ui/tabs/tab_strip_model_observer.h"
#include "components/sessions/core/serialized_navigation_entry.h"
#include "components/sessions/core/serialized_user_agent_override.h"
#include "components/tab_groups/tab_group_color.h"
#include "components/tab_groups/tab_group_id.h"
#include "components/tab_groups/tab_group_visual_data.h"
#include "components/tabs/public/tab_group.h"
#include "rumba/carpetas/carpetas.h"
#include "rumba/carpetas/datos_carpeta.h"
#include "rumba/sincro/extensiones.h"
#include "rumba/sincro/marcadores.h"
#include "rumba/sincro/ventanas.h"
#include "ui/base/page_transition_types.h"
#include "ui/gfx/range/range.h"
#include "url/gurl.h"

namespace rumba::sincro::lateral {

using carpetas::Copia;
using carpetas::Pagina;

std::vector<BrowserWindowInterface*> VentanasDe(Profile* perfil) {
  std::vector<BrowserWindowInterface*> ventanas;
  ForEachCurrentBrowserWindowInterfaceOrderedByActivation(
      [&](BrowserWindowInterface* ventana) {
        if (ventana->GetProfile() == perfil &&
            ventana->GetType() == BrowserWindowInterface::Type::TYPE_NORMAL &&
            ventana->GetTabStripModel()->group_model()) {
          ventanas.push_back(ventana);
        }
        return true;
      });
  return ventanas;
}

namespace {

// El espacio con ese identificador y la ventana en la que está.
std::optional<std::pair<BrowserWindowInterface*, tab_groups::TabGroupId>>
Encontrar(Profile* perfil, const std::string& id) {
  const std::optional<tab_groups::TabGroupId> espacio =
      carpetas::EspacioDeIdSincro(id);
  if (!espacio) {
    return std::nullopt;
  }
  for (BrowserWindowInterface* ventana : VentanasDe(perfil)) {
    if (ventana->GetTabStripModel()->group_model()->ContainsTabGroup(
            *espacio)) {
      return std::make_pair(ventana, *espacio);
    }
  }
  return std::nullopt;
}

std::string NuevoId() {
  return base::HexEncodeLower(base::RandBytesAsVector(12));
}

// --- De la copia al texto y al revés ---

base::DictValue PaginaAValor(const Pagina& pagina) {
  base::DictValue valor = base::DictValue()
                              .Set("u", pagina.url.spec())
                              .Set("t", base::UTF16ToUTF8(pagina.titulo));
  if (!pagina.nombre.empty()) {
    valor.Set("n", base::UTF16ToUTF8(pagina.nombre));
  }
  return valor;
}

Pagina PaginaDeValor(const base::DictValue& valor) {
  const std::string* url = valor.FindString("u");
  const std::string* titulo = valor.FindString("t");
  const std::string* nombre = valor.FindString("n");
  return {url ? GURL(*url) : GURL(),
          titulo ? base::UTF8ToUTF16(*titulo) : std::u16string(),
          nombre ? base::UTF8ToUTF16(*nombre) : std::u16string()};
}

base::ListValue CopiaAValor(const std::vector<Copia>& copia) {
  base::ListValue lista;
  for (const Copia& rama : copia) {
    if (rama.carpeta.empty()) {
      lista.Append(PaginaAValor(rama.pagina));
      continue;
    }
    lista.Append(base::DictValue()
                     .Set("id", rama.carpeta)
                     .Set("n", base::UTF16ToUTF8(rama.nombre))
                     .Set("c", rama.color)
                     .Set("h", CopiaAValor(rama.hijos)));
  }
  return lista;
}

// Lo que llega de otro dispositivo trae solo webs normales: nada de direcciones
// internas, ni de programas, ni de archivos. Con `de_aqui`, ya está mezclado
// con lo de este equipo, que sí puede tener archivos.
bool Vale(const GURL& url, bool de_aqui) {
  return url.SchemeIsHTTPOrHTTPS() || (de_aqui && url.SchemeIsFile());
}

std::vector<Copia> CopiaDeValor(const base::ListValue& lista,
                                bool de_aqui,
                                int nivel = 0) {
  std::vector<Copia> copia;
  if (nivel > 16) {
    return copia;
  }
  for (const base::Value& valor : lista) {
    const base::DictValue* dict = valor.GetIfDict();
    if (!dict) {
      continue;
    }
    Copia rama;
    if (const std::string* id = dict->FindString("id")) {
      const std::string* nombre = dict->FindString("n");
      rama.carpeta = *id;
      rama.nombre = nombre ? base::UTF8ToUTF16(*nombre) : std::u16string();
      rama.color = dict->FindInt("c").value_or(-1);
      if (const base::ListValue* hijos = dict->FindList("h")) {
        rama.hijos = CopiaDeValor(*hijos, de_aqui, nivel + 1);
      }
    } else {
      rama.pagina = PaginaDeValor(*dict);
      if (!Vale(rama.pagina.url, de_aqui)) {
        continue;
      }
    }
    copia.push_back(std::move(rama));
  }
  return copia;
}

// Los archivos de este equipo que hay fijados, en sus carpetas.
std::vector<Copia> SoloArchivos(std::vector<Copia> copia) {
  std::erase_if(copia, [](Copia& rama) {
    if (rama.carpeta.empty()) {
      return !rama.pagina.url.SchemeIsFile();
    }
    rama.hijos = SoloArchivos(std::move(rama.hijos));
    return rama.hijos.empty();
  });
  return copia;
}

// Lo que ha llegado, con lo de aquí que no se puede cerrar por eso: los
// archivos, que no viajan, o todo si se están juntando.
base::ListValue Mezclar(const base::ListValue& llegada,
                        std::vector<Copia> aqui,
                        bool juntar) {
  if (!juntar) {
    aqui = SoloArchivos(std::move(aqui));
  }
  return Unir(CopiaAValor(CopiaDeValor(llegada, /*de_aqui=*/false)),
              CopiaAValor(aqui), /*todo=*/true);
}

std::string Escribir(const base::Value& valor) {
  std::string texto;
  base::JSONWriter::Write(valor, &texto);
  return texto;
}

// --- Abrir lo que llega ---

}  // namespace

base::ListValue AValor(const std::vector<Copia>& copia) {
  return CopiaAValor(copia);
}

std::vector<Copia> DeValor(const base::ListValue& lista) {
  return CopiaDeValor(lista, /*de_aqui=*/true);
}

std::optional<tabs::TabHandle> AbrirPestana(
    BrowserWindowInterface* ventana,
    const Pagina& pagina,
    const std::optional<tab_groups::TabGroupId>& espacio) {
  sessions::SerializedNavigationEntry entrada;
  entrada.set_index(0);
  entrada.set_virtual_url(pagina.url);
  entrada.set_original_request_url(pagina.url);
  entrada.set_title(pagina.titulo);
  entrada.set_transition_type(ui::PAGE_TRANSITION_AUTO_BOOKMARK);
  entrada.set_timestamp(base::Time::Now());
  const std::vector<sessions::SerializedNavigationEntry> entradas = {entrada};
  // Una web llega ya fijada, con su página (como al restaurar la sesión).
  std::map<std::string, std::string> datos;
  if (espacio && pagina.url.SchemeIsHTTPOrHTTPS()) {
    datos[carpetas::kClaveSesion] = Escribir(base::Value(
        base::DictValue()
            .Set("url", pagina.url.spec())
            .Set("titulo", base::UTF16ToUTF8(pagina.titulo))));
  }
  if (!pagina.nombre.empty()) {
    datos[carpetas::kClaveNombre] = base::UTF16ToUTF8(pagina.nombre);
  }
  TabStripModel* const modelo = ventana->GetTabStripModel();
  int indice = modelo->count();
  if (espacio && modelo->group_model()->ContainsTabGroup(*espacio)) {
    indice = static_cast<int>(
        modelo->group_model()->GetTabGroup(*espacio)->ListTabs().end());
  } else if (!espacio) {
    indice = modelo->IndexOfFirstNonPinnedTab();
  }
  content::WebContents* const contenido = chrome::AddRestoredTab(
      ventana, entradas, indice, /*selected_navigation=*/0,
      /*extension_app_id=*/std::string(), espacio, /*select=*/false,
      /*pin=*/!espacio, base::TimeTicks(), base::Time(),
      /*storage_namespace=*/nullptr, sessions::SerializedUserAgentOverride(),
      datos,
      /*from_session_restore=*/false, /*is_active_browser=*/std::nullopt);
  if (!contenido) {
    return std::nullopt;
  }
  const int nuevo = modelo->GetIndexOfWebContents(contenido);
  if (nuevo == TabStripModel::kNoTab) {
    return std::nullopt;
  }
  return modelo->GetTabAtIndex(nuevo)->GetHandle();
}

namespace {

// El servicio de grupos guardados de Chromium devuelve a veces a un grupo
// recién creado su aspecto inicial, sin nombre. Durante unos segundos se le
// vuelve a poner (como al importar de Arc).
class GuardaAspecto : public TabStripModelObserver {
 public:
  GuardaAspecto(TabStripModel* modelo,
                tab_groups::TabGroupId espacio,
                tab_groups::TabGroupVisualData aspecto)
      : modelo_(modelo), espacio_(espacio), aspecto_(std::move(aspecto)) {
    modelo_->AddObserver(this);
    fin_.Start(FROM_HERE, base::Seconds(5),
               base::BindOnce([](GuardaAspecto* g) { delete g; },
                              base::Unretained(this)));
  }
  ~GuardaAspecto() override = default;

  void OnTabGroupChanged(const TabGroupChange& cambio) override {
    if (cambio.type != TabGroupChange::kVisualsChanged ||
        cambio.group != espacio_) {
      return;
    }
    base::SingleThreadTaskRunner::GetCurrentDefault()->PostTask(
        FROM_HERE,
        base::BindOnce(&GuardaAspecto::Reponer, weak_factory_.GetWeakPtr()));
  }

  void OnTabStripModelDestroyed(TabStripModel* modelo) override {
    modelo_ = nullptr;
  }

 private:
  void Reponer() {
    if (!modelo_ || !modelo_->group_model()->ContainsTabGroup(espacio_)) {
      return;
    }
    const tab_groups::TabGroupVisualData* actual =
        modelo_->group_model()->GetTabGroup(espacio_)->visual_data();
    if (actual->title() != aspecto_.title() ||
        actual->color() != aspecto_.color()) {
      modelo_->ChangeTabGroupVisuals(espacio_, aspecto_,
                                     /*is_customized=*/true);
    }
  }

  raw_ptr<TabStripModel> modelo_;
  const tab_groups::TabGroupId espacio_;
  const tab_groups::TabGroupVisualData aspecto_;
  base::OneShotTimer fin_;
  base::WeakPtrFactory<GuardaAspecto> weak_factory_{this};
};

}  // namespace

void PonerAspecto(TabStripModel* modelo,
                  const tab_groups::TabGroupId& espacio,
                  const tab_groups::TabGroupVisualData& aspecto,
                  bool nuevo) {
  const tab_groups::TabGroupVisualData* actual =
      modelo->group_model()->GetTabGroup(espacio)->visual_data();
  if (actual->title() != aspecto.title() ||
      actual->color() != aspecto.color()) {
    modelo->ChangeTabGroupVisuals(espacio, aspecto, /*is_customized=*/true);
  }
  if (nuevo) {
    new GuardaAspecto(modelo, espacio, aspecto);
  }
}

namespace {

// Un espacio de aquí sin identificador de sincronización y con ese nombre.
std::optional<std::pair<BrowserWindowInterface*, tab_groups::TabGroupId>>
SinIdConNombre(Profile* perfil, const std::u16string& nombre) {
  // En las demás ventanas no lo tiene ninguno: son los mismos que en la
  // principal.
  if (BrowserWindowInterface* const ventana = ventanas::Principal(perfil)) {
    TabStripModel* const modelo = ventana->GetTabStripModel();
    for (const tab_groups::TabGroupId& espacio :
         modelo->group_model()->ListTabGroups()) {
      if (!modelo->IsEphemeralTabGroup(espacio) &&
          carpetas::IdSincroDe(espacio).empty() &&
          modelo->group_model()->GetTabGroup(espacio)->visual_data()->title() ==
              nombre) {
        return std::make_pair(ventana, espacio);
      }
    }
  }
  return std::nullopt;
}

// Los de aquí que son el mismo que uno de otra ventana, con lo que tenían al
// darles la baja: mientras no cambien, no se vuelven a contar como espacios.
std::map<tab_groups::TabGroupId, std::string>& Aparte() {
  static base::NoDestructor<std::map<tab_groups::TabGroupId, std::string>>
      aparte;
  return *aparte;
}

// Pasa las pestañas de un espacio a otro que es el mismo. Con `fijadas`,
// también las webs fijadas, que luego ordena Igualar(); si no, el otro ya las
// tiene y se cierran.
void Mudar(TabStripModel* modelo,
           const tab_groups::TabGroupId& de,
           const tab_groups::TabGroupId& a,
           bool fijadas) {
  const bool activo = modelo->GetFocusedGroup() == de;
  tabs::TabInterface* const activa = modelo->GetActiveTab();
  const tabs::TabHandle abierta =
      activa ? activa->GetHandle() : tabs::TabHandle::Null();
  std::vector<int> pestanas;
  const gfx::Range rango = modelo->group_model()->GetTabGroup(de)->ListTabs();
  for (size_t i = rango.start(); i < rango.end(); ++i) {
    const int indice = static_cast<int>(i);
    // Una pestaña nueva en blanco que no se está viendo no hace falta.
    const bool blanca =
        modelo->GetWebContentsAt(indice)->GetVisibleURL().SchemeIs("chrome") &&
        modelo->GetWebContentsAt(indice)->GetVisibleURL().host() == "newtab";
    if (indice == modelo->active_index() ||
        (carpetas::FijadaEn(modelo, indice) ? fijadas : !blanca)) {
      pestanas.push_back(indice);
    }
  }
  if (!pestanas.empty()) {
    modelo->AddToExistingGroup(pestanas, a);
  }
  if (modelo->group_model()->ContainsTabGroup(de)) {
    modelo->CloseAllTabsInGroup(de);
  }
  if (activo && modelo->group_model()->ContainsTabGroup(a)) {
    modelo->EnterFocusMode(a);
    if (const int indice = modelo->GetIndexOfTab(abierta);
        indice != TabStripModel::kNoTab) {
      modelo->ActivateTabAt(indice);
    }
  }
}

// Un espacio de aquí que se ha quitado. Si hay otro igual (mismo nombre y
// color), es que se han unido: lo que tuviera abierto pasa a él.
void QuitarEspacio(Profile* perfil,
                   const std::string& id,
                   const std::vector<Registro>& registros) {
  const auto donde = Encontrar(perfil, id);
  if (!donde) {
    return;
  }
  TabStripModel* const modelo = donde->first->GetTabStripModel();
  const tab_groups::TabGroupId espacio = donde->second;
  const tab_groups::TabGroupVisualData aspecto =
      *modelo->group_model()->GetTabGroup(espacio)->visual_data();
  if (!aspecto.title().empty()) {
    const auto de_registros = [&](const std::string& suyo) {
      const auto it = std::ranges::find_if(registros, [&](const Registro& r) {
        return r.tipo == kTipoEspacio && r.id == suyo;
      });
      return it == registros.end() ? nullptr : &*it;
    };
    for (BrowserWindowInterface* ventana : VentanasDe(perfil)) {
      TabStripModel* const suyo = ventana->GetTabStripModel();
      for (const tab_groups::TabGroupId& otro :
           suyo->group_model()->ListTabGroups()) {
        const tab_groups::TabGroupVisualData* datos =
            suyo->group_model()->GetTabGroup(otro)->visual_data();
        const std::string otro_id = carpetas::IdSincroDe(otro);
        if (otro == espacio || otro_id.empty() ||
            suyo->IsEphemeralTabGroup(otro) ||
            datos->title() != aspecto.title() ||
            datos->color() != aspecto.color()) {
          continue;
        }
        const Registro* const registro = de_registros(otro_id);
        if (registro && registro->borrado()) {
          continue;
        }
        if (suyo == modelo) {
          ventanas::Quitar(perfil, espacio);
          Mudar(modelo, espacio, otro, /*fijadas=*/registro != nullptr);
        } else {
          // El de otra ventana se queda como está, sin contar como uno más.
          Aparte()[espacio] =
              Escribir(base::Value(CopiaAValor(
                  carpetas::Retratar(modelo, espacio))));
          carpetas::PonerIdSincro(espacio, std::string());
          carpetas::Normalizar(modelo);
        }
        return;
      }
    }
    // El que queda aún no está aquí: es este.
    for (const Registro& registro : registros) {
      if (registro.tipo != kTipoEspacio || registro.borrado() ||
          Encontrar(perfil, registro.id)) {
        continue;
      }
      const std::optional<base::DictValue> valor =
          base::JSONReader::ReadDict(*registro.valor, base::JSON_PARSE_RFC);
      const std::string* nombre = valor ? valor->FindString("n") : nullptr;
      if (nombre && base::UTF8ToUTF16(*nombre) == aspecto.title() &&
          valor->FindInt("c").value_or(0) ==
              static_cast<int>(aspecto.color())) {
        carpetas::PonerIdSincro(espacio, registro.id);
        return;
      }
    }
  }
  ventanas::Quitar(perfil, espacio);
  modelo->CloseAllTabsInGroup(espacio);
}

// Un espacio que llega de otro dispositivo.
void AplicarEspacio(Profile* perfil,
                    BrowserWindowInterface* principal,
                    const std::string& id,
                    const base::DictValue& valor,
                    bool juntar) {
  const std::string* nombre = valor.FindString("n");
  const int color = std::clamp(
      valor.FindInt("c").value_or(0), 0,
      static_cast<int>(tab_groups::TabGroupColorId::kNumEntries) - 1);
  const tab_groups::TabGroupVisualData aspecto(
      nombre ? base::UTF8ToUTF16(*nombre) : std::u16string(),
      static_cast<tab_groups::TabGroupColorId>(color));
  base::ListValue llegada;
  if (const base::ListValue* fijadas = valor.FindList("f")) {
    llegada = fijadas->Clone();
  }

  BrowserWindowInterface* ventana = principal;
  std::optional<tab_groups::TabGroupId> espacio;
  bool nuevo = false;
  if (const auto donde = Encontrar(perfil, id)) {
    ventana = donde->first;
    espacio = donde->second;
  } else if (const auto suyo = SinIdConNombre(perfil, aspecto.title())) {
    // Uno de aquí que aún no se ha sincronizado y se llama igual (el
    // «Personal» de serie al unirse a la cadena): es el mismo.
    ventana = suyo->first;
    espacio = suyo->second;
    carpetas::PonerIdSincro(*espacio, id);
    // Lo que tenga se conserva.
    juntar = true;
  } else {
    // Un espacio nuevo: su primera web, o una pestaña nueva si no tiene.
    nuevo = true;
    espacio = tab_groups::TabGroupId::GenerateNew();
    std::optional<Pagina> primera;
    auto buscar = [&](auto& buscar, const std::vector<Copia>& ramas) -> void {
      for (const Copia& rama : ramas) {
        if (primera) {
          return;
        }
        if (rama.carpeta.empty()) {
          primera = rama.pagina;
        } else {
          buscar(buscar, rama.hijos);
        }
      }
    };
    buscar(buscar, CopiaDeValor(llegada, /*de_aqui=*/false));
    if (!AbrirPestana(ventana, primera.value_or(Pagina{GURL("chrome://newtab/"),
                                                        std::u16string()}),
                      espacio)) {
      return;
    }
    carpetas::PonerIdSincro(*espacio, id);
  }
  TabStripModel* const modelo = ventana->GetTabStripModel();
  if (!modelo->group_model()->ContainsTabGroup(*espacio)) {
    return;
  }
  PonerAspecto(modelo, *espacio, aspecto, nuevo);
  const base::ListValue mezcla =
      Mezclar(llegada, carpetas::Retratar(modelo, *espacio), juntar);
  carpetas::Igualar(
      modelo, *espacio, CopiaDeValor(mezcla, /*de_aqui=*/true),
      base::BindRepeating(&AbrirPestana, base::Unretained(ventana)));
}

}  // namespace

Vista::Vista() = default;
Vista::Vista(Vista&&) = default;
Vista& Vista::operator=(Vista&&) = default;
Vista::~Vista() = default;

std::optional<Vista> Hacer(Profile* perfil, const Conocidos* conocidos) {
  if (SessionRestore::IsRestoring(perfil) || !marcadores::Listos(perfil) ||
      carpetas::Arrastrando()) {
    return std::nullopt;
  }
  // Todas enseñan lo mismo: se pone al día y habla la principal.
  if (!rumba::ventanas::PonerAlDia(perfil)) {
    return std::nullopt;
  }
  std::vector<BrowserWindowInterface*> ventanas = VentanasDe(perfil);
  // Una ventana que se está cerrando pierde sus pestañas una a una.
  if (ventanas.empty() ||
      std::ranges::any_of(ventanas, [](BrowserWindowInterface* ventana) {
        return ventana->GetTabStripModel()->closing_all();
      })) {
    return std::nullopt;
  }
  ventanas = {rumba::ventanas::Principal(perfil)};
  Vista vista;
  for (BrowserWindowInterface* ventana : ventanas) {
    const int numero = ventana->GetSessionID().id();
    vista.lateral.ventanas.push_back(numero);
    base::ListValue pines;
    for (const Pagina& pagina :
         carpetas::RetratarFavoritos(ventana->GetTabStripModel())) {
      pines.Append(PaginaAValor(pagina));
    }
    vista.lateral.pines[numero] = std::move(pines);
  }
  int orden = 0;
  for (BrowserWindowInterface* ventana : ventanas) {
    TabStripModel* const modelo = ventana->GetTabStripModel();
    bool nuevos = false;
    for (const tab_groups::TabGroupId& espacio :
         modelo->group_model()->ListTabGroups()) {
      if (modelo->IsEphemeralTabGroup(espacio)) {
        continue;
      }
      const tab_groups::TabGroupVisualData* aspecto =
          modelo->group_model()->GetTabGroup(espacio)->visual_data();
      const std::vector<Copia> copia = carpetas::Retratar(modelo, espacio);
      std::string id = carpetas::IdSincroDe(espacio);
      bool adoptado = false;
      if (id.empty()) {
        if (!conocidos) {
          continue;
        }
        // Si no se ha podido leer de la sesión, el que tenía con su nombre.
        bool repetido = false;
        for (const auto& [suyo, nombre] : *conocidos) {
          if (nombre != aspecto->title()) {
            continue;
          }
          if (!Encontrar(perfil, suyo)) {
            id = suyo;
            adoptado = true;
            break;
          }
          repetido = true;
        }
        if (id.empty()) {
          const auto aparte = Aparte().find(espacio);
          if (repetido &&
              (copia.empty() ||
               (aparte != Aparte().end() &&
                aparte->second == Escribir(base::Value(CopiaAValor(copia)))))) {
            // El «Personal» en blanco de otra ventana, o uno que ya se ha unido
            // al suyo: no es uno más.
            continue;
          }
          id = NuevoId();
        }
        carpetas::PonerIdSincro(espacio, id);
        nuevos = true;
      }
      base::DictValue valor;
      valor.Set("n", base::UTF16ToUTF8(aspecto->title()));
      valor.Set("c", static_cast<int>(aspecto->color()));
      valor.Set("o", orden++);
      valor.Set("f", CopiaAValor(copia));
      vista.lateral.espacios[id] = {
          .valor = Escribir(base::Value(std::move(valor))),
          .ventana = ventana->GetSessionID().id(),
          .adoptado = adoptado};
    }
    // Para que el identificador nuevo se guarde con la sesión.
    if (nuevos) {
      carpetas::Normalizar(modelo);
    }
  }
  marcadores::Hacer(perfil, vista.resto);
  extensiones::Hacer(perfil, vista.resto);
  return vista;
}

bool EnBlanco(Profile* perfil) {
  if (SessionRestore::IsRestoring(perfil)) {
    return false;
  }
  const std::vector<BrowserWindowInterface*> ventanas = VentanasDe(perfil);
  return !ventanas.empty() &&
         std::ranges::all_of(ventanas, [](BrowserWindowInterface* ventana) {
           TabStripModel* const modelo = ventana->GetTabStripModel();
           return !modelo->empty() && !modelo->closing_all() &&
                  carpetas::RetratarFavoritos(modelo).empty() &&
                  std::ranges::all_of(
                      modelo->group_model()->ListTabGroups(),
                      [&](const tab_groups::TabGroupId& espacio) {
                        return carpetas::Retratar(modelo, espacio).empty();
                      });
         });
}

bool Aplicar(Profile* perfil,
             const std::vector<Registro>& registros,
             bool juntar) {
  // Se pone en la principal; las demás se igualan con ella.
  BrowserWindowInterface* const principal = ventanas::Principal(perfil);
  if (!principal || SessionRestore::IsRestoring(perfil) ||
      carpetas::Arrastrando()) {
    return false;
  }
  marcadores::Aplicar(perfil, registros);
  // Primero los que se quitan: lo suyo puede pasar a otro de los que llegan.
  for (const Registro& registro : registros) {
    if (registro.tipo == kTipoEspacio && registro.borrado()) {
      QuitarEspacio(perfil, registro.id, registros);
    }
  }
  std::vector<std::pair<int, std::string>> orden;
  for (const Registro& registro : registros) {
    if (registro.tipo == kTipoEspacio) {
      if (registro.borrado()) {
        continue;
      }
      std::optional<base::DictValue> valor = base::JSONReader::ReadDict(
          *registro.valor, base::JSON_PARSE_RFC);
      if (!valor) {
        continue;
      }
      AplicarEspacio(perfil, principal, registro.id, *valor, juntar);
      orden.emplace_back(valor->FindInt("o").value_or(0), registro.id);
    } else if (registro.tipo == kTipoFavoritos && !registro.borrado()) {
      std::optional<base::ListValue> lista = base::JSONReader::ReadList(
          *registro.valor, base::JSON_PARSE_RFC);
      if (!lista) {
        continue;
      }
      std::vector<Copia> aqui;
      for (Pagina& pagina :
           carpetas::RetratarFavoritos(principal->GetTabStripModel())) {
        aqui.emplace_back().pagina = std::move(pagina);
      }
      std::vector<Pagina> paginas;
      for (Copia& copia : CopiaDeValor(
               Mezclar(*lista, std::move(aqui), juntar), /*de_aqui=*/true)) {
        if (copia.carpeta.empty()) {
          paginas.push_back(std::move(copia.pagina));
        }
      }
      carpetas::IgualarFavoritos(
          principal->GetTabStripModel(), paginas,
          base::BindRepeating(&AbrirPestana, base::Unretained(principal)));
    }
  }

  // Los espacios que han llegado, en el orden del otro dispositivo, detrás de
  // los favoritos.
  std::ranges::sort(orden);
  for (BrowserWindowInterface* ventana : VentanasDe(perfil)) {
    TabStripModel* const modelo = ventana->GetTabStripModel();
    int sitio = modelo->IndexOfFirstNonPinnedTab();
    for (const auto& [o, id] : orden) {
      const auto donde = Encontrar(perfil, id);
      if (!donde || donde->first != ventana) {
        continue;
      }
      const gfx::Range tabs =
          modelo->group_model()->GetTabGroup(donde->second)->ListTabs();
      if (static_cast<int>(tabs.start()) != sitio) {
        modelo->MoveGroupTo(donde->second, sitio);
      }
      sitio += static_cast<int>(tabs.length());
    }
  }
  ventanas::PonerAlDia(perfil);
  return true;
}

}  // namespace rumba::sincro::lateral
