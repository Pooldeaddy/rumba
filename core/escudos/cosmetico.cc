#include "rumba/escudos/cosmetico.h"

#include "rumba/escudos/actualizar_listas.h"
#include "rumba/escudos/cookies.h"
#include "rumba/escudos/estadisticas.h"

#include <map>
#include <memory>
#include <optional>
#include <set>
#include <string>
#include <string_view>
#include <vector>

#include "base/logging.h"
#include "base/files/file_path.h"
#include "base/files/file_util.h"
#include "base/functional/bind.h"
#include "base/functional/callback_helpers.h"
#include "base/json/json_reader.h"
#include "base/json/json_writer.h"
#include "base/no_destructor.h"
#include "base/path_service.h"
#include "base/strings/strcat.h"
#include "base/strings/utf_string_conversions.h"
#include "base/task/thread_pool.h"
#include "base/values.h"
#include "chrome/browser/content_settings/host_content_settings_map_factory.h"
#include "chrome/browser/profiles/profile.h"
#include "chrome/common/chrome_isolated_world_ids.h"
#include "components/content_settings/core/browser/host_content_settings_map.h"
#include "components/content_settings/core/common/content_settings.h"
#include "components/content_settings/core/common/content_settings_types.h"
#include "components/subresource_filter/content/browser/content_subresource_filter_throttle_manager.h"
#include "content/public/browser/page.h"
#include "content/public/browser/navigation_handle.h"
#include "content/public/browser/render_frame_host.h"
#include "content/public/browser/web_contents.h"
#include "content/public/browser/web_contents_observer.h"
#include "content/public/browser/web_contents_user_data.h"
#include "net/base/registry_controlled_domains/registry_controlled_domain.h"
#include "url/gurl.h"

namespace rumba::escudos {

namespace {

constexpr char kOcultar[] = "{display:none!important}";
// Selectores por regla en los genéricos: todos son válidos (solo clase o id),
// pero así un fallo raro no anula la lista entera.
constexpr size_t kPorGrupo = 500;

struct Reglas {
  std::string css_genericos;
  std::set<std::string> genericos;
  std::map<std::string, std::vector<std::string>> dominios;
  std::map<std::string, std::set<std::string>> excepciones;
  std::set<std::string> sin_genericos;
  std::set<std::string> sin_ocultar;
};

std::set<std::string> Conjunto(const base::ListValue* lista) {
  std::set<std::string> salida;
  if (lista) {
    for (const base::Value& v : *lista) {
      if (v.is_string()) {
        salida.insert(v.GetString());
      }
    }
  }
  return salida;
}

// En segundo plano: lee y prepara rumba_cosmetico.json.
std::unique_ptr<Reglas> Cargar() {
  const base::FilePath ruta = RutaLista("rumba_cosmetico.json");
  std::string texto;
  if (ruta.empty() || !base::ReadFileToString(ruta, &texto)) {
    return nullptr;
  }
  std::optional<base::DictValue> datos = base::JSONReader::ReadDict(
      texto, base::JSON_PARSE_RFC);
  if (!datos) {
    return nullptr;
  }
  const std::string* formato = datos->FindString("formato");
  if (!formato || *formato != "rumba-cosmetico") {
    return nullptr;
  }

  auto reglas = std::make_unique<Reglas>();
  reglas->genericos = Conjunto(datos->FindList("genericos"));
  reglas->sin_genericos = Conjunto(datos->FindList("sin_genericos"));
  reglas->sin_ocultar = Conjunto(datos->FindList("sin_ocultar"));
  if (const base::DictValue* dominios = datos->FindDict("dominios")) {
    for (const auto [dominio, lista] : *dominios) {
      if (!lista.is_list()) {
        continue;
      }
      std::vector<std::string>& selectores = reglas->dominios[dominio];
      for (const base::Value& v : lista.GetList()) {
        if (v.is_string()) {
          selectores.push_back(v.GetString());
        }
      }
    }
  }
  if (const base::DictValue* excepciones = datos->FindDict("excepciones")) {
    for (const auto [dominio, lista] : *excepciones) {
      if (lista.is_list()) {
        reglas->excepciones[dominio] = Conjunto(&lista.GetList());
      }
    }
  }

  size_t en_grupo = 0;
  for (const std::string& selector : reglas->genericos) {
    if (en_grupo > 0) {
      reglas->css_genericos += ',';
    }
    reglas->css_genericos += selector;
    if (++en_grupo == kPorGrupo) {
      reglas->css_genericos += kOcultar;
      en_grupo = 0;
    }
  }
  if (en_grupo > 0) {
    reglas->css_genericos += kOcultar;
  }
  return reglas;
}

class Almacen {
 public:
  static Almacen& Get() {
    static base::NoDestructor<Almacen> almacen;
    return *almacen;
  }

  void CargarSiHaceFalta() {
    if (pedidas_) {
      return;
    }
    pedidas_ = true;
    base::ThreadPool::PostTaskAndReplyWithResult(
        FROM_HERE, {base::MayBlock(), base::TaskPriority::USER_VISIBLE},
        base::BindOnce(&Cargar),
        base::BindOnce(
            [](std::unique_ptr<Reglas> reglas) {
              // Si una lista nueva no se puede leer, sigue la anterior.
              if (reglas || !Almacen::Get().reglas_) {
                Almacen::Get().reglas_ = std::move(reglas);
              }
            }));
  }

  const Reglas* reglas() const { return reglas_.get(); }

  // Lista nueva: se cambia al terminar de leerla.
  void Recargar() {
    pedidas_ = false;
    CargarSiHaceFalta();
  }

 private:
  bool pedidas_ = false;
  std::unique_ptr<Reglas> reglas_;
};

// «a.b.ejemplo.com» → {«a.b.ejemplo.com», «b.ejemplo.com», «ejemplo.com»}.
std::vector<std::string> Sufijos(const std::string& host) {
  std::vector<std::string> salida;
  std::string_view resto(host);
  while (!resto.empty()) {
    salida.emplace_back(resto);
    const size_t punto = resto.find('.');
    if (punto == std::string_view::npos) {
      break;
    }
    resto.remove_prefix(punto + 1);
  }
  return salida;
}

// La hoja de estilo para una web. Vacía si no hay nada que ocultar.
std::string CssPara(const Reglas& reglas,
                    const std::string& host,
                    bool con_genericos) {
  const std::vector<std::string> sufijos = Sufijos(host);
  std::set<std::string> excepciones;
  for (const std::string& s : sufijos) {
    if (reglas.sin_ocultar.contains(s)) {
      return std::string();
    }
    if (reglas.sin_genericos.contains(s)) {
      con_genericos = false;
    }
    if (auto it = reglas.excepciones.find(s); it != reglas.excepciones.end()) {
      excepciones.insert(it->second.begin(), it->second.end());
    }
  }

  std::string css;
  for (const std::string& s : sufijos) {
    auto it = reglas.dominios.find(s);
    if (it == reglas.dominios.end()) {
      continue;
    }
    // Uno por regla: un selector que este Blink no entienda solo anula el
    // suyo.
    for (const std::string& selector : it->second) {
      if (!excepciones.contains(selector)) {
        base::StrAppend(&css, {selector, kOcultar});
      }
    }
  }

  if (con_genericos) {
    bool afectan = false;
    for (const std::string& selector : excepciones) {
      if (reglas.genericos.contains(selector)) {
        afectan = true;
        break;
      }
    }
    if (!afectan) {
      css += reglas.css_genericos;
    } else {
      for (const std::string& selector : reglas.genericos) {
        if (!excepciones.contains(selector)) {
          base::StrAppend(&css, {selector, kOcultar});
        }
      }
    }
  }
  return css;
}

class Cosmetico : public content::WebContentsObserver,
                  public content::WebContentsUserData<Cosmetico> {
 public:
  Cosmetico(const Cosmetico&) = delete;
  Cosmetico& operator=(const Cosmetico&) = delete;
  ~Cosmetico() override = default;

  int bloqueados() const { return bloqueados_; }

  void Sumar(uint32_t cuantos) {
    bloqueados_ += cuantos;
    // A las estadísticas de la Biblioteca (solo el número del día).
    Profile* perfil =
        Profile::FromBrowserContext(web_contents()->GetBrowserContext());
    if (perfil && !perfil->IsOffTheRecord()) {
      ::rumba::escudos::Sumar(perfil->GetPrefs(), Dato::kBloqueos,
                              static_cast<int>(cuantos));
    }
    VLOG(1) << "Escudos: " << bloqueados_ << " bloqueos en "
            << web_contents()->GetLastCommittedURL().host();
    Avisar();
  }

  // content::WebContentsObserver:
  void DidFinishNavigation(content::NavigationHandle* navegacion) override {
    if (!navegacion->HasCommitted() || navegacion->IsSameDocument()) {
      return;
    }
    if (navegacion->IsInPrimaryMainFrame() && bloqueados_ != 0) {
      bloqueados_ = 0;
      Avisar();
    }
    if (navegacion->IsErrorPage()) {
      return;
    }
    const Reglas* reglas = Almacen::Get().reglas();
    const GURL& url = navegacion->GetURL();
    if (!url.SchemeIsHTTPOrHTTPS()) {
      return;
    }
    content::RenderFrameHost* marco = navegacion->GetRenderFrameHost();
    if (!marco) {
      return;
    }
    const GURL principal = marco->GetOutermostMainFrame()->GetLastCommittedURL();
    if (!principal.SchemeIsHTTPOrHTTPS()) {
      return;
    }

    // Escudos quitados en esta web (ajuste «Anuncios»: Permitir).
    Profile* perfil =
        Profile::FromBrowserContext(web_contents()->GetBrowserContext());
    HostContentSettingsMap* mapa =
        HostContentSettingsMapFactory::GetForProfile(perfil);
    if (!mapa || mapa->GetContentSetting(principal, GURL(),
                                         ContentSettingsType::ADS) ==
                     CONTENT_SETTING_ALLOW) {
      return;
    }

    RechazarCookies(navegacion);
    if (!reglas) {
      return;
    }

    // Los genéricos, en la web principal y en sus marcos del mismo sitio; en
    // los de otros sitios (casi siempre anuncios ya bloqueados), solo las
    // reglas propias de ese sitio.
    const bool con_genericos =
        navegacion->IsInOutermostMainFrame() ||
        net::registry_controlled_domains::SameDomainOrHost(
            url, principal,
            net::registry_controlled_domains::INCLUDE_PRIVATE_REGISTRIES);
    const std::string css = CssPara(*reglas, std::string(url.host()), con_genericos);
    if (css.empty()) {
      return;
    }

    std::string literal;
    base::JSONWriter::Write(base::Value(css), &literal);
    // En un mundo aislado: la web no ve este código. La hoja va en
    // adoptedStyleSheets, que existe aunque el documento aún esté vacío.
    const std::string script = base::StrCat(
        {"(()=>{try{const s=new CSSStyleSheet();s.replaceSync(", literal,
         ");document.adoptedStyleSheets=[...document.adoptedStyleSheets,s];}"
         "catch(e){}})();"});
    marco->ExecuteJavaScriptInIsolatedWorld(base::UTF8ToUTF16(script),
                                            base::DoNothing(),
                                            ISOLATED_WORLD_ID_CHROME_INTERNAL);
  }

 private:
  friend class content::WebContentsUserData<Cosmetico>;

  void Avisar();

  int bloqueados_ = 0;

  explicit Cosmetico(content::WebContents* web_contents)
      : content::WebContentsObserver(web_contents),
        content::WebContentsUserData<Cosmetico>(*web_contents) {}

  WEB_CONTENTS_USER_DATA_KEY_DECL();
};

WEB_CONTENTS_USER_DATA_KEY_IMPL(Cosmetico);

base::RepeatingCallbackList<void(content::WebContents*)>& Avisos() {
  static base::NoDestructor<
      base::RepeatingCallbackList<void(content::WebContents*)>>
      avisos;
  return *avisos;
}

void Cosmetico::Avisar() {
  Avisos().Notify(web_contents());
}

// Lo llama el filtro de subrecursos (parche 0018) con lo bloqueado en un
// marco. Solo cuenta la página que se ve, no las que se precargan.
void Contar(content::RenderFrameHost* marco, uint32_t cuantos) {
  if (!marco->GetPage().IsPrimary()) {
    return;
  }
  Cosmetico* cosmetico = Cosmetico::FromWebContents(
      content::WebContents::FromRenderFrameHost(marco));
  if (cosmetico) {
    cosmetico->Sumar(cuantos);
  }
}

}  // namespace

void AdjuntarCosmetico(content::WebContents* web_contents) {
  if (!web_contents) {
    return;
  }
  static bool enganchado = false;
  if (!enganchado) {
    enganchado = true;
    subresource_filter::ContentSubresourceFilterThrottleManager::
        RumbaSetDisallowedCallback(base::BindRepeating(&Contar));
  }
  Almacen::Get().CargarSiHaceFalta();
  Cosmetico::CreateForWebContents(web_contents);
}

void RecargarCosmetico() {
  Almacen::Get().Recargar();
}

int BloqueadosEn(content::WebContents* web_contents) {
  Cosmetico* cosmetico =
      web_contents ? Cosmetico::FromWebContents(web_contents) : nullptr;
  return cosmetico ? cosmetico->bloqueados() : 0;
}

base::CallbackListSubscription AlCambiarBloqueados(
    base::RepeatingCallback<void(content::WebContents*)> callback) {
  return Avisos().Add(std::move(callback));
}

}  // namespace rumba::escudos
