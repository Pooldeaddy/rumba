// Textos de la bienvenida. El español es el idioma principal de Rumba; el
// inglés se usa para cualquier otro idioma hasta que haya traducciones.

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
  listoBoton: 'Start browsing',
};

export type ClaveTexto = keyof Textos;

const textos: Textos =
    navigator.language.toLowerCase().startsWith('es') ? ES : EN;

export const idioma: string = textos === ES ? 'es' : 'en';

export function texto(clave: ClaveTexto, ...sustitutos: string[]): string {
  return textos[clave].replace(
      /\$(\d)/g, (_, n: string) => sustitutos[Number(n) - 1] ?? '');
}
