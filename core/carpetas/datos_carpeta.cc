#include "rumba/carpetas/datos_carpeta.h"

#include <algorithm>
#include <optional>
#include <set>
#include <utility>

#include "base/json/json_reader.h"
#include "base/json/json_writer.h"
#include "base/no_destructor.h"
#include "base/strings/utf_string_conversions.h"
#include "base/uuid.h"
#include "base/values.h"
#include "components/prefs/pref_registry_simple.h"
#include "components/prefs/pref_service.h"
#include "components/user_prefs/user_prefs.h"
#include "content/public/browser/browser_context.h"
#include "content/public/browser/navigation_controller.h"
#include "content/public/browser/navigation_entry.h"
#include "content/public/browser/web_contents.h"
#include "content/public/browser/web_contents_user_data.h"
#include "rumba/carpetas/enlaces_fijada.h"

namespace rumba::carpetas {
namespace {

constexpr char kPrefReparados[] = "rumba.favoritos.en_su_pagina";


// La marca de una pestaña, pegada a ella.
class Marca : public content::WebContentsUserData<Marca> {
 public:
  ~Marca() override = default;

  bool fijada = false;
  std::string carpeta;
  Pagina pagina;
  std::u16string nombre;
  // Las carpetas de su espacio, si es la que las guarda.
  std::string arbol;
  // Las que traía de la sesión, hasta que se colocan.
  std::string arbol_leido;

 private:
  explicit Marca(content::WebContents* contenido)
      : content::WebContentsUserData<Marca>(*contenido) {}

  friend content::WebContentsUserData<Marca>;
  WEB_CONTENTS_USER_DATA_KEY_DECL();
};

WEB_CONTENTS_USER_DATA_KEY_IMPL(Marca);

const Marca* MarcaDe(const content::WebContents* contenido) {
  return contenido ? Marca::FromWebContents(contenido) : nullptr;
}

struct Registro {
  // Las carpetas que se han visto desde que se abrió Rumba. Mandan sobre lo
  // guardado en cada pestaña: al recuperar una pestaña cerrada antes de
  // cambiar el nombre, vale el nuevo.
  std::map<std::string, Carpeta> carpetas;
  std::vector<std::string> orden;
  std::set<std::string> borradas;
  std::map<tab_groups::TabGroupId, Arbol> arboles;
  std::map<tab_groups::TabGroupId, std::string> ids_sincro;
  base::RepeatingClosureList avisos;
  base::RepeatingCallbackList<void(const tab_groups::TabGroupId&, Peticion)>
      peticiones;
};

Registro& Datos() {
  static base::NoDestructor<Registro> registro;
  return *registro;
}

base::DictValue EscribirCarpeta(const std::string& id) {
  const Carpeta carpeta = Buscar(id);
  base::DictValue datos;
  datos.Set("id", id);
  datos.Set("nombre", base::UTF16ToUTF8(carpeta.nombre));
  datos.Set("plegada", carpeta.plegada);
  if (!carpeta.padre.empty()) {
    datos.Set("padre", carpeta.padre);
  }
  if (carpeta.color >= 0) {
    datos.Set("color", carpeta.color);
  }
  return datos;
}

std::optional<Leida> LeerCarpeta(const base::DictValue& datos) {
  const std::string* id = datos.FindString("id");
  if (!id || id->empty()) {
    return std::nullopt;
  }
  const std::string* nombre = datos.FindString("nombre");
  const std::string* padre = datos.FindString("padre");
  return Leida{
      .id = *id,
      .carpeta = {.nombre = nombre ? base::UTF8ToUTF16(*nombre)
                                   : std::u16string(),
                  .plegada = datos.FindBool("plegada").value_or(false),
                  .padre = padre ? *padre : std::string(),
                  .antes = datos.FindInt("antes").value_or(-1),
                  .color = datos.FindInt("color").value_or(-1)}};
}

void Recordar(const Leida& leida) {
  if (!Existe(leida.id)) {
    Guardar(leida.id, leida.carpeta);
  }
}

}  // namespace

std::string IdDe(const content::WebContents* contenido) {
  const Marca* marca = MarcaDe(contenido);
  return marca ? marca->carpeta : std::string();
}

void Asignar(content::WebContents* contenido, const std::string& id) {
  if (contenido && IdDe(contenido) != id) {
    Marca::GetOrCreateForWebContents(contenido)->carpeta = id;
    PonerEnlaces(contenido);
  }
}

bool EsFijada(const content::WebContents* contenido) {
  const Marca* marca = MarcaDe(contenido);
  return marca && (marca->fijada || !marca->carpeta.empty());
}

void PonerFijada(content::WebContents* contenido, bool fijada) {
  if (!contenido || (!fijada && !MarcaDe(contenido))) {
    return;
  }
  Marca* marca = Marca::GetOrCreateForWebContents(contenido);
  marca->fijada = fijada;
  if (!fijada) {
    marca->carpeta.clear();
    marca->pagina = Pagina();
  }
  PonerEnlaces(contenido);
}

Pagina PaginaFijada(const content::WebContents* contenido) {
  const Marca* marca = MarcaDe(contenido);
  return marca ? marca->pagina : Pagina();
}

bool FavoritoApagado(content::WebContents* contenido) {
  return EsFijada(contenido) && (contenido->WasDiscarded() ||
                                 contenido->GetController().NeedsReload());
}

void PonerPaginaFijada(content::WebContents* contenido, const Pagina& pagina) {
  if (contenido) {
    Marca::GetOrCreateForWebContents(contenido)->pagina = pagina;
    PonerEnlaces(contenido);
  }
}

std::u16string NombrePropio(const content::WebContents* contenido) {
  const Marca* marca = MarcaDe(contenido);
  return marca ? marca->nombre : std::u16string();
}

void PonerNombrePropio(content::WebContents* contenido,
                       const std::u16string& nombre) {
  if (contenido && NombrePropio(contenido) != nombre) {
    Marca::GetOrCreateForWebContents(contenido)->nombre = nombre;
  }
}

std::u16string TituloDe(content::WebContents* contenido) {
  std::u16string nombre = NombrePropio(contenido);
  return nombre.empty() ? contenido->GetTitle() : nombre;
}

std::u16string NombreAlLado(content::WebContents* contenido) {
  const std::u16string nombre = NombrePropio(contenido);
  const content::NavigationEntry* const entrada =
      contenido->GetController().GetLastCommittedEntry();
  // Sin título, GetTitle() da la dirección.
  if (nombre.empty() || !EsFijada(contenido) || FavoritoApagado(contenido) ||
      !entrada || entrada->GetTitle().empty() ||
      contenido->GetTitle() == nombre) {
    return std::u16string();
  }
  return contenido->GetTitle();
}

void Copiar(const content::WebContents* de, content::WebContents* a) {
  const Marca* origen = MarcaDe(de);
  if (!origen || !a) {
    return;
  }
  Marca* copia = Marca::GetOrCreateForWebContents(a);
  copia->fijada = origen->fijada;
  copia->carpeta = origen->carpeta;
  copia->pagina = origen->pagina;
  copia->nombre = origen->nombre;
  copia->arbol = origen->arbol;
  copia->arbol_leido = origen->arbol_leido;
  PonerEnlaces(a);
}

Carpeta Buscar(const std::string& id) {
  const auto it = Datos().carpetas.find(id);
  return it != Datos().carpetas.end() ? it->second : Carpeta();
}

bool Existe(const std::string& id) {
  return Datos().carpetas.contains(id);
}

void Guardar(const std::string& id, const Carpeta& carpeta) {
  Registro& datos = Datos();
  if (datos.carpetas.insert_or_assign(id, carpeta).second) {
    datos.orden.push_back(id);
  }
  datos.borradas.erase(id);
}

std::string IdComun(const std::string& id) {
  return id.substr(0, id.find('~'));
}

std::string OtroId(const std::string& id) {
  return IdComun(id) + "~" +
         base::Uuid::GenerateRandomV4().AsLowercaseString().substr(0, 8);
}

std::string Nueva(const Carpeta& carpeta) {
  const std::string id = base::Uuid::GenerateRandomV4().AsLowercaseString();
  Guardar(id, carpeta);
  return id;
}

void Borrar(const std::string& id) {
  Registro& datos = Datos();
  if (datos.carpetas.erase(id)) {
    std::erase(datos.orden, id);
    datos.borradas.insert(id);
  }
}

std::vector<CarpetaDelArbol> DeEspacio(const tab_groups::TabGroupId& espacio) {
  std::vector<CarpetaDelArbol> lista;
  for (const std::string& id : Datos().orden) {
    const Carpeta& carpeta = Datos().carpetas.at(id);
    if (carpeta.espacio == espacio) {
      lista.push_back({id, carpeta.padre, carpeta.antes});
    }
  }
  return lista;
}

Arbol& ArbolDe(const tab_groups::TabGroupId& espacio) {
  return Datos().arboles[espacio];
}

std::string ParaSesion(const content::WebContents* contenido) {
  if (!EsFijada(contenido)) {
    return std::string();
  }
  const Marca* marca = MarcaDe(contenido);
  base::DictValue datos;
  if (!marca->carpeta.empty()) {
    datos = EscribirCarpeta(marca->carpeta);
    // Las que la contienen, para que una pestaña cerrada vuelva a su sitio
    // aunque ya no quede nada de ellas.
    base::ListValue padres;
    std::set<std::string> vistas = {marca->carpeta};
    for (std::string id = Buscar(marca->carpeta).padre;
         Existe(id) && vistas.insert(id).second; id = Buscar(id).padre) {
      padres.Append(EscribirCarpeta(id));
    }
    if (!padres.empty()) {
      datos.Set("padres", std::move(padres));
    }
  }
  datos.Set("fijada", true);
  if (marca->pagina.url.is_valid()) {
    datos.Set("url", marca->pagina.url.spec());
    datos.Set("titulo", base::UTF16ToUTF8(marca->pagina.titulo));
  }
  return base::WriteJson(datos).value_or(std::string());
}

std::string ArbolParaSesion(const content::WebContents* contenido) {
  const Marca* marca = MarcaDe(contenido);
  if (!marca) {
    return std::string();
  }
  return marca->arbol.empty() ? marca->arbol_leido : marca->arbol;
}

bool EncargarArbol(content::WebContents* contenido, const std::string& texto) {
  if (!contenido || (texto.empty() && !MarcaDe(contenido))) {
    return false;
  }
  Marca* marca = Marca::GetOrCreateForWebContents(contenido);
  if (marca->arbol == texto) {
    return false;
  }
  marca->arbol = texto;
  return true;
}

std::string EscribirArbol(const Arbol& arbol, const std::string& espacio_id) {
  base::ListValue lista;
  // Sin "id": las versiones de antes lo saltan.
  if (!espacio_id.empty()) {
    lista.Append(base::DictValue().Set("espacio", espacio_id));
  }
  int antes = 0;
  for (const Plano& plano : Aplanar(arbol)) {
    if (!plano.clave.es_carpeta()) {
      ++antes;
      continue;
    }
    base::DictValue carpeta = EscribirCarpeta(plano.clave.carpeta);
    carpeta.Set("antes", antes);
    lista.Append(std::move(carpeta));
  }
  return lista.empty() ? std::string()
                       : base::WriteJson(lista).value_or(std::string());
}

void RestaurarDeSesion(content::WebContents* contenido,
                       const std::map<std::string, std::string>& datos) {
  if (const auto arbol = datos.find(kClaveArbol);
      arbol != datos.end() && !arbol->second.empty()) {
    Marca::GetOrCreateForWebContents(contenido)->arbol_leido = arbol->second;
  }
  if (const auto nombre = datos.find(kClaveNombre); nombre != datos.end()) {
    PonerNombrePropio(contenido, base::UTF8ToUTF16(nombre->second));
  }
  const auto it = datos.find(kClaveSesion);
  if (it == datos.end() || it->second.empty()) {
    return;
  }
  const std::optional<base::DictValue> leido =
      base::JSONReader::ReadDict(it->second, base::JSON_PARSE_RFC);
  if (!leido) {
    return;
  }
  // Las sesiones de antes de que hubiera webs fijadas solo traen la carpeta.
  if (const std::optional<Leida> carpeta = LeerCarpeta(*leido)) {
    if (const base::ListValue* padres = leido->FindList("padres")) {
      for (const base::Value& padre : *padres) {
        if (const base::DictValue* dict = padre.GetIfDict()) {
          if (const std::optional<Leida> leida = LeerCarpeta(*dict)) {
            Recordar(*leida);
          }
        }
      }
    }
    Recordar(*carpeta);
    Asignar(contenido, carpeta->id);
  }
  PonerFijada(contenido, true);
  if (const std::string* url = leido->FindString("url")) {
    const std::string* titulo = leido->FindString("titulo");
    PonerPaginaFijada(contenido,
                      {GURL(*url), titulo ? base::UTF8ToUTF16(*titulo)
                                          : std::u16string()});
  }
}

void RegistrarPreferencias(PrefRegistrySimple* registro) {
  registro->RegisterBooleanPref(kPrefReparados, false);
}

void NoHaceFaltaReparar(PrefService* preferencias) {
  preferencias->SetBoolean(kPrefReparados, true);
}

std::optional<Pagina> ReparaAlRecuperar(content::WebContents* contenido,
                                        const GURL& url) {
  // Los perfiles que se reparan mientras Rumba siga abierta.
  static base::NoDestructor<std::set<std::string>> en_curso;
  content::BrowserContext* const contexto = contenido->GetBrowserContext();
  PrefService* const preferencias = user_prefs::UserPrefs::Get(contexto);
  if (!preferencias->GetBoolean(kPrefReparados)) {
    preferencias->SetBoolean(kPrefReparados, true);
    en_curso->insert(contexto->UniqueId());
  }
  const Pagina pagina = PaginaFijada(contenido);
  if (!en_curso->contains(contexto->UniqueId()) || !EsFijada(contenido) ||
      !pagina.url.is_valid() || pagina.url == url) {
    return std::nullopt;
  }
  return pagina;
}

std::vector<Leida> TomarArbolLeido(content::WebContents* contenido,
                                   std::string* espacio_id) {
  std::vector<Leida> lista;
  if (!MarcaDe(contenido)) {
    return lista;
  }
  const std::string texto = std::exchange(
      Marca::FromWebContents(contenido)->arbol_leido, std::string());
  if (texto.empty()) {
    return lista;
  }
  const std::optional<base::ListValue> leido =
      base::JSONReader::ReadList(texto, base::JSON_PARSE_RFC);
  if (!leido) {
    return lista;
  }
  for (const base::Value& valor : *leido) {
    const base::DictValue* dict = valor.GetIfDict();
    if (const std::string* id = dict ? dict->FindString("espacio") : nullptr;
        id && espacio_id) {
      *espacio_id = *id;
      continue;
    }
    std::optional<Leida> leida = dict ? LeerCarpeta(*dict) : std::nullopt;
    if (leida && !Datos().borradas.contains(leida->id)) {
      lista.push_back(std::move(*leida));
    }
  }
  return lista;
}

std::string IdSincroDe(const tab_groups::TabGroupId& espacio) {
  const auto it = Datos().ids_sincro.find(espacio);
  return it == Datos().ids_sincro.end() ? std::string() : it->second;
}

void PonerIdSincro(const tab_groups::TabGroupId& espacio,
                   const std::string& id) {
  // Uno por espacio: si lo tenía otro (de una ventana ya cerrada), lo pierde.
  std::erase_if(Datos().ids_sincro, [&](const auto& par) {
    return par.first == espacio || par.second == id;
  });
  if (!id.empty()) {
    Datos().ids_sincro[espacio] = id;
  }
}

std::optional<tab_groups::TabGroupId> EspacioDeIdSincro(const std::string& id) {
  for (const auto& [espacio, suyo] : Datos().ids_sincro) {
    if (suyo == id) {
      return espacio;
    }
  }
  return std::nullopt;
}

base::CallbackListSubscription AlCambiar(base::RepeatingClosure aviso) {
  return Datos().avisos.Add(std::move(aviso));
}

void Avisar() {
  Datos().avisos.Notify();
}

base::CallbackListSubscription AlPedir(AvisoPeticion aviso) {
  return Datos().peticiones.Add(std::move(aviso));
}

void Pedir(const tab_groups::TabGroupId& espacio, Peticion peticion) {
  Datos().peticiones.Notify(espacio, peticion);
}

}  // namespace rumba::carpetas
