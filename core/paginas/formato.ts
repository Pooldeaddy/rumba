// Da formato a las respuestas del asistente (Markdown básico). Todo se crea
// como nodos de texto y elementos conocidos: nunca se interpreta HTML, no hay
// imágenes y los enlaces solo pueden ser webs.

import {el} from './comun.js';

const EN_LINEA = new RegExp(
    [
      '`([^`\\n]+)`',                                      // 1 código
      '\\*\\*(.+?)\\*\\*',                                 // 2 negrita
      '\\[([^\\]\\n]+)\\]\\((https?://[^\\s)]+)\\)',       // 3, 4 enlace
      '(?<![\\w*])\\*(?=\\S)([^*\\n]+?)(?<=\\S)\\*(?!\\w)',  // 5 cursiva
      '(https?://[^\\s<>()]+[^\\s<>().,;:!?»"\'])',        // 6 dirección
    ].join('|'),
    'g');

function enLinea(texto: string): Node[] {
  const nodos: Node[] = [];
  let desde = 0;
  for (const c of texto.matchAll(EN_LINEA)) {
    if (c.index > desde) {
      nodos.push(document.createTextNode(texto.slice(desde, c.index)));
    }
    desde = c.index + c[0].length;
    if (c[1]) {
      nodos.push(el('code', {}, c[1]));
    } else if (c[2]) {
      nodos.push(el('strong', {}, ...enLinea(c[2])));
    } else if (c[3] && c[4]) {
      nodos.push(el('a', {href: c[4], title: c[4]}, c[3]));
    } else if (c[5]) {
      nodos.push(el('em', {}, ...enLinea(c[5])));
    } else if (c[6]) {
      nodos.push(el('a', {href: c[6], title: c[6]}, c[6]));
    }
  }
  if (desde < texto.length) {
    nodos.push(document.createTextNode(texto.slice(desde)));
  }
  return nodos;
}

const LISTA = /^(\s*)([-*•]|\d+[.)])\s+(.*)$/;

function celdas(linea: string): string[] {
  return linea.trim().replace(/^\||\|$/g, '').split('|').map(c => c.trim());
}

export function darFormato(texto: string): DocumentFragment {
  const salida = document.createDocumentFragment();
  const lineas = texto.replace(/\r/g, '').split('\n');
  let i = 0;
  const linea = () => lineas[i] ?? '';

  while (i < lineas.length) {
    if (!linea().trim()) {
      i++;
      continue;
    }

    // Bloque de código.
    if (/^\s*```/.test(linea())) {
      const codigo: string[] = [];
      for (i++; i < lineas.length && !/^\s*```/.test(linea()); i++) {
        codigo.push(linea());
      }
      i++;
      salida.append(el('pre', {}, el('code', {}, codigo.join('\n'))));
      continue;
    }

    const titulo = linea().match(/^(#{1,6})\s+(.*)$/);
    if (titulo) {
      salida.append(
          el(titulo[1]!.length < 3 ? 'h3' : 'h4', {}, ...enLinea(titulo[2]!)));
      i++;
      continue;
    }

    if (/^\s*([-*_])(\s*\1){2,}\s*$/.test(linea())) {
      salida.append(el('hr'));
      i++;
      continue;
    }

    // Tabla: una fila de celdas y debajo la de guiones.
    if (linea().includes('|') &&
        /^\s*\|?\s*:?-{2,}:?\s*(\|\s*:?-{2,}:?\s*)*\|?\s*$/.test(
            lineas[i + 1] ?? '')) {
      const tabla = el(
          'table', {},
          el('tr', {},
             ...celdas(linea()).map(c => el('th', {}, ...enLinea(c)))));
      for (i += 2; i < lineas.length && linea().includes('|'); i++) {
        tabla.append(el(
            'tr', {}, ...celdas(linea()).map(c => el('td', {}, ...enLinea(c)))));
      }
      salida.append(el('div', {className: 'tabla'}, tabla));
      continue;
    }

    if (/^\s*>/.test(linea())) {
      const cita: string[] = [];
      for (; i < lineas.length && /^\s*>/.test(linea()); i++) {
        cita.push(linea().replace(/^\s*>\s?/, ''));
      }
      salida.append(el('blockquote', {}, darFormato(cita.join('\n'))));
      continue;
    }

    if (LISTA.test(linea())) {
      // Listas, con las de dentro según la sangría.
      const pila: Array<{sangria: number, lista: HTMLElement}> = [];
      while (i < lineas.length) {
        const punto = linea().match(LISTA);
        if (!punto) {
          // Una línea en blanco entre dos puntos no corta la lista.
          if (!linea().trim() && LISTA.test(lineas[i + 1] ?? '')) {
            i++;
            continue;
          }
          break;
        }
        const sangria = punto[1]!.length;
        while (pila.length > 1 && sangria < pila.at(-1)!.sangria) {
          pila.pop();
        }
        if (!pila.length || sangria > pila.at(-1)!.sangria + 1) {
          const numerada = /\d/.test(punto[2]!);
          const lista: HTMLElement = numerada ?
              el('ol', {start: parseInt(punto[2]!, 10)}) :
              el('ul');
          (pila.at(-1)?.lista.lastElementChild ?? salida).append(lista);
          pila.push({sangria, lista});
        }
        pila.at(-1)!.lista.append(el('li', {}, ...enLinea(punto[3]!)));
        i++;
      }
      continue;
    }

    // Párrafo.
    const parrafo = el('p');
    let primera = true;
    do {
      if (!primera) {
        parrafo.append(el('br'));
      }
      primera = false;
      parrafo.append(...enLinea(linea().trim()));
      i++;
    } while (i < lineas.length && linea().trim() &&
             !/^\s*(```|#{1,6}\s|>)/.test(linea()) && !LISTA.test(linea()));
    salida.append(parrafo);
  }
  return salida;
}
