// Biblioteca de Rumba: pestañas archivadas, notas, y los espacios con sus
// sesiones y sus enlaces. Habla con core/biblioteca/biblioteca_ui.cc.

import {browserProxyFactory} from './biblioteca.mojom-webui.js';
import type {Ajustes, Archivada, Atajo, DiaEscudos, Espacio, EventoCalendario, Nota, RecordatorioCal, Regla, Sincro} from './biblioteca.mojom-webui.js';
import {$, confirmar, dominio, el, idiomaPagina, sinTildes, t, traducir} from './comun.js';

const {handler: navegador, callbackRouter: avisos} =
    browserProxyFactory.getInstance();

const idioma = idiomaPagina === 'en' ? 'en' : navigator.language;

// --- Pestañas archivadas ---

let archivadas: Archivada[] = [];
// Con muchas, se enseñan por partes.
let cuantas = 200;

function dia(fecha: number): string {
  const hoy = new Date();
  hoy.setHours(0, 0, 0, 0);
  const suyo = new Date(fecha);
  suyo.setHours(0, 0, 0, 0);
  const dias = Math.round((hoy.getTime() - suyo.getTime()) / 86400000);
  const texto = dias < 2 ?
      new Intl.RelativeTimeFormat(idioma, {numeric: 'auto'})
          .format(-dias, 'day') :
      suyo.toLocaleDateString(
          idioma, {weekday: 'long', day: 'numeric', month: 'long'});
  return texto.charAt(0).toUpperCase() + texto.slice(1);
}

function pintarArchivo() {
  const buscado = sinTildes($<HTMLInputElement>('buscar-archivo').value.trim());
  const lista = archivadas.filter(
      a => !buscado ||
          sinTildes(`${a.titulo} ${a.url} ${a.espacio}`).includes(buscado));
  const sitio = $('lista-archivo');
  sitio.replaceChildren();
  let ultimo = '';
  for (const a of lista.slice(0, cuantas)) {
    const suyo = dia(a.fecha);
    if (suyo !== ultimo) {
      ultimo = suyo;
      sitio.append(el('h3', {}, suyo));
    }
    const texto = t('Quitar de la lista', 'Remove from the list');
    sitio.append(el(
        'div', {className: 'archivada'},
        el('button', {
             className: 'abrir',
             title: a.url,
             onclick: () => navegador.recuperar(a.id, a.url, a.espacio),
           },
           el('span', {className: 'corta'}, a.titulo || a.url),
           el('small', {className: 'corta'}, dominio(a.url))),
        a.espacio && el('small', {className: 'corta'}, a.espacio),
        el('button', {
          className: 'quitar',
          title: texto,
          ariaLabel: texto,
          onclick: () => navegador.quitarArchivadas([a.id]),
        }, '✕')));
  }
  if (lista.length > cuantas) {
    sitio.append(el('button', {
      onclick: () => {
        cuantas += 200;
        pintarArchivo();
      },
    }, t('Ver más', 'Show more')));
  }
  $('archivo-vacio').hidden = lista.length > 0;
  $('archivo-vacio').textContent = buscado ?
      t('Nada con ese texto.', 'Nothing matches.') :
      t('Aquí quedarán las pestañas que se archiven.',
        'Archived tabs will show up here.');
  $('vaciar-archivo').hidden = archivadas.length === 0;
}

async function cargarArchivo() {
  archivadas = (await navegador.obtenerArchivo()).archivadas;
  pintarArchivo();
}

// --- Notas ---

let notas: Nota[] = [];
let cargadas = false;
let abierta: Nota = notaNueva();
let guardado = 0;
// El último guardado que se ha pedido, para que no se crucen dos.
let guardando: Promise<void> = Promise.resolve();

function notaNueva(): Nota {
  return {id: '', titulo: '', texto: '', url: '', fecha: 0, imagen: ''};
}

function pintarNotas() {
  const buscado = sinTildes($<HTMLInputElement>('buscar-notas').value.trim());
  const lista = notas.filter(
      n => !buscado || sinTildes(`${n.titulo} ${n.texto}`).includes(buscado));
  $('lista-notas').replaceChildren(...lista.map(n => {
    const primera =
        (n.texto.trim().split('\n')[0] ?? '').replace(/^[#>*\-\s]+/, '');
    const fecha = new Date(n.fecha).toLocaleDateString(
        idioma, {day: 'numeric', month: 'short'});
    const boton = el(
        'button', {className: 'nota', onclick: () => abrirNota(n)},
        el('b', {className: 'corta'},
           n.titulo || primera || t('Sin título', 'Untitled')),
        el('small', {className: 'corta'},
           fecha + (n.titulo && primera ? ` · ${primera}` : '')));
    if (n.id === abierta.id) {
      boton.setAttribute('aria-current', 'true');
    }
    return boton;
  }));
}

async function abrirNota(nota: Nota) {
  await guardarYa();
  abierta = {...nota};
  $<HTMLInputElement>('titulo-nota').value = nota.titulo;
  ponerTexto(nota.texto);
  const origen = $<HTMLAnchorElement>('origen-nota');
  origen.hidden = !nota.url;
  origen.textContent = dominio(nota.url);
  origen.title = nota.url;
  const imagen = $<HTMLImageElement>('imagen-nota');
  imagen.hidden = !nota.imagen;
  imagen.removeAttribute('src');
  if (nota.imagen) {
    const pedida = nota.imagen;
    navegador.obtenerImagen(pedida).then(({png}) => {
      if (png && abierta.imagen === pedida) {
        imagen.src = `data:image/png;base64,${png}`;
      }
    });
  }
  $('estado-nota').textContent = '';
  pintarNotas();
}

function alEscribir() {
  abierta.titulo = $<HTMLInputElement>('titulo-nota').value;
  abierta.texto = leerTexto();
  clearTimeout(guardado);
  guardado = setTimeout(guardarYa, 600);
  $('estado-nota').textContent = '';
}

function guardarYa(): Promise<void> {
  if (!guardado) {
    return guardando;
  }
  clearTimeout(guardado);
  guardado = 0;
  const nota = abierta;
  guardando = guardando.then(async () => {
    if (!nota.id && !nota.titulo.trim() && !nota.texto.trim()) {
      return;
    }
    nota.id = (await navegador.guardarNota(nota)).id;
    if (nota === abierta) {
      $('estado-nota').textContent = t('Guardada', 'Saved');
      pintarNotas();
    }
  });
  return guardando;
}

async function cargarNotas() {
  const antes = notas.length;
  notas = (await navegador.obtenerNotas()).notas;
  cargadas = true;
  const vacia = !abierta.id && !abierta.titulo && !abierta.texto;
  if (webPedida) {
    abrirNotaDeWeb();
  } else if (notaPedida) {
    abrirNotaPedida();
  } else if (!antes && notas[0] && vacia) {
    // Al entrar, la última.
    abrirNota(notas[0]);
  } else {
    pintarNotas();
  }
}

async function borrarNota() {
  const nota = abierta;
  const escrita = nota.id || nota.titulo.trim() || nota.texto.trim();
  if (escrita &&
      !await confirmar(
          t('¿Borrar esta nota? No se puede recuperar.',
            'Delete this note? It cannot be recovered.'),
          t('Borrar', 'Delete'))) {
    return;
  }
  clearTimeout(guardado);
  guardado = 0;
  await guardando;
  if (nota.id) {
    navegador.borrarNota(nota.id);
  }
  abrirNota(notaNueva());
}

// --- El texto de una nota: una línea por bloque; las casillas, en Markdown
// («- [ ] por hacer», «- [x] hecho»). ---

const CASILLA = /^\s*[-*+] \[( |x|X)\] ?(.*)$/;

function bloque(texto: string, casilla: boolean|null): HTMLElement {
  const linea = el('div', {className: 'bloque'});
  if (casilla !== null) {
    const marca = el('input', {type: 'checkbox', checked: casilla});
    marca.setAttribute('aria-label', t('Hecho', 'Done'));
    marca.onchange = () => {
      linea.classList.toggle('hecha', marca.checked);
      alEscribir();
    };
    linea.append(marca);
    linea.classList.add('con-casilla');
    linea.classList.toggle('hecha', casilla);
  }
  const editable = el('div', {className: 'texto'});
  editable.contentEditable = 'plaintext-only';
  editable.textContent = texto;
  linea.append(editable);
  return linea;
}

function editables(): HTMLElement[] {
  return [...$('texto-nota').querySelectorAll<HTMLElement>('.texto')];
}

function ponerTexto(texto: string) {
  const lineas = texto.split('\n');
  $('texto-nota').replaceChildren(...lineas.map(l => {
    const m = l.match(CASILLA);
    return m ? bloque(m[2]!, m[1] !== ' ') : bloque(l, null);
  }));
  pintarPista();
}

function leerTexto(): string {
  return [...$('texto-nota').children]
      .map(linea => {
        const marca = linea.querySelector('input');
        const texto = linea.querySelector('.texto')?.textContent ?? '';
        return marca ? `- [${marca.checked ? 'x' : ' '}] ${texto}` : texto;
      })
      .join('\n')
      .replace(/\n+$/, '');
}

// «Escribe aquí» en la primera línea si la nota está vacía.
function pintarPista() {
  const primero = editables()[0];
  const vacia = editables().length === 1 && !primero?.textContent;
  primero?.setAttribute(
      'data-pista', vacia ? t('Escribe aquí. Se guarda solo.',
                               'Write here. It saves itself.') : '');
}

function posicion(editable: HTMLElement): number {
  const sel = getSelection();
  if (!sel || !sel.rangeCount || !editable.contains(sel.anchorNode)) {
    return 0;
  }
  const r = sel.getRangeAt(0).cloneRange();
  r.selectNodeContents(editable);
  r.setEnd(sel.anchorNode!, sel.anchorOffset);
  return r.toString().length;
}

function ponerCursor(editable: HTMLElement, donde: number) {
  editable.focus();
  const sel = getSelection()!;
  const texto = editable.firstChild;
  const r = document.createRange();
  if (texto && texto.nodeType === Node.TEXT_NODE) {
    r.setStart(texto, Math.min(donde, texto.textContent!.length));
  } else {
    r.setStart(editable, 0);
  }
  r.collapse(true);
  sel.removeAllRanges();
  sel.addRange(r);
}

// El cursor está en la primera (o la última) línea de lo que se ve del
// bloque.
function enBorde(editable: HTMLElement, arriba: boolean): boolean {
  const sel = getSelection();
  if (!sel || !sel.rangeCount) {
    return true;
  }
  const r = sel.getRangeAt(0).getClientRects()[0];
  if (!r) {
    return true;
  }
  const caja = editable.getBoundingClientRect();
  const alto = parseFloat(getComputedStyle(editable).lineHeight) || 24;
  return arriba ? r.top - caja.top < alto * 0.8 :
                  caja.bottom - r.bottom < alto * 0.8;
}

function alternarCasilla(linea: HTMLElement) {
  const editable = linea.querySelector<HTMLElement>('.texto')!;
  const donde = posicion(editable);
  const marca = linea.querySelector('input');
  const nueva = bloque(editable.textContent ?? '', marca ? null : false);
  linea.replaceWith(nueva);
  ponerCursor(nueva.querySelector<HTMLElement>('.texto')!, donde);
  alEscribir();
}

function enlazarEditor() {
  const caja = $('texto-nota');
  caja.addEventListener('input', e => {
    const editable = (e.target as HTMLElement).closest<HTMLElement>('.texto');
    const linea = editable?.parentElement;
    // «[] », «[ ] » o «- [ ] » al empezar la línea: una casilla.
    if (editable && linea && !linea.querySelector('input')) {
      const m = (editable.textContent ?? '').match(/^(?:[-*] )?\[ ?\] (.*)$/s);
      if (m) {
        const nueva = bloque(m[1]!, false);
        linea.replaceWith(nueva);
        ponerCursor(nueva.querySelector<HTMLElement>('.texto')!, 0);
      }
    }
    pintarPista();
    alEscribir();
  });
  caja.addEventListener('keydown', e => {
    const editable = (e.target as HTMLElement).closest<HTMLElement>('.texto');
    const linea = editable?.parentElement;
    if (!editable || !linea || e.isComposing) {
      return;
    }
    const lista = editables();
    const i = lista.indexOf(editable);
    const donde = posicion(editable);
    const texto = editable.textContent ?? '';
    const marca = linea.querySelector('input');
    if (e.key === 'Enter' && (e.ctrlKey || e.metaKey)) {
      // Marcar o desmarcar la casilla.
      e.preventDefault();
      if (marca) {
        marca.checked = !marca.checked;
        marca.dispatchEvent(new Event('change'));
      } else {
        alternarCasilla(linea);
      }
    } else if (e.key === 'Enter' && !e.shiftKey) {
      e.preventDefault();
      // Intro en una casilla vacía: deja de ser casilla.
      if (marca && !texto) {
        alternarCasilla(linea);
        return;
      }
      editable.textContent = texto.slice(0, donde);
      const nueva = bloque(texto.slice(donde), marca ? false : null);
      linea.after(nueva);
      ponerCursor(nueva.querySelector<HTMLElement>('.texto')!, 0);
      pintarPista();
      alEscribir();
    } else if (e.key === 'Backspace' && donde === 0 &&
               getSelection()?.isCollapsed) {
      if (marca) {
        e.preventDefault();
        alternarCasilla(linea);
      } else if (i > 0) {
        e.preventDefault();
        const anterior = lista[i - 1]!;
        const largo = (anterior.textContent ?? '').length;
        anterior.textContent = (anterior.textContent ?? '') + texto;
        linea.remove();
        ponerCursor(anterior, largo);
        pintarPista();
        alEscribir();
      }
    } else if (e.key === 'Delete' && donde === texto.length && i < lista.length - 1 &&
               getSelection()?.isCollapsed) {
      e.preventDefault();
      const siguiente = lista[i + 1]!;
      editable.textContent = texto + (siguiente.textContent ?? '');
      siguiente.parentElement!.remove();
      ponerCursor(editable, donde);
      alEscribir();
    } else if (e.key === 'ArrowUp' && i > 0 && enBorde(editable, true)) {
      e.preventDefault();
      ponerCursor(lista[i - 1]!, donde);
    } else if (e.key === 'ArrowDown' && i < lista.length - 1 &&
               enBorde(editable, false)) {
      e.preventDefault();
      ponerCursor(lista[i + 1]!, donde);
    }
  });
  caja.addEventListener('paste', e => {
    const editable = (e.target as HTMLElement).closest<HTMLElement>('.texto');
    const pegado = e.clipboardData?.getData('text/plain') ?? '';
    if (!editable || !pegado.includes('\n')) {
      return;
    }
    // Varias líneas: un bloque por línea.
    e.preventDefault();
    const linea = editable.parentElement!;
    const texto = editable.textContent ?? '';
    const donde = posicion(editable);
    const lineas = pegado.replace(/\r/g, '').split('\n');
    editable.textContent = texto.slice(0, donde) + lineas[0];
    let ultima = linea;
    for (const l of lineas.slice(1)) {
      const m = l.match(CASILLA);
      const nueva = m ? bloque(m[2]!, m[1] !== ' ') : bloque(l, null);
      ultima.after(nueva);
      ultima = nueva;
    }
    const fin = ultima.querySelector<HTMLElement>('.texto')!;
    const largo = (fin.textContent ?? '').length;
    fin.textContent = (fin.textContent ?? '') + texto.slice(donde);
    ponerCursor(fin, largo);
    alEscribir();
  });
  // Un clic en el hueco de debajo: al final de la última línea.
  caja.addEventListener('mousedown', e => {
    if (e.target === caja) {
      e.preventDefault();
      const ultima = editables().at(-1);
      if (ultima) {
        ponerCursor(ultima, (ultima.textContent ?? '').length);
      }
    }
  });
  $('casilla-nota').onclick = () => {
    const activo = document.activeElement?.closest<HTMLElement>('.bloque') ??
        $('texto-nota').lastElementChild as HTMLElement | null;
    if (activo) {
      alternarCasilla(activo);
    }
  };
}

function exportarNota() {
  const titulo = abierta.titulo.trim() || t('Nota', 'Note');
  const texto = `# ${titulo}\n\n` + (abierta.url ? `${abierta.url}\n\n` : '') +
      `${abierta.texto}\n`;
  const url = URL.createObjectURL(new Blob([texto], {type: 'text/markdown'}));
  el('a', {
    href: url,
    download: titulo.replace(/[\\/:*?"<>|]+/g, ' ').slice(0, 80) + '.md',
  }).click();
  setTimeout(() => URL.revokeObjectURL(url), 10000);
}

// --- Espacios y enlaces ---

let espacios: Espacio[] = [];
let reglas: Regla[] = [];
let ajustes: Ajustes;

function nombreDe(espacio: Espacio): string {
  return espacio.nombre || t('Espacio sin nombre', 'Unnamed space');
}

async function cambiarSesion(espacio: Espacio, interruptor: HTMLInputElement) {
  const propia = interruptor.checked;
  if (!propia &&
      !await confirmar(
          t(`Se borrarán las cookies y los datos de «${nombreDe(espacio)}» ` +
                'y se recargarán sus pestañas. Tendrás que volver a entrar ' +
                'en tus cuentas.',
            `Cookies and data of “${nombreDe(espacio)}” will be deleted and ` +
                'its tabs will reload. You will need to sign in again.'),
          t('Quitar la sesión', 'Turn it off'))) {
    interruptor.checked = true;
    return;
  }
  navegador.ponerSesionPropia(espacio.id, propia);
  espacio.sesionPropia = propia;
}

function pintarEspacios() {
  $('lista-espacios').replaceChildren(...espacios.map(espacio => {
    const punto = el('span', {className: 'punto'});
    punto.style.background = espacio.color;
    const interruptor = el('input', {
      type: 'checkbox',
      className: 'interruptor',
      checked: espacio.sesionPropia,
    });
    interruptor.onchange = () => cambiarSesion(espacio, interruptor);
    const pestanas = espacio.pestanas === 1 ?
        t('1 pestaña', '1 tab') :
        t(`${espacio.pestanas} pestañas`, `${espacio.pestanas} tabs`);
    return el(
        'label', {className: 'linea'}, punto,
        el('span', {className: 'crece corta'}, nombreDe(espacio), '  ',
           el('small', {}, pestanas)),
        interruptor);
  }));
  const lista = $<HTMLSelectElement>('espacio-regla');
  const elegido = lista.value;
  lista.replaceChildren(...espacios.filter(e => e.nombre)
                            .map(e => el('option', {}, e.nombre)));
  if (espacios.some(e => e.nombre === elegido)) {
    lista.value = elegido;
  }
}

function pintarReglas() {
  $('lista-reglas').replaceChildren(...reglas.map((regla, i) => {
    const existe = espacios.some(e => e.nombre === regla.espacio);
    return el(
        'div', {className: 'linea'},
        el('span', {className: 'crece corta'}, regla.patron,
           el('small', {}, `  →  ${regla.espacio}`),
           !existe &&
               el('small', {},
                  t(' (no hay ningún espacio con ese nombre)',
                    ' (no space has that name)'))),
        el('button', {
             className: 'plano peligro',
             onclick: () => guardarReglas(reglas.filter((_, j) => j !== i)),
           },
           t('Quitar', 'Remove')));
  }));
}

async function guardarReglas(nuevas: Regla[]) {
  reglas = (await navegador.guardarReglas(nuevas)).reglas;
  pintarReglas();
}

async function cargarEspacios() {
  espacios = (await navegador.obtenerEspacios()).espacios;
  reglas = (await navegador.obtenerReglas()).reglas;
  pintarEspacios();
  pintarReglas();
}

async function anadirRegla() {
  const campo = $<HTMLInputElement>('patron');
  const espacio = $<HTMLSelectElement>('espacio-regla').value;
  // Una web, un solo espacio: la regla nueva sustituye a la que hubiera.
  const limpio = campo.value.trim()
                     .toLowerCase()
                     .replace(/^https?:\/\//, '')
                     .replace(/^www\./, '')
                     .replace(/\/$/, '');
  const otras = reglas.filter(r => r.patron !== limpio);
  await guardarReglas([...otras, {patron: campo.value, espacio}]);
  const bien = reglas.length > otras.length;
  $('error-regla').textContent = bien ?
      '' :
      t('Escribe una web, como github.com, y elige un espacio con nombre.',
        'Type a website, such as github.com, and choose a named space.');
  if (bien) {
    campo.value = '';
  }
}

// --- Sincronización ---

let sincro: Sincro|null = null;

function textoEstado(s: Sincro): string {
  switch (s.estado) {
    case 1:
      return t('Conectando…', 'Connecting…');
    case 2:
      return t('Esperando a tus otros dispositivos. Se ponen al día al abrir Rumba en ellos.',
               'Waiting for your other devices. They catch up when Rumba opens on them.');
    case 3:
      return s.otros === 1 ?
          t('Sincronizada con 1 dispositivo', 'Synced with 1 device') :
          t(`Sincronizada con ${s.otros} dispositivos`,
            `Synced with ${s.otros} devices`);
    case 4:
      return t('Sin conexión. Se vuelve a intentar sola.',
               'Offline. It will try again by itself.');
    default:
      return '';
  }
}

async function cargarSincro() {
  sincro = (await navegador.obtenerSincro()).sincro;
  const encendida = sincro.estado !== 0;
  $('sincro-apagada').hidden = encendida;
  $('sincro-encendida').hidden = !encendida;
  $('estado-sincro').textContent = textoEstado(sincro);
  $('punto-sincro').dataset['estado'] = String(sincro.estado);
  $('codigo-sincro').textContent = sincro.codigo;
  pintarQr(sincro.qr, sincro.qrLado);
  pintarDispositivos(sincro);
  const lista = $('lista-extensiones-sincro');
  lista.replaceChildren();
  for (const extension of sincro.extensiones) {
    const instalar = el('button', {className: 'plano'}, t('Instalar', 'Install'));
    instalar.onclick = () => navegador.abrirDireccion(
        `https://chromewebstore.google.com/detail/${extension.id}`);
    lista.append(el('div', {className: 'linea'},
                    el('span', {className: 'crece'}, extension.nombre), instalar));
  }
  $('extensiones-sincro').hidden = sincro.extensiones.length === 0;
}

// El código como QR, en SVG: un cuadradito por módulo oscuro, con el margen
// de cuatro módulos que piden los lectores.
function pintarQr(qr: number[], lado: number) {
  const caja = $('qr-sincro');
  caja.replaceChildren();
  if (!lado) {
    return;
  }
  const ns = 'http://www.w3.org/2000/svg';
  const margen = 4;
  const total = lado + margen * 2;
  const svg = document.createElementNS(ns, 'svg');
  svg.setAttribute('viewBox', `0 0 ${total} ${total}`);
  svg.setAttribute('role', 'img');
  svg.setAttribute('aria-label',
                   t('Código QR para añadir otro dispositivo',
                     'QR code to add another device'));
  svg.setAttribute('shape-rendering', 'crispEdges');
  let trazo = '';
  for (let y = 0; y < lado; y++) {
    for (let x = 0; x < lado; x++) {
      if (qr[y * lado + x]) {
        trazo += `M${x + margen} ${y + margen}h1v1h-1z`;
      }
    }
  }
  const camino = document.createElementNS(ns, 'path');
  camino.setAttribute('d', trazo);
  camino.setAttribute('fill', '#000');
  svg.append(camino);
  caja.append(svg);
}

// «Visto hace…», para los dispositivos que no están conectados ahora.
function haceCuanto(ms: number): string {
  if (!ms) {
    return t('Aún no se ha conectado', "Hasn't connected yet");
  }
  const minutos = Math.max(0, Math.round((Date.now() - ms) / 60000));
  if (minutos < 2) {
    return t('Visto hace un momento', 'Seen a moment ago');
  }
  if (minutos < 60) {
    return t(`Visto hace ${minutos} minutos`, `Seen ${minutos} minutes ago`);
  }
  const horas = Math.round(minutos / 60);
  if (horas < 24) {
    return horas === 1 ? t('Visto hace 1 hora', 'Seen 1 hour ago') :
                         t(`Visto hace ${horas} horas`, `Seen ${horas} hours ago`);
  }
  const dias = Math.round(horas / 24);
  return dias === 1 ? t('Visto ayer', 'Seen yesterday') :
                      t(`Visto hace ${dias} días`, `Seen ${dias} days ago`);
}

function pintarDispositivos(s: Sincro) {
  const lista = $('lista-dispositivos');
  lista.replaceChildren();
  for (const d of s.dispositivos) {
    const icono = el('span', {className: 'dispositivo-icono'},
                     d.sistema === 'macOS' ? '💻' : '🖥️');
    icono.setAttribute('aria-hidden', 'true');
    const nombre = el('b', {}, d.nombre);
    const estado = el('small', {},
                      d.este ? t('Este dispositivo', 'This device') :
                          d.conectado ? t('Conectado ahora', 'Connected now') :
                                        haceCuanto(d.visto));
    if (d.conectado && !d.este) {
      estado.classList.add('conectado');
    }
    const texto = el('span', {className: 'dispositivo-texto crece'}, nombre,
                     el('small', {}, d.sistema), estado);
    const fila = el('div', {className: 'linea'}, icono, texto);
    if (d.este) {
      const renombrar = el('button', {className: 'plano'},
                           t('Cambiar el nombre', 'Rename'));
      renombrar.onclick = () => {
        const campo = el('input', {value: d.nombre, maxLength: 60});
        campo.setAttribute('aria-label', t('Nombre de este dispositivo',
                                           'Name of this device'));
        const guardar = el('button', {className: 'plano'}, t('Guardar', 'Save'));
        const hecho = () => navegador.renombrarDispositivo(campo.value);
        guardar.onclick = hecho;
        campo.onkeydown = e => {
          if (e.key === 'Enter') {
            hecho();
          } else if (e.key === 'Escape') {
            cargarSincro();
          }
        };
        texto.replaceChildren(campo);
        renombrar.replaceWith(guardar);
        campo.focus();
        campo.select();
      };
      fila.append(renombrar);
    } else {
      const quitar = el('button', {className: 'plano peligro'},
                        t('Quitar', 'Remove'));
      quitar.onclick = async () => {
        if (await confirmar(
                t(`¿Quitar «${d.nombre}» de la sincronización? Dejará de recibir y de mandar cambios en cuanto se conecte; lo que ya tiene se queda en él.`,
                  `Remove “${d.nombre}” from sync? It will stop receiving and sending changes as soon as it connects; what it already has stays on it.`),
                t('Quitar', 'Remove'))) {
          navegador.quitarDispositivo(d.id);
        }
      };
      fila.append(quitar);
    }
    lista.append(fila);
  }
}

// --- Leer el QR de otro dispositivo con la cámara ---
// Usa el lector de códigos del sistema (BarcodeDetector) donde lo hay.

interface CodigoLeido {
  rawValue: string;
}
interface LectorCodigos {
  detect(imagen: CanvasImageSource): Promise<CodigoLeido[]>;
}
type ClaseLector = new (opciones: {formats: string[]}) => LectorCodigos;

const PREFIJO_QR = 'rumba-sincro:';
let camara: MediaStream|null = null;
let leyendo = 0;

function claseLector(): ClaseLector|null {
  return (window as unknown as {BarcodeDetector?: ClaseLector})
             .BarcodeDetector ?? null;
}

function pararCamara() {
  clearInterval(leyendo);
  leyendo = 0;
  camara?.getTracks().forEach(pista => pista.stop());
  camara = null;
  $<HTMLVideoElement>('video-qr').srcObject = null;
}

async function leerQr() {
  const Lector = claseLector();
  if (!Lector) {
    return;
  }
  const dialogo = $<HTMLDialogElement>('dialogo-qr');
  const video = $<HTMLVideoElement>('video-qr');
  $('error-qr').textContent = '';
  dialogo.showModal();
  try {
    camara = await navigator.mediaDevices.getUserMedia({video: true});
  } catch {
    $('error-qr').textContent =
        t('No se ha podido usar la cámara. Escribe el código a mano.',
          "Couldn't use the camera. Type the code instead.");
    return;
  }
  video.srcObject = camara;
  const lector = new Lector({formats: ['qr_code']});
  leyendo = setInterval(async () => {
    if (video.readyState < 2) {
      return;
    }
    let codigos: CodigoLeido[] = [];
    try {
      codigos = await lector.detect(video);
    } catch {
      return;
    }
    const leido = codigos.find(c => c.rawValue.startsWith(PREFIJO_QR));
    if (!leido) {
      return;
    }
    pararCamara();
    dialogo.close();
    $<HTMLInputElement>('codigo-cadena').value =
        leido.rawValue.slice(PREFIJO_QR.length);
    unirse();
  }, 300);
}

async function unirse() {
  const campo = $<HTMLInputElement>('codigo-cadena');
  const {valido} = await navegador.unirseCadena(campo.value);
  $('error-cadena').textContent = valido ?
      '' :
      t('Ese código no es válido. Cópialo entero desde el otro dispositivo.',
        "That code isn't valid. Copy all of it from the other device.");
  if (valido) {
    campo.value = '';
  }
}

function enlazarSincro() {
  avisos.cambioSincro.addListener(cargarSincro);
  $('crear-cadena').onclick = () => navegador.crearCadena();
  $('unirse-cadena').onsubmit = e => {
    e.preventDefault();
    unirse();
  };
  $('leer-qr').hidden = !claseLector();
  $('leer-qr').onclick = () => leerQr();
  $('cerrar-qr').onclick = () => {
    pararCamara();
    $<HTMLDialogElement>('dialogo-qr').close();
  };
  $<HTMLDialogElement>('dialogo-qr').onclose = () => pararCamara();
  $('ver-codigo').onclick = () => {
    const oculto = !$('codigo-sincro').hidden;
    $('codigo-sincro').hidden = oculto;
    $('copiar-codigo').hidden = oculto;
    $('qr-sincro').hidden = oculto;
    $('ver-codigo').textContent =
        oculto ? t('Ver el código', 'Show the code') : t('Ocultar', 'Hide');
  };
  $('copiar-codigo').onclick = () => {
    if (sincro) {
      navigator.clipboard.writeText(sincro.codigo);
    }
  };
  $('salir-cadena').onclick = async () => {
    if (await confirmar(
            t('¿Dejar de sincronizar este dispositivo? Lo que ya tiene se queda; los demás siguen sincronizándose entre ellos.',
              'Stop syncing this device? What it already has stays; the others keep syncing with each other.'),
            t('Dejar de sincronizar', 'Stop syncing'))) {
      navegador.salirCadena();
    }
  };
  cargarSincro();
}


// --- Captura con notas (#captura) ---
// La imagen se queda como está; encima van las marcas, y el recorte se aplica
// al copiarla, guardarla o llevarla a las notas.

type Punto = {x: number, y: number};
type Marca = {tipo: 'lapiz', puntos: Punto[]}|
             {tipo: 'caja'|'flecha', desde: Punto, hasta: Punto}|
             {tipo: 'texto', en: Punto, texto: string};
type Herramienta = 'recortar'|'lapiz'|'caja'|'flecha'|'texto';

const CORAL = '#e0533d';
const lienzo = $<HTMLCanvasElement>('lienzo-captura');
const pincel = lienzo.getContext('2d')!;
const foto = new Image();
let captura = {titulo: '', url: ''};
let marcas: Marca[] = [];
let recorte: {desde: Punto, hasta: Punto}|null = null;
let herramienta: Herramienta = 'caja';
// Lo que se está dibujando con el ratón pulsado.
let enCurso: Marca|{tipo: 'recortar', desde: Punto, hasta: Punto}|null = null;

function grosor(): number {
  return Math.max(3, Math.round(lienzo.width / 400));
}

function enLienzo(e: PointerEvent): Punto {
  const caja = lienzo.getBoundingClientRect();
  return {
    x: (e.clientX - caja.left) * lienzo.width / caja.width,
    y: (e.clientY - caja.top) * lienzo.height / caja.height,
  };
}

function caja(desde: Punto, hasta: Punto) {
  return {
    x: Math.min(desde.x, hasta.x),
    y: Math.min(desde.y, hasta.y),
    w: Math.abs(hasta.x - desde.x),
    h: Math.abs(hasta.y - desde.y),
  };
}

function trazar(c: CanvasRenderingContext2D, marca: Marca) {
  c.strokeStyle = CORAL;
  c.fillStyle = CORAL;
  c.lineWidth = grosor();
  c.lineCap = 'round';
  c.lineJoin = 'round';
  if (marca.tipo === 'lapiz') {
    c.beginPath();
    marca.puntos.forEach((p, i) => i ? c.lineTo(p.x, p.y) : c.moveTo(p.x, p.y));
    c.stroke();
  } else if (marca.tipo === 'caja') {
    const r = caja(marca.desde, marca.hasta);
    c.beginPath();
    c.roundRect(r.x, r.y, r.w, r.h, grosor() * 2);
    c.stroke();
  } else if (marca.tipo === 'flecha') {
    const {desde, hasta} = marca;
    const angulo = Math.atan2(hasta.y - desde.y, hasta.x - desde.x);
    const punta = grosor() * 5;
    c.beginPath();
    c.moveTo(desde.x, desde.y);
    c.lineTo(hasta.x, hasta.y);
    c.stroke();
    c.beginPath();
    c.moveTo(hasta.x, hasta.y);
    c.lineTo(hasta.x - punta * Math.cos(angulo - 0.45),
             hasta.y - punta * Math.sin(angulo - 0.45));
    c.lineTo(hasta.x - punta * Math.cos(angulo + 0.45),
             hasta.y - punta * Math.sin(angulo + 0.45));
    c.closePath();
    c.fill();
  } else if (marca.tipo === 'texto') {
    c.font = `600 ${grosor() * 7}px system-ui, sans-serif`;
    c.textBaseline = 'top';
    c.lineWidth = grosor() * 1.5;
    c.strokeStyle = '#fff';
    c.strokeText(marca.texto, marca.en.x, marca.en.y);
    c.fillText(marca.texto, marca.en.x, marca.en.y);
  }
}

function pintarCaptura() {
  pincel.clearRect(0, 0, lienzo.width, lienzo.height);
  pincel.drawImage(foto, 0, 0);
  for (const marca of marcas) {
    trazar(pincel, marca);
  }
  if (enCurso && enCurso.tipo !== 'recortar') {
    trazar(pincel, enCurso);
  }
  const zona = enCurso?.tipo === 'recortar' ? enCurso : recorte;
  if (zona) {
    // Lo que queda fuera, oscurecido.
    const r = caja(zona.desde, zona.hasta);
    pincel.save();
    pincel.fillStyle = 'rgba(0, 0, 0, 0.5)';
    pincel.beginPath();
    pincel.rect(0, 0, lienzo.width, lienzo.height);
    pincel.rect(r.x, r.y, r.w, r.h);
    pincel.fill('evenodd');
    pincel.setLineDash([grosor() * 3, grosor() * 2]);
    pincel.strokeStyle = '#fff';
    pincel.lineWidth = Math.max(1, grosor() / 2);
    pincel.strokeRect(r.x, r.y, r.w, r.h);
    pincel.restore();
  }
}

// La imagen final: recortada y con las marcas.
function imagenFinal(): HTMLCanvasElement {
  const r = recorte ? caja(recorte.desde, recorte.hasta) :
                      {x: 0, y: 0, w: lienzo.width, h: lienzo.height};
  const final = document.createElement('canvas');
  final.width = Math.max(1, Math.round(r.w));
  final.height = Math.max(1, Math.round(r.h));
  const c = final.getContext('2d')!;
  c.translate(-r.x, -r.y);
  c.drawImage(foto, 0, 0);
  for (const marca of marcas) {
    trazar(c, marca);
  }
  return final;
}

function elegirHerramienta(nueva: Herramienta) {
  herramienta = nueva;
  for (const boton of $('herramientas').querySelectorAll<HTMLElement>(
           '[data-herramienta]')) {
    boton.setAttribute(
        'aria-pressed', String(boton.dataset['herramienta'] === nueva));
  }
}

function escribirTexto(en: Punto, e: PointerEvent) {
  const caja = lienzo.getBoundingClientRect();
  const marco = $('lienzo').getBoundingClientRect();
  const entrada = el('input', {
    type: 'text',
    ariaLabel: t('Texto de la marca', 'Note text'),
  });
  entrada.style.left = `${e.clientX - marco.left}px`;
  entrada.style.top = `${e.clientY - marco.top}px`;
  entrada.style.width = `${Math.max(120, caja.right - e.clientX - 8)}px`;
  let hecho = false;
  const acabar = (guardar: boolean) => {
    if (hecho) {
      return;
    }
    hecho = true;
    const texto = entrada.value.trim();
    entrada.remove();
    if (guardar && texto) {
      marcas.push({tipo: 'texto', en, texto});
      pintarCaptura();
    }
  };
  entrada.onkeydown = (k: KeyboardEvent) => {
    if (k.key === 'Enter' || k.key === 'Escape') {
      k.preventDefault();
      acabar(k.key === 'Enter');
    }
  };
  entrada.onblur = () => acabar(true);
  $('lienzo').append(entrada);
  setTimeout(() => entrada.focus());
}

lienzo.onpointerdown = (e: PointerEvent) => {
  if (!foto.naturalWidth || e.button !== 0) {
    return;
  }
  const p = enLienzo(e);
  if (herramienta === 'texto') {
    e.preventDefault();
    escribirTexto(p, e);
    return;
  }
  try {
    lienzo.setPointerCapture(e.pointerId);
  } catch {
    // Sin captura del puntero también se dibuja, aunque se salga del lienzo.
  }
  enCurso = herramienta === 'lapiz' ? {tipo: 'lapiz', puntos: [p]} :
      herramienta === 'recortar'    ? {tipo: 'recortar', desde: p, hasta: p} :
                                      {tipo: herramienta, desde: p, hasta: p};
};

lienzo.onpointermove = (e: PointerEvent) => {
  if (!enCurso) {
    return;
  }
  const p = enLienzo(e);
  if (enCurso.tipo === 'lapiz') {
    enCurso.puntos.push(p);
  } else if (enCurso.tipo !== 'texto') {
    enCurso.hasta = p;
  }
  pintarCaptura();
};

lienzo.onpointerup = () => {
  const hecho = enCurso;
  enCurso = null;
  if (!hecho) {
    return;
  }
  if (hecho.tipo === 'recortar') {
    const r = caja(hecho.desde, hecho.hasta);
    // Un clic sin arrastrar quita el recorte.
    recorte = r.w > 8 && r.h > 8 ? {desde: hecho.desde, hasta: hecho.hasta} :
                                   null;
  } else if (hecho.tipo !== 'lapiz' || hecho.puntos.length > 1) {
    marcas.push(hecho);
  }
  pintarCaptura();
};

$('herramientas').onclick = (e: MouseEvent) => {
  const boton = (e.target as HTMLElement).closest<HTMLElement>(
      '[data-herramienta]');
  if (boton) {
    elegirHerramienta(boton.dataset['herramienta'] as Herramienta);
  }
};

$('deshacer-captura').onclick = () => {
  if (marcas.length) {
    marcas.pop();
  } else {
    recorte = null;
  }
  pintarCaptura();
};

function avisoCaptura(texto: string) {
  $('estado-captura').textContent = texto;
}

$('copiar-captura').onclick = () => {
  imagenFinal().toBlob(async (blob) => {
    if (!blob) {
      return;
    }
    try {
      await navigator.clipboard.write([new ClipboardItem({'image/png': blob})]);
      avisoCaptura(t('Copiada. Pégala donde quieras.',
                     'Copied. Paste it anywhere.'));
    } catch {
      avisoCaptura(t('No se ha podido copiar.', 'It could not be copied.'));
    }
  }, 'image/png');
};

$('archivo-captura').onclick = () => {
  const fecha = new Date().toISOString().slice(0, 16).replace(/[:T]/g, '-');
  el('a', {
    href: imagenFinal().toDataURL('image/png'),
    download: `${t('captura', 'capture')}-${fecha}.png`,
  }).click();
};

$('nota-captura').onclick = async () => {
  const png = imagenFinal().toDataURL('image/png').split(',')[1] || '';
  const sitio = captura.titulo || dominio(captura.url);
  const {id} = await navegador.guardarCaptura({
    png,
    titulo: t('Captura de ', 'Capture of ') + sitio,
    url: captura.url,
  });
  if (id) {
    location.hash = `#notas/${id}`;
  } else {
    avisoCaptura(t('No se ha podido guardar.', 'It could not be saved.'));
  }
};

async function cargarCaptura() {
  const {captura: datos} = await navegador.obtenerCaptura();
  captura = {titulo: datos.titulo, url: datos.url};
  marcas = [];
  recorte = null;
  avisoCaptura('');
  $('captura-vacia').hidden = !!datos.png;
  $('lienzo').hidden = !datos.png;
  $('nota-captura').toggleAttribute('disabled', !datos.png);
  $('copiar-captura').toggleAttribute('disabled', !datos.png);
  $('archivo-captura').toggleAttribute('disabled', !datos.png);
  if (!datos.png) {
    return;
  }
  foto.onload = () => {
    lienzo.width = foto.naturalWidth;
    lienzo.height = foto.naturalHeight;
    pintarCaptura();
  };
  foto.src = `data:image/png;base64,${datos.png}`;
  elegirHerramienta('caja');
}

// --- Arranque ---

const SECCIONES =
    ['archivo', 'notas', 'calendario', 'recordar', 'atajos', 'espacios',
     'escudos', 'sincro', 'captura'];

// La nota pedida con «#notas/<id>» (desde la barra de comandos o el
// lateral), o la de una web con «#notas/web/<dirección>».
let notaPedida = '';
let webPedida = '';

function abrirNotaPedida() {
  const nota = notas.find(n => n.id === notaPedida);
  if (nota) {
    notaPedida = '';
    abrirNota(nota);
  }
}

async function abrirNotaDeWeb() {
  const url = webPedida;
  webPedida = '';
  const sitio = dominio(url);
  const suya = notas.find(n => n.url && dominio(n.url) === sitio);
  if (suya) {
    abrirNota(suya);
    return;
  }
  await abrirNota({...notaNueva(), url, titulo: sitio});
  ponerTexto('- [ ] ');
  abierta.texto = '';
  editables()[0] && ponerCursor(editables()[0]!, 0);
}

function irASeccion() {
  const [pedida = '', id = ''] = location.hash.slice(1).split('/');
  if (pedida === 'notas' && id === 'web') {
    webPedida = decodeURIComponent(location.hash.split('/').slice(2).join('/'));
    if (notas.length || cargadas) {
      abrirNotaDeWeb();
    }
  } else if (pedida === 'notas' && id) {
    notaPedida = id;
    abrirNotaPedida();
  }
  const actual = SECCIONES.includes(pedida) ? pedida : 'archivo';
  for (const s of SECCIONES) {
    $(`seccion-${s}`).hidden = s !== actual;
    // La captura no sale en el menú.
    const enlace = document.querySelector(`nav a[href="#${s}"]`);
    if (s === actual) {
      enlace?.setAttribute('aria-current', 'page');
      document.title = enlace?.textContent || t('Captura', 'Capture');
    } else {
      enlace?.removeAttribute('aria-current');
    }
  }
  if (actual === 'recordar') {
    // «#recordar/<texto>» desde la barra de comandos: busca al momento.
    if (id) {
      $<HTMLInputElement>('texto-recordar').value = decodeURIComponent(id);
      buscarRecuerdo();
    } else {
      $('texto-recordar').focus();
    }
  } else if (actual === 'atajos') {
    cargarAtajos();
  } else if (actual === 'espacios') {
    cargarEspacios();
  } else if (actual === 'escudos') {
    cargarEscudos();
  } else if (actual === 'captura') {
    cargarCaptura();
  } else if (actual === 'calendario') {
    cargarCalendario();
    cargarEnlaces();
  }
}

// --- Calendario ---

// El mes que se ve (día 1) y el día elegido.
let mesVisto = new Date(new Date().getFullYear(), new Date().getMonth(), 1);
let diaElegido = hoy();
let eventos: EventoCalendario[] = [];
let recordatorios: RecordatorioCal[] = [];
let turnoCalendario = 0;

function hoy(): Date {
  const d = new Date();
  return new Date(d.getFullYear(), d.getMonth(), d.getDate());
}

function mismoDia(a: Date, b: Date): boolean {
  return a.getFullYear() === b.getFullYear() && a.getMonth() === b.getMonth() &&
      a.getDate() === b.getDate();
}

function horaDe(ms: number): string {
  return new Date(ms).toLocaleTimeString(
      idioma, {hour: '2-digit', minute: '2-digit'});
}

// La primera casilla de la rejilla: el lunes de la semana del día 1.
function inicioRejilla(): Date {
  const d = new Date(mesVisto);
  d.setDate(1 - ((d.getDay() + 6) % 7));
  return d;
}

// Lo que toca un día: eventos que lo pisan y recordatorios de ese día.
function deDia(dia: Date): {eventos: EventoCalendario[], recordatorios: RecordatorioCal[]} {
  const inicio = dia.getTime();
  const fin = new Date(dia.getFullYear(), dia.getMonth(), dia.getDate() + 1).getTime();
  return {
    eventos: eventos.filter(
        e => e.inicio < fin && (e.fin > inicio || (e.fin === e.inicio && e.inicio >= inicio))),
    recordatorios: recordatorios.filter(r => r.cuando >= inicio && r.cuando < fin),
  };
}

async function cargarCalendario() {
  const turno = ++turnoCalendario;
  const desde = inicioRejilla();
  const hasta = new Date(desde);
  hasta.setDate(hasta.getDate() + 42);
  const r = await navegador.obtenerCalendario(desde.getTime(), hasta.getTime());
  if (turno !== turnoCalendario) {
    return;
  }
  eventos = r.eventos;
  recordatorios = r.recordatorios;
  const errores: Record<string, string> = {
    privado: t('No se pudo leer un calendario: la dirección ya no vale o no es pública. Cópiala otra vez.',
               'A calendar could not be read: the address no longer works or is not public. Copy it again.'),
    formato: t('Una dirección no es de un calendario en formato iCal (.ics).',
               'An address is not an iCal (.ics) calendar.'),
    red: t('No se pudo descargar un calendario. Se vuelve a probar en 10 minutos.',
           'A calendar could not be downloaded. Trying again in 10 minutes.'),
  };
  $('error-calendario').textContent = errores[r.error] ?? '';
  pintarCalendario();
}

function pintarCalendario() {
  $('mes-calendario').textContent =
      mesVisto.toLocaleDateString(idioma, {month: 'long', year: 'numeric'})
          .replace(/^./, c => c.toUpperCase());
  const lunes = inicioRejilla();
  $('dias-semana').replaceChildren(...Array.from({length: 7}, (_, i) => {
    const d = new Date(lunes);
    d.setDate(d.getDate() + i);
    return el('span', {}, d.toLocaleDateString(idioma, {weekday: 'short'}));
  }));
  const casillas: HTMLElement[] = [];
  for (let i = 0; i < 42; i++) {
    const d = new Date(lunes);
    d.setDate(d.getDate() + i);
    const {eventos: suyos, recordatorios: rs} = deDia(d);
    const marcas = [
      // En la casilla cabe poco: el título, y la hora al pasar el ratón (y en
      // la lista del día).
      ...suyos.slice(0, 3).map(e => el(
          'span', {
            className: 'marca evento' + (e.todoElDia ? ' todo-dia' : ''),
            title: (e.todoElDia ? '' : horaDe(e.inicio) + ' ') + e.titulo,
          },
          e.titulo || '·')),
      ...rs.slice(0, Math.max(0, 3 - suyos.length)).map(r => el(
          'span', {
            className: 'marca recordatorio' + (r.hecho ? ' hecho' : ''),
            title: horaDe(r.cuando) + ' ' + (r.texto || dominio(r.url)),
          },
          '🔔 ' + (r.texto || dominio(r.url)))),
    ];
    const mas = suyos.length + rs.length - marcas.length;
    const casilla = el(
        'button', {
          className: 'casilla' + (d.getMonth() !== mesVisto.getMonth() ? ' fuera' : '') +
              (mismoDia(d, hoy()) ? ' hoy' : ''),
          onclick: () => {
            diaElegido = d;
            pintarCalendario();
          },
        },
        el('span', {className: 'numero'}, String(d.getDate())), ...marcas,
        mas > 0 ? el('span', {className: 'mas'}, `+${mas}`) : null);
    casilla.setAttribute(
        'aria-label',
        d.toLocaleDateString(idioma, {weekday: 'long', day: 'numeric', month: 'long'}) +
            (suyos.length + rs.length ? ` · ${suyos.length + rs.length}` : ''));
    if (mismoDia(d, diaElegido)) {
      casilla.setAttribute('aria-pressed', 'true');
    }
    casillas.push(casilla);
  }
  $('rejilla').replaceChildren(...casillas);
  pintarDia();
}

function pintarDia() {
  const titulo = diaElegido.toLocaleDateString(
      idioma, {weekday: 'long', day: 'numeric', month: 'long'});
  $('dia-elegido').textContent = titulo.replace(/^./, c => c.toUpperCase());
  const {eventos: suyos, recordatorios: rs} = deDia(diaElegido);
  const filas: HTMLElement[] = suyos.map(e => el(
      'div', {className: 'cita'},
      el('span', {className: 'hora'},
         e.todoElDia ? t('Todo el día', 'All day') :
                       `${horaDe(e.inicio)}–${horaDe(e.fin)}`),
      el('span', {className: 'crece'}, el('b', {}, e.titulo || t('Sin título', 'Untitled')),
         el('small', {}, [e.lugar, e.calendario].filter(Boolean).join(' · '))),
      e.enlace ? el('button', {
        className: 'primario',
        textContent: t('Unirse', 'Join'),
        onclick: () => navegador.abrirDireccion(e.enlace),
      }) : null));
  for (const r of rs) {
    const marca = el('input', {type: 'checkbox', checked: r.hecho});
    marca.setAttribute('aria-label', t('Hecho', 'Done'));
    marca.onchange = () => navegador.guardarRecordatorio({...r, hecho: marca.checked});
    const texto = r.texto || dominio(r.url);
    filas.push(el(
        'div', {className: 'cita recordatorio' + (r.hecho ? ' hecho' : '')},
        el('span', {className: 'hora'}, horaDe(r.cuando)),
        marca,
        el('span', {className: 'crece'},
           r.url ? el('a', {
             href: '#',
             textContent: texto,
             title: r.url,
             onclick: (ev: Event) => {
               ev.preventDefault();
               navegador.abrirDireccion(r.url);
             },
           }) : el('b', {}, texto),
           el('small', {}, r.url ? t('Pestaña que vuelve', 'Tab coming back') :
                                   t('Recordatorio', 'Reminder'))),
        el('button', {
          className: 'plano quitar',
          textContent: '×',
          title: t('Borrar', 'Delete'),
          onclick: () => navegador.borrarRecordatorio(r.id),
        })));
  }
  $('lista-dia').replaceChildren(...filas);
  $('dia-vacio').hidden = filas.length > 0;
}

async function anadirRecordatorio() {
  const texto = $<HTMLInputElement>('texto-recordatorio');
  const [h = 9, m = 0] = $<HTMLInputElement>('hora-recordatorio').value.split(':').map(Number);
  const cuando = new Date(diaElegido);
  cuando.setHours(h, m, 0, 0);
  if (!texto.value.trim()) {
    return;
  }
  await navegador.guardarRecordatorio(
      {id: '', texto: texto.value.trim(), cuando: cuando.getTime(), url: '', hecho: false});
  texto.value = '';
}

let enlaces: string[] = [];

async function cargarEnlaces() {
  enlaces = (await navegador.obtenerEnlacesCalendario()).enlaces;
  pintarEnlaces();
}

function pintarEnlaces() {
  $('lista-enlaces').replaceChildren(...enlaces.map(e => el(
      'div', {className: 'linea'},
      el('span', {className: 'crece corta', title: e}, dominio(e) + ' · ' +
         e.replace(/^https:\/\/[^/]+/, '').slice(0, 24) + '…'),
      el('button', {
        className: 'plano peligro',
        textContent: t('Quitar', 'Remove'),
        onclick: async () => {
          enlaces = (await navegador.ponerEnlacesCalendario(
                         enlaces.filter(x => x !== e))).enlaces;
          pintarEnlaces();
        },
      }))));
}

function enlazarCalendario() {
  const mover = (meses: number) => {
    mesVisto = new Date(mesVisto.getFullYear(), mesVisto.getMonth() + meses, 1);
    cargarCalendario();
  };
  $('mes-antes').onclick = () => mover(-1);
  $('mes-despues').onclick = () => mover(1);
  $('mes-hoy').onclick = () => {
    diaElegido = hoy();
    mesVisto = new Date(diaElegido.getFullYear(), diaElegido.getMonth(), 1);
    cargarCalendario();
  };
  $('nuevo-recordatorio').onsubmit = e => {
    e.preventDefault();
    anadirRecordatorio();
  };
  $('nuevo-enlace').onsubmit = async e => {
    e.preventDefault();
    const campo = $<HTMLInputElement>('texto-enlace');
    const antes = enlaces.length;
    enlaces = (await navegador.ponerEnlacesCalendario(
                   [...enlaces, campo.value])).enlaces;
    if (enlaces.length > antes) {
      campo.value = '';
      $('error-calendario').textContent = '';
    } else {
      $('error-calendario').textContent =
          t('Esa dirección no vale: tiene que empezar por https:// o webcal://.',
            'That address does not work: it must start with https:// or webcal://.');
    }
    pintarEnlaces();
  };
}

// --- Atajos de teclado ---

const CTRL = 1;
const MAYUS = 2;
const ALT = 4;
const esMac = navigator.platform.startsWith('Mac');

let atajos: Atajo[] = [];
// La acción a la que se le está poniendo atajo, o null.
let grabando: number|null = null;

const NOMBRES_TECLA: Record<number, [string, string]> = {
  8: ['Retroceso', 'Backspace'], 9: ['Tab', 'Tab'], 13: ['Intro', 'Enter'],
  32: ['Espacio', 'Space'], 33: ['RePág', 'PgUp'], 34: ['AvPág', 'PgDn'],
  35: ['Fin', 'End'], 36: ['Inicio', 'Home'], 37: ['←', '←'], 38: ['↑', '↑'],
  39: ['→', '→'], 40: ['↓', '↓'], 45: ['Insert', 'Insert'],
  46: ['Supr', 'Delete'], 186: ['`', ';'], 187: ['+', '='], 188: [',', ','],
  189: ['-', '-'], 190: ['.', '.'], 191: ['ç', '/'], 192: ['Ñ', '`'],
  219: ['\'', '['], 220: ['º', '\\'], 221: ['¡', ']'], 222: ['´', '\''],
};

function nombreTecla(tecla: number): string {
  if ((tecla >= 0x30 && tecla <= 0x39) || (tecla >= 0x41 && tecla <= 0x5A)) {
    return String.fromCharCode(tecla);
  }
  if (tecla >= 0x70 && tecla <= 0x87) {
    return `F${tecla - 0x6F}`;
  }
  if (tecla >= 0x60 && tecla <= 0x69) {
    return t(`${tecla - 0x60} (teclado numérico)`, `Numpad ${tecla - 0x60}`);
  }
  const nombre = NOMBRES_TECLA[tecla];
  return nombre ? t(...nombre) : t(`Tecla ${tecla}`, `Key ${tecla}`);
}

function textoAtajo(tecla: number, mods: number): string {
  const partes: string[] = [];
  if (mods & CTRL) {
    partes.push(esMac ? '⌘' : 'Ctrl');
  }
  if (mods & ALT) {
    partes.push(esMac ? '⌥' : 'Alt');
  }
  if (mods & MAYUS) {
    partes.push(t('Mayús', 'Shift'));
  }
  partes.push(nombreTecla(tecla));
  return partes.join(' + ');
}

function avisoAtajos(texto: string) {
  const aviso = $('aviso-atajos');
  aviso.textContent = texto;
  aviso.hidden = !texto;
}

async function cargarAtajos() {
  ({atajos} = await navegador.obtenerAtajos());
  pintarAtajos();
}

function pintarAtajos() {
  const buscado = sinTildes($<HTMLInputElement>('buscar-atajos').value.trim());
  const lista = $('lista-atajos');
  lista.replaceChildren();
  // Primero las que tienen atajo.
  const orden = [...atajos].sort((a, b) => Number(!a.tecla) - Number(!b.tecla));
  for (const atajo of orden) {
    const nombre = t(atajo.nombre, atajo.nombreEn);
    if (buscado && !sinTildes(nombre).includes(buscado)) {
      continue;
    }
    const enGrabacion = grabando === atajo.comando;
    const combinacion = enGrabacion ?
        el('span', {className: 'grabando'},
           t('Pulsa la combinación… (Esc para cancelar)',
             'Press the keys… (Esc to cancel)')) :
        atajo.tecla ? el('kbd', {}, textoAtajo(atajo.tecla, atajo.mods)) :
                      el('span', {className: 'sin-atajo'}, t('Sin atajo', 'None'));
    const cambiar = el('button', {
      className: 'plano',
      textContent: atajo.tecla ? t('Cambiar', 'Change') : t('Poner', 'Set'),
      onclick: () => {
        grabando = atajo.comando;
        avisoAtajos('');
        pintarAtajos();
      },
    });
    cambiar.setAttribute('aria-label', `${cambiar.textContent}: ${nombre}`);
    const fila = el('div', {className: 'atajo'}, el('span', {}, nombre),
                    combinacion, enGrabacion ? null : cambiar);
    if (atajo.tecla && !enGrabacion) {
      const quitar = el('button', {
        className: 'plano',
        textContent: t('Quitar', 'Remove'),
        onclick: async () => {
          navegador.quitarAtajo(atajo.comando);
          await cargarAtajos();
        },
      });
      quitar.setAttribute('aria-label', `${t('Quitar', 'Remove')}: ${nombre}`);
      fila.append(quitar);
    }
    lista.append(fila);
  }
}

document.addEventListener('keydown', async evento => {
  if (grabando === null) {
    return;
  }
  evento.preventDefault();
  evento.stopPropagation();
  if (['Control', 'Shift', 'Alt', 'Meta', 'AltGraph'].includes(evento.key)) {
    return;
  }
  const comando = grabando;
  if (evento.key === 'Escape') {
    grabando = null;
    pintarAtajos();
    return;
  }
  const mods = ((esMac ? evento.metaKey : evento.ctrlKey) ? CTRL : 0) |
      (evento.shiftKey ? MAYUS : 0) | (evento.altKey ? ALT : 0);
  const tecla = evento.keyCode;
  const otra = atajos.find(
      a => a.comando !== comando && a.tecla === tecla && a.mods === mods);
  const {bien} = await navegador.ponerAtajo(comando, tecla, mods);
  if (!bien) {
    avisoAtajos(t('Esa combinación no vale: hace falta Ctrl o Alt, o una tecla F.',
                  'That combination is not allowed: it needs Ctrl or Alt, or an F key.'));
    return;  // Sigue esperando otra.
  }
  grabando = null;
  const n = otra ? t(otra.nombre, otra.nombreEn) : '';
  avisoAtajos(otra ? t(`Se ha quitado de «${n}», que la tenía.`,
                       `Removed from “${n}”, which had it.`) :
                     '');
  await cargarAtajos();
}, true);

$('buscar-atajos').addEventListener('input', pintarAtajos);

// --- Recordar ---

let turnoRecordar = 0;

async function buscarRecuerdo() {
  const texto = $<HTMLInputElement>('texto-recordar').value.trim();
  if (!texto) {
    return;
  }
  const turno = ++turnoRecordar;
  const estado = $('estado-recordar');
  const lista = $('lista-recordar');
  lista.replaceChildren();
  estado.hidden = false;
  estado.textContent = t('Buscando en tu historial…', 'Searching your history…');
  $<HTMLButtonElement>('boton-recordar').disabled = true;
  const {aviso, paginas} = await navegador.recordar(texto);
  if (turno !== turnoRecordar) {
    return;
  }
  $<HTMLButtonElement>('boton-recordar').disabled = false;
  estado.hidden = paginas.length > 0;
  estado.textContent = aviso;
  for (const p of paginas) {
    lista.append(el(
        'div', {className: 'archivada'},
        el('button', {
             className: 'abrir',
             title: p.url,
             onclick: () => navegador.abrirDireccion(p.url),
           },
           el('span', {className: 'corta'}, p.titulo || p.url),
           el('small', {className: 'corta'}, dominio(p.url))),
        el('small', {},
           p.dias === 0 ? t('hoy', 'today') :
               p.dias === 1 ? t('ayer', 'yesterday') :
                              t(`hace ${p.dias} días`, `${p.dias} days ago`))));
  }
}

$('form-recordar').addEventListener('submit', e => {
  e.preventDefault();
  buscarRecuerdo();
});

// --- Escudos ---

const numero = (n: number) => n.toLocaleString(idioma);

async function cargarEscudos() {
  const {dias} = await navegador.obtenerEscudos();
  const semana: DiaEscudos[] = dias.slice(-7);
  const suma = (lista: DiaEscudos[], c: 'bloqueos'|'cookies'|'peligrosas') =>
      lista.reduce((s, d) => s + d[c], 0);
  $('cifra-bloqueos').textContent = numero(suma(semana, 'bloqueos'));
  $('cifra-cookies').textContent = numero(suma(semana, 'cookies'));
  $('cifra-peligrosas').textContent = numero(suma(semana, 'peligrosas'));

  const barras = $('barras-escudos');
  barras.replaceChildren();
  const maximo = Math.max(1, ...semana.map(d => d.bloqueos));
  const diaCorto = new Intl.DateTimeFormat(idioma, {weekday: 'short'});
  const resumen: string[] = [];
  semana.forEach((d, i) => {
    const [a, m, dd] = d.dia.split('-').map(Number);
    const nombre = i === semana.length - 1 ? t('hoy', 'today') :
                                             diaCorto.format(new Date(a!, m! - 1, dd));
    const barra = el('div', {className: 'barra'});
    barra.style.setProperty('--alto', `${Math.round(100 * d.bloqueos / maximo)}%`);
    barra.title = `${nombre}: ${numero(d.bloqueos)}`;
    if (i === semana.length - 1) {
      barra.classList.add('hoy');
    }
    barras.append(el('div', {className: 'columna'}, barra,
                     el('small', {textContent: nombre})));
    resumen.push(`${nombre} ${numero(d.bloqueos)}`);
  });
  barras.setAttribute('aria-label',
      t('Bloqueos por día: ', 'Blocked per day: ') + resumen.join(', '));
  $('mes-escudos').textContent = t(
      `En los últimos 30 días: ${numero(suma(dias, 'bloqueos'))} bloqueos y ` +
          `${numero(suma(dias, 'cookies'))} avisos de cookies rechazados.`,
      `In the last 30 days: ${numero(suma(dias, 'bloqueos'))} blocked and ` +
          `${numero(suma(dias, 'cookies'))} cookie notices rejected.`);
}

function enlazar(id: string, clave: 'ventanaPequena'|'botonAsistente'|'rechazarCookies') {
  const interruptor = $<HTMLInputElement>(id);
  interruptor.checked = ajustes[clave];
  interruptor.onchange = () => {
    ajustes[clave] = interruptor.checked;
    navegador.ponerAjustes(ajustes);
  };
}

async function empezar() {
  traducir();
  avisos.cambioArchivo.addListener(cargarArchivo);
  avisos.cambioNotas.addListener(cargarNotas);
  avisos.cambioCalendario.addListener(() => {
    if (location.hash.startsWith('#calendario')) {
      cargarCalendario();
    }
  });
  addEventListener('hashchange', irASeccion);
  irASeccion();
  cargarArchivo();
  cargarNotas();

  $('buscar-archivo').oninput = pintarArchivo;
  $('vaciar-archivo').onclick = async () => {
    if (await confirmar(
            t('¿Olvidar todas las pestañas archivadas?',
              'Forget all archived tabs?'),
            t('Vaciar', 'Empty'))) {
      navegador.vaciarArchivo();
    }
  };

  $('buscar-notas').oninput = pintarNotas;
  $('nueva-nota').onclick = async () => {
    await abrirNota(notaNueva());
    $('titulo-nota').focus();
  };
  $('titulo-nota').oninput = alEscribir;
  $('titulo-nota').onkeydown = e => {
    if (e.key === 'Enter' || e.key === 'ArrowDown') {
      e.preventDefault();
      editables()[0] && ponerCursor(editables()[0]!, 0);
    }
  };
  enlazarEditor();
  enlazarCalendario();
  $('borrar-nota').onclick = borrarNota;
  $('exportar-nota').onclick = exportarNota;
  $('origen-nota').onclick = e => {
    e.preventDefault();
    navegador.abrirDireccion(abierta.url);
  };
  addEventListener('pagehide', () => guardarYa());
  addEventListener('focus', () => {
    if (location.hash === '#espacios') {
      cargarEspacios();
    } else if (location.hash === '#escudos') {
      cargarEscudos();
    }
  });
  document.addEventListener('visibilitychange', () => {
    if (document.hidden) {
      guardarYa();
    } else if (location.hash === '#espacios') {
      cargarEspacios();
    }
  });

  $('nueva-regla').onsubmit = e => {
    e.preventDefault();
    anadirRegla();
  };

  const dialogo = $<HTMLDialogElement>('confirmar');
  $('confirmar-no').onclick = () => dialogo.close('no');
  $('confirmar-si').onclick = () => dialogo.close('si');

  ajustes = (await navegador.obtenerAjustes()).ajustes;
  const horas = $<HTMLSelectElement>('horas');
  horas.value = String(ajustes.horasArchivo);
  horas.onchange = () => {
    ajustes.horasArchivo = Number(horas.value);
    navegador.ponerAjustes(ajustes);
  };
  enlazar('ventana-pequena', 'ventanaPequena');
  enlazar('boton-asistente', 'botonAsistente');
  enlazar('rechazar-cookies', 'rechazarCookies');
  enlazarSincro();
}

empezar();
