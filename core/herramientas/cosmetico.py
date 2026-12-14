#!/usr/bin/env python3
"""Saca las reglas de ocultar elementos (cosméticas) de listas tipo EasyList.

Escribe core/escudos/listas/cosmetico.json, que Rumba carga al arrancar
(core/escudos/cosmetico.cc) para ocultar los huecos que dejan los anuncios.
Lo llama core/herramientas/actualizar_escudos.ps1. Ver docs/escudos.md.

Formato:
  {
    "genericos": ["sel", ...],            en todas las webs
    "dominios": {"ej.com": ["sel", ...]}, solo en ese dominio y subdominios
    "excepciones": {"ej.com": ["sel"]},   no ocultar esos en ese dominio
    "sin_genericos": ["ej.com"],          $generichide: sin los genéricos
    "sin_ocultar": ["ej.com"]             $elemhide: sin ocultar nada
  }

Uso: python cosmetico.py salida.json lista1.txt lista2.txt ...
"""

import json
import re
import sys

# Sintaxis ampliada de los bloqueadores (no es CSS) o reglas que ejecutan
# código: se saltan.
NO_CSS = (
    ":-abp-", ":has-text(", ":contains(", ":xpath(", ":matches-css",
    ":style(", ":remove(", ":upward(", ":nth-ancestor(", ":min-text-length(",
    ":matches-path(", ":watch-attr(", ":others(", ":if(", ":if-not(",
    ":matches-attr(", ":matches-prop(", ":remove-attr(", ":remove-class(",
    ":-ext-",
)
SEPARADORES_RAROS = ("#?#", "#$#", "#%#", "#@?#", "#@$#", "#@%#", "$$")

# Genéricos baratos: solo por clase o id, que Blink busca por tabla. Los de
# atributos se miran en cada elemento de cada web y la ralentizan.
GENERICO_SIMPLE = re.compile(
    r"^(?:[a-z][a-z0-9]*)?[#.][A-Za-z_][A-Za-z0-9_-]*$")
DOMINIO = re.compile(r"^[a-z0-9][a-z0-9.-]*\.[a-z0-9-]+$")
EXCEPCION_RED = re.compile(
    r"^@@\|\|([a-z0-9.-]+)\^?\$(.+)$")


def dominios(texto):
    """«a.com,~b.a.com» → ({"a.com"}, {"b.a.com"}). Sin comodines."""
    incluidos, excluidos = set(), set()
    for d in texto.split(","):
        d = d.strip().lower()
        if not d:
            continue
        negado = d.startswith("~")
        d = d.lstrip("~")
        if not DOMINIO.match(d):
            continue
        (excluidos if negado else incluidos).add(d)
    return incluidos, excluidos


def css_valido(selector):
    if not selector or len(selector) > 500:
        return False
    if any(m in selector for m in NO_CSS):
        return False
    # Las llaves romperían la hoja de estilo.
    return "{" not in selector and "}" not in selector


def main():
    salida, entradas = sys.argv[1], sys.argv[2:]
    genericos = set()
    por_dominio = {}
    excepciones = {}
    sin_genericos = set()
    sin_ocultar = set()
    complejos = 0

    for ruta in entradas:
        with open(ruta, encoding="utf-8", errors="replace") as f:
            for linea in f:
                linea = linea.strip()
                if not linea or linea.startswith(("!", "[")):
                    continue

                red = EXCEPCION_RED.match(linea)
                if red:
                    dominio, opciones = red.group(1), red.group(2).split(",")
                    if "elemhide" in opciones or "ehide" in opciones:
                        sin_ocultar.add(dominio)
                    elif "generichide" in opciones or "ghide" in opciones:
                        sin_genericos.add(dominio)
                    continue

                if any(s in linea for s in SEPARADORES_RAROS):
                    continue
                if "#@#" in linea:
                    texto, selector = linea.split("#@#", 1)
                    if not css_valido(selector):
                        continue
                    incluidos, _ = dominios(texto)
                    for d in incluidos:
                        excepciones.setdefault(d, set()).add(selector)
                    continue
                if "##" not in linea:
                    continue
                texto, selector = linea.split("##", 1)
                if not css_valido(selector):
                    continue
                incluidos, excluidos = dominios(texto)
                if texto and not incluidos and not excluidos:
                    continue  # solo dominios con comodín u otros raros
                if incluidos:
                    for d in incluidos:
                        por_dominio.setdefault(d, set()).add(selector)
                    for d in excluidos:
                        excepciones.setdefault(d, set()).add(selector)
                    continue
                # Genérico (quizá con excepciones «~dominio»).
                if not GENERICO_SIMPLE.match(selector):
                    complejos += 1
                    continue
                genericos.add(selector)
                for d in excluidos:
                    excepciones.setdefault(d, set()).add(selector)

    datos = {
        "formato": "rumba-cosmetico",
        "version": 1,
        "genericos": sorted(genericos),
        "dominios": {d: sorted(s) for d, s in sorted(por_dominio.items())},
        "excepciones": {d: sorted(s) for d, s in sorted(excepciones.items())},
        "sin_genericos": sorted(sin_genericos),
        "sin_ocultar": sorted(sin_ocultar),
    }
    with open(salida, "w", encoding="utf-8", newline="\n") as f:
        json.dump(datos, f, ensure_ascii=False, separators=(",", ":"))
    print(f"Genéricos: {len(genericos)} (saltados por complejos: {complejos})."
          f" Dominios: {len(por_dominio)}"
          f" ({sum(len(s) for s in por_dominio.values())} reglas)."
          f" Excepciones: {len(excepciones)}."
          f" Sin genéricos: {len(sin_genericos)}. Sin ocultar: {len(sin_ocultar)}.")


if __name__ == "__main__":
    main()
