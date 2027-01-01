"""Deja chromium/src como dicen los parches, escribiendo solo lo que cambia.

Lo llaman aplicar-parches.ps1 y aplicar-parches.sh. Quitar y volver a poner los
parches reescribía unos 400 archivos, y el compilador rehacía medio navegador
aunque quedaran igual. Ver docs/compilar-chromium-windows.md.

Uso: python -X utf8 scripts/desarrollo/poner_parches.py parches [--ver]
     python -X utf8 scripts/desarrollo/poner_parches.py textos <patrón>...

- parches: calcula cada archivo en un índice de git aparte. Si alguno tiene
  cambios que no están en ningún parche, ni de ahora ni de antes, no toca nada.
  Con --ver solo dice lo que haría.
- textos: los vuelve a crear desde los originales con marca.py y devuelve su
  fecha a los que quedan igual.
"""
import glob
import hashlib
import os
import shutil
import subprocess
import sys
import tempfile

RAIZ = os.path.dirname(os.path.dirname(os.path.dirname(os.path.abspath(__file__))))
SRC = os.environ.get('RUMBA_SRC') or os.path.join(RAIZ, 'chromium', 'src')
PARCHES = os.path.join(RAIZ, 'parches')
TEXTOS = ('.grd', '.grdp', '.xtb')  # los hace marca.py
HISTORIA = 80  # commits de parches/ que se miran, del más nuevo al más viejo


def git(*orden, donde=SRC, indice=None, entrada=None, falla=True):
    entorno = dict(os.environ)
    if indice:
        entorno['GIT_INDEX_FILE'] = indice
    r = subprocess.run(['git', '-c', 'core.fsmonitor=false', '-C', donde, *orden], input=entrada,
                       capture_output=True, env=entorno)
    if r.returncode and falla:
        sys.exit(f'  XX  git {" ".join(orden[:3])}: '
                 f'{r.stderr.decode("utf-8", "replace").strip()}')
    return r


def lista(salida):
    return [x.decode('utf-8') for x in salida.split(b'\0') if x]


def nuevo_indice(carpeta, nombre):
    """El de src en HEAD. Sale de una copia del suyo: conserva las fechas y git
    no tiene que leer los 500 000 archivos."""
    suyo = git('rev-parse', '--git-path', 'index').stdout.decode('utf-8').strip()
    indice = os.path.join(carpeta, nombre)
    shutil.copyfile(os.path.join(SRC, suyo), indice)
    git('read-tree', '--reset', 'HEAD', indice=indice)
    return indice


def huellas(indice, archivos):
    """{archivo: huella} de los que están en el índice."""
    sal = git('ls-files', '-s', '-z', '--', *archivos, indice=indice).stdout if archivos else b''
    return {l.split('\t', 1)[1]: l.split(' ')[1] for l in lista(sal)}


def en_disco(archivos):
    hay = [f for f in archivos if os.path.isfile(os.path.join(SRC, f))]
    if not hay:
        return {}
    sal = git('hash-object', '--stdin-paths',
              entrada='\n'.join(hay).encode('utf-8') + b'\n').stdout.decode()
    return dict(zip(hay, sal.split()))


def tocados(indice):
    """Los que los parches cambian o crean."""
    return set(lista(git('diff-index', '--cached', '--name-only', '-z', '--no-renames',
                         'HEAD', indice=indice).stdout))


def por_trozos(x, n=200):
    x = sorted(x)
    return [x[i:i + n] for i in range(0, len(x), n)]


def parches(solo_ver):
    fijos = {os.path.relpath(os.path.join(d, f), os.path.join(PARCHES, 'archivos')).replace('\\', '/')
             for d, _, fs in os.walk(os.path.join(PARCHES, 'archivos')) for f in fs}
    # El número de versión lo pone publicar.
    ajeno = lambda f: f == 'chrome/VERSION' or f in fijos or f.endswith(TEXTOS)

    with tempfile.TemporaryDirectory() as tmp:
        ahora = nuevo_indice(tmp, 'ahora')
        for p in sorted(glob.glob(os.path.join(PARCHES, '*.patch'))):
            r = git('apply', '--cached', '--whitespace=nowarn', p, indice=ahora, falla=False)
            if r.returncode:
                print(f'  XX  {os.path.basename(p)}: no encaja con esta versión de Chromium. '
                      'Hay que rehacerlo.\n' + r.stderr.decode('utf-8', 'replace'))
                return 1
        suyos = tocados(ahora)

        # Lo que en el disco no está como debe.
        distintos = {f for f in lista(git('diff-files', '--name-only', '-z',
                                          '--ignore-submodules', indice=ahora).stdout)
                     if not ajeno(f)}
        # diff-files también da los que solo tienen otra fecha.
        disco, debe = {}, {}
        for t in por_trozos(distintos):
            disco.update(en_disco(t))
            debe.update(huellas(ahora, t))
        distintos = {f for f in distintos if disco.get(f) != debe[f]}

        original = {}
        for t in por_trozos(distintos):
            for l in lista(git('ls-tree', '-z', 'HEAD', '--', *t).stdout):
                original[l.split('\t', 1)[1]] = l.split('\t', 1)[0].split(' ')[2]
        # Sin parche todavía: se puede escribir encima.
        dudosos = {f for f in distintos if disco.get(f) != original.get(f)}

        # Puestos por un parche anterior: también. Y los que aquel creaba y los de
        # ahora no llevan, sobran.
        sobran = set()
        commits = git('log', f'-{HISTORIA}', '--format=%H', '--', 'parches',
                      donde=RAIZ).stdout.decode().split()
        creados = {}
        for c in commits:
            lineas = git('grep', '-h', '-A1', '-e', '^new file mode', '-e', '^diff --git ',
                         c, '--', 'parches/*.patch', donde=RAIZ, falla=False).stdout
            ultimo = None
            for l in lineas.decode('utf-8', 'replace').split('\n'):
                if l.startswith('diff --git '):
                    ultimo = l.split(' ')[2][2:]
                elif l.startswith('new file mode') and ultimo not in suyos and not ajeno(ultimo):
                    creados.setdefault(ultimo, c)
        # Los que están en Chromium no los creó un parche nuestro para esta versión.
        creados = {f: c for f, c in creados.items()
                   if os.path.isfile(os.path.join(SRC, f)) and not huellas(ahora, [f])}
        disco.update(en_disco(creados))
        dudosos |= set(creados)

        # Con un índice que solo lleva los dudosos, cada commit es un momento.
        viejo = os.path.join(tmp, 'viejo')
        for c in commits:
            if not dudosos:
                break
            git('read-tree', '--empty', indice=viejo)
            for t in por_trozos(dudosos):
                git('update-index', '-z', '--index-info', indice=viejo,
                    entrada=git('ls-tree', '-z', 'HEAD', '--', *t).stdout)
            for p in sorted(lista(git('ls-tree', '-z', '--name-only', c, '--', 'parches/',
                                      donde=RAIZ).stdout)):
                if not p.endswith('.patch'):
                    continue
                parche = git('show', f'{c}:{p}', donde=RAIZ).stdout
                tiene = [f for f in dudosos if f'diff --git a/{f} '.encode() in parche]
                if tiene:
                    git('apply', '--cached', '--whitespace=nowarn',
                        *(f'--include={f}' for f in tiene), '-',
                        indice=viejo, falla=False, entrada=parche)
            antes = {}
            for t in por_trozos(dudosos):
                antes.update(huellas(viejo, t))
            hallados = {f for f in dudosos if antes.get(f) == disco.get(f)}
            sobran |= hallados & set(creados)
            dudosos -= hallados

        if dudosos:
            print('  XX  Estos archivos de chromium/src tienen cambios que no están en parches/:')
            for f in sorted(dudosos):
                print(f'        {f}')
            print('      No se ha tocado nada. Guárdalos con exportar_parches.py, o deshazlos con\n'
                  '      git -C chromium/src checkout -- <archivo>, y repite.')
            return 1

        if not solo_ver:
            for t in por_trozos(distintos):
                git('checkout-index', '-f', '--', *t, indice=ahora)
            for f in sobran:
                os.remove(os.path.join(SRC, f))
        for f in sorted(distintos):
            print(f'  >>  {f}')
        for f in sorted(sobran):
            print(f'  <<  {f} (ya no hace falta)')
        print(f'  >>  parches: {len(distintos) + len(sobran)} de {len(suyos)} archivo(s) '
              + ('por cambiar' if solo_ver else 'cambiados'))
    return 0


def textos(patrones):
    def foto():
        r = {}
        for f in lista(git('ls-files', '-z', '--', *patrones).stdout):
            ruta = os.path.join(SRC, f)
            if os.path.isfile(ruta):
                with open(ruta, 'rb') as a:
                    r[f] = (hashlib.sha256(a.read()).digest(), os.stat(ruta))
        return r

    antes = foto()
    # Siempre desde los originales, para no acumular cambios.
    git('checkout', '--', *patrones)
    r = subprocess.run([sys.executable, '-X', 'utf8',
                        os.path.join(RAIZ, 'core', 'herramientas', 'marca.py'), SRC])
    if r.returncode:
        return 1
    despues = foto()
    cambian = 0
    for f, (huella, _) in despues.items():
        if f in antes and antes[f][0] == huella:
            e = antes[f][1]
            os.utime(os.path.join(SRC, f), ns=(e.st_atime_ns, e.st_mtime_ns))
        else:
            cambian += 1
    print(f'  >>  textos: {cambian} de {len(despues)} archivo(s) cambiados')
    return 0


if __name__ == '__main__':
    if sys.argv[1:2] == ['parches']:
        sys.exit(parches('--ver' in sys.argv[2:]))
    if sys.argv[1:2] == ['textos'] and sys.argv[2:]:
        sys.exit(textos(sys.argv[2:]))
    sys.exit(__doc__)
