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
    "version": "160.0.8195.1917",
    "fecha": "2026-12-26",
    "nuevo": [
      {
        "solo": "mac",
        "titulo": {
          "es": "Icono a la medida de macOS",
          "en": "An icon that fits macOS",
          "pt": "Ícone à medida do macOS",
          "fr": "Une icône aux mesures de macOS"
        },
        "texto": {
          "es": "Un solo icono blanco, con los mismos márgenes y esquinas que los del sistema.",
          "en": "A single white icon, with the same margins and corners as the system ones.",
          "pt": "Um único ícone branco, com as mesmas margens e cantos que os do sistema.",
          "fr": "Une seule icône blanche, avec les mêmes marges et coins que celles du système."
        }
      }
    ],
    "corregido": [
      {
        "solo": "mac",
        "texto": {
          "es": "En los paneles web, como WhatsApp, no se podía escribir.",
          "en": "In web panels such as WhatsApp, you could not type.",
          "pt": "Nos painéis web, como o WhatsApp, não era possível escrever.",
          "fr": "Dans les panneaux web, comme WhatsApp, on ne pouvait pas écrire."
        }
      }
    ]
  },
  {
    "version": "160.0.8195.1916",
    "fecha": "2026-12-26",
    "nuevo": [
      {
        "titulo": {
          "es": "Sincronización más fiable, y con tu configuración",
          "en": "More reliable sync, now with your settings",
          "pt": "Sincronização mais fiável, e com a sua configuração",
          "fr": "Synchronisation plus fiable, avec vos réglages"
        },
        "texto": {
          "es": "Cada favorito y cada carpeta viaja por separado, y lo que cambias sin conexión se envía al volver. También viajan los colores, los botones y su sitio, los paneles, los atajos y los buscadores. Actualiza todos tus equipos.",
          "en": "Each favorite and folder now travels on its own, and changes made offline are sent when you reconnect. Colors, buttons and where they go, panels, shortcuts and search engines travel too. Update all your devices.",
          "pt": "Cada favorito e cada pasta viaja em separado, e o que altera sem ligação é enviado quando volta. Também viajam as cores, os botões e o seu lugar, os painéis, os atalhos e os motores de busca. Atualize todos os seus dispositivos.",
          "fr": "Chaque favori et chaque dossier voyage séparément, et les changements faits hors connexion partent au retour. Les couleurs, les boutons et leur place, les panneaux, les raccourcis et les moteurs de recherche voyagent aussi. Mettez à jour tous vos appareils."
        }
      },
      {
        "titulo": {
          "es": "Tu web, la primera",
          "en": "Your site comes first",
          "pt": "O seu site, em primeiro",
          "fr": "Votre site en premier"
        },
        "texto": {
          "es": "Al escribir en la barra de direcciones sale primero la portada de la web que más usas. Con su dirección y Tab, buscas dentro de ella.",
          "en": "When you type in the address bar, the home page of the site you use most comes first. Type its address and press Tab to search inside it.",
          "pt": "Ao escrever na barra de endereço, aparece primeiro a página inicial do site que mais usa. Com o endereço e Tab, pesquisa dentro dele.",
          "fr": "Quand vous écrivez dans la barre d’adresse, la page d’accueil du site que vous utilisez le plus sort en premier. Avec son adresse et Tab, vous cherchez dans ce site."
        }
      },
      {
        "titulo": {
          "es": "Suelta pestañas en las carpetas",
          "en": "Drop tabs into folders",
          "pt": "Largue separadores nas pastas",
          "fr": "Déposez des onglets dans les dossiers"
        },
        "texto": {
          "es": "Arrastra una pestaña o un enlace encima de una carpeta del lateral. Y al crear una, su nombre sale marcado para que escribas el tuyo.",
          "en": "Drag a tab or a link onto a folder in the sidebar. When you create one, its name is selected so you can type your own.",
          "pt": "Arraste um separador ou uma ligação para cima de uma pasta da barra lateral. Ao criar uma, o nome fica selecionado para escrever o seu.",
          "fr": "Glissez un onglet ou un lien sur un dossier de la barre latérale. À la création, son nom est sélectionné pour que vous écriviez le vôtre."
        }
      },
      {
        "titulo": {
          "es": "Una sola barra de favoritos",
          "en": "A single favorites bar",
          "pt": "Uma só barra de favoritos",
          "fr": "Une seule barre de favoris"
        },
        "texto": {
          "es": "Los favoritos son siempre los del lateral. La barra de marcadores clásica ya no está.",
          "en": "Your favorites are always the ones in the sidebar. The classic bookmarks bar is gone.",
          "pt": "Os favoritos são sempre os da barra lateral. A barra de marcadores clássica já não existe.",
          "fr": "Vos favoris sont toujours ceux de la barre latérale. La barre de favoris classique a disparu."
        }
      },
      {
        "titulo": {
          "es": "Exporta tus favoritos",
          "en": "Export your favorites",
          "pt": "Exporte os seus favoritos",
          "fr": "Exportez vos favoris"
        },
        "texto": {
          "es": "En Biblioteca → Ajustes, como HTML para otros navegadores o como copia de Rumba.",
          "en": "In Library → Settings, as HTML for other browsers or as a Rumba copy.",
          "pt": "Em Biblioteca → Ajustes, como HTML para outros navegadores ou como cópia do Rumba.",
          "fr": "Dans Bibliothèque → Réglages, en HTML pour d’autres navigateurs ou en copie de Rumba."
        }
      },
      {
        "solo": "mac",
        "titulo": {
          "es": "Icono blanco con la ola grande",
          "en": "White icon with a large wave",
          "pt": "Ícone branco com a onda grande",
          "fr": "Icône blanche avec la grande vague"
        },
        "texto": {
          "es": "Un icono más para el Dock, en Configuración → Aspecto.",
          "en": "One more icon for the Dock, in Settings → Appearance.",
          "pt": "Mais um ícone para a Dock, em Configurações → Aspeto.",
          "fr": "Une icône de plus pour le Dock, dans Paramètres → Apparence."
        }
      }
    ],
    "corregido": [
      {
        "texto": {
          "es": "Al sincronizar dos equipos, el lateral podía quedarse vacío un momento o perder una carpeta.",
          "en": "When syncing two devices, the sidebar could go empty for a moment or lose a folder.",
          "pt": "Ao sincronizar dois dispositivos, a barra lateral podia ficar vazia um momento ou perder uma pasta.",
          "fr": "En synchronisant deux appareils, la barre latérale pouvait se vider un instant ou perdre un dossier."
        }
      },
      {
        "solo": "mac",
        "texto": {
          "es": "En los paneles web, como WhatsApp, hacía falta un doble clic para pulsar un botón.",
          "en": "In web panels such as WhatsApp, it took a double click to press a button.",
          "pt": "Nos painéis web, como o WhatsApp, era preciso um duplo clique para carregar num botão.",
          "fr": "Dans les panneaux web, comme WhatsApp, il fallait un double clic pour appuyer sur un bouton."
        }
      },
      {
        "texto": {
          "es": "Todavía aparecía el logo de Chromium en algunos sitios.",
          "en": "The Chromium logo still appeared in some places.",
          "pt": "O logótipo do Chromium ainda aparecia em alguns sítios.",
          "fr": "Le logo de Chromium apparaissait encore à certains endroits."
        }
      }
    ]
  },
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
