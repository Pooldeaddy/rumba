// Lo que comparten la biblioteca y el asistente.

import {TRADUCCIONES} from './traducciones.js';

const lengua = navigator.language.toLowerCase();
export const enEspanol = lengua.startsWith('es');
// El de la interfaz: 'es', 'pt', 'fr' o 'en' (para cualquier otro).
export const idiomaPagina = enEspanol ? 'es' :
    lengua.startsWith('pt')           ? 'pt' :
    lengua.startsWith('fr')           ? 'fr' :
                                        'en';

// Los textos con ${…} de la tabla, como expresiones: se buscan con los
// valores ya puestos y se ponen en la traducción en el mismo orden.
let conHuecos: Array<{patron: RegExp, pt: string, fr: string}>|null = null;
const HUECO = /\$\{[^}]*\}/g;

function traducirConHuecos(es: string): string|null {
  if (!conHuecos) {
    conHuecos = Object.entries(TRADUCCIONES)
                    // Con texto fijo suficiente para no casar con cualquier
                    // frase (« de » casaría con casi todo).
                    .filter(([clave]) => clave.includes('${') &&
                                clave.replace(HUECO, '').trim().length >= 5)
                    .map(([clave, [pt, fr]]) => ({
                           patron: new RegExp(
                               '^' +
                               clave.split(HUECO)
                                   .map(p => p.replace(/[.*+?^${}()|[\]\\]/g, '\\$&'))
                                   .join('([\\s\\S]*?)') +
                               '$'),
                           pt,
                           fr,
                         }));
  }
  for (const {patron, pt, fr} of conHuecos) {
    const m = es.match(patron);
    if (m) {
      let i = 1;
      return (idiomaPagina === 'pt' ? pt : fr).replace(HUECO, () => m[i++] ?? '');
    }
  }
  return null;
}

// El español es el idioma principal; el portugués y el francés salen de la
// tabla (core/idioma/traducciones.json); el inglés, para los demás y para lo
// que no esté traducido.
export function t(es: string, en: string): string {
  return teclas(enSuIdioma(es, en));
}

// En Mac, los textos que nombran teclas de Windows llevan las suyas:
// «Ctrl+T» es «⌘T» y «Ctrl o Alt», «⌘ o ⌥».
export const esMac = navigator.platform.startsWith('Mac');

function teclas(texto: string): string {
  if (!esMac || !/\bCtrl\b/.test(texto)) {
    return texto;
  }
  return texto.replace(/\bCtrl\b\+?/g, '⌘')
      .replace(/\bAlt\b\+?/g, '⌥')
      .replace(/(Mayús|Shift|Maj)\+/g, '⇧');
}

function enSuIdioma(es: string, en: string): string {
  if (idiomaPagina === 'es') {
    return es;
  }
  if (idiomaPagina === 'en') {
    return en;
  }
  const fila = TRADUCCIONES[es];
  if (fila) {
    return idiomaPagina === 'pt' ? fila[0] : fila[1];
  }
  return traducirConHuecos(es) ?? en;
}

// Textos de la página: data-es y data-en en cada elemento, y lo mismo para
// los atributos (data-es-placeholder, data-en-aria-label…).
export function traducir() {
  document.documentElement.lang = idiomaPagina;
  for (const e of document.querySelectorAll<HTMLElement>('[data-es]')) {
    e.textContent =
        t(e.getAttribute('data-es')!, e.getAttribute('data-en') ?? '');
  }
  for (const atributo of ['placeholder', 'title', 'aria-label']) {
    for (const e of document.querySelectorAll(`[data-es-${atributo}]`)) {
      e.setAttribute(
          atributo,
          t(e.getAttribute(`data-es-${atributo}`)!,
            e.getAttribute(`data-en-${atributo}`) ?? ''));
    }
  }
}

export function $<T extends HTMLElement = HTMLElement>(id: string): T {
  return document.getElementById(id) as T;
}

type Hijo = Node|string|null|undefined|false;

// Crea un elemento. Los textos van siempre como texto, nunca como HTML.
export function el<K extends keyof HTMLElementTagNameMap>(
    etiqueta: K, propiedades: Partial<HTMLElementTagNameMap[K]> = {},
    ...hijos: Hijo[]): HTMLElementTagNameMap[K] {
  const e = document.createElement(etiqueta);
  Object.assign(e, propiedades);
  e.append(...hijos.filter((h): h is Node|string => !!h));
  return e;
}

// Pregunta con el diálogo #confirmar de la página.
export function confirmar(texto: string, boton: string): Promise<boolean> {
  const dialogo = $<HTMLDialogElement>('confirmar');
  $('confirmar-texto').textContent = texto;
  $('confirmar-si').textContent = boton;
  dialogo.returnValue = '';
  dialogo.showModal();
  return new Promise(listo => {
    dialogo.onclose = () => listo(dialogo.returnValue === 'si');
  });
}

export function dominio(url: string): string {
  try {
    return new URL(url).hostname.replace(/^www\./, '');
  } catch {
    return url;
  }
}

export function sinTildes(texto: string): string {
  return texto.normalize('NFD').replace(/[\u0300-\u036f]/g, '').toLowerCase();
}
