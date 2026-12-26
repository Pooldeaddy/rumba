// Generado por scripts/novedades.py a partir de novedades.json.
// No se edita a mano.

#include "base/containers/span.h"
#include "rumba/novedades/versiones.h"

namespace rumba::novedades {
namespace {

constexpr Punto kNuevo_160_0_8195_1915[] = {
    {Solo::kTodos,
     {u"Mueve cada icono por separado",
      u"Move each icon on its own",
      u"Mova cada ícone separadamente",
      u"Déplacez chaque icône séparément"},
     {u"Descargas, historial, incógnito y los demás botones que añades a la barra se arrastran uno a uno a cualquier zona. Antes iban juntos.",
      u"Downloads, history, incognito and the other buttons you add to the bar can be dragged one by one to any area. They used to move together.",
      u"Transferências, histórico, navegação anónima e os outros botões que adiciona à barra arrastam-se um a um para qualquer zona. Antes moviam-se juntos.",
      u"Téléchargements, historique, navigation privée et les autres boutons ajoutés à la barre se glissent un par un où vous voulez. Avant, ils bougeaient ensemble."}},
    {Solo::kTodos,
     {u"Novedades al actualizar",
      u"What’s new after an update",
      u"Novidades ao atualizar",
      u"Nouveautés après une mise à jour"},
     {u"Una ventana con lo principal y una página con todos los cambios.",
      u"A small window with the highlights and a page with every change.",
      u"Uma janela com o principal e uma página com todas as alterações.",
      u"Une petite fenêtre avec l’essentiel et une page avec tous les changements."}},
};

constexpr Punto kCorregido_160_0_8195_1915[] = {
    {Solo::kMac,
     {u"",
      u"",
      u"",
      u""},
     {u"En macOS 26 y posteriores, el icono de Rumba salía en blanco, sin la ola.",
      u"On macOS 26 and later, the Rumba icon was blank, without the wave.",
      u"No macOS 26 e posteriores, o ícone do Rumba aparecia em branco, sem a onda.",
      u"Sous macOS 26 et versions ultérieures, l’icône de Rumba était vide, sans la vague."}},
    {Solo::kWindows,
     {u"",
      u"",
      u"",
      u""},
     {u"En «Aplicaciones predeterminadas» de Windows, las webs y los PDF salían con el icono de Chromium.",
      u"In Windows “Default apps”, websites and PDFs showed the Chromium icon.",
      u"Em «Aplicações predefinidas» do Windows, os sites e os PDF apareciam com o ícone do Chromium.",
      u"Dans « Applications par défaut » de Windows, les sites et les PDF affichaient l’icône de Chromium."}},
    {Solo::kTodos,
     {u"",
      u"",
      u"",
      u""},
     {u"Algunos botones guardados en «»» salían con la palabra «fijada» detrás del nombre.",
      u"Some buttons kept under “»” showed the word “pinned” after their name.",
      u"Alguns botões guardados em «»» apareciam com a palavra «fixada» a seguir ao nome.",
      u"Certains boutons rangés sous « » » affichaient le mot « épinglé » après leur nom."}},
};

constexpr Punto kNuevo_160_0_8195_1914[] = {
    {Solo::kTodos,
     {u"Personalizar la barra",
      u"Customize the bar",
      u"Personalizar a barra",
      u"Personnaliser la barre"},
     {u"Clic derecho en un hueco de la barra de arriba para poner y quitar botones.",
      u"Right-click an empty spot on the top bar to add and remove buttons.",
      u"Clique com o botão direito num espaço vazio da barra de cima para pôr e tirar botões.",
      u"Clic droit sur un espace vide de la barre du haut pour ajouter ou retirer des boutons."}},
    {Solo::kTodos,
     {u"Copias automáticas de tus espacios",
      u"Automatic copies of your spaces",
      u"Cópias automáticas dos seus espaços",
      u"Copies automatiques de vos espaces"},
     {u"Rumba guarda copias de tus espacios y favoritos para poder recuperarlos.",
      u"Rumba keeps copies of your spaces and favorites so you can get them back.",
      u"O Rumba guarda cópias dos seus espaços e favoritos para os poder recuperar.",
      u"Rumba garde des copies de vos espaces et favoris pour pouvoir les récupérer."}},
    {Solo::kMac,
     {u"Elige el icono del Dock",
      u"Choose the Dock icon",
      u"Escolha o ícone da Dock",
      u"Choisissez l’icône du Dock"},
     {u"Blanco, oscuro o el original, en Configuración → Aspecto.",
      u"White, dark or the original, in Settings → Appearance.",
      u"Branco, escuro ou o original, em Definições → Aspeto.",
      u"Blanc, sombre ou l’original, dans Paramètres → Apparence."}},
};

constexpr Punto kCorregido_160_0_8195_1914[] = {
    {Solo::kTodos,
     {u"",
      u"",
      u"",
      u""},
     {u"La sincronización podía borrar los espacios y favoritos al abrir una ventana vacía.",
      u"Sync could delete spaces and favorites when an empty window was opened.",
      u"A sincronização podia apagar os espaços e favoritos ao abrir uma janela vazia.",
      u"La synchronisation pouvait effacer les espaces et les favoris à l’ouverture d’une fenêtre vide."}},
};

constexpr Punto kNuevo_160_0_8195_1913[] = {
    {Solo::kTodos,
     {u"Configuración con diseño propio",
      u"Settings with a design of their own",
      u"Definições com design próprio",
      u"Des paramètres au design propre"},
     {u"También la página de extensiones.",
      u"The extensions page too.",
      u"A página de extensões também.",
      u"La page des extensions aussi."}},
    {Solo::kTodos,
     {u"Descargas en la Biblioteca",
      u"Downloads in the Library",
      u"Transferências na Biblioteca",
      u"Les téléchargements dans la Bibliothèque"},
     {u"Con todo su historial, por días y por tipo de archivo.",
      u"With their full history, by day and by file type.",
      u"Com todo o histórico, por dias e por tipo de ficheiro.",
      u"Avec tout leur historique, par jour et par type de fichier."}},
    {Solo::kTodos,
     {u"Paneles que se minimizan",
      u"Panels that minimize",
      u"Painéis que se minimizam",
      u"Des panneaux qui se réduisent"},
     {u"Al abrirlos de nuevo siguen como los dejaste, sin recargar.",
      u"Open them again and they are as you left them, without reloading.",
      u"Ao abri-los de novo, continuam como os deixou, sem recarregar.",
      u"En les rouvrant, vous les retrouvez tels quels, sans rechargement."}},
    {Solo::kTodos,
     {u"Nombres propios para tus pestañas",
      u"Your own names for tabs",
      u"Nomes próprios para os seus separadores",
      u"Vos propres noms d’onglets"},
     {u"Cambia el nombre de cualquiera, también dentro de las carpetas.",
      u"Rename any of them, including those inside folders.",
      u"Mude o nome de qualquer um, também dentro das pastas.",
      u"Renommez n’importe lequel, y compris dans les dossiers."}},
};

constexpr Punto kCorregido_160_0_8195_1913[] = {
    {Solo::kTodos,
     {u"",
      u"",
      u"",
      u""},
     {u"Al pulsar un enlace en otra aplicación con Rumba cerrada, la pestaña se perdía.",
      u"Clicking a link in another app while Rumba was closed lost the tab.",
      u"Ao clicar numa ligação noutra aplicação com o Rumba fechado, o separador perdia-se.",
      u"Un lien ouvert depuis une autre application quand Rumba était fermé se perdait."}},
    {Solo::kTodos,
     {u"",
      u"",
      u"",
      u""},
     {u"Los botones que se sacaban de «»» quedaban invisibles hasta reiniciar.",
      u"Buttons taken out of “»” stayed invisible until a restart.",
      u"Os botões retirados de «»» ficavam invisíveis até reiniciar.",
      u"Les boutons sortis de « » » restaient invisibles jusqu’au redémarrage."}},
};

// De la más nueva a la más vieja.
constexpr Version kVersiones[] = {
    {"160.0.8195.1915", kNuevo_160_0_8195_1915, kCorregido_160_0_8195_1915},
    {"160.0.8195.1914", kNuevo_160_0_8195_1914, kCorregido_160_0_8195_1914},
    {"160.0.8195.1913", kNuevo_160_0_8195_1913, kCorregido_160_0_8195_1913},
};

}  // namespace

base::span<const Version> Todas() {
  return kVersiones;
}

}  // namespace rumba::novedades
