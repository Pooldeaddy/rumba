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
    "version": "160.0.8195.1922",
    "fecha": "2027-01-01",
    "nuevo": [
      {
        "titulo": {
          "es": "Todo en todas las ventanas",
          "en": "Everything in every window",
          "pt": "Tudo em todas as janelas",
          "fr": "Tout dans toutes les fenêtres"
        },
        "texto": {
          "es": "Una ventana nueva sale ya con tus espacios, favoritos, carpetas y pines. Lo que cambies en una pasa a las demás.",
          "en": "A new window opens with your spaces, favorites, folders and pins. What you change in one carries over to the others.",
          "pt": "Uma janela nova abre já com os teus espaços, favoritos, pastas e pins. O que mudares numa passa para as outras.",
          "fr": "Une nouvelle fenêtre s'ouvre avec vos espaces, favoris, dossiers et épingles. Ce que vous changez dans l'une passe aux autres."
        }
      },
      {
        "titulo": {
          "es": "Carpetas cerradas al abrir",
          "en": "Folders closed on start",
          "pt": "Pastas fechadas ao abrir",
          "fr": "Dossiers fermés au démarrage"
        },
        "texto": {
          "es": "Al abrir Rumba, las carpetas del panel lateral salen cerradas.",
          "en": "When you open Rumba, the sidebar folders start closed.",
          "pt": "Ao abrir o Rumba, as pastas do painel lateral aparecem fechadas.",
          "fr": "À l'ouverture de Rumba, les dossiers du panneau latéral sont fermés."
        }
      },
      {
        "solo": "windows",
        "titulo": {
          "es": "Ctrl+clic en más webs",
          "en": "Ctrl+click on more sites",
          "pt": "Ctrl+clique em mais sites",
          "fr": "Ctrl+clic sur plus de sites"
        },
        "texto": {
          "es": "Ctrl+clic abre el enlace en una pestaña nueva también en las webs que antes cambiaban de página.",
          "en": "Ctrl+click opens the link in a new tab, even on sites that used to change the page instead.",
          "pt": "Ctrl+clique abre o link num separador novo, também nos sites que antes mudavam de página.",
          "fr": "Ctrl+clic ouvre le lien dans un nouvel onglet, même sur les sites qui changeaient de page."
        }
      }
    ],
    "corregido": [
      {
        "texto": {
          "es": "En Mac, la pantalla completa se ve igual que la ventana, con tu barra y tus colores, no una franja vacía. Al salir, Rumba ya no se cierra.",
          "en": "On Mac, full screen looks just like the window, with your bar and colors instead of an empty strip. Leaving it no longer closes Rumba.",
          "pt": "No Mac, o ecrã inteiro fica igual à janela, com a tua barra e as tuas cores, não uma faixa vazia. Ao sair, o Rumba já não se fecha.",
          "fr": "Sur Mac, le plein écran ressemble à la fenêtre, avec votre barre et vos couleurs, et non une bande vide. En sortir ne ferme plus Rumba."
        }
      },
      {
        "texto": {
          "es": "El nombre que le pones a un favorito se queda siempre. Mientras está abierto, al lado se ve el de la web.",
          "en": "The name you give a favorite always stays. While it is open, the site’s own name shows next to it.",
          "pt": "O nome que dás a um favorito fica sempre. Enquanto está aberto, vê-se ao lado o do site.",
          "fr": "Le nom que vous donnez à un favori reste toujours. Tant qu'il est ouvert, celui du site s'affiche à côté."
        }
      },
      {
        "texto": {
          "es": "Los favoritos conservan su icono al cerrar y abrir Rumba.",
          "en": "Favorites keep their icon when you close and reopen Rumba.",
          "pt": "Os favoritos mantêm o ícone ao fechar e abrir o Rumba.",
          "fr": "Les favoris gardent leur icône quand vous fermez et rouvrez Rumba."
        }
      },
      {
        "texto": {
          "es": "Con el gestor de contraseñas apagado, Rumba ya no enseña sugerencias al entrar en una cuenta. Así no tapa el tuyo.",
          "en": "With the password manager off, Rumba no longer shows suggestions when you sign in, so it does not cover your own.",
          "pt": "Com o gestor de palavras-passe desligado, o Rumba já não mostra sugestões ao entrar numa conta. Assim não tapa o teu.",
          "fr": "Avec le gestionnaire de mots de passe désactivé, Rumba ne propose plus rien à la connexion et ne cache plus le vôtre."
        }
      },
      {
        "texto": {
          "es": "Los favoritos no cambian de página tampoco en webs como YouTube: los vídeos y las búsquedas se abren en una pestaña nueva.",
          "en": "Favorites stay on their page on sites like YouTube too: videos and searches open in a new tab.",
          "pt": "Os favoritos também não mudam de página em sites como o YouTube: os vídeos e as pesquisas abrem num separador novo.",
          "fr": "Les favoris restent sur leur page même sur des sites comme YouTube : les vidéos et les recherches s'ouvrent dans un nouvel onglet."
        }
      },
      {
        "texto": {
          "es": "La × ya cierra favoritos como YouTube o WhatsApp. Si no queda nada abierto, sale una pestaña nueva.",
          "en": "The × now closes favorites like YouTube or WhatsApp. If nothing else is open, you get a new tab.",
          "pt": "O × já fecha favoritos como o YouTube ou o WhatsApp. Se não ficar nada aberto, aparece um separador novo.",
          "fr": "La × ferme maintenant les favoris comme YouTube ou WhatsApp. S'il ne reste rien d'ouvert, un nouvel onglet apparaît."
        }
      },
      {
        "texto": {
          "es": "Si buscas una web que tienes en favoritos, vas a ella y se ve debajo de su carpeta.",
          "en": "If you search for a site you have in favorites, you go to it and it shows under its folder.",
          "pt": "Se procurares um site que tens nos favoritos, vais para ele e vê-se debaixo da sua pasta.",
          "fr": "Si vous cherchez un site qui est dans vos favoris, vous y allez et il s'affiche sous son dossier."
        }
      },
      {
        "texto": {
          "es": "Ahora dice qué ha traído y dónde está. Los marcadores van siempre al panel lateral.",
          "en": "It now tells you what came over and where it is. Bookmarks always go to the sidebar.",
          "pt": "Agora diz o que trouxe e onde está. Os marcadores vão sempre para o painel lateral.",
          "fr": "Rumba indique maintenant ce qui a été importé et où. Les favoris vont toujours dans le panneau latéral."
        }
      }
    ]
  },
  {
    "version": "160.0.8195.1921",
    "fecha": "2026-12-31",
    "nuevo": [
      {
        "titulo": {
          "es": "Los favoritos no cambian",
          "en": "Favorites stay put",
          "pt": "Os favoritos não mudam",
          "fr": "Les favoris ne bougent plus"
        },
        "texto": {
          "es": "Si desde un favorito o un pin vas a otra página, se abre en una pestaña nueva, abajo. El favorito se queda siempre en la suya.",
          "en": "When you go to another page from a favorite or a pin, it opens in a new tab below. The favorite always stays on its own page.",
          "pt": "Se fores para outra página a partir de um favorito ou de um pin, ela abre num separador novo, em baixo. O favorito fica sempre na sua.",
          "fr": "Si vous allez vers une autre page depuis un favori ou une épingle, elle s'ouvre dans un nouvel onglet, en dessous. Le favori garde toujours la sienne."
        }
      }
    ],
    "corregido": []
  },
  {
    "version": "160.0.8195.1920",
    "fecha": "2026-12-30",
    "nuevo": [],
    "corregido": [
      {
        "texto": {
          "es": "Al abrir Rumba, algunos favoritos conservaban su nombre pero abrían la web de otro. La primera vez que abras esta versión, cada uno vuelve a su página.",
          "en": "When opening Rumba, some favorites kept their name but opened another one's website. The first time you open this version, each one goes back to its own page.",
          "pt": "Ao abrir o Rumba, alguns favoritos mantinham o nome mas abriam o site de outro. Na primeira vez que abrir esta versão, cada um volta à sua página.",
          "fr": "À l'ouverture de Rumba, certains favoris gardaient leur nom mais ouvraient le site d'un autre. À la première ouverture de cette version, chacun retrouve sa page."
        }
      },
      {
        "texto": {
          "es": "La × solo sale en los favoritos que tienes cargados. Al abrir Rumba, los demás esperan apagados, sin gastar memoria, hasta que los pulsas.",
          "en": "The × only appears on favorites that are loaded. When you open Rumba, the others stay off, using no memory, until you click them.",
          "pt": "O × só aparece nos favoritos que estão carregados. Ao abrir o Rumba, os outros ficam desligados, sem gastar memória, até clicar neles.",
          "fr": "Le × n'apparaît que sur les favoris chargés. À l'ouverture de Rumba, les autres restent en veille, sans utiliser de mémoire, jusqu'à ce que vous cliquiez dessus."
        }
      }
    ]
  },
  {
    "version": "160.0.8195.1919",
    "fecha": "2026-12-27",
    "nuevo": [],
    "corregido": [
      {
        "solo": "mac",
        "texto": {
          "es": "Al cerrar la ventana y volver a abrirla desde el Dock, los favoritos y las carpetas tardaban en salir. Ahora vuelve todo al momento, también las pestañas.",
          "en": "After closing the window and reopening it from the Dock, favorites and folders took a while to appear. Now everything comes back right away, tabs included.",
          "pt": "Ao fechar a janela e voltar a abri-la a partir do Dock, os favoritos e as pastas demoravam a aparecer. Agora volta tudo de imediato, incluindo os separadores.",
          "fr": "Après avoir fermé puis rouvert la fenêtre depuis le Dock, les favoris et les dossiers tardaient à apparaître. Tout revient maintenant aussitôt, onglets compris."
        }
      },
      {
        "texto": {
          "es": "Al abrir un enlace de otra aplicación sin ninguna ventana abierta podía salir un espacio repetido.",
          "en": "Opening a link from another app with no window open could create a duplicate space.",
          "pt": "Ao abrir uma ligação de outra aplicação sem nenhuma janela aberta, podia aparecer um espaço repetido.",
          "fr": "Ouvrir un lien depuis une autre application sans fenêtre ouverte pouvait créer un espace en double."
        }
      }
    ]
  },
  {
    "version": "160.0.8195.1918",
    "fecha": "2026-12-27",
    "nuevo": [
      {
        "titulo": {
          "es": "Registro de la sincronización",
          "en": "Sync log",
          "pt": "Registo da sincronização",
          "fr": "Journal de synchronisation"
        },
        "texto": {
          "es": "En Biblioteca → Ajustes, por si algo no llega a otro equipo. No lleva direcciones ni nombres.",
          "en": "In Library → Settings, in case something doesn't reach another device. It has no addresses or names.",
          "pt": "Em Biblioteca → Definições, caso algo não chegue a outro dispositivo. Não contém endereços nem nomes.",
          "fr": "Dans Bibliothèque → Réglages, si quelque chose n'arrive pas sur un autre appareil. Il ne contient ni adresses ni noms."
        }
      }
    ],
    "corregido": [
      {
        "texto": {
          "es": "Los favoritos con la misma dirección podían intercambiarse los nombres al sincronizar. Actualiza todos tus equipos.",
          "en": "Favorites with the same address could swap names when syncing. Update all your devices.",
          "pt": "Os favoritos com o mesmo endereço podiam trocar de nome ao sincronizar. Atualize todos os seus dispositivos.",
          "fr": "Les favoris ayant la même adresse pouvaient échanger leurs noms lors de la synchronisation. Mettez à jour tous vos appareils."
        }
      },
      {
        "texto": {
          "es": "Los nombres puestos a los favoritos podían no llegar a otros equipos, o volver a los de antes.",
          "en": "Names given to favorites could fail to reach other devices, or go back to the old ones.",
          "pt": "Os nomes dados aos favoritos podiam não chegar a outros dispositivos ou voltar aos anteriores.",
          "fr": "Les noms donnés aux favoris pouvaient ne pas arriver sur les autres appareils, ou revenir aux anciens."
        }
      },
      {
        "texto": {
          "es": "Al sincronizar podían salir espacios repetidos. Ahora los que tienen el mismo nombre y color se unen en uno, con todo lo que tenían.",
          "en": "Syncing could create duplicate spaces. Those with the same name and color are now merged into one, keeping everything in them.",
          "pt": "Ao sincronizar podiam aparecer espaços repetidos. Agora os que têm o mesmo nome e cor juntam-se num só, com tudo o que tinham.",
          "fr": "La synchronisation pouvait créer des espaces en double. Ceux qui ont le même nom et la même couleur sont désormais réunis, avec tout leur contenu."
        }
      },
      {
        "texto": {
          "es": "Al cambiar el nombre de un favorito, la barra espaciadora abría su web.",
          "en": "When renaming a favorite, the space bar opened its site.",
          "pt": "Ao mudar o nome de um favorito, a barra de espaço abria o seu site.",
          "fr": "En renommant un favori, la barre d’espace ouvrait son site."
        }
      },
      {
        "texto": {
          "es": "En el panel de WhatsApp, el menú del clic derecho podía salir cortado.",
          "en": "In the WhatsApp panel, the right-click menu could be cut off.",
          "pt": "No painel do WhatsApp, o menu do clique direito podia aparecer cortado.",
          "fr": "Dans le panneau WhatsApp, le menu du clic droit pouvait être coupé."
        }
      }
    ]
  },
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
          "es": "Todos los favoritos, en el lateral",
          "en": "All your favorites in the sidebar",
          "pt": "Todos os favoritos na barra lateral",
          "fr": "Tous vos favoris dans la barre latérale"
        },
        "texto": {
          "es": "La estrella y Ctrl+D (⌘D en Mac) añaden al lateral. Ya no hay otra barra de marcadores; los que tuvieras están en «Marcadores antiguos».",
          "en": "The star and Ctrl+D (⌘D on Mac) add to the sidebar. There is no separate bookmarks bar anymore; the ones you had are in “Old bookmarks”.",
          "pt": "A estrela e Ctrl+D (⌘D no Mac) adicionam à barra lateral. Já não há outra barra de marcadores; os que tinha estão em «Marcadores antigos».",
          "fr": "L’étoile et Ctrl+D (⌘D sur Mac) ajoutent à la barre latérale. Il n’y a plus d’autre barre de favoris ; ceux que vous aviez sont dans « Anciens favoris de Chromium »."
        }
      },
      {
        "titulo": {
          "es": "Tu web de siempre, la primera",
          "en": "Your usual site comes first",
          "pt": "O seu site de sempre, em primeiro",
          "fr": "Votre site habituel en premier"
        },
        "texto": {
          "es": "Al escribir en la barra de direcciones, sale primero la portada de la web que más usas. Con su dirección y Tab, buscas dentro de ella.",
          "en": "As you type in the address bar, the home page of the site you use most comes first. Type its address and press Tab to search inside it.",
          "pt": "Ao escrever na barra de endereço, aparece primeiro a página inicial do site que mais usa. Com o endereço e Tab, pesquisa dentro dele.",
          "fr": "Quand vous écrivez dans la barre d’adresse, l’accueil du site que vous utilisez le plus sort en premier. Avec son adresse et Tab, vous cherchez dedans."
        }
      },
      {
        "titulo": {
          "es": "Suelta pestañas y enlaces en una carpeta",
          "en": "Drop tabs and links onto a folder",
          "pt": "Largue separadores e links numa pasta",
          "fr": "Déposez onglets et liens dans un dossier"
        },
        "texto": {
          "es": "Aunque esté cerrada: la carpeta se ilumina y entran en ella. Al crear una, el nombre sale ya marcado para escribir el tuyo.",
          "en": "Even if it is closed: the folder lights up and they go in. When you create one, its name is already selected so you can type yours.",
          "pt": "Mesmo fechada: a pasta ilumina-se e eles entram. Ao criar uma, o nome já aparece selecionado para escrever o seu.",
          "fr": "Même fermé : le dossier s’illumine et ils y entrent. À la création, le nom est déjà sélectionné pour écrire le vôtre."
        }
      },
      {
        "titulo": {
          "es": "Llévate tus favoritos",
          "en": "Take your favorites with you",
          "pt": "Leve os seus favoritos",
          "fr": "Emportez vos favoris"
        },
        "texto": {
          "es": "En Biblioteca → Ajustes puedes exportarlos para otro navegador, y guardar o recuperar una copia de Rumba.",
          "en": "In Library → Settings you can export them for another browser, and save or restore a Rumba backup.",
          "pt": "Em Biblioteca → Ajustes pode exportá-los para outro navegador, e guardar ou recuperar uma cópia do Rumba.",
          "fr": "Dans Bibliothèque → Réglages, vous pouvez les exporter vers un autre navigateur, et enregistrer ou récupérer une copie de Rumba."
        }
      },
      {
        "solo": "mac",
        "titulo": {
          "es": "Un icono más para el Dock",
          "en": "One more Dock icon",
          "pt": "Mais um ícone para a Dock",
          "fr": "Une icône de plus pour le Dock"
        },
        "texto": {
          "es": "Blanco con la ola grande, en Configuración → Aspecto.",
          "en": "White with a large wave, in Settings → Appearance.",
          "pt": "Branco com a onda grande, em Definições → Aspeto.",
          "fr": "Blanche avec une grande vague, dans Paramètres → Apparence."
        }
      }
    ],
    "corregido": [
      {
        "texto": {
          "es": "Con la sincronización, una carpeta recién creada podía desaparecer si otro equipo cambiaba algo del mismo espacio.",
          "en": "With sync on, a new folder could disappear if another device changed something in the same space.",
          "pt": "Com a sincronização, uma pasta acabada de criar podia desaparecer se outro dispositivo mudasse algo no mesmo espaço.",
          "fr": "Avec la synchronisation, un dossier tout juste créé pouvait disparaître si un autre appareil modifiait le même espace."
        }
      },
      {
        "texto": {
          "es": "La sincronización no llevaba todos los ajustes: ahora viajan también los botones y su orden, los paneles, los atajos y los buscadores.",
          "en": "Sync did not carry every setting: buttons and their order, panels, shortcuts and search engines now travel too.",
          "pt": "A sincronização não levava todas as definições: agora também vão os botões e a sua ordem, os painéis, os atalhos e os motores de pesquisa.",
          "fr": "La synchronisation n’emportait pas tous les réglages : les boutons et leur ordre, les panneaux, les raccourcis et les moteurs de recherche suivent aussi désormais."
        }
      },
      {
        "texto": {
          "es": "Quedaban logotipos de Chromium en los perfiles, el primer arranque y otras pantallas.",
          "en": "Some Chromium logos were still showing in profiles, first run and other screens.",
          "pt": "Ainda havia logótipos do Chromium nos perfis, no primeiro arranque e noutros ecrãs.",
          "fr": "Il restait des logos de Chromium dans les profils, au premier démarrage et sur d’autres écrans."
        }
      },
      {
        "solo": "mac",
        "texto": {
          "es": "El primer clic en un panel web solo lo activaba y había que repetirlo.",
          "en": "The first click in a web panel only activated it, so you had to click again.",
          "pt": "O primeiro clique num painel web só o ativava e era preciso repeti-lo.",
          "fr": "Le premier clic dans un panneau web ne faisait que l’activer, il fallait recommencer."
        }
      },
      {
        "solo": "mac",
        "texto": {
          "es": "Tras actualizar, el icono podía seguir en blanco en Aplicaciones y en el Dock.",
          "en": "After updating, the icon could stay blank in Applications and the Dock.",
          "pt": "Depois de atualizar, o ícone podia continuar em branco em Aplicações e na Dock.",
          "fr": "Après une mise à jour, l’icône pouvait rester vide dans Applications et le Dock."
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
