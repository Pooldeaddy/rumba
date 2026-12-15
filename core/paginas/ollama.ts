// Preparar Ollama con un botón: la parte de la pantalla. Quien descarga,
// comprueba y arranca es el navegador (core/asistente/ollama/ollama.cc), y
// sigue aunque el panel se cierre.

import {browserProxyFactory, FaseOllama} from './asistente.mojom-webui.js';
import type {EquipoOllama, EstadoOllama, Motor} from './asistente.mojom-webui.js';
import {$, confirmar, el, enEspanol, t} from './comun.js';

const {handler: navegador, callbackRouter: avisos} =
    browserProxyFactory.getInstance();

let equipo: EquipoOllama|null = null;
let estado: EstadoOllama|null = null;
// El Ollama que está configurado ahora, si lo hay.
let guardado: Motor|undefined;
// Lo que se ve al conectar a mano, sin que Rumba prepare nada.
let aMano = false;
// Para calcular cuánto queda: cuándo empezó esta fase y por dónde iba.
let inicio = {fase: FaseOllama.kNada, momento: 0, hecho: 0};
let alEmpezar: (modelo: string|null) => void = () => {};
let alCambiarModo: () => void = () => {};

function tamano(bytes: number): string {
  const gigas = bytes >= 1e9;
  return (bytes / (gigas ? 1e9 : 1e6)).toLocaleString(enEspanol ? 'es' : 'en', {
    maximumFractionDigits: gigas ? 1 : 0,
  }) + (gigas ? ' GB' : ' MB');
}

function trabajando(): boolean {
  return !!estado && estado.fase !== FaseOllama.kNada &&
      estado.fase !== FaseOllama.kListo && estado.fase !== FaseOllama.kError;
}

// Si el motor es el Ollama que prepara Rumba, y no uno del usuario.
export function esDeRumba(motor: Motor|undefined): boolean {
  return motor?.id === 'ollama' && /:41434(\/|$)/.test(motor.url);
}

// Letras de página que le caben, o 0 si no lo lleva Rumba.
export function letrasQueCaben(motor: Motor|undefined): number {
  return !esDeRumba(motor) || !equipo ? 0 :
      equipo.contexto >= 16384        ? 24000 :
                                        12000;
}

// Si Rumba lo puede preparar y el usuario no ha elegido hacerlo a mano.
export function loPreparaRumba(): boolean {
  return !!equipo?.disponible && !aMano;
}

function queda(): string {
  if (!estado) {
    return '';
  }
  const segundos = (Date.now() - inicio.momento) / 1000;
  const llegado = estado.hecho - inicio.hecho;
  if (segundos < 5 || llegado <= 0) {
    return '';
  }
  const faltan = (estado.total - estado.hecho) * segundos / llegado;
  if (faltan < 60) {
    return t(' · menos de un minuto', ' · less than a minute');
  }
  const minutos = Math.round(faltan / 60);
  return minutos < 90 ?
      t(` · quedan unos ${minutos} min`, ` · about ${minutos} min left`) :
      t(` · quedan unas ${Math.round(minutos / 60)} h`,
        ` · about ${Math.round(minutos / 60)} h left`);
}

function textoError(e: EstadoOllama): string {
  switch (e.error) {
    case '':
      return '';
    case 'espacio':
      return t(
          `No hay sitio en el disco: hacen falta ${tamano(e.total)} libres y ` +
              `hay ${tamano(e.hecho)}.`,
          `Not enough disk space: ${tamano(e.total)} needed, ` +
              `${tamano(e.hecho)} free.`);
    case 'red':
      return t(
          'Se ha cortado la descarga. Lo que ya ha llegado está guardado: ' +
              'comprueba la conexión y sigue cuando quieras.',
          'The download was interrupted. What has arrived is saved: check ' +
              'your connection and continue whenever you want.');
    case 'verificacion':
      return t(
          'El archivo descargado no es el que tenía que ser, así que se ha ' +
              'borrado sin abrirlo. Prueba otra vez.',
          'The downloaded file is not the expected one, so it was deleted ' +
              'without opening it. Try again.');
    case 'extraer':
      return t(
          'No se ha podido guardar Ollama en el disco. Puede que el ' +
              'antivirus lo esté mirando: espera un momento y prueba otra vez.',
          'Ollama could not be saved to disk. The antivirus may be checking ' +
              'it: wait a moment and try again.');
    case 'arranque':
      return t(
          'Ollama está descargado, pero no arranca. Prueba otra vez; si ' +
              'sigue igual, mira si el antivirus lo ha bloqueado.',
          'Ollama is downloaded but does not start. Try again; if it keeps ' +
              'failing, check whether the antivirus blocked it.');
    case 'borrar':
      return t(
          'No se ha podido borrar todo. Prueba otra vez dentro de un momento.',
          'Not everything could be deleted. Try again in a moment.');
    default:
      return t('No se ha podido descargar el modelo.',
               'The model could not be downloaded.') +
          (e.detalle ? ` (${e.detalle})` : '');
  }
}

function pintarProgreso(e: EstadoOllama) {
  const paso = {
    [FaseOllama.kDescargando]: t('Descargando Ollama', 'Downloading Ollama'),
    [FaseOllama.kPreparando]: t('Preparando Ollama', 'Setting up Ollama'),
    [FaseOllama.kArrancando]: t('Arrancando Ollama', 'Starting Ollama'),
    [FaseOllama.kModelo]: t('Descargando el modelo', 'Downloading the model'),
    [FaseOllama.kQuitando]: t('Quitando Ollama', 'Removing Ollama'),
  }[e.fase as number] ?? '';
  $('ollama-paso').textContent = paso;
  const barra = $<HTMLProgressElement>('ollama-barra');
  if (e.total > 0) {
    barra.max = e.total;
    barra.value = e.hecho;
  } else {
    barra.removeAttribute('value');
  }
  $('ollama-cuenta').textContent = e.total > 0 ?
      t(`${tamano(e.hecho)} de ${tamano(e.total)}`,
        `${tamano(e.hecho)} of ${tamano(e.total)}`) +
          queda() :
      '';
  $('ollama-cancelar').hidden = e.fase === FaseOllama.kQuitando;
}

function elegido() {
  const id = $<HTMLSelectElement>('ollama-modelo').value;
  return equipo?.modelos.find(m => m.id === id);
}

function pintarOferta() {
  const modelo = elegido();
  if (!equipo || !modelo) {
    return;
  }
  const enUso = guardado?.modelo === modelo.id;
  const bajar = equipo.bytesPrograma + modelo.bytes;
  $('ollama-preparar').textContent = enUso ? t('Usar', 'Use') :
      equipo.aMedias ? t('Seguir con la descarga', 'Continue the download') :
      equipo.bytesPrograma ? t('Preparar todo', 'Set everything up') :
                             t('Descargar y usar', 'Download and use');
  $('ollama-detalle').textContent = enUso ? '' :
      t(`Se descargan unos ${tamano(bajar)}. Puedes seguir navegando ` +
            'mientras tanto, y cerrar este panel.',
        `About ${tamano(bajar)} will be downloaded. You can keep browsing ` +
            'meanwhile, and close this panel.');
}

function pintar() {
  const visible = loPreparaRumba();
  $('ollama').hidden = !visible;
  $('ollama-a-mano').hidden = !equipo?.disponible;
  $('ollama-a-mano').textContent = aMano ?
      t('Que lo prepare Rumba', 'Let Rumba set it up') :
      t('Ya tengo Ollama: conectar a mano', 'I have Ollama: connect manually');
  if (!visible || !equipo || !estado) {
    return;
  }
  $('ollama-oferta').hidden = trabajando();
  $('ollama-progreso').hidden = !trabajando();
  $('ollama-a-mano').hidden = trabajando();
  if (trabajando()) {
    pintarProgreso(estado);
  }
  $('ollama-error').textContent = textoError(estado);
  $('ollama-actualizar').hidden = !equipo.hayVersionNueva || !guardado;
  $('ollama-quitar').hidden = !equipo.ocupa || trabajando();
  pintarOferta();
}

function pintarModelos() {
  const lista = $<HTMLSelectElement>('ollama-modelo');
  const antes = lista.value;
  lista.replaceChildren(...equipo!.modelos.map(m => {
    const nota = m.id === equipo!.recomendado ?
        t(' · para tu equipo', ' · for your computer') :
        '';
    return el('option', {value: m.id}, `${m.nombre} · ${tamano(m.bytes)}${nota}`);
  }));
  const propuesto = estado?.modelo || antes || guardado?.modelo || '';
  lista.value = equipo!.modelos.some(m => m.id === propuesto) ?
      propuesto :
      equipo!.recomendado;
}

async function mirar() {
  ({equipo, estado} = await navegador.obtenerOllama());
  pintarModelos();
  pintar();
}

// Al enseñar la pantalla de motores con Ollama elegido.
export function abrirOllama(motor: Motor|undefined) {
  guardado = motor;
  // Uno que ha configurado el usuario por su cuenta se sigue llevando a mano.
  aMano = !!motor?.modelo && !esDeRumba(motor) &&
      !equipo?.modelos.some(m => m.id === motor.modelo);
  if (equipo) {
    pintarModelos();
  }
  pintar();
}

export function cerrarOllama() {
  $('ollama').hidden = true;
  $('ollama-a-mano').hidden = true;
}

export async function iniciarOllama(
    empezar: (modelo: string|null) => void, cambiarModo: () => void) {
  alEmpezar = empezar;
  alCambiarModo = cambiarModo;

  $('ollama-modelo').onchange = pintarOferta;
  $('ollama-preparar').onclick = () => {
    const modelo = elegido();
    if (!modelo) {
      return;
    }
    if (guardado?.modelo === modelo.id) {
      navegador.elegirMotor('ollama');
      alEmpezar(null);
    } else {
      navegador.prepararOllama(modelo.id);
    }
  };
  $('ollama-actualizar').onclick = () => {
    const modelo = guardado && equipo?.modelos.find(
        m => m.id === guardado!.modelo);
    navegador.prepararOllama(modelo?.id ?? equipo!.recomendado);
  };
  $('ollama-cancelar').onclick = () => navegador.cancelarOllama();
  $('ollama-quitar').onclick = async () => {
    if (await confirmar(
            t(`Se borrarán Ollama y sus modelos (${tamano(equipo!.ocupa)}). ` +
                  'Podrás volver a prepararlo cuando quieras.',
              `Ollama and its models will be deleted (${
                  tamano(equipo!.ocupa)}). You can set it up again whenever ` +
                  'you want.'),
            t('Quitar', 'Remove'))) {
      navegador.quitarOllama();
      guardado = undefined;
    }
  };
  $('ollama-a-mano').onclick = () => {
    aMano = !aMano;
    pintar();
    alCambiarModo();
  };

  avisos.cambioOllama.addListener(async (nuevo: EstadoOllama) => {
    const antes = estado?.fase;
    estado = nuevo;
    if (nuevo.fase !== inicio.fase || nuevo.hecho < inicio.hecho) {
      inicio =
          {fase: nuevo.fase, momento: Date.now(), hecho: nuevo.hecho};
    }
    if (nuevo.fase === FaseOllama.kListo && antes !== FaseOllama.kListo) {
      await mirar();
      alEmpezar(nuevo.modelo);
    } else if (!trabajando() && antes !== nuevo.fase) {
      // Lo que falta por descargar ha cambiado.
      await mirar();
      alCambiarModo();
    } else {
      pintar();
    }
  });
  await mirar();
}
