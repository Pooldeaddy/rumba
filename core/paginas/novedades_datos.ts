// Generado por scripts/novedades.py a partir de
// core/novedades/novedades.json. No se edita a mano.

export type Textos = Record<'es'|'en'|'pt'|'fr', string>;

export interface Punto {
  // Solo en ese sistema.
  solo?: 'windows'|'mac';
  titulo?: Textos;
  texto: Textos;
}

export interface Version {
  version: string;
  // AAAA-MM-DD, o vacía si aún no se ha publicado.
  fecha: string;
  nuevo: Punto[];
  corregido: Punto[];
}

// De la más nueva a la más vieja.
export const VERSIONES: Version[] = [
  {
    "version": "160.0.8195.1915",
    "fecha": "2026-12-26",
    "nuevo": [
      {
        "titulo": {
          "es": "Mueve cada icono por separado",
          "en": "Move each icon on its own",
          "pt": "Mova cada ícone separadamente",
          "fr": "Déplacez chaque icône séparément"
        },
        "texto": {
          "es": "Descargas, historial, incógnito y los demás botones que añades a la barra se arrastran uno a uno a cualquier zona. Antes iban juntos.",
          "en": "Downloads, history, incognito and the other buttons you add to the bar can be dragged one by one to any area. They used to move together.",
          "pt": "Transferências, histórico, navegação anónima e os outros botões que adiciona à barra arrastam-se um a um para qualquer zona. Antes moviam-se juntos.",
          "fr": "Téléchargements, historique, navigation privée et les autres boutons ajoutés à la barre se glissent un par un où vous voulez. Avant, ils bougeaient ensemble."
        }
      },
      {
        "titulo": {
          "es": "Novedades al actualizar",
          "en": "What’s new after an update",
          "pt": "Novidades ao atualizar",
          "fr": "Nouveautés après une mise à jour"
        },
        "texto": {
          "es": "Una ventana con lo principal y una página con todos los cambios.",
          "en": "A small window with the highlights and a page with every change.",
          "pt": "Uma janela com o principal e uma página com todas as alterações.",
          "fr": "Une petite fenêtre avec l’essentiel et une page avec tous les changements."
        }
      }
    ],
    "corregido": [
      {
        "solo": "mac",
        "texto": {
          "es": "En macOS 26 y posteriores, el icono de Rumba salía en blanco, sin la ola.",
          "en": "On macOS 26 and later, the Rumba icon was blank, without the wave.",
          "pt": "No macOS 26 e posteriores, o ícone do Rumba aparecia em branco, sem a onda.",
          "fr": "Sous macOS 26 et versions ultérieures, l’icône de Rumba était vide, sans la vague."
        }
      },
      {
        "solo": "windows",
        "texto": {
          "es": "En «Aplicaciones predeterminadas» de Windows, las webs y los PDF salían con el icono de Chromium.",
          "en": "In Windows “Default apps”, websites and PDFs showed the Chromium icon.",
          "pt": "Em «Aplicações predefinidas» do Windows, os sites e os PDF apareciam com o ícone do Chromium.",
          "fr": "Dans « Applications par défaut » de Windows, les sites et les PDF affichaient l’icône de Chromium."
        }
      },
      {
        "texto": {
          "es": "Algunos botones guardados en «»» salían con la palabra «fijada» detrás del nombre.",
          "en": "Some buttons kept under “»” showed the word “pinned” after their name.",
          "pt": "Alguns botões guardados em «»» apareciam com a palavra «fixada» a seguir ao nome.",
          "fr": "Certains boutons rangés sous « » » affichaient le mot « épinglé » après leur nom."
        }
      }
    ]
  },
  {
    "version": "160.0.8195.1914",
    "fecha": "2026-12-25",
    "nuevo": [
      {
        "titulo": {
          "es": "Personalizar la barra",
          "en": "Customize the bar",
          "pt": "Personalizar a barra",
          "fr": "Personnaliser la barre"
        },
        "texto": {
          "es": "Clic derecho en un hueco de la barra de arriba para poner y quitar botones.",
          "en": "Right-click an empty spot on the top bar to add and remove buttons.",
          "pt": "Clique com o botão direito num espaço vazio da barra de cima para pôr e tirar botões.",
          "fr": "Clic droit sur un espace vide de la barre du haut pour ajouter ou retirer des boutons."
        }
      },
      {
        "titulo": {
          "es": "Copias automáticas de tus espacios",
          "en": "Automatic copies of your spaces",
          "pt": "Cópias automáticas dos seus espaços",
          "fr": "Copies automatiques de vos espaces"
        },
        "texto": {
          "es": "Rumba guarda copias de tus espacios y favoritos para poder recuperarlos.",
          "en": "Rumba keeps copies of your spaces and favorites so you can get them back.",
          "pt": "O Rumba guarda cópias dos seus espaços e favoritos para os poder recuperar.",
          "fr": "Rumba garde des copies de vos espaces et favoris pour pouvoir les récupérer."
        }
      },
      {
        "solo": "mac",
        "titulo": {
          "es": "Elige el icono del Dock",
          "en": "Choose the Dock icon",
          "pt": "Escolha o ícone da Dock",
          "fr": "Choisissez l’icône du Dock"
        },
        "texto": {
          "es": "Blanco, oscuro o el original, en Configuración → Aspecto.",
          "en": "White, dark or the original, in Settings → Appearance.",
          "pt": "Branco, escuro ou o original, em Definições → Aspeto.",
          "fr": "Blanc, sombre ou l’original, dans Paramètres → Apparence."
        }
      }
    ],
    "corregido": [
      {
        "texto": {
          "es": "La sincronización podía borrar los espacios y favoritos al abrir una ventana vacía.",
          "en": "Sync could delete spaces and favorites when an empty window was opened.",
          "pt": "A sincronização podia apagar os espaços e favoritos ao abrir uma janela vazia.",
          "fr": "La synchronisation pouvait effacer les espaces et les favoris à l’ouverture d’une fenêtre vide."
        }
      }
    ]
  },
  {
    "version": "160.0.8195.1913",
    "fecha": "2026-12-25",
    "nuevo": [
      {
        "titulo": {
          "es": "Configuración con diseño propio",
          "en": "Settings with a design of their own",
          "pt": "Definições com design próprio",
          "fr": "Des paramètres au design propre"
        },
        "texto": {
          "es": "También la página de extensiones.",
          "en": "The extensions page too.",
          "pt": "A página de extensões também.",
          "fr": "La page des extensions aussi."
        }
      },
      {
        "titulo": {
          "es": "Descargas en la Biblioteca",
          "en": "Downloads in the Library",
          "pt": "Transferências na Biblioteca",
          "fr": "Les téléchargements dans la Bibliothèque"
        },
        "texto": {
          "es": "Con todo su historial, por días y por tipo de archivo.",
          "en": "With their full history, by day and by file type.",
          "pt": "Com todo o histórico, por dias e por tipo de ficheiro.",
          "fr": "Avec tout leur historique, par jour et par type de fichier."
        }
      },
      {
        "titulo": {
          "es": "Paneles que se minimizan",
          "en": "Panels that minimize",
          "pt": "Painéis que se minimizam",
          "fr": "Des panneaux qui se réduisent"
        },
        "texto": {
          "es": "Al abrirlos de nuevo siguen como los dejaste, sin recargar.",
          "en": "Open them again and they are as you left them, without reloading.",
          "pt": "Ao abri-los de novo, continuam como os deixou, sem recarregar.",
          "fr": "En les rouvrant, vous les retrouvez tels quels, sans rechargement."
        }
      },
      {
        "titulo": {
          "es": "Nombres propios para tus pestañas",
          "en": "Your own names for tabs",
          "pt": "Nomes próprios para os seus separadores",
          "fr": "Vos propres noms d’onglets"
        },
        "texto": {
          "es": "Cambia el nombre de cualquiera, también dentro de las carpetas.",
          "en": "Rename any of them, including those inside folders.",
          "pt": "Mude o nome de qualquer um, também dentro das pastas.",
          "fr": "Renommez n’importe lequel, y compris dans les dossiers."
        }
      }
    ],
    "corregido": [
      {
        "texto": {
          "es": "Al pulsar un enlace en otra aplicación con Rumba cerrada, la pestaña se perdía.",
          "en": "Clicking a link in another app while Rumba was closed lost the tab.",
          "pt": "Ao clicar numa ligação noutra aplicação com o Rumba fechado, o separador perdia-se.",
          "fr": "Un lien ouvert depuis une autre application quand Rumba était fermé se perdait."
        }
      },
      {
        "texto": {
          "es": "Los botones que se sacaban de «»» quedaban invisibles hasta reiniciar.",
          "en": "Buttons taken out of “»” stayed invisible until a restart.",
          "pt": "Os botões retirados de «»» ficavam invisíveis até reiniciar.",
          "fr": "Les boutons sortis de « » » restaient invisibles jusqu’au redémarrage."
        }
      }
    ]
  }
];
