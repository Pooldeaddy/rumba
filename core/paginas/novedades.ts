// Novedades y correcciones de cada versión (rumba://rumba-novedades). Los
// textos salen de core/novedades/novedades.json. Ver docs/novedades.md.

import {$, el, esMac, idiomaPagina, t, traducir} from './comun.js';
import type {Punto, Version} from './novedades_datos.js';
import {VERSIONES} from './novedades_datos.js';

// Compara «160.0.8195.1915» número a número.
function comparar(a: string, b: string): number {
  const unos = a.split('.').map(Number);
  const otros = b.split('.').map(Number);
  for (let i = 0; i < Math.max(unos.length, otros.length); ++i) {
    const resta = (unos[i] ?? 0) - (otros[i] ?? 0);
    if (resta) {
      return resta;
    }
  }
  return 0;
}

const corta = (version: string) => version.split('.').pop()!;

function fecha(version: Version): string {
  if (!version.fecha) {
    return '';
  }
  const [ano, mes, dia] = version.fecha.split('-').map(Number);
  return new Date(ano!, mes! - 1, dia)
      .toLocaleDateString(idiomaPagina, {dateStyle: 'long'});
}

function lista(titulo: string, puntos: Punto[], etiqueta: 'h2'|'h3'): Node[] {
  const deAqui =
      puntos.filter(p => !p.solo || p.solo === (esMac ? 'mac' : 'windows'));
  if (!deAqui.length) {
    return [];
  }
  return [
    el(etiqueta, {textContent: titulo}),
    el('ul', {},
       ...deAqui.map(
           p => el(
               'li', {},
               p.titulo && el('b', {textContent: p.titulo[idiomaPagina]}),
               el('span', {textContent: p.texto[idiomaPagina]})))),
  ];
}

function cambios(version: Version, etiqueta: 'h2'|'h3'): Node[] {
  return [
    ...lista(t('Nuevo', 'New'), version.nuevo, etiqueta),
    ...lista(t('Corregido', 'Fixed'), version.corregido, etiqueta),
  ];
}

function pintar() {
  const actual = document.documentElement.dataset['version']!;
  const desde = decodeURIComponent(location.hash.slice(1));
  const [ultima, ...resto] =
      VERSIONES.filter(v => comparar(v.version, actual) <= 0);
  if (!ultima) {
    return;
  }
  // Una versión puede traer cambios solo para el otro sistema.
  const deAhora = cambios(ultima, 'h2');
  const anteriores = resto.filter(v => cambios(v, 'h3').length);
  const dia = fecha(ultima);
  $('ultima').replaceChildren(
      el('p', {
        className: 'version',
        textContent: t(`Versión ${corta(ultima.version)}`,
                       `Version ${corta(ultima.version)}`) +
            (dia && ` · ${dia}`),
      }),
      ...(deAhora.length ? deAhora : [el('p', {
        textContent:
            t('Los cambios de esta versión son para el otro sistema.',
              'The changes in this version are for the other system.'),
      })]));
  $('anteriores').hidden = !anteriores.length;
  $('lista').replaceChildren(...anteriores.map(
      (v, i) => el(
              'details', {
                open: (!i && !deAhora.length) ||
                    (!!desde && comparar(v.version, desde) > 0),
              },
              el('summary', {}, corta(v.version),
                 el('span', {textContent: fecha(v)})),
              ...cambios(v, 'h3'))));
}

traducir();
document.title = t('Novedades de Rumba', 'What’s new in Rumba');
pintar();
window.addEventListener('hashchange', pintar);
