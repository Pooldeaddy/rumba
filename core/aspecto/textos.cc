#include "rumba/aspecto/textos.h"

#include "base/strings/string_util.h"
#include "build/build_config.h"
#include "rumba/idioma/idioma.h"

namespace rumba {
namespace {

struct Texto {
  const char* clave;
  const char16_t* es;
  const char16_t* en;
};

constexpr Texto kTextos[] = {
    {"rumbaPaleta", u"Paleta de color", u"Color palette"},
    {"rumbaPaletaDetalle",
     u"El color que predomina en la ventana, los botones y las páginas de "
     u"Rumba",
     u"The main color of the window, the buttons and Rumba's own pages"},
    {"rumbaPaletaRumba", u"Rumba", u"Rumba"},
    {"rumbaPaletaSistema", u"Del sistema", u"System"},
    {"rumbaPaletaOceano", u"Océano", u"Ocean"},
    {"rumbaPaletaBosque", u"Bosque", u"Forest"},
    {"rumbaPaletaAtardecer", u"Atardecer", u"Sunset"},
    {"rumbaPaletaLavanda", u"Lavanda", u"Lavender"},
    {"rumbaPaletaCereza", u"Cereza", u"Cherry"},
    {"rumbaPaletaArena", u"Arena", u"Sand"},
    {"rumbaPaletaGrafito", u"Grafito", u"Graphite"},
    {"rumbaPaletaPersonal", u"Tu color", u"Your color"},
    {"rumbaMaterial", u"Material de la ventana", u"Window material"},
#if BUILDFLAG(IS_MAC)
    {"rumbaMaterialMica", u"El de macOS", u"macOS default"},
    {"rumbaMaterialAcrilico", u"Translúcido", u"Translucent"},
#else
    {"rumbaMaterialMica", u"Mica (el de Windows 11)",
     u"Mica (Windows 11 default)"},
    {"rumbaMaterialAcrilico", u"Acrílico (translúcido)",
     u"Acrylic (translucent)"},
#endif
    {"rumbaMaterialSolido", u"Sólido", u"Solid"},
    {"rumbaTransparencia", u"Transparencia", u"Transparency"},
    {"rumbaTransparenciaMin", u"Nada", u"None"},
    {"rumbaTransparenciaMax", u"Máxima", u"Full"},
    {"rumbaIntensidad", u"Intensidad del color", u"Color intensity"},
    {"rumbaIntensidadMin", u"Neutro", u"Neutral"},
    {"rumbaIntensidadMax", u"Vivo", u"Vivid"},
    {"rumbaDegradado", u"Degradado", u"Gradient"},
    {"rumbaDegradadoDetalle", u"Si lo quitas, la ventana lleva un color liso",
     u"Turn it off for a flat color"},
    {"rumbaColorEspacios", u"Añadir el color de cada espacio",
     u"Add each space's color"},
    {"rumbaColorEspaciosDetalle",
     u"El espacio activo tiñe la parte baja de la ventana",
     u"The active space tints the bottom of the window"},
    {"rumbaDireccionEnLaWeb", u"Barra de direcciones centrada en la web",
     u"Center the address bar on the page"},
    {"rumbaDireccionEnLaWebDetalle",
     u"Si lo quitas, se centra en toda la ventana",
     u"Turn it off to center it on the whole window"},
    {"rumbaDireccionEnLateral", u"Barra de direcciones en el lateral",
     u"Address bar in the sidebar"},
    {"rumbaDireccionEnLateralDetalle",
     u"Encima de los favoritos. Con el lateral en iconos u oculto, vuelve "
     u"arriba",
     u"Above your favorites. With the sidebar collapsed or hidden, it goes "
     u"back to the top"},
    {"rumbaElegirFoto", u"Usar una foto tuya…", u"Use your own photo…"},
    {"rumbaElegirFotoDetalle",
     u"Elige una imagen del equipo: se recorta en cuadrado y sale la primera "
     u"de la lista",
     u"Pick an image from your computer: it's cropped square and shown first "
     u"in the list"},
    {"rumbaSombraIconos", u"Botones con fondo y sombra",
     u"Buttons with background and shadow"},
    {"rumbaSombraIconosDetalle",
     u"Los botones de arriba se ven en relieve, y más al pasar el ratón",
     u"Top buttons look raised, more so on hover"},
    {"rumbaBotonGrupos", u"Botón de espacios y grupos guardados",
     u"Spaces and saved groups button"},
    {"rumbaBotonGruposDetalle",
     u"Si lo quitas, los espacios siguen en el menú de Rumba",
     u"If you turn it off, spaces are still in the Rumba menu"},
    {"rumbaBotonBuscar", u"Botón de buscar pestañas", u"Search tabs button"},
    {"rumbaBotonBuscarDetalle",
     u"Si lo quitas, se buscan con Ctrl+Mayús+A o desde el menú de Rumba",
     u"If you turn it off, search with Ctrl+Shift+A or from the Rumba menu"},
    {"rumbaEscudosFila", u"Escudos: webs con excepciones",
     u"Shields: website exceptions"},
    {"rumbaEscudosFilaDetalle",
     u"Mira, añade o quita las webs en las que los escudos no actúan",
     u"See, add or remove the websites where shields are off"},
};

}  // namespace

std::vector<std::pair<std::string, std::u16string>> TextosAjustes(
    std::string_view idioma) {
  std::vector<std::pair<std::string, std::u16string>> textos;
  for (const Texto& t : kTextos) {
    textos.emplace_back(
        t.clave, base::StartsWith(idioma, "es") ? t.es : rumba::idioma::Texto(t.es, t.en));
  }
  return textos;
}

}  // namespace rumba
