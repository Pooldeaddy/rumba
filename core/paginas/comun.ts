// Lo que comparten la biblioteca y el asistente.

export const enEspanol = navigator.language.toLowerCase().startsWith('es');

// El español es el idioma principal; el inglés, para los demás.
export function t(es: string, en: string): string {
  return enEspanol ? es : en;
}

// Textos de la página: data-es y data-en en cada elemento, y lo mismo para
// los atributos (data-es-placeholder, data-en-aria-label…).
export function traducir() {
  document.documentElement.lang = enEspanol ? 'es' : 'en';
  const propio = enEspanol ? 'data-es' : 'data-en';
  for (const e of document.querySelectorAll<HTMLElement>(`[${propio}]`)) {
    e.textContent = e.getAttribute(propio);
  }
  for (const atributo of ['placeholder', 'title', 'aria-label']) {
    for (const e of document.querySelectorAll(`[${propio}-${atributo}]`)) {
      e.setAttribute(atributo, e.getAttribute(`${propio}-${atributo}`)!);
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
