// Bienvenida de Rumba: pantallas del primer arranque. Habla con el navegador
// (core/bienvenida/bienvenida_ui.cc) por Mojo; la interfaz está en
// core/bienvenida/bienvenida.mojom.

import {browserProxyFactory, Tema as TemaMojo} from './bienvenida.mojom-webui.js';
import type {Buscador, Estado} from './bienvenida.mojom-webui.js';
import {idioma, texto} from './textos.js';
import type {ClaveTexto} from './textos.js';

type Tema = 'sistema'|'claro'|'oscuro';

const TEMAS: Record<Tema, TemaMojo> = {
  sistema: TemaMojo.kSistema,
  claro: TemaMojo.kClaro,
  oscuro: TemaMojo.kOscuro,
};

function temaDe(tema: TemaMojo): Tema {
  switch (tema) {
    case TemaMojo.kClaro:
      return 'claro';
    case TemaMojo.kOscuro:
      return 'oscuro';
    default:
      return 'sistema';
  }
}

const navegador = browserProxyFactory.getInstance().handler;

// --- Pantallas ---

const PASOS =
    ['hola', 'arc', 'buscador', 'tema', 'predeterminado', 'listo'] as const;
type Paso = typeof PASOS[number];

let estado: Estado;
let pasos: Paso[] = [...PASOS];
let actual = 0;
let buscadorElegido: Buscador|null = null;

function $<T extends HTMLElement>(selector: string): T {
  const elemento = document.querySelector<T>(selector);
  if (!elemento) {
    throw new Error(`Falta ${selector}`);
  }
  return elemento;
}

function mostrar(indice: number, haciaAtras = false, enfocar = true) {
  actual = indice;
  for (const seccion of document.querySelectorAll<HTMLElement>('.paso')) {
    const activa = seccion.dataset['paso'] === pasos[indice];
    seccion.classList.toggle('activo', activa);
    seccion.classList.toggle('desde-atras', activa && haciaAtras);
  }
  const puntos = document.querySelectorAll('.progreso li');
  puntos.forEach((punto, i) => {
    punto.classList.toggle('actual', i === indice);
    punto.classList.toggle('hecho', i < indice);
  });
  // Lleva el foco al botón principal de la pantalla para usar el teclado.
  const principal = document.querySelector<HTMLButtonElement>(
      '.paso.activo .primario:not(:disabled)');
  if (enfocar) {
    principal?.focus({preventScroll: true});
  }
}

function siguiente() {
  if (actual < pasos.length - 1) {
    mostrar(actual + 1);
  }
}

function atras() {
  if (actual > 0) {
    mostrar(actual - 1, /*haciaAtras=*/ true);
  }
}

// Colores para las iniciales; se asignan por posición para que no se repitan.
const COLORES = [
  '#FF6B57', '#6E56F7', '#1F9D8B', '#E0A21B',
  '#2F7DE1', '#D6457A', '#4E9A3A', '#5B6475',
];

function pintarBuscadores() {
  const rejilla = $('#buscadores');
  rejilla.setAttribute('aria-label', texto('buscadoresEtiqueta'));
  rejilla.replaceChildren();

  estado.buscadores.forEach((buscador, posicion) => {
    const tarjeta = document.createElement('button');
    tarjeta.className = 'buscador';
    tarjeta.setAttribute('role', 'radio');
    tarjeta.setAttribute('aria-checked', 'false');
    tarjeta.dataset['id'] = String(buscador.id);

    // La inicial de color queda detrás del logotipo: se ve si no hay
    // logotipo o si no carga.
    const inicial = document.createElement('span');
    inicial.className = 'inicial';
    inicial.style.background = COLORES[posicion % COLORES.length]!;
    inicial.textContent = Array.from(buscador.nombre)[0]!.toUpperCase();
    inicial.setAttribute('aria-hidden', 'true');
    if (buscador.logo) {
      const logo = document.createElement('img');
      logo.className = 'logo-buscador';
      logo.alt = '';
      logo.src = `logos/${buscador.logo}.png`;
      logo.addEventListener('load', () => inicial.classList.add('con-logo'));
      logo.addEventListener('error', () => logo.remove());
      inicial.append(logo);
    }

    const datos = document.createElement('span');
    datos.className = 'datos';
    const nombre = document.createElement('strong');
    nombre.textContent = buscador.nombre;
    const dominio = document.createElement('span');
    dominio.textContent = buscador.dominio;
    datos.append(nombre, dominio);

    tarjeta.append(inicial, datos);
    tarjeta.addEventListener('click', () => elegirTarjeta(buscador));
    rejilla.append(tarjeta);
  });
  activarFlechas(rejilla, '.buscador');
}

function elegirTarjeta(buscador: Buscador) {
  buscadorElegido = buscador;
  for (const tarjeta of document.querySelectorAll<HTMLElement>('.buscador')) {
    tarjeta.setAttribute(
        'aria-checked', String(tarjeta.dataset['id'] === String(buscador.id)));
  }
  $<HTMLButtonElement>('#elegir-buscador').disabled = false;
}

function marcarTema(tema: Tema) {
  for (const tarjeta of document.querySelectorAll<HTMLElement>('.tema')) {
    tarjeta.setAttribute('aria-checked', String(tarjeta.dataset['tema'] === tema));
  }
  // La página se adelanta al cambio para que se vea al momento.
  if (tema === 'sistema') {
    delete document.documentElement.dataset['tema'];
  } else {
    document.documentElement.dataset['tema'] = tema;
  }
}

// Flechas del teclado para moverse entre opciones de un grupo.
function activarFlechas(grupo: HTMLElement, selector: string) {
  grupo.addEventListener('keydown', evento => {
    const opciones = Array.from(grupo.querySelectorAll<HTMLElement>(selector));
    const posicion = opciones.indexOf(document.activeElement as HTMLElement);
    if (posicion < 0) {
      return;
    }
    const pasosTecla: Record<string, number> = {
      ArrowRight: 1,
      ArrowDown: 1,
      ArrowLeft: -1,
      ArrowUp: -1,
    };
    const salto = pasosTecla[evento.key];
    if (salto === undefined) {
      return;
    }
    evento.preventDefault();
    const destino =
        opciones[(posicion + salto + opciones.length) % opciones.length]!;
    destino.focus();
    destino.click();
  });
}

// «1 espacio», «3 espacios».
function cuantos(n: number, singular: ClaveTexto, plural: ClaveTexto): string {
  return texto(n === 1 ? singular : plural, String(n));
}

function rellenarTextos() {
  document.documentElement.lang = idioma;
  for (const elemento of document.querySelectorAll<HTMLElement>('[data-texto]')) {
    elemento.textContent = texto(elemento.dataset['texto'] as ClaveTexto);
  }
  document.title = 'Rumba';
}

async function iniciar() {
  rellenarTextos();
  ({estado} = await navegador.obtenerEstado());

  pasos = PASOS.filter(paso => {
    switch (paso) {
      case 'arc':
        return !!estado.arc && estado.arc.espacios > 0;
      case 'buscador':
        return estado.buscadores.length > 0;
      case 'predeterminado':
        return estado.ofrecerPredeterminado;
      default:
        return true;
    }
  });

  const progreso = $('.progreso');
  progreso.replaceChildren(...pasos.map(() => document.createElement('li')));

  if (estado.buscadores.length > 0) {
    pintarBuscadores();
  }
  if (estado.arc) {
    const arc = estado.arc;
    $('#arc-espacios').textContent = cuantos(arc.espacios, 'arcEspacio', 'arcEspacios');
    $('#arc-favoritos').textContent =
        cuantos(arc.favoritos, 'arcFavorito', 'arcFavoritos');
    $('#arc-pestanas').textContent = cuantos(arc.pestanas, 'arcPestana', 'arcPestanas');
    $('#arc-extensiones').hidden = arc.extensiones === 0;
    $('#arc-extensiones').textContent =
        cuantos(arc.extensiones, 'arcExtension', 'arcExtensiones');
    $('#arc-otros-perfiles').hidden = !arc.otrosPerfiles;
  }
  marcarTema(temaDe(estado.tema));
  $('#nota-windows').hidden = !estado.esWindows;

  for (const boton of document.querySelectorAll<HTMLElement>(
           '[data-accion="siguiente"]')) {
    boton.addEventListener('click', siguiente);
  }
  for (const boton of document.querySelectorAll<HTMLElement>(
           '[data-accion="atras"]')) {
    boton.addEventListener('click', atras);
  }

  $('#elegir-buscador').addEventListener('click', async () => {
    if (!buscadorElegido) {
      return;
    }
    await navegador.elegirBuscador(buscadorElegido.id);
    $('#resumen-buscador').textContent =
        texto('listoBuscador', buscadorElegido.nombre);
    siguiente();
  });

  $('#importar-arc').addEventListener('click', () => {
    navegador.importarArc();
    $('#resumen-arc').hidden = false;
    siguiente();
  });

  const temas = $('#temas');
  for (const tarjeta of temas.querySelectorAll<HTMLElement>('.tema')) {
    tarjeta.addEventListener('click', () => {
      const tema = tarjeta.dataset['tema'] as Tema;
      marcarTema(tema);
      navegador.elegirTema(TEMAS[tema]);
    });
  }
  activarFlechas(temas, '.tema');

  // Windows abre su configuración y no responde hasta que se cierra, así que
  // no se espera a la respuesta para seguir.
  $('#hacer-predeterminado').addEventListener('click', () => {
    navegador.hacerPredeterminado();
    siguiente();
  });

  $('#terminar').addEventListener('click', () => {
    navegador.terminar();
  });

  mostrar(0, /*haciaAtras=*/ false, /*enfocar=*/ false);
}

iniciar();
