// Textos de la bienvenida. El español es el idioma principal de Rumba; hay
// portugués y francés, y el inglés para cualquier otro idioma.

const ES = {
  holaTitulo: 'Hola, esto es Rumba',
  holaTexto: 'Un navegador que va a tu ritmo y protege tu privacidad ' +
      'desde el primer clic.',
  holaBoton: 'Empezar',
  // La misma frase está en core/origen/origen.cc («Acerca de Rumba»).
  origen: 'Hecho en Málaga, Andalucía, con amor para el mundo',
  continuar: 'Continuar',
  atras: 'Atrás',
  ahoraNo: 'Ahora no',
  arcTitulo: '¿Vienes de Arc?',
  arcTexto: 'Rumba ha encontrado Arc en este equipo. Trae tus espacios ' +
      'y sigue justo donde lo dejaste.',
  arcEspacio: '$1 espacio, con su nombre y su color',
  arcEspacios: '$1 espacios, con su nombre y su color',
  arcFavorito: '$1 favorito',
  arcFavoritos: '$1 favoritos',
  arcPestana: '$1 pestaña fijada o abierta',
  arcPestanas: '$1 pestañas fijadas o abiertas',
  arcHistorial: 'Tu historial y tus carpetas, como marcadores',
  arcExtension: '$1 extensión, para reinstalarla con un clic desde Marcadores → Arc',
  arcExtensiones: '$1 extensiones, para reinstalarlas con un clic desde Marcadores → Arc',
  arcOtrosPerfiles: 'También se traen los espacios de tus otros perfiles de Arc, ' +
      'a esta misma ventana.',
  arcContrasenas: 'Las contraseñas no se tocan: expórtalas desde Arc e ' +
      'impórtalas en Configuración → Contraseñas.',
  arcBoton: 'Traer mis espacios',
  buscadorTitulo: 'Elige tu buscador',
  buscadorTexto: 'Es el que usará la barra de direcciones. Puedes ' +
      'cambiarlo cuando quieras en Configuración.',
  buscadoresEtiqueta: 'Buscadores disponibles',
  temaTitulo: '¿Cómo te gusta Rumba?',
  temaTexto: 'Elige la apariencia. También puedes cambiarla más adelante.',
  temaSistema: 'Como el sistema',
  temaClaro: 'Claro',
  temaOscuro: 'Oscuro',
  predeterminadoTitulo: 'Abre tus enlaces con Rumba',
  predeterminadoTexto: 'Haz que Rumba sea tu navegador predeterminado y ' +
      'los enlaces de otras aplicaciones se abrirán aquí.',
  predeterminadoNotaWindows:
      'Windows te pedirá que lo confirmes en su configuración.',
  predeterminadoBoton: 'Usar Rumba',
  listoTitulo: 'Todo listo',
  listoTexto: 'Rumba ya viene protegido de serie.',
  listoCookies: 'Cookies de terceros bloqueadas',
  listoRastreo: 'Sin precarga de páginas ni avisos de cada clic',
  listoCuenta: 'Sin pedirte ninguna cuenta',
  listoBuscador: 'Buscas con $1',
  listoArc: 'Tus espacios de Arc te esperan',
  listoBoton: 'Empezar a navegar',
};

type Textos = typeof ES;

const EN: Textos = {
  holaTitulo: 'Hi, this is Rumba',
  holaTexto: 'A browser that moves at your pace and protects your privacy ' +
      'from the very first click.',
  holaBoton: 'Get started',
  origen: 'Made in Málaga, Andalusia, with love for the world',
  continuar: 'Continue',
  atras: 'Back',
  ahoraNo: 'Not now',
  arcTitulo: 'Coming from Arc?',
  arcTexto: 'Rumba found Arc on this computer. Bring your spaces over ' +
      'and pick up right where you left off.',
  arcEspacio: '$1 space, with its name and color',
  arcEspacios: '$1 spaces, with their names and colors',
  arcFavorito: '$1 favorite',
  arcFavoritos: '$1 favorites',
  arcPestana: '$1 pinned or open tab',
  arcPestanas: '$1 pinned or open tabs',
  arcHistorial: 'Your history, and your folders as bookmarks',
  arcExtension: '$1 extension, to reinstall in one click from Bookmarks → Arc',
  arcExtensiones: '$1 extensions, to reinstall in one click from Bookmarks → Arc',
  arcOtrosPerfiles: 'Spaces from your other Arc profiles come over too, ' +
      'into this same window.',
  arcContrasenas: 'Passwords are left alone: export them from Arc and ' +
      'import them in Settings → Passwords.',
  arcBoton: 'Bring my spaces',
  buscadorTitulo: 'Choose your search engine',
  buscadorTexto: 'The address bar will search with it. You can change it ' +
      'any time in Settings.',
  buscadoresEtiqueta: 'Available search engines',
  temaTitulo: 'How do you like Rumba?',
  temaTexto: 'Pick a look. You can change it later too.',
  temaSistema: 'Match system',
  temaClaro: 'Light',
  temaOscuro: 'Dark',
  predeterminadoTitulo: 'Open your links in Rumba',
  predeterminadoTexto: 'Make Rumba your default browser and links from ' +
      'other apps will open here.',
  predeterminadoNotaWindows:
      'Windows will ask you to confirm it in its settings.',
  predeterminadoBoton: 'Use Rumba',
  listoTitulo: 'All set',
  listoTexto: 'Rumba comes protected out of the box.',
  listoCookies: 'Third-party cookies blocked',
  listoRastreo: 'No page preloading or click pings',
  listoCuenta: 'No account required',
  listoBuscador: 'Searching with $1',
  listoArc: 'Your Arc spaces are waiting for you',
  listoBoton: 'Start browsing',
};

const PT: Textos = {
  holaTitulo: 'Olá, este é o Rumba',
  holaTexto: 'Um navegador que segue o seu ritmo e protege a sua ' +
      'privacidade desde o primeiro clique.',
  holaBoton: 'Começar',
  origen: 'Feito em Málaga, Andaluzia, com amor para o mundo',
  continuar: 'Continuar',
  atras: 'Voltar',
  ahoraNo: 'Agora não',
  arcTitulo: 'Vem do Arc?',
  arcTexto: 'O Rumba encontrou o Arc neste computador. Traga seus espaços ' +
      'e continue exatamente de onde parou.',
  arcEspacio: '$1 espaço, com seu nome e sua cor',
  arcEspacios: '$1 espaços, com seu nome e sua cor',
  arcFavorito: '$1 favorito',
  arcFavoritos: '$1 favoritos',
  arcPestana: '$1 guia fixada ou aberta',
  arcPestanas: '$1 guias fixadas ou abertas',
  arcHistorial: 'Seu histórico e suas pastas, como favoritos',
  arcExtension: '$1 extensão, para reinstalar com um clique em Favoritos → Arc',
  arcExtensiones: '$1 extensões, para reinstalar com um clique em Favoritos → Arc',
  arcOtrosPerfiles: 'Os espaços dos seus outros perfis do Arc também vêm, ' +
      'para esta mesma janela.',
  arcContrasenas: 'As senhas não são tocadas: exporte-as do Arc e ' +
      'importe-as em Configurações → Senhas.',
  arcBoton: 'Trazer meus espaços',
  buscadorTitulo: 'Escolha seu buscador',
  buscadorTexto: 'É o que a barra de endereços vai usar. Você pode ' +
      'trocá-lo quando quiser em Configurações.',
  buscadoresEtiqueta: 'Buscadores disponíveis',
  temaTitulo: 'Como você gosta do Rumba?',
  temaTexto: 'Escolha a aparência. Você também pode trocá-la depois.',
  temaSistema: 'Como o sistema',
  temaClaro: 'Claro',
  temaOscuro: 'Escuro',
  predeterminadoTitulo: 'Abra seus links com o Rumba',
  predeterminadoTexto: 'Faça do Rumba seu navegador padrão e os links ' +
      'de outros aplicativos vão abrir aqui.',
  predeterminadoNotaWindows:
      'O Windows vai pedir que você confirme nas configurações dele.',
  predeterminadoBoton: 'Usar o Rumba',
  listoTitulo: 'Tudo pronto',
  listoTexto: 'O Rumba já vem protegido de fábrica.',
  listoCookies: 'Cookies de terceiros bloqueados',
  listoRastreo: 'Sem pré-carregamento de páginas nem avisos de cada clique',
  listoCuenta: 'Sem pedir nenhuma conta',
  listoBuscador: 'Você pesquisa com $1',
  listoArc: 'Seus espaços do Arc estão esperando',
  listoBoton: 'Começar a navegar',
};

const FR: Textos = {
  holaTitulo: 'Bonjour, voici Rumba',
  holaTexto: 'Un navigateur qui va à votre rythme et protège votre vie ' +
      'privée dès le premier clic.',
  holaBoton: 'Commencer',
  origen: 'Fait à Malaga, en Andalousie, avec amour pour le monde entier',
  continuar: 'Continuer',
  atras: 'Retour',
  ahoraNo: 'Pas maintenant',
  arcTitulo: 'Vous venez d’Arc ?',
  arcTexto: 'Rumba a trouvé Arc sur cet ordinateur. Apportez vos espaces ' +
      'et reprenez là où vous en étiez.',
  arcEspacio: '$1 espace, avec son nom et sa couleur',
  arcEspacios: '$1 espaces, avec leur nom et leur couleur',
  arcFavorito: '$1 favori',
  arcFavoritos: '$1 favoris',
  arcPestana: '$1 onglet épinglé ou ouvert',
  arcPestanas: '$1 onglets épinglés ou ouverts',
  arcHistorial: 'Votre historique et vos dossiers, en favoris',
  arcExtension: '$1 extension, à réinstaller d’un clic depuis Favoris → Arc',
  arcExtensiones: '$1 extensions, à réinstaller d’un clic depuis Favoris → Arc',
  arcOtrosPerfiles: 'Les espaces de vos autres profils Arc viennent aussi, ' +
      'dans cette même fenêtre.',
  arcContrasenas: 'Les mots de passe ne sont pas touchés : exportez-les ' +
      'depuis Arc et importez-les dans Paramètres → Mots de passe.',
  arcBoton: 'Apporter mes espaces',
  buscadorTitulo: 'Choisissez votre moteur de recherche',
  buscadorTexto: 'C’est celui qu’utilisera la barre d’adresse. Vous pouvez ' +
      'le changer quand vous voulez dans les Paramètres.',
  buscadoresEtiqueta: 'Moteurs de recherche disponibles',
  temaTitulo: 'Comment aimez-vous Rumba ?',
  temaTexto: 'Choisissez l’apparence. Vous pourrez aussi la changer plus tard.',
  temaSistema: 'Comme le système',
  temaClaro: 'Clair',
  temaOscuro: 'Sombre',
  predeterminadoTitulo: 'Ouvrez vos liens avec Rumba',
  predeterminadoTexto: 'Faites de Rumba votre navigateur par défaut et les ' +
      'liens des autres applications s’ouvriront ici.',
  predeterminadoNotaWindows:
      'Windows vous demandera de le confirmer dans ses paramètres.',
  predeterminadoBoton: 'Utiliser Rumba',
  listoTitulo: 'Tout est prêt',
  listoTexto: 'Rumba est protégé d’origine.',
  listoCookies: 'Cookies tiers bloqués',
  listoRastreo: 'Pas de préchargement des pages ni de suivi des clics',
  listoCuenta: 'Aucun compte demandé',
  listoBuscador: 'Vous recherchez avec $1',
  listoArc: 'Vos espaces Arc vous attendent',
  listoBoton: 'Commencer à naviguer',
};

export type ClaveTexto = keyof Textos;

const lengua = navigator.language.toLowerCase();
export const idioma: string = lengua.startsWith('es') ? 'es' :
    lengua.startsWith('pt')                           ? 'pt' :
    lengua.startsWith('fr')                           ? 'fr' :
                                                        'en';
const textos: Textos =
    {es: ES, pt: PT, fr: FR}[idioma as 'es'|'pt'|'fr'] ?? EN;

export function texto(clave: ClaveTexto, ...sustitutos: string[]): string {
  return textos[clave].replace(
      /\$(\d)/g, (_, n: string) => sustitutos[Number(n) - 1] ?? '');
}
