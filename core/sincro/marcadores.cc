// Sincronización de los marcadores: cada marcador y cada carpeta es un
// registro (tipo "marcador") con su identificador de Chromium (uuid), que es
// el mismo en todos los dispositivos. Las carpetas fijas (barra, otros, móvil)
// tienen el mismo uuid en todas partes y no se sincronizan: son los padres.
// Se compila con lateral.cc.

#include "rumba/sincro/marcadores.h"

#include <algorithm>
#include <utility>

#include "base/json/json_reader.h"
#include "base/json/json_writer.h"
#include "base/location.h"
#include "base/strings/utf_string_conversions.h"
#include "base/uuid.h"
#include "base/values.h"
#include "chrome/browser/bookmarks/bookmark_model_factory.h"
#include "chrome/browser/profiles/profile.h"
#include "components/bookmarks/browser/bookmark_model.h"
#include "components/bookmarks/browser/bookmark_node.h"
#include "components/bookmarks/common/bookmark_metrics.h"
#include "url/gurl.h"

namespace rumba::sincro::marcadores {
namespace {

using bookmarks::BookmarkModel;
using bookmarks::BookmarkNode;
using Busqueda = BookmarkModel::NodeTypeForUuidLookup;

constexpr auto kOrigen = bookmarks::metrics::BookmarkEditSource::kOther;

BookmarkModel* Modelo(Profile* perfil) {
  BookmarkModel* modelo =
      BookmarkModelFactory::GetForBrowserContextIfExists(perfil);
  return modelo && modelo->loaded() ? modelo : nullptr;
}

void Recorrer(const BookmarkNode* carpeta, lateral::Foto& foto) {
  for (size_t i = 0; i < carpeta->children().size(); ++i) {
    const BookmarkNode* nodo = carpeta->children()[i].get();
    base::DictValue valor;
    valor.Set("t", base::UTF16ToUTF8(nodo->GetTitle()));
    valor.Set("p", carpeta->uuid().AsLowercaseString());
    valor.Set("i", static_cast<int>(i));
    if (nodo->is_url()) {
      valor.Set("u", nodo->url().spec());
    }
    std::string texto;
    base::JSONWriter::Write(valor, &texto);
    foto[{kTipo, nodo->uuid().AsLowercaseString()}] = std::move(texto);
    if (nodo->is_folder()) {
      Recorrer(nodo, foto);
    }
  }
}

const BookmarkNode* Buscar(BookmarkModel* modelo, const std::string& id) {
  const base::Uuid uuid = base::Uuid::ParseLowercase(id);
  return uuid.is_valid()
             ? modelo->GetNodeByUuid(uuid, Busqueda::kLocalOrSyncableNodes)
             : nullptr;
}

// Solo los marcadores de este equipo, no los de la cuenta ni los gestionados.
bool EsLocal(BookmarkModel* modelo, const BookmarkNode* nodo) {
  for (const BookmarkNode* actual = nodo; actual; actual = actual->parent()) {
    if (actual == modelo->bookmark_bar_node() ||
        actual == modelo->other_node() || actual == modelo->mobile_node()) {
      return true;
    }
  }
  return false;
}

struct Llegado {
  std::string id;
  std::u16string titulo;
  std::string padre;
  size_t indice = 0;
  std::optional<GURL> url;
};

}  // namespace

bool Listos(Profile* perfil) {
  return Modelo(perfil) != nullptr;
}

void Hacer(Profile* perfil, lateral::Foto& foto) {
  BookmarkModel* const modelo = Modelo(perfil);
  if (!modelo) {
    return;
  }
  Recorrer(modelo->bookmark_bar_node(), foto);
  Recorrer(modelo->other_node(), foto);
  Recorrer(modelo->mobile_node(), foto);
}

void Aplicar(Profile* perfil, const std::vector<Registro>& registros) {
  BookmarkModel* const modelo = Modelo(perfil);
  if (!modelo) {
    return;
  }
  std::vector<Llegado> llegados;
  for (const Registro& registro : registros) {
    if (registro.tipo != kTipo) {
      continue;
    }
    if (registro.borrado()) {
      const BookmarkNode* nodo = Buscar(modelo, registro.id);
      if (nodo && !modelo->is_permanent_node(nodo) && EsLocal(modelo, nodo)) {
        modelo->Remove(nodo, kOrigen, FROM_HERE);
      }
      continue;
    }
    std::optional<base::DictValue> valor =
        base::JSONReader::ReadDict(*registro.valor, base::JSON_PARSE_RFC);
    if (!valor) {
      continue;
    }
    const std::string* titulo = valor->FindString("t");
    const std::string* padre = valor->FindString("p");
    const std::string* url = valor->FindString("u");
    Llegado llegado;
    llegado.id = registro.id;
    llegado.titulo = titulo ? base::UTF8ToUTF16(*titulo) : std::u16string();
    llegado.padre = padre ? *padre : std::string();
    llegado.indice = static_cast<size_t>(std::max(0, valor->FindInt("i").value_or(0)));
    if (url) {
      const GURL direccion(*url);
      if (!direccion.is_valid() || direccion.SchemeIs("javascript")) {
        continue;
      }
      llegado.url = direccion;
    }
    llegados.push_back(std::move(llegado));
  }
  // Por posición, para que cada uno caiga en su sitio al irlos poniendo.
  std::ranges::stable_sort(llegados, {}, &Llegado::indice);

  // Dos vueltas: en la primera se crea lo que falta (las carpetas pueden
  // llegar después que lo que tienen dentro); en la segunda, cada uno a su
  // carpeta y su sitio.
  for (int vuelta = 0; vuelta < 2; ++vuelta) {
    for (const Llegado& llegado : llegados) {
      const BookmarkNode* padre = Buscar(modelo, llegado.padre);
      if (!padre || !padre->is_folder() || !EsLocal(modelo, padre)) {
        padre = modelo->other_node();
      }
      const size_t indice = std::min(llegado.indice, padre->children().size());
      const BookmarkNode* nodo = Buscar(modelo, llegado.id);
      if (nodo && (modelo->is_permanent_node(nodo) || !EsLocal(modelo, nodo))) {
        continue;
      }
      if (!nodo) {
        const base::Uuid uuid = base::Uuid::ParseLowercase(llegado.id);
        if (!uuid.is_valid()) {
          continue;
        }
        if (llegado.url) {
          modelo->AddURL(padre, indice, llegado.titulo, *llegado.url, nullptr,
                         std::nullopt, uuid);
        } else {
          modelo->AddFolder(padre, indice, llegado.titulo, nullptr,
                            std::nullopt, uuid);
        }
        continue;
      }
      if (nodo->GetTitle() != llegado.titulo) {
        modelo->SetTitle(nodo, llegado.titulo, kOrigen);
      }
      if (llegado.url && nodo->is_url() && nodo->url() != *llegado.url) {
        modelo->SetURL(nodo, *llegado.url, kOrigen);
      }
      // Una carpeta no puede ir dentro de sí misma.
      bool dentro = false;
      for (const BookmarkNode* p = padre; p; p = p->parent()) {
        dentro |= p == nodo;
      }
      if (dentro) {
        continue;
      }
      const std::optional<size_t> ahora =
          nodo->parent() == padre ? padre->GetIndexOf(nodo) : std::nullopt;
      if (ahora != indice) {
        // Move() cuenta la posición como si aún estuviera donde está.
        modelo->Move(nodo, padre,
                     ahora && *ahora < indice ? indice + 1 : indice);
      }
    }
  }
}

}  // namespace rumba::sincro::marcadores
