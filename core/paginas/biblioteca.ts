// Biblioteca de Rumba: un vistazo a todo, pestañas archivadas, descargas, notas,
// calendario, recordar y los ajustes de espacios, enlaces, escudos,
// sincronización y atajos. Habla con core/biblioteca/biblioteca_ui.cc.

import {AccionCopias, AccionDescarga, browserProxyFactory, EstadoDescarga} from './biblioteca.mojom-webui.js';
import type {Ajustes, Archivada, Atajo, Colores, Descarga, DiaEscudos, DispositivoSincro, Espacio, EventoCalendario, Nota, RecordatorioCal, Regla, Sincro} from './biblioteca.mojom-webui.js';
import {$, confirmar, dominio, el, esMac, idiomaPagina, sinTildes, t, traducir} from './comun.js';

const {handler: navegador, callbackRouter: avisos} =
    browserProxyFactory.getInstance();

// Una dirección de esta página, para los iconos y las fichas.
const NS_SVG = 'http://www.w3.org/2000/svg';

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

// Una web en una lista: su icono, el título y de dónde es.
function filaWeb(
    titulo: string, url: string, detalle: string, hora: string,
    alAbrir: () => void, alQuitar?: () => void): HTMLElement {
  const icono = el('img', {alt: '', loading: 'lazy'});
  icono.src = 'chrome://favicon2/?size=16&scaleFactor=2x' +
      `&allowGoogleServerFallback=0&pageUrl=${encodeURIComponent(url)}`;
  const quitar = t('Quitar de la lista', 'Remove from the list');
  return el(
      'div', {className: 'web'},
      el('button', {className: 'abrir', title: url, onclick: alAbrir},
         el('span', {className: 'icono-web'}, icono),
         el('span', {className: 'crece'},
            el('b', {className: 'corta'}, titulo || url),
            el('small', {className: 'corta'},
               [dominio(url), detalle].filter(Boolean).join(' · '))),
         !!hora && el('time', {}, hora)),
      alQuitar && el('button', {
        className: 'quitar',
        title: quitar,
        ariaLabel: quitar,
        onclick: alQuitar,
      }, '✕'));
}

function filaArchivada(a: Archivada, conHora = true): HTMLElement {
  return filaWeb(
      a.titulo, a.url, a.espacio, conHora ? horaDe(a.fecha) : '',
      () => navegador.recuperar(a.id, a.url, a.espacio),
      conHora ? () => navegador.quitarArchivadas([a.id]) : undefined);
}

// Los espacios con pestañas archivadas, para enseñar solo las de uno.
let espacioArchivo: string|null = null;

function pintarFiltro() {
  const nombres = [...new Set(archivadas.map(a => a.espacio))].filter(Boolean);
  if (espacioArchivo !== null && !nombres.includes(espacioArchivo)) {
    espacioArchivo = null;
  }
  const ficha = (nombre: string|null, texto: string) => {
    const color = espacios.find(e => e.nombre === nombre)?.color;
    const punto = el('span', {className: 'punto'});
    if (color) {
      punto.style.background = color;
    }
    const boton = el('button', {
      className: 'ficha',
      onclick: () => {
        espacioArchivo = nombre;
        pintarArchivo();
      },
    }, !!color && punto, texto);
    boton.setAttribute('aria-pressed', String(espacioArchivo === nombre));
    return boton;
  };
  $('filtro-espacios').replaceChildren(...(nombres.length < 2 ? [] : [
    ficha(null, t('Todas', 'All')),
    ...nombres.map(n => ficha(n, n)),
  ]));
}

function pintarArchivo() {
  pintarFiltro();
  const lista = archivadas.filter(
      a => espacioArchivo === null || a.espacio === espacioArchivo);
  const sitio = $('lista-archivo');
  sitio.replaceChildren();
  let ultimo = '';
  let columnas: HTMLElement|null = null;
  for (const a of lista.slice(0, cuantas)) {
    const suyo = dia(a.fecha);
    if (suyo !== ultimo || !columnas) {
      ultimo = suyo;
      columnas = el('div', {className: 'lista'});
      sitio.append(el('h3', {}, suyo), columnas);
    }
    columnas.append(filaArchivada(a));
  }
  if (lista.length > cuantas) {
    sitio.append(el('button', {
      className: 'ver-mas',
      onclick: () => {
        cuantas += 200;
        pintarArchivo();
      },
    }, t('Ver más', 'Show more')));
  }
  $('cuantas-archivadas').textContent = archivadas.length === 0 ? '' :
      archivadas.length === 1 ? t('1 pestaña', '1 tab') :
      t(`${archivadas.length} pestañas`, `${archivadas.length} tabs`);
  $('archivo-vacio').hidden = lista.length > 0;
  $('archivo-vacio').textContent =
      t('Aquí quedarán las pestañas que se archiven.',
        'Archived tabs will show up here.');
  $('vaciar-archivo').hidden = archivadas.length === 0;
}

async function cargarArchivo() {
  archivadas = (await navegador.obtenerArchivo()).archivadas;
  pintarArchivo();
  pintarInicioArchivo();
  pintarResultados();
}

// --- Descargas ---

let descargas: Descarga[] = [];
// El histórico se va pintando según se baja.
const TANDA_DESCARGAS = 60;
let cuantasDescargas = TANDA_DESCARGAS;

type TipoArchivo = 'imagen'|'video'|'audio'|'documento'|'comprimido'|
    'programa'|'otro';

const EXTENSIONES: Array<[TipoArchivo, string]> = [
  ['imagen', 'jpg jpeg png gif webp avif svg heic heif bmp tif tiff ico psd'],
  ['video', 'mp4 mkv mov avi webm wmv m4v mpg mpeg'],
  ['audio', 'mp3 m4a wav flac ogg opus aac wma'],
  [
    'documento',
    'pdf doc docx odt rtf txt md xls xlsx ods csv ppt pptx odp epub html htm ' +
        'json xml',
  ],
  ['comprimido', 'zip rar 7z tar gz bz2 xz tgz iso'],
  ['programa', 'exe msi msix appx dmg pkg deb rpm apk jar bat ps1 sh crx'],
];

let tipoDescargas: TipoArchivo|null = null;

function extension(nombre: string): string {
  const punto = nombre.lastIndexOf('.');
  return punto > 0 ? nombre.slice(punto + 1).toLowerCase() : '';
}

function tipoDe(nombre: string): TipoArchivo {
  const suya = extension(nombre);
  return EXTENSIONES.find(([, lista]) => lista.split(' ').includes(suya))?.[0] ??
      'otro';
}

function nombreTipo(tipo: TipoArchivo): string {
  return {
    imagen: t('Imágenes', 'Images'),
    video: t('Vídeos', 'Videos'),
    audio: t('Audio', 'Audio'),
    documento: t('Documentos', 'Documents'),
    comprimido: t('Comprimidos', 'Archives'),
    programa: t('Programas', 'Programs'),
    otro: t('Otros', 'Other'),
  }[tipo];
}

function pesa(bytes: number): string {
  const unidades = ['B', 'KB', 'MB', 'GB', 'TB'];
  let i = 0;
  while (bytes >= 1000 && i < unidades.length - 1) {
    bytes /= 1024;
    i++;
  }
  return `${bytes.toLocaleString(idioma, {
    maximumFractionDigits: bytes < 10 && i > 0 ? 1 : 0,
  })} ${unidades[i]}`;
}

function faltan(segundos: number): string {
  if (segundos < 60) {
    return t(`quedan ${Math.ceil(segundos)} s`,
             `${Math.ceil(segundos)} s left`);
  }
  const minutos = Math.round(segundos / 60);
  return minutos < 90 ?
      t(`quedan ${minutos} min`, `${minutos} min left`) :
      t(`quedan ${Math.round(minutos / 60)} h`,
        `${Math.round(minutos / 60)} h left`);
}

function enMarcha(d: Descarga): boolean {
  return d.estado === EstadoDescarga.kEnCurso ||
      d.estado === EstadoDescarga.kPausada;
}

function detalleDescarga(d: Descarga): string {
  const sitio = d.url ? dominio(d.url) : '';
  const tamano = d.total > 0 ? pesa(d.total) : '';
  const van = d.total > 0 ?
      t(`${pesa(d.recibido)} de ${pesa(d.total)}`,
        `${pesa(d.recibido)} of ${pesa(d.total)}`) :
      pesa(d.recibido);
  const partes: string[] = {
    [EstadoDescarga.kEnCurso]: [van, d.falta > 0 ? faltan(d.falta) : ''],
    [EstadoDescarga.kPausada]: [t('En pausa', 'Paused'), van],
    [EstadoDescarga.kCompleta]:
        [d.borrado ? t('Ya no está en su carpeta', 'No longer in its folder') :
                     '',
         tamano],
    [EstadoDescarga.kCancelada]: [t('Cancelada', 'Canceled')],
    [EstadoDescarga.kCortada]: [t('Se cortó', 'Interrupted'), van],
    [EstadoDescarga.kRetenida]:
        [t('Retenida por seguridad', 'Held for safety')],
  }[d.estado];
  return [...partes, sitio].filter(Boolean).join(' · ');
}

// `corta`, en los resultados del buscador: sin botones y con el día.
function filaDescarga(d: Descarga, corta = false): HTMLElement {
  const hacer = (accion: AccionDescarga) => () =>
      navegador.hacerDescarga(d.id, accion);
  const completa = d.estado === EstadoDescarga.kCompleta;
  const retenida = d.estado === EstadoDescarga.kRetenida;
  const boton =
      (texto: string, alPulsar: () => void) =>
          el('button', {className: 'hacer', onclick: alPulsar}, texto);
  const botones: HTMLElement[] = [];
  if (corta) {
    // Nada: se abre pulsando.
  } else if (completa && !d.borrado) {
    botones.push(boton(
        t('Ver en su carpeta', 'Show in folder'),
        hacer(AccionDescarga.kMostrar)));
  } else if (d.estado === EstadoDescarga.kEnCurso) {
    botones.push(
        boton(t('Pausar', 'Pause'), hacer(AccionDescarga.kPausar)),
        boton(t('Cancelar', 'Cancel'), hacer(AccionDescarga.kCancelar)));
  } else if (d.estado === EstadoDescarga.kPausada) {
    botones.push(
        boton(t('Seguir', 'Resume'), hacer(AccionDescarga.kSeguir)),
        boton(t('Cancelar', 'Cancel'), hacer(AccionDescarga.kCancelar)));
  } else if (retenida) {
    botones.push(boton(
        t('Revisar', 'Review'), () => navegador.revisarDescargas()));
  } else {
    botones.push(boton(
        d.puedeSeguir ? t('Seguir', 'Resume') :
                        t('Volver a bajar', 'Download again'),
        hacer(AccionDescarga.kReintentar)));
  }
  const quitar = t('Quitar de la lista', 'Remove from the list');
  const letras = extension(d.nombre).slice(0, 4);
  const abrir = el(
      'button', {
        className: 'abrir',
        title: d.nombre,
        disabled: !completa || d.borrado,
        onclick: hacer(AccionDescarga.kAbrir),
      },
      el('span', {className: `icono-web tipo ${tipoDe(d.nombre)}`},
         letras || '·'),
      el('span', {className: 'crece'},
         el('b', {className: 'corta'}, d.nombre),
         el('small', {className: 'corta'}, detalleDescarga(d))));
  const fila = el(
      'div', {className: 'web descarga'}, abrir, ...botones,
      el('time', {}, corta ? fechaCorta(d.fecha) : horaDe(d.fecha)),
      // Sin nada que quitar todavía, guarda el sitio: las horas, en columna.
      !corta && el('button', {
        className: 'quitar',
        disabled: enMarcha(d) || retenida,
        title: quitar,
        ariaLabel: quitar,
        onclick: hacer(AccionDescarga.kQuitar),
      }, '✕'));
  fila.classList.toggle('apagada', d.borrado || (!completa && !enMarcha(d)));
  fila.classList.toggle('retenida', retenida);
  if (enMarcha(d)) {
    const avance = el('progress', {max: 1});
    if (d.total > 0) {
      avance.value = d.recibido / d.total;
    }
    avance.setAttribute('aria-label', d.nombre);
    fila.append(avance);
  }
  return fila;
}

function pintarFiltroDescargas() {
  const tipos = EXTENSIONES.map(([tipo]) => tipo)
                    .concat('otro')
                    .filter(tipo => descargas.some(
                                d => tipoDe(d.nombre) === tipo));
  if (tipoDescargas && !tipos.includes(tipoDescargas)) {
    tipoDescargas = null;
  }
  const ficha = (tipo: TipoArchivo|null, texto: string) => {
    const boton = el('button', {
      className: 'ficha',
      onclick: () => {
        tipoDescargas = tipo;
        cuantasDescargas = TANDA_DESCARGAS;
        pintarDescargas();
      },
    }, texto);
    boton.setAttribute('aria-pressed', String(tipoDescargas === tipo));
    return boton;
  };
  $('filtro-descargas').replaceChildren(...(tipos.length < 2 ? [] : [
    ficha(null, t('Todas', 'All')),
    ...tipos.map(tipo => ficha(tipo, nombreTipo(tipo))),
  ]));
}

// Al bajar hasta aquí se pinta otra tanda del histórico.
const finDescargas = new IntersectionObserver(vistos => {
  if (vistos.some(v => v.isIntersecting)) {
    cuantasDescargas += TANDA_DESCARGAS;
    pintarDescargas();
  }
}, {rootMargin: '600px'});

function pintarDescargas() {
  // Con el foco en una fila no se pierde al repintar por un avance.
  const activo = document.activeElement?.closest<HTMLElement>('[data-id]');
  const botones = activo ? [...activo.querySelectorAll('button')] : [];
  const cual = botones.indexOf(document.activeElement as HTMLButtonElement);

  pintarFiltroDescargas();
  const lista = descargas.filter(
      d => !tipoDescargas || tipoDe(d.nombre) === tipoDescargas);
  const sitio = $('lista-descargas');
  const nuevo: HTMLElement[] = [];
  const grupo = (titulo: string, suyas: Descarga[]) => {
    if (suyas.length) {
      nuevo.push(
          el('h3', {}, titulo),
          el('div', {className: 'lista'}, ...suyas.map(d => {
            const fila = filaDescarga(d);
            fila.dataset['id'] = d.id;
            return fila;
          })));
    }
  };
  grupo(t('Bajando ahora', 'Downloading now'), lista.filter(enMarcha));
  const acabadas = lista.filter(d => !enMarcha(d));
  const porDias = new Map<string, Descarga[]>();
  for (const d of acabadas.slice(0, cuantasDescargas)) {
    const suyo = dia(d.fecha);
    porDias.set(suyo, [...(porDias.get(suyo) ?? []), d]);
  }
  porDias.forEach((suyas, titulo) => grupo(titulo, suyas));

  finDescargas.disconnect();
  if (acabadas.length > cuantasDescargas) {
    const fin = el('div', {className: 'fin-lista'});
    nuevo.push(fin);
    finDescargas.observe(fin);
  }
  sitio.replaceChildren(...nuevo);
  if (activo && cual >= 0) {
    sitio.querySelector(`[data-id="${activo.dataset['id']}"]`)
        ?.querySelectorAll('button')[cual]
        ?.focus({preventScroll: true});
  }

  $('cuantas-descargas').textContent = descargas.length === 0 ? '' :
      descargas.length === 1 ? t('1 archivo', '1 file') :
      t(`${descargas.length} archivos`, `${descargas.length} files`);
  $('descargas-vacio').hidden = lista.length > 0;
  $('descargas-vacio').textContent =
      t('Aquí quedará lo que descargues.', 'Your downloads will show up here.');
  $('vaciar-descargas').hidden = acabadas.length === 0;
}

async function cargarDescargas() {
  descargas = (await navegador.obtenerDescargas()).descargas;
  if (seccionActual() === 'descargas') {
    pintarDescargas();
  }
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

// La primera línea con texto, sin las marcas de Markdown.
function primeraLinea(texto: string): string {
  return (texto.trim().split('\n')[0] ?? '')
      .replace(/^\s*[-*+] \[[ xX]\]\s*/, '')
      .replace(/^[#>*\-\s]+/, '');
}

function nombreNota(n: Nota): string {
  return n.titulo || primeraLinea(n.texto) || t('Sin título', 'Untitled');
}

function fechaCorta(fecha: number): string {
  return new Date(fecha).toLocaleDateString(
      idioma, {day: 'numeric', month: 'short'});
}

function pintarNotas() {
  $('lista-notas').replaceChildren(...notas.map(n => {
    const primera = primeraLinea(n.texto);
    const boton = el(
        'button', {className: 'nota', onclick: () => abrirNota(n)},
        el('b', {className: 'corta'}, nombreNota(n)),
        el('small', {className: 'corta'},
           fechaCorta(n.fecha) + (n.titulo && primera ? ` · ${primera}` : '')));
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
  pintarInicioNotas();
  pintarResultados();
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
  pintarFiltro();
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
      return t('Sin conexión con el servidor: tus dispositivos no se están sincronizando. Se vuelve a intentar sola.',
               "Can't reach the server: your devices aren't syncing. It will try again by itself.");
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
  pintarInicioDispositivos(sincro);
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

// Verde si está encendido y conectado.
function puntoDispositivo(d: DispositivoSincro): HTMLElement {
  return el('span', {
    className: 'punto ' + (d.este || d.conectado ? 'vivo' : 'lejos'),
  });
}

function estadoDispositivo(d: DispositivoSincro): string {
  return d.este   ? t('Este dispositivo', 'This device') :
      d.conectado ? t('Conectado ahora', 'Connected now') :
                    haceCuanto(d.visto);
}

function pintarDispositivos(s: Sincro) {
  const lista = $('lista-dispositivos');
  lista.replaceChildren();
  for (const d of s.dispositivos) {
    const icono = puntoDispositivo(d);
    const nombre = el('b', {}, d.nombre);
    const texto = el(
        'span', {className: 'dispositivo-texto crece'}, nombre,
        el('small', {},
           [d.sistema, estadoDispositivo(d)].filter(Boolean).join(' · ')));
    const fila = el('div', {className: 'linea'}, icono, texto);
    if (d.este) {
      const renombrar = el('button', {className: 'plano'},
                           t('Cambiar el nombre', 'Rename'));
      renombrar.onclick = () => {
        const campo =
            el('input', {className: 'campo', value: d.nombre, maxLength: 60});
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

let volverACopiar = 0;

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
  $('copiar-codigo').onclick = async () => {
    if (!sincro) {
      return;
    }
    const boton = $('copiar-codigo');
    let copiado = true;
    try {
      await navigator.clipboard.writeText(sincro.codigo);
    } catch {
      copiado = false;
    }
    boton.textContent = copiado ? t('Copiado', 'Copied') :
                                  t('No se ha podido copiar.', "Couldn't copy.");
    boton.classList.toggle('hecho', copiado);
    clearTimeout(volverACopiar);
    volverACopiar = setTimeout(() => {
      boton.textContent = t('Copiar', 'Copy');
      boton.classList.remove('hecho');
    }, 2000);
  };
  $('ver-registro').onclick = () => navegador.mostrarRegistroSincro();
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
    ['inicio', 'archivo', 'descargas', 'notas', 'calendario', 'recordar', 'ajustes',
     'captura'];
// Las que son una tarjeta de Ajustes, con su dirección de siempre.
const TARJETAS = ['escudos', 'espacios', 'sincro', 'copias', 'atajos'];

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
  const actual = SECCIONES.includes(pedida) ? pedida :
      TARJETAS.includes(pedida)            ? 'ajustes' :
                                             'inicio';
  $<HTMLInputElement>('buscar-todo').value = '';
  $('resultados').hidden = true;
  document.querySelector('main')!.scrollTop = 0;
  for (const s of SECCIONES) {
    $(`seccion-${s}`).hidden = s !== actual;
    // La captura no sale en el menú.
    const enlace = document.querySelector(`nav a[data-seccion="${s}"]`);
    if (s === actual) {
      enlace?.setAttribute('aria-current', 'page');
      document.title = s === 'inicio' ? t('Biblioteca', 'Library') :
          enlace?.textContent || t('Captura', 'Capture');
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
  } else if (actual === 'descargas') {
    cuantasDescargas = TANDA_DESCARGAS;
    cargarDescargas();
  } else if (actual === 'inicio') {
    cargarInicio();
  } else if (actual === 'ajustes') {
    // «#sincro» y las demás: Ajustes, con su tarjeta señalada.
    for (const tarjeta of TARJETAS) {
      $(`tarjeta-${tarjeta}`).classList.toggle('pedida', tarjeta === pedida);
    }
    cargarAjustes().then(() => {
      if (pedida !== 'ajustes') {
        $(`tarjeta-${pedida}`).scrollIntoView({block: 'nearest'});
      }
    });
  } else if (actual === 'captura') {
    cargarCaptura();
  } else if (actual === 'calendario') {
    cargarCalendario();
    cargarEnlaces();
  }
}

// Lo de la página que cambia fuera de ella.
async function cargarAjustes() {
  await Promise.all([cargarAtajos(), cargarEspacios(), cargarEscudos()]);
}

// --- Buscador de arriba: archivo, notas y acciones, sin salir de aquí ---

function pintarResultados() {
  const texto = $<HTMLInputElement>('buscar-todo').value.trim();
  const sitio = $('resultados');
  if (!texto) {
    if (!sitio.hidden) {
      sitio.hidden = true;
      $(`seccion-${seccionActual()}`).hidden = false;
    }
    return;
  }
  const buscado = sinTildes(texto);
  const tiene = (...donde: string[]) =>
      donde.some(d => sinTildes(d).includes(buscado));
  const grupo = (titulo: string, filas: HTMLElement[]) => filas.length ?
      [el('h3', {}, titulo), el('div', {className: 'lista'}, ...filas)] :
      [];
  const halladas = notas.filter(n => tiene(n.titulo, n.texto, dominio(n.url)));
  const enNotas = halladas.slice(0, 12).map(n => {
    const linea = n.texto.split('\n').find(l => tiene(l)) ?? n.texto;
    const icono = document.createElementNS(NS_SVG, 'svg');
    icono.classList.add('icono');
    const uso = document.createElementNS(NS_SVG, 'use');
    uso.setAttribute('href', '#i-notas');
    icono.append(uso);
    return el(
        'div', {className: 'web'},
        el('button', {
             className: 'abrir',
             onclick: () => {
               location.hash = `#notas/${n.id}`;
             },
           },
           el('span', {className: 'icono-web'}, icono),
           el('span', {className: 'crece'},
              el('b', {className: 'corta'}, nombreNota(n)),
              el('small', {className: 'corta'}, primeraLinea(linea))),
           el('time', {}, fechaCorta(n.fecha))));
  });
  const enArchivo =
      archivadas.filter(a => tiene(a.titulo, a.url, a.espacio))
          .slice(0, 60)
          .map(a => filaWeb(
                   a.titulo, a.url, a.espacio, fechaCorta(a.fecha),
                   () => navegador.recuperar(a.id, a.url, a.espacio)));
  const enDescargas = descargas.filter(d => tiene(d.nombre, dominio(d.url)))
                          .slice(0, 30)
                          .map(d => filaDescarga(d, /*corta=*/ true));
  const recordar = el('button', {
    className: 'primario ver-mas',
    onclick: () => {
      location.hash = `#recordar/${encodeURIComponent(texto)}`;
    },
  }, t('Buscarlo también en el historial, con la IA',
       'Look for it in your history too, with AI'));
  for (const s of SECCIONES) {
    $(`seccion-${s}`).hidden = true;
  }
  sitio.hidden = false;
  sitio.replaceChildren(
      ...grupo(t('Notas', 'Notes'), enNotas),
      ...grupo(t('Pestañas archivadas', 'Archived tabs'), enArchivo),
      ...grupo(t('Descargas', 'Downloads'), enDescargas),
      ...(enNotas.length + enArchivo.length + enDescargas.length ? [] : [
        el('p', {className: 'vacio'}, t('Nada con ese texto.', 'Nothing matches.')),
      ]),
      recordar);
}

function seccionActual(): string {
  const enlace =
      document.querySelector<HTMLElement>('nav a[aria-current]');
  return enlace?.dataset['seccion'] ?? 'captura';
}

// --- Inicio ---

function mayuscula(texto: string): string {
  return texto.charAt(0).toUpperCase() + texto.slice(1);
}

async function cargarInicio() {
  $('fecha-hoy').textContent = mayuscula(new Date().toLocaleDateString(
      idioma, {weekday: 'long', day: 'numeric', month: 'long'}));
  pintarInicioNotas();
  pintarInicioArchivo();
  cargarEscudos();
  const dia1 = new Date();
  const desde = new Date(dia1.getFullYear(), dia1.getMonth(), 1);
  const hasta = new Date(dia1.getFullYear(), dia1.getMonth() + 2, 1);
  const r = await navegador.obtenerCalendario(desde.getTime(), hasta.getTime());
  pintarInicioCitas(r.eventos, r.recordatorios);
}

function pintarInicioCitas(
    todos: EventoCalendario[], avisosDia: RecordatorioCal[]) {
  const inicio = hoy().getTime();
  const manana = new Date(hoy());
  manana.setDate(manana.getDate() + 1);
  const deHoy = enRango(todos, avisosDia, inicio, manana.getTime());
  const luego = [
    ...todos.filter(e => e.inicio >= manana.getTime())
        .map(e => ({cuando: e.inicio, fila: () => filaEvento(e, true)})),
    ...avisosDia.filter(r => r.cuando >= manana.getTime() && !r.hecho)
        .map(r => ({cuando: r.cuando, fila: () => filaRecordatorio(r, true)})),
  ].sort((a, b) => a.cuando - b.cuando).slice(0, 4);
  const filas: HTMLElement[] = [
    ...deHoy.eventos.map(e => filaEvento(e)),
    ...deHoy.recordatorios.map(r => filaRecordatorio(r)),
  ];
  $('inicio-citas').replaceChildren(
      ...(filas.length ? filas : [
        el('small', {}, t('Nada para hoy.', 'Nothing for today.')),
      ]),
      ...(luego.length ? [
        el('h3', {}, t('Más adelante', 'Coming up')),
        ...luego.map(l => l.fila()),
      ] : []));

  // El mes, para ver de un vistazo qué días tienen algo.
  const primero = new Date(hoy().getFullYear(), hoy().getMonth(), 1);
  const dias = new Date(
      primero.getFullYear(), primero.getMonth() + 1, 0).getDate();
  const piezas: HTMLElement[] = [];
  for (let i = 0; i < 7; i++) {
    // El 1 de enero de 2024 fue lunes.
    piezas.push(el('span', {}, new Date(2024, 0, 1 + i).toLocaleDateString(
        idioma, {weekday: 'narrow'})));
  }
  for (let i = 0; i < (primero.getDay() + 6) % 7; i++) {
    piezas.push(el('span'));
  }
  for (let n = 1; n <= dias; n++) {
    const d = new Date(primero.getFullYear(), primero.getMonth(), n);
    const fin = new Date(primero.getFullYear(), primero.getMonth(), n + 1);
    const suyo = enRango(todos, avisosDia, d.getTime(), fin.getTime());
    const cuantos = suyo.eventos.length + suyo.recordatorios.length;
    const boton = el('button', {
      onclick: () => {
        diaElegido = d;
        mesVisto = primero;
        location.hash = '#calendario';
      },
    }, String(n));
    boton.classList.toggle('con-algo', cuantos > 0);
    boton.classList.toggle('hoy-mini', mismoDia(d, hoy()));
    boton.setAttribute('aria-label', d.toLocaleDateString(
        idioma, {day: 'numeric', month: 'long'}) + (cuantos ? ` · ${cuantos}` : ''));
    piezas.push(boton);
  }
  $('inicio-mes').replaceChildren(...piezas);
}

// La captura de una nota, en pequeño. Se guarda para no volver a pedirla.
const miniaturas = new Map<string, Promise<string>>();

function miniatura(id: string): HTMLElement {
  if (!miniaturas.has(id)) {
    miniaturas.set(id, navegador.obtenerImagen(id).then(r => r.png));
  }
  const imagen = el('img', {alt: ''});
  miniaturas.get(id)!.then(png => {
    if (png) {
      imagen.src = `data:image/png;base64,${png}`;
    } else {
      imagen.remove();
    }
  });
  return imagen;
}

function pintarInicioNotas() {
  // En una ventana alta, dos filas.
  const huecos = innerHeight >= 900 && notas.length >= 5 ? 6 : 3;
  const ultimas: HTMLElement[] = notas.slice(0, huecos).map(n => {
    const texto = n.texto.replace(/^\s*[-*+] \[ \] ?/gm, '☐ ')
                      .replace(/^\s*[-*+] \[[xX]\] ?/gm, '☑ ')
                      .slice(0, 400);
    return el(
        'button', {
          className: 'notita',
          onclick: () => {
            location.hash = `#notas/${n.id}`;
          },
        },
        el('b', {className: 'corta'}, nombreNota(n)),
        !!n.imagen && miniatura(n.imagen), el('p', {}, texto),
        el('small', {}, fechaCorta(n.fecha)));
  });
  if (ultimas.length < huecos) {
    ultimas.push(el('button', {
      className: 'notita nueva',
      onclick: async () => {
        location.hash = '#notas';
        await abrirNota(notaNueva());
        $('titulo-nota').focus();
      },
    }, t('Nota nueva', 'New note')));
  }
  $('inicio-notas').replaceChildren(...ultimas);
}

// Las que quepan enteras en la tarjeta.
function pintarInicioArchivo() {
  const lista = $('inicio-archivo');
  if ($('seccion-inicio').hidden) {
    return;
  }
  const columnas = getComputedStyle(lista).gridTemplateColumns.split(' ').length;
  const pocas = archivadas.length <= columnas * 3;
  lista.parentElement!.classList.toggle('pocas', pocas);
  // En una ventana estrecha la página crece hacia abajo.
  const filas = pocas || innerWidth <= 1080 ?
      4 :
      Math.max(1, Math.floor((lista.clientHeight + 2) / 52));
  lista.replaceChildren(
      ...archivadas.slice(0, columnas * filas).map(a => filaArchivada(a, false)));
  if (!archivadas.length) {
    lista.append(el('small', {className: 'abrir'},
                    t('Aquí quedarán las pestañas que se archiven.',
                      'Archived tabs will show up here.')));
  }
  $('inicio-ver-archivo').textContent = archivadas.length ?
      t(`Ver las ${archivadas.length}`, `See all ${archivadas.length}`) :
      t('Archivo', 'Archive');
}

function pintarInicioDispositivos(s: Sincro) {
  const lista = $('inicio-dispositivos');
  if (s.estado === 0) {
    lista.replaceChildren(
        el('small', {}, t('Lleva tus espacios, notas y contraseñas a otro equipo, sin que ningún servidor los guarde.',
                          'Take your spaces, notes and passwords to another computer, with no server keeping them.')));
    return;
  }
  lista.replaceChildren(...s.dispositivos.slice(0, 5).map(
      d => el('div', {className: 'linea'}, puntoDispositivo(d),
              el('span', {className: 'dispositivo-texto crece'},
                 el('b', {className: 'corta'}, d.nombre),
                 el('small', {}, estadoDispositivo(d))))));
}

function enlazarInicio() {
  new ResizeObserver(() => pintarInicioArchivo())
      .observe($('inicio-archivo').parentElement!);
  $('inicio-recordar').onsubmit = async e => {
    e.preventDefault();
    const campo = $<HTMLInputElement>('inicio-texto-recordar');
    const texto = campo.value.trim();
    if (!texto) {
      return;
    }
    const {cuando} = await navegador.crearRecordatorio(texto);
    if (!cuando) {
      return;
    }
    campo.value = '';
    const fecha = new Date(cuando).toLocaleString(
        idioma, {weekday: 'long', day: 'numeric', month: 'long',
                 hour: '2-digit', minute: '2-digit'});
    $('inicio-aviso-recordar').textContent =
        t(`Te lo recordaré el ${fecha}.`, `I'll remind you on ${fecha}.`);
  };
}

// --- Colores de la paleta (rumba/aspecto) ---

function ponerColores(colores: Colores) {
  const estilo = document.documentElement.style;
  estilo.setProperty('--pal-acento', colores.acento);
  estilo.setProperty('--pal-segundo', colores.segundo);
  estilo.setProperty('--pal-sobre', colores.sobre);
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

// Los eventos que pisan un rato y los recordatorios que caen en él.
function enRango(
    todos: EventoCalendario[], avisosDia: RecordatorioCal[], inicio: number,
    fin: number): {eventos: EventoCalendario[], recordatorios: RecordatorioCal[]} {
  return {
    eventos: todos.filter(
        e => e.inicio < fin && (e.fin > inicio || (e.fin === e.inicio && e.inicio >= inicio))),
    recordatorios: avisosDia.filter(r => r.cuando >= inicio && r.cuando < fin),
  };
}

function deDia(dia: Date) {
  return enRango(
      eventos, recordatorios, dia.getTime(),
      new Date(dia.getFullYear(), dia.getMonth(), dia.getDate() + 1).getTime());
}

// Las semanas que ocupa el mes que se ve: cuatro, cinco o seis.
function semanasDelMes(): number {
  const dias = new Date(
      mesVisto.getFullYear(), mesVisto.getMonth() + 1, 0).getDate();
  return Math.ceil(((mesVisto.getDay() + 6) % 7 + dias) / 7);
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
  for (let i = 0; i < semanasDelMes() * 7; i++) {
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
          r.texto || dominio(r.url))),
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

// La hora, o el día si es de más adelante.
function horaCita(ms: number, conDia: boolean, todoElDia = false): string {
  if (conDia) {
    return new Date(ms).toLocaleDateString(
        idioma, {weekday: 'short', day: 'numeric'});
  }
  return todoElDia ? t('Todo el día', 'All day') : horaDe(ms);
}

function filaEvento(e: EventoCalendario, conDia = false): HTMLElement {
  const horas = e.todoElDia ? '' : `${horaDe(e.inicio)}–${horaDe(e.fin)}`;
  return el(
      'div', {className: 'cita'},
      el('span', {className: 'hora'}, horaCita(e.inicio, conDia, e.todoElDia)),
      el('span', {className: 'franja'}),
      el('span', {className: 'crece'},
         el('b', {title: e.titulo}, e.titulo || t('Sin título', 'Untitled')),
         el('small', {},
            [horas, e.lugar, e.calendario].filter(Boolean).join(' · '))),
      !!e.enlace && !conDia && el('button', {
        className: 'primario',
        textContent: t('Unirse', 'Join'),
        onclick: () => navegador.abrirDireccion(e.enlace),
      }));
}

function filaRecordatorio(r: RecordatorioCal, conDia = false): HTMLElement {
  const marca = el('input', {type: 'checkbox', checked: r.hecho});
  marca.setAttribute('aria-label', t('Hecho', 'Done'));
  marca.onchange = () =>
      navegador.guardarRecordatorio({...r, hecho: marca.checked});
  const texto = r.texto || dominio(r.url);
  const borrar = t('Borrar', 'Delete');
  return el(
      'div', {className: 'cita recordatorio' + (r.hecho ? ' hecho' : '')},
      el('span', {className: 'hora'}, horaCita(r.cuando, conDia)),
      el('span', {className: 'franja'}),
      el('span', {className: 'crece'},
         r.url ? el('a', {
           href: '#',
           textContent: texto,
           title: r.url,
           onclick: (ev: Event) => {
             ev.preventDefault();
             navegador.abrirDireccion(r.url);
           },
         }) : el('b', {title: texto}, texto),
         el('small', {},
            [conDia ? horaDe(r.cuando) : '',
             r.url ? t('Pestaña que vuelve', 'Tab coming back') :
                     t('Recordatorio', 'Reminder')].filter(Boolean).join(' · '))),
      el('button', {
        className: 'quitar',
        textContent: '✕',
        title: borrar,
        ariaLabel: borrar,
        onclick: () => navegador.borrarRecordatorio(r.id),
      }),
      marca);
}

function pintarDia() {
  const titulo = diaElegido.toLocaleDateString(
      idioma, {weekday: 'long', day: 'numeric', month: 'long'});
  $('dia-elegido').textContent = titulo.replace(/^./, c => c.toUpperCase());
  const {eventos: suyos, recordatorios: rs} = deDia(diaElegido);
  const filas: HTMLElement[] = [
    ...suyos.map(e => filaEvento(e)),
    ...rs.map(r => filaRecordatorio(r)),
  ];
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
  $('tus-calendarios').textContent = t('Tus calendarios', 'Your calendars') +
      (enlaces.length ? ` · ${enlaces.length}` : '');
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
  const calendarios = $<HTMLDialogElement>('dialogo-calendarios');
  $('tus-calendarios').onclick = () => {
    $('error-enlace').textContent = '';
    calendarios.showModal();
  };
  $('cerrar-calendarios').onclick = () => calendarios.close();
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
      $('error-enlace').textContent = '';
    } else {
      $('error-enlace').textContent =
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
        // Con esta dirección delante, el navegador deja pasar las teclas a la
        // página en vez de hacer su atajo (BrowserView).
        history.replaceState(null, '', '#atajos');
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
    lista.append(filaWeb(
        p.titulo, p.url, '',
        p.dias === 0 ? t('hoy', 'today') :
            p.dias === 1 ? t('ayer', 'yesterday') :
                           t(`hace ${p.dias} días`, `${p.dias} days ago`),
        () => navegador.abrirDireccion(p.url)));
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

  $('inicio-bloqueos').textContent = numero(suma(semana, 'bloqueos'));

  const maximo = Math.max(1, ...semana.map(d => d.bloqueos));
  const diaCorto = new Intl.DateTimeFormat(idioma, {weekday: 'short'});
  const resumen: string[] = [];
  const columnas = semana.map((d, i) => {
    const ultima = i === semana.length - 1;
    const [a, m, dd] = d.dia.split('-').map(Number);
    const nombre = ultima ? t('hoy', 'today') :
                            diaCorto.format(new Date(a!, m! - 1, dd));
    const barra = el('i');
    barra.style.setProperty('--alto', `${Math.round(100 * d.bloqueos / maximo)}%`);
    resumen.push(`${nombre} ${numero(d.bloqueos)}`);
    return el('div', {
      className: 'columna' + (ultima ? ' ultima' : ''),
      title: `${nombre}: ${numero(d.bloqueos)}`,
    }, el('span', {}, barra), el('small', {}, nombre));
  });
  $('inicio-barras').replaceChildren(
      ...columnas.map(c => c.cloneNode(true)));
  const barras = $('barras-escudos');
  barras.replaceChildren(...columnas);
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
    const actual = seccionActual();
    if (actual === 'calendario') {
      cargarCalendario();
    } else if (actual === 'inicio') {
      cargarInicio();
    }
  });
  avisos.cambioDescargas.addListener(cargarDescargas);
  avisos.cambioColores.addListener(ponerColores);
  addEventListener('hashchange', irASeccion);
  irASeccion();
  cargarArchivo();
  cargarNotas();
  cargarDescargas();
  cargarEspacios();
  enlazarInicio();

  $('buscar-todo').oninput = pintarResultados;
  $('buscar-todo').onkeydown = e => {
    if (e.key === 'Escape') {
      $<HTMLInputElement>('buscar-todo').value = '';
      pintarResultados();
    }
  };
  $('vaciar-archivo').onclick = async () => {
    if (await confirmar(
            t('¿Olvidar todas las pestañas archivadas?',
              'Forget all archived tabs?'),
            t('Vaciar', 'Empty'))) {
      navegador.vaciarArchivo();
    }
  };

  const copias: Array<[string, AccionCopias]> = [
    ['exportar-html', AccionCopias.kExportarHtml],
    ['exportar-rumba', AccionCopias.kExportarRumba],
    ['importar-rumba', AccionCopias.kImportarRumba],
    ['recuperar-copia', AccionCopias.kRecuperar],
    ['traer-marcadores', AccionCopias.kTraerMarcadores],
  ];
  for (const [boton, accion] of copias) {
    $(boton).onclick = () => navegador.hacerCopia(accion);
  }

  $('vaciar-descargas').onclick = async () => {
    if (await confirmar(
            t('¿Limpiar la lista de descargas? Los archivos se quedan en tu equipo.',
              'Clear the downloads list? The files stay on your computer.'),
            t('Limpiar', 'Clear'))) {
      navegador.vaciarDescargas();
    }
  };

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
    if (seccionActual() === 'ajustes') {
      cargarAjustes();
    } else if (seccionActual() === 'inicio') {
      cargarInicio();
    }
  });
  document.addEventListener('visibilitychange', () => {
    if (document.hidden) {
      guardarYa();
    } else if (seccionActual() === 'ajustes') {
      cargarAjustes();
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
