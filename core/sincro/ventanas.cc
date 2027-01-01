#include "rumba/sincro/ventanas.h"

#include <algorithm>
#include <iterator>
#include <map>
#include <memory>
#include <optional>
#include <set>
#include <string>
#include <utility>
#include <vector>

#include "base/auto_reset.h"
#include "base/callback_list.h"
#include "base/functional/bind.h"
#include "base/memory/raw_ptr.h"
#include "base/strings/string_number_conversions.h"
#include "base/strings/utf_string_conversions.h"
#include "base/supports_user_data.h"
#include "base/time/time.h"
#include "base/timer/timer.h"
#include "chrome/browser/profiles/profile.h"
#include "chrome/browser/sessions/session_restore.h"
#include "chrome/browser/tab_group_sync/tab_group_sync_service_factory.h"
#include "chrome/browser/ui/browser_window/public/browser_window_interface.h"
#include "chrome/browser/ui/tabs/tab_group_model.h"
#include "chrome/browser/ui/tabs/tab_strip_model.h"
#include "chrome/browser/ui/views/tabs/dragging/tab_drag_controller.h"
#include "components/saved_tab_groups/public/tab_group_sync_service.h"
#include "components/tab_groups/tab_group_visual_data.h"
#include "components/tabs/public/tab_group.h"
#include "rumba/carpetas/carpetas.h"
#include "rumba/carpetas/datos_carpeta.h"
#include "rumba/sesiones/sesiones_ventana.h"
#include "rumba/sincro/lateral.h"
#include "rumba/sincro/vigia.h"
#include "ui/gfx/range/range.h"
#include "url/gurl.h"

namespace rumba::ventanas {
namespace {

using carpetas::Copia;
using carpetas::Pagina;
using tab_groups::TabGroupId;
using tab_groups::TabGroupVisualData;

constexpr base::TimeDelta kEspera = base::Milliseconds(250);

// Cómo es un espacio, igual en todas las ventanas.
struct Foto {
  TabGroupVisualData aspecto;
  // La sesión propia. Sin valor si aún no se sabe.
  std::optional<std::string> sesion;
  std::vector<Copia> fijadas;
};

struct Espacio {
  int numero = 0;
  Foto foto;
  // El identificador con el que viaja a otros dispositivos, si tiene.
  std::string id_sincro;
  // El suyo de cada ventana y cómo estaba la última vez que se miró.
  struct Suyo {
    TabGroupId grupo;
    Foto foto;
  };
  std::map<int, Suyo> ventanas;
};

// Lo que se vio en una ventana la última vez.
struct Vista {
  std::vector<Copia> favoritos;
  std::vector<int> orden;
};

// Para comparar. Sin los títulos, que los cambian las webs.
std::string Texto(const std::vector<Copia>& copia) {
  std::string texto;
  for (const Copia& rama : copia) {
    if (rama.carpeta.empty()) {
      texto += "w" + rama.pagina.url.spec() + "\n" +
               base::UTF16ToUTF8(rama.pagina.nombre) + "\n";
    } else {
      texto += "c" + rama.carpeta + "\n" + base::UTF16ToUTF8(rama.nombre) +
               "\n" + base::NumberToString(rama.color) + "{" +
               Texto(rama.hijos) + "}";
    }
  }
  return texto;
}

bool MismoAspecto(const TabGroupVisualData& uno,
                  const TabGroupVisualData& otro) {
  return uno.title() == otro.title() && uno.color() == otro.color();
}

// `una` con lo de `otra` que le falte.
std::vector<Copia> Sumar(const std::vector<Copia>& una,
                         const std::vector<Copia>& otra) {
  return sincro::lateral::DeValor(
      sincro::lateral::Unir(sincro::lateral::AValor(una),
                            sincro::lateral::AValor(otra), /*todo=*/true));
}

std::vector<Copia> FavoritosDe(const TabStripModel* modelo) {
  std::vector<Copia> copia;
  for (Pagina& pagina : carpetas::RetratarFavoritos(modelo)) {
    copia.emplace_back().pagina = std::move(pagina);
  }
  return copia;
}

// Los espacios de una ventana, en su orden.
std::vector<TabGroupId> EspaciosDe(const TabStripModel* modelo) {
  std::vector<TabGroupId> espacios;
  for (int i = 0; i < modelo->count(); ++i) {
    const std::optional<TabGroupId> grupo = modelo->GetTabGroupForTab(i);
    if (grupo && !modelo->IsEphemeralTabGroup(*grupo) &&
        !std::ranges::contains(espacios, *grupo)) {
      espacios.push_back(*grupo);
    }
  }
  return espacios;
}

Foto FotoDe(const TabStripModel* modelo, const TabGroupId& grupo) {
  Foto foto;
  foto.aspecto = *modelo->group_model()->GetTabGroup(grupo)->visual_data();
  std::string sesion;
  if (sesiones::DeEspacio(grupo, &sesion)) {
    foto.sesion = sesion;
  }
  foto.fijadas = carpetas::Retratar(modelo, grupo);
  return foto;
}

const Pagina* PrimeraWeb(const std::vector<Copia>& copia) {
  for (const Copia& rama : copia) {
    if (!rama.carpeta.empty()) {
      if (const Pagina* dentro = PrimeraWeb(rama.hijos)) {
        return dentro;
      }
    } else if (rama.pagina.url.SchemeIsHTTPOrHTTPS()) {
      return &rama.pagina;
    }
  }
  return nullptr;
}

int NumeroDe(const BrowserWindowInterface* ventana) {
  return ventana->GetSessionID().id();
}

class Estado : public base::SupportsUserData::Data {
 public:
  explicit Estado(Profile* perfil)
      : perfil_(perfil),
        aviso_(carpetas::AlCambiar(
            base::BindRepeating(&Estado::Programar, base::Unretained(this)))) {}

  static Estado& De(Profile* perfil) {
    static const char kClave = 0;
    auto* estado = static_cast<Estado*>(perfil->GetUserData(&kClave));
    if (!estado) {
      auto nuevo = std::make_unique<Estado>(perfil);
      estado = nuevo.get();
      perfil->SetUserData(&kClave, std::move(nuevo));
    }
    return *estado;
  }

  void Programar() {
    if (!en_curso_ && !reloj_.IsRunning()) {
      reloj_.Start(FROM_HERE, kEspera,
                   base::BindOnce(base::IgnoreResult(&Estado::PonerAlDia),
                                  base::Unretained(this)));
    }
  }

  bool PonerAlDia() {
    if (en_curso_) {
      return true;
    }
    std::vector<BrowserWindowInterface*> ventanas =
        sincro::lateral::VentanasDe(perfil_);
    if (SessionRestore::IsRestoring(perfil_) || carpetas::Arrastrando() ||
        TabDragController::IsActive() ||
        std::ranges::any_of(ventanas, [](BrowserWindowInterface* ventana) {
          return ventana->GetTabStripModel()->closing_all();
        })) {
      Programar();
      return false;
    }
    std::erase_if(ventanas, [](BrowserWindowInterface* ventana) {
      return ventana->GetTabStripModel()->empty();
    });
    // Sin ninguna abierta se guarda lo último, para la siguiente.
    if (ventanas.empty()) {
      return true;
    }
    const base::AutoReset<bool> en_curso(&en_curso_, true);

    std::set<int> abiertas;
    for (const BrowserWindowInterface* ventana : ventanas) {
      abiertas.insert(NumeroDe(ventana));
    }
    std::erase_if(vistas_,
                  [&](const auto& par) { return !abiertas.contains(par.first); });
    for (const auto& espacio : espacios_) {
      std::erase_if(espacio->ventanas, [&](const auto& par) {
        return !abiertas.contains(par.first);
      });
    }

    Reconocer(ventanas);
    Quitados(ventanas);
    RecordarActivo(ventanas);
    std::set<int> cambiados = MirarEspacios(ventanas);
    const bool otros_favoritos = MirarFavoritos(ventanas);
    MirarOrden(ventanas);

    for (BrowserWindowInterface* ventana : ventanas) {
      Igualar(ventana, cambiados, otros_favoritos);
    }
    Identificar(ventanas);
    SinCopiasGuardadas(ventanas);
    Apuntar(ventanas);
    return true;
  }

  std::optional<TabGroupId> EspacioAlAbrir(TabStripModel* modelo) const {
    for (const auto& espacio : espacios_) {
      if (espacio->numero != activo_) {
        continue;
      }
      for (const auto& [ventana, suyo] : espacio->ventanas) {
        if (modelo->group_model()->ContainsTabGroup(suyo.grupo)) {
          return suyo.grupo;
        }
      }
    }
    return std::nullopt;
  }

  void Quitar(const TabGroupId& grupo) {
    const auto it = std::ranges::find_if(espacios_, [&](const auto& espacio) {
      return std::ranges::any_of(espacio->ventanas, [&](const auto& par) {
        return par.second.grupo == grupo;
      });
    });
    // El último no se quita de las demás: se quedarían sin nada.
    if (it == espacios_.end() || espacios_.size() < 2) {
      return;
    }
    const std::unique_ptr<Espacio> espacio = std::move(*it);
    espacios_.erase(it);
    for (const auto& [numero, suyo] : espacio->ventanas) {
      quitados_.insert(suyo.grupo);
    }
    const base::AutoReset<bool> en_curso(&en_curso_, true);
    for (BrowserWindowInterface* ventana :
         sincro::lateral::VentanasDe(perfil_)) {
      TabStripModel* const modelo = ventana->GetTabStripModel();
      const auto suyo = espacio->ventanas.find(NumeroDe(ventana));
      if (suyo == espacio->ventanas.end() || suyo->second.grupo == grupo ||
          !modelo->group_model()->ContainsTabGroup(suyo->second.grupo) ||
          // Sin otra cosa, se cerraría la ventana.
          modelo->group_model()
                  ->GetTabGroup(suyo->second.grupo)
                  ->tab_count() == modelo->count()) {
        continue;
      }
      modelo->CloseAllTabsInGroup(suyo->second.grupo);
    }
  }

 private:
  Espacio* Con(int numero) {
    const auto it = std::ranges::find(espacios_, numero, &Espacio::numero);
    return it == espacios_.end() ? nullptr : it->get();
  }

  // Qué espacio es cada grupo de cada ventana. Los de una ventana que se ve por
  // primera vez son los que se llaman igual o, si no hay, otros.
  void Reconocer(const std::vector<BrowserWindowInterface*>& ventanas) {
    for (BrowserWindowInterface* ventana : ventanas) {
      const int numero = NumeroDe(ventana);
      const TabStripModel* const modelo = ventana->GetTabStripModel();
      for (const TabGroupId& grupo : EspaciosDe(modelo)) {
        if (quitados_.contains(grupo) ||
            std::ranges::any_of(espacios_, [&](const auto& espacio) {
              const auto suyo = espacio->ventanas.find(numero);
              return suyo != espacio->ventanas.end() &&
                     suyo->second.grupo == grupo;
            })) {
          continue;
        }
        const Foto foto = FotoDe(modelo, grupo);
        const std::string id = carpetas::IdSincroDe(grupo);
        Espacio* suyo = nullptr;
        // Por su identificador; si no, por el nombre y el color; si no, por el
        // nombre.
        for (int vuelta = 0; vuelta < 3 && !suyo; ++vuelta) {
          for (const auto& espacio : espacios_) {
            const auto en_esta = espacio->ventanas.find(numero);
            if (en_esta != espacio->ventanas.end() &&
                modelo->group_model()->ContainsTabGroup(
                    en_esta->second.grupo)) {
              continue;
            }
            const bool otro_id = !id.empty() && !espacio->id_sincro.empty() &&
                                 id != espacio->id_sincro;
            const bool es =
                vuelta == 0
                    ? !id.empty() && id == espacio->id_sincro
                    : !otro_id &&
                          foto.aspecto.title() ==
                              espacio->foto.aspecto.title() &&
                          (vuelta == 2 || foto.aspecto.color() ==
                                              espacio->foto.aspecto.color());
            if (es) {
              suyo = espacio.get();
              break;
            }
          }
        }
        if (!suyo) {
          auto nuevo = std::make_unique<Espacio>();
          nuevo->numero = siguiente_++;
          nuevo->foto = foto;
          suyo = nuevo.get();
          espacios_.push_back(std::move(nuevo));
          // En esta ya está como tiene que estar.
          suyo->ventanas.insert_or_assign(numero,
                                          Espacio::Suyo{grupo, foto});
        } else {
          sin_mirar_.insert({suyo->numero, numero});
          suyo->ventanas.insert_or_assign(numero,
                                          Espacio::Suyo{grupo, foto});
        }
        if (!id.empty()) {
          suyo->id_sincro = id;
        }
      }
    }
  }

  // Los que ya no están en ninguna ventana de las que los tenían.
  void Quitados(const std::vector<BrowserWindowInterface*>& ventanas) {
    std::erase_if(espacios_, [&](const auto& espacio) {
      bool estaba = false;
      bool esta = false;
      for (BrowserWindowInterface* ventana : ventanas) {
        const auto suyo = espacio->ventanas.find(NumeroDe(ventana));
        if (suyo == espacio->ventanas.end()) {
          continue;
        }
        estaba = true;
        if (ventana->GetTabStripModel()->group_model()->ContainsTabGroup(
                suyo->second.grupo)) {
          esta = true;
        } else {
          espacio->ventanas.erase(suyo);
        }
      }
      return estaba && !esta;
    });
    std::erase_if(quitados_, [&](const TabGroupId& grupo) {
      return std::ranges::none_of(
          ventanas, [&](BrowserWindowInterface* ventana) {
            return ventana->GetTabStripModel()->group_model()->ContainsTabGroup(
                grupo);
          });
    });
  }

  // El espacio que se ve en la última ventana usada.
  void RecordarActivo(const std::vector<BrowserWindowInterface*>& ventanas) {
    for (BrowserWindowInterface* ventana : ventanas) {
      const std::optional<TabGroupId> foco =
          ventana->GetTabStripModel()->GetFocusedGroup();
      for (const auto& espacio : espacios_) {
        const auto suyo = espacio->ventanas.find(NumeroDe(ventana));
        if (foco && suyo != espacio->ventanas.end() &&
            suyo->second.grupo == *foco) {
          activo_ = espacio->numero;
          return;
        }
      }
    }
  }

  // Lleva a cada espacio lo que ha cambiado en alguna ventana. Si ha cambiado
  // en varias, o en una que no se conocía hay algo más, se suma: así no se
  // pierde nada.
  std::set<int> MirarEspacios(
      const std::vector<BrowserWindowInterface*>& ventanas) {
    std::set<int> cambiados;
    for (const auto& espacio : espacios_) {
      std::optional<std::vector<Copia>> fijadas;
      std::vector<std::vector<Copia>> de_nuevas;
      const std::string antes = Texto(espacio->foto.fijadas);
      bool otro_aspecto = false;
      bool otra_sesion = false;
      for (BrowserWindowInterface* ventana : ventanas) {
        const int numero = NumeroDe(ventana);
        const auto suyo = espacio->ventanas.find(numero);
        if (suyo == espacio->ventanas.end()) {
          continue;
        }
        Foto ahora = FotoDe(ventana->GetTabStripModel(), suyo->second.grupo);
        if (sin_mirar_.contains({espacio->numero, numero})) {
          de_nuevas.push_back(std::move(ahora.fijadas));
          continue;
        }
        if (!otro_aspecto &&
            !MismoAspecto(ahora.aspecto, suyo->second.foto.aspecto)) {
          espacio->foto.aspecto = ahora.aspecto;
          otro_aspecto = true;
        }
        if (!otra_sesion && ahora.sesion &&
            ahora.sesion != suyo->second.foto.sesion) {
          espacio->foto.sesion = ahora.sesion;
          otra_sesion = true;
        }
        if (Texto(ahora.fijadas) != Texto(suyo->second.foto.fijadas)) {
          fijadas = fijadas ? Sumar(*fijadas, ahora.fijadas) : ahora.fijadas;
        } else if (Texto(ahora.fijadas) == antes && !fijadas) {
          // Los títulos, al día.
          espacio->foto.fijadas = ahora.fijadas;
        }
      }
      if (fijadas) {
        espacio->foto.fijadas = std::move(*fijadas);
      }
      for (const std::vector<Copia>& suyas : de_nuevas) {
        espacio->foto.fijadas = Sumar(espacio->foto.fijadas, suyas);
      }
      if (otro_aspecto || otra_sesion ||
          Texto(espacio->foto.fijadas) != antes) {
        cambiados.insert(espacio->numero);
      }
    }
    return cambiados;
  }

  bool MirarFavoritos(const std::vector<BrowserWindowInterface*>& ventanas) {
    const std::string antes = Texto(favoritos_);
    std::optional<std::vector<Copia>> cambio;
    std::vector<std::vector<Copia>> de_nuevas;
    for (BrowserWindowInterface* ventana : ventanas) {
      std::vector<Copia> ahora = FavoritosDe(ventana->GetTabStripModel());
      const auto vista = vistas_.find(NumeroDe(ventana));
      if (vista == vistas_.end()) {
        de_nuevas.push_back(std::move(ahora));
      } else if (Texto(ahora) != Texto(vista->second.favoritos)) {
        cambio = cambio ? Sumar(*cambio, ahora) : ahora;
      } else if (Texto(ahora) == antes && !cambio) {
        favoritos_ = std::move(ahora);
      }
    }
    if (cambio) {
      favoritos_ = std::move(*cambio);
    }
    for (const std::vector<Copia>& suyos : de_nuevas) {
      favoritos_ = Sumar(favoritos_, suyos);
    }
    return Texto(favoritos_) != antes;
  }

  std::vector<int> OrdenDe(BrowserWindowInterface* ventana) const {
    std::vector<int> orden;
    for (const TabGroupId& grupo : EspaciosDe(ventana->GetTabStripModel())) {
      for (const auto& espacio : espacios_) {
        const auto suyo = espacio->ventanas.find(NumeroDe(ventana));
        if (suyo != espacio->ventanas.end() && suyo->second.grupo == grupo) {
          orden.push_back(espacio->numero);
        }
      }
    }
    return orden;
  }

  // El orden de los espacios, si se ha cambiado en alguna ventana.
  void MirarOrden(const std::vector<BrowserWindowInterface*>& ventanas) {
    for (BrowserWindowInterface* ventana : ventanas) {
      const auto vista = vistas_.find(NumeroDe(ventana));
      const std::vector<int> orden = OrdenDe(ventana);
      if (vista == vistas_.end() || orden == vista->second.orden) {
        continue;
      }
      // Que falte uno no es otro orden.
      std::vector<int> sabido;
      for (const auto& espacio : espacios_) {
        if (std::ranges::contains(orden, espacio->numero)) {
          sabido.push_back(espacio->numero);
        }
      }
      if (orden == sabido) {
        continue;
      }
      std::vector<std::unique_ptr<Espacio>> nuevos;
      for (const int numero : orden) {
        const auto it = std::ranges::find(espacios_, numero, &Espacio::numero);
        nuevos.push_back(std::move(*it));
        espacios_.erase(it);
      }
      std::ranges::move(espacios_, std::back_inserter(nuevos));
      espacios_ = std::move(nuevos);
      return;
    }
  }

  void Igualar(BrowserWindowInterface* ventana,
               const std::set<int>& cambiados,
               bool otros_favoritos) {
    const int numero = NumeroDe(ventana);
    TabStripModel* const modelo = ventana->GetTabStripModel();
    const bool nueva = !vistas_.contains(numero);
    const auto crear =
        base::BindRepeating(&sincro::lateral::AbrirPestana,
                            base::Unretained(ventana));

    if ((nueva || otros_favoritos) &&
        Texto(FavoritosDe(modelo)) != Texto(favoritos_)) {
      std::vector<Pagina> paginas;
      for (const Copia& copia : favoritos_) {
        if (copia.carpeta.empty()) {
          paginas.push_back(copia.pagina);
        }
      }
      carpetas::IgualarFavoritos(modelo, paginas, crear);
    }

    bool otra_sesion = false;
    for (const auto& espacio : espacios_) {
      const Foto& foto = espacio->foto;
      auto suyo = espacio->ventanas.find(numero);
      const bool falta = suyo == espacio->ventanas.end();
      if (falta) {
        const TabGroupId grupo = TabGroupId::GenerateNew();
        if (foto.sesion) {
          sesiones::PonerEspacio(grupo, *foto.sesion);
        }
        // Un espacio no puede estar sin pestañas: su primera web o, si no
        // tiene, una pestaña nueva.
        const Pagina* const primera = PrimeraWeb(foto.fijadas);
        if (!sincro::lateral::AbrirPestana(
                ventana,
                primera ? *primera
                        : Pagina{GURL("chrome://newtab/"), std::u16string()},
                grupo)) {
          continue;
        }
        suyo = espacio->ventanas.insert_or_assign(
                                    numero, Espacio::Suyo{grupo, foto})
                   .first;
      } else if (!cambiados.contains(espacio->numero) &&
                 !sin_mirar_.contains({espacio->numero, numero})) {
        continue;
      }
      const TabGroupId grupo = suyo->second.grupo;
      if (!modelo->group_model()->ContainsTabGroup(grupo)) {
        continue;
      }
      sincro::lateral::PonerAspecto(modelo, grupo, foto.aspecto, falta);
      std::string sesion;
      if (!falta && !sin_mirar_.contains({espacio->numero, numero}) &&
          foto.sesion &&
          (!sesiones::DeEspacio(grupo, &sesion) || sesion != *foto.sesion)) {
        sesiones::PonerEspacio(grupo, *foto.sesion);
        otra_sesion = true;
      }
      if (Texto(carpetas::Retratar(modelo, grupo)) != Texto(foto.fijadas)) {
        carpetas::Igualar(modelo, grupo, foto.fijadas, crear);
      }
    }
    if (otra_sesion) {
      sesiones::Sincronizar(modelo);
    }

    // En el mismo orden, detrás de los favoritos.
    std::vector<int> debido;
    for (const auto& espacio : espacios_) {
      if (espacio->ventanas.contains(numero)) {
        debido.push_back(espacio->numero);
      }
    }
    if (OrdenDe(ventana) != debido) {
      int sitio = modelo->IndexOfFirstNonPinnedTab();
      for (const int cual : debido) {
        const TabGroupId grupo = Con(cual)->ventanas.at(numero).grupo;
        if (!modelo->group_model()->ContainsTabGroup(grupo)) {
          continue;
        }
        const gfx::Range pestanas =
            modelo->group_model()->GetTabGroup(grupo)->ListTabs();
        if (static_cast<int>(pestanas.start()) != sitio) {
          modelo->MoveGroupTo(grupo, sitio);
        }
        sitio += static_cast<int>(pestanas.length());
      }
    }
  }

  // El identificador para otros dispositivos lo lleva solo el de la ventana
  // principal: así cada espacio cuenta una vez.
  void Identificar(const std::vector<BrowserWindowInterface*>& ventanas) {
    BrowserWindowInterface* const principal = Principal(ventanas);
    bool otros = false;
    for (const auto& espacio : espacios_) {
      for (const auto& [numero, suyo] : espacio->ventanas) {
        const std::string id = carpetas::IdSincroDe(suyo.grupo);
        if (!id.empty()) {
          espacio->id_sincro = id;
        }
      }
      const auto suyo = espacio->ventanas.find(NumeroDe(principal));
      if (espacio->id_sincro.empty() || suyo == espacio->ventanas.end() ||
          carpetas::IdSincroDe(suyo->second.grupo) == espacio->id_sincro) {
        continue;
      }
      carpetas::PonerIdSincro(suyo->second.grupo, espacio->id_sincro);
      otros = true;
    }
    if (otros) {
      // Para que se guarde con la sesión.
      for (BrowserWindowInterface* ventana : ventanas) {
        carpetas::Normalizar(ventana->GetTabStripModel());
      }
    }
  }

  // Chromium guarda cada grupo que se crea, y siguen ahí al cerrar la ventana.
  // Con los de la principal basta.
  void SinCopiasGuardadas(
      const std::vector<BrowserWindowInterface*>& ventanas) {
    tab_groups::TabGroupSyncService* const servicio =
        tab_groups::TabGroupSyncServiceFactory::GetForProfile(perfil_);
    if (!servicio) {
      return;
    }
    const int principal = NumeroDe(Principal(ventanas));
    for (const auto& espacio : espacios_) {
      for (const auto& [numero, suyo] : espacio->ventanas) {
        if (numero != principal && servicio->GetGroup(suyo.grupo)) {
          servicio->UnsaveGroup(suyo.grupo);
        }
      }
    }
  }

  // Cómo queda todo: lo que se vea distinto la próxima vez es un cambio.
  void Apuntar(const std::vector<BrowserWindowInterface*>& ventanas) {
    sin_mirar_.clear();
    for (BrowserWindowInterface* ventana : ventanas) {
      const int numero = NumeroDe(ventana);
      const TabStripModel* const modelo = ventana->GetTabStripModel();
      for (const auto& espacio : espacios_) {
        const auto suyo = espacio->ventanas.find(numero);
        if (suyo != espacio->ventanas.end() &&
            modelo->group_model()->ContainsTabGroup(suyo->second.grupo)) {
          suyo->second.foto = FotoDe(modelo, suyo->second.grupo);
        }
      }
      vistas_[numero] = {FavoritosDe(modelo), OrdenDe(ventana)};
    }
  }

  static BrowserWindowInterface* Principal(
      const std::vector<BrowserWindowInterface*>& ventanas) {
    return *std::ranges::min_element(ventanas, {}, &NumeroDe);
  }

  const raw_ptr<Profile> perfil_;
  // En el orden en que se ven.
  std::vector<std::unique_ptr<Espacio>> espacios_;
  std::vector<Copia> favoritos_;
  std::map<int, Vista> vistas_;
  // (espacio, ventana) que se acaban de reconocer.
  std::set<std::pair<int, int>> sin_mirar_;
  // Los que se están quitando a propósito.
  std::set<TabGroupId> quitados_;
  int siguiente_ = 1;
  int activo_ = 0;
  bool en_curso_ = false;
  base::OneShotTimer reloj_;
  base::CallbackListSubscription aviso_;
};

}  // namespace

bool PonerAlDia(Profile* perfil) {
  return perfil->IsOffTheRecord() || Estado::De(perfil).PonerAlDia();
}

void Programar(Profile* perfil) {
  if (!perfil->IsOffTheRecord()) {
    Estado::De(perfil).Programar();
  }
}

std::optional<TabGroupId> EspacioAlAbrir(Profile* perfil,
                                         TabStripModel* modelo) {
  if (perfil->IsOffTheRecord()) {
    return std::nullopt;
  }
  return Estado::De(perfil).EspacioAlAbrir(modelo);
}

void Quitar(Profile* perfil, const TabGroupId& espacio) {
  if (!perfil->IsOffTheRecord()) {
    Estado::De(perfil).Quitar(espacio);
  }
}

BrowserWindowInterface* Principal(Profile* perfil) {
  const std::vector<BrowserWindowInterface*> ventanas =
      sincro::lateral::VentanasDe(perfil);
  return ventanas.empty()
             ? nullptr
             : *std::ranges::min_element(ventanas, {}, &NumeroDe);
}

}  // namespace rumba::ventanas
