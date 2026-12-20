// Biblioteca de Rumba: pestañas archivadas, notas, y los espacios con sus
// sesiones y sus enlaces. Habla con core/biblioteca/biblioteca_ui.cc.

import {browserProxyFactory} from './biblioteca.mojom-webui.js';
import type {Ajustes, Archivada, DiaEscudos, Espacio, Nota, Regla, Sincro} from './biblioteca.mojom-webui.js';
import {$, confirmar, dominio, el, enEspanol, sinTildes, t, traducir} from './comun.js';

const {handler: navegador, callbackRouter: avisos} =
    browserProxyFactory.getInstance();

const idioma = enEspanol ? navigator.language : 'en';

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
let abierta: Nota = notaNueva();
let guardado = 0;
// El último guardado que se ha pedido, para que no se crucen dos.
let guardando: Promise<void> = Promise.resolve();

function notaNueva(): Nota {
  return {id: '', titulo: '', texto: '', url: '', fecha: 0};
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
  $<HTMLTextAreaElement>('texto-nota').value = nota.texto;
  const origen = $<HTMLAnchorElement>('origen-nota');
  origen.hidden = !nota.url;
  origen.textContent = dominio(nota.url);
  origen.title = nota.url;
  $('estado-nota').textContent = '';
  pintarNotas();
}

function alEscribir() {
  abierta.titulo = $<HTMLInputElement>('titulo-nota').value;
  abierta.texto = $<HTMLTextAreaElement>('texto-nota').value;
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
  const vacia = !abierta.id && !abierta.titulo && !abierta.texto;
  if (notaPedida) {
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
  $('ver-codigo').onclick = () => {
    const oculto = !$('codigo-sincro').hidden;
    $('codigo-sincro').hidden = oculto;
    $('copiar-codigo').hidden = oculto;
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

// --- Arranque ---

const SECCIONES = ['archivo', 'notas', 'espacios', 'escudos', 'sincro'];

// La nota pedida con «#notas/<id>» (desde la barra de comandos).
let notaPedida = '';

function abrirNotaPedida() {
  const nota = notas.find(n => n.id === notaPedida);
  if (nota) {
    notaPedida = '';
    abrirNota(nota);
  }
}

function irASeccion() {
  const [pedida = '', id = ''] = location.hash.slice(1).split('/');
  if (pedida === 'notas' && id) {
    notaPedida = id;
    abrirNotaPedida();
  }
  const actual = SECCIONES.includes(pedida) ? pedida : 'archivo';
  for (const s of SECCIONES) {
    $(`seccion-${s}`).hidden = s !== actual;
    const enlace = document.querySelector(`nav a[href="#${s}"]`)!;
    if (s === actual) {
      enlace.setAttribute('aria-current', 'page');
      document.title = enlace.textContent!;
    } else {
      enlace.removeAttribute('aria-current');
    }
  }
  if (actual === 'espacios') {
    cargarEspacios();
  } else if (actual === 'escudos') {
    cargarEscudos();
  }
}

// --- Escudos ---

const numero = (n: number) => n.toLocaleString(enEspanol ? 'es' : 'en');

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
  const nombres = enEspanol ? ['dom', 'lun', 'mar', 'mié', 'jue', 'vie', 'sáb'] :
                                ['Sun', 'Mon', 'Tue', 'Wed', 'Thu', 'Fri', 'Sat'];
  const resumen: string[] = [];
  semana.forEach((d, i) => {
    const [a, m, dd] = d.dia.split('-').map(Number);
    const nombre = i === semana.length - 1 ? t('hoy', 'today') :
                                             nombres[new Date(a!, m! - 1, dd).getDay()];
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
  $('texto-nota').oninput = alEscribir;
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
