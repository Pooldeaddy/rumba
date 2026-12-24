"""Exporta a parches/ los cambios hechos en chromium/src.

Uso: python -X utf8 scripts/desarrollo/exportar_parches.py

Cada archivo vuelve al parche que ya lo tenía; los que no están en ninguno van
al 0026 y, si son de Configuración o Extensiones, al 0027. Al final comprueba que todos encajan: una línea «MAL» es un error.
«dobles {'chrome/BUILD.gn'}» es normal: ese archivo está en varios parches y no
se exporta; si cambia, hay que rehacer su bloque a mano.
"""
import subprocess,re,glob,os
R=os.path.dirname(os.path.dirname(os.path.dirname(os.path.abspath(__file__)))).replace('\\','/')+'/'
SRC=R+'chromium/src'; P=R+'parches/'
g=lambda *a: subprocess.run(['git','-C',SRC,*a],capture_output=True).stdout.decode('utf-8')
CONF='0027-configuracion-y-extensiones-propias.patch'
AJ='chrome/browser/resources/settings/'
NUEVOS=[AJ+'privacy_page/privacy_page.css']+[AJ+'rumba/'+f for f in ('buscar.ts','grupos.ts','paletas.ts')]
NUEVOS+=[AJ+f'rumba/rumba_{n}{e}' for n in ('muestra','opciones','paletas','portada') for e in ('.css','.html.ts','.ts')]
NUEVOS+=['ui/webui/resources/cr_elements/rumba_barra/'+f for f in ('rumba_barra.css','rumba_barra.html.ts','rumba_barra.ts','rumba_iconos.html.ts')]
NUEVOS+=['content/public/browser/rumba_particion.h','content/browser/rumba_particion.cc','chrome/browser/notifications/rumba_notification_handler.h','chrome/browser/notifications/rumba_notification_handler.cc']
g('add','-N',*NUEVOS)
def bloques(t):
    b=re.split(r'(?=^diff --git )',t,flags=re.M)
    return b
nom=lambda b:b.split('\n',1)[0].split(' ')[2][2:]
CARP=['chrome/browser/ui/views/frame/vertical_tab_strip_region_view.cc','chrome/browser/ui/views/tabs/dragging/BUILD.gn','chrome/browser/ui/views/tabs/dragging/tab_drag_controller.cc','chrome/browser/sessions/BUILD.gn','chrome/browser/sessions/session_service_base.cc','chrome/browser/ui/browser_live_tab_context.cc','chrome/browser/ui/browser_tabrestore.cc','chrome/browser/ui/tabs/tab_menu_model.cc','chrome/browser/ui/tabs/tab_menu_model.h','chrome/browser/ui/tabs/tab_strip_model.cc','chrome/browser/ui/views/tabs/common/dragged_tabs_container.cc','chrome/browser/ui/views/tabs/common/dragged_tabs_container.h','chrome/browser/ui/views/tabs/common/tab_group_view.h','components/tabs/public/tab_context_menu_command.h']
INST=['chrome/installer/setup/installer_state.cc','chrome/installer/setup/setup.rc']
DE={f:'0022-carpetas-de-pestanas.patch' for f in CARP}
DE.update({f:'0023-instalador-ventana-de-progreso.patch' for f in INST})
ESC=['chrome/browser/resources/settings/site_settings/ads_page.html','components/content_settings/core/browser/content_settings_pref.cc']
nuevos_parches={'0026-sincronizacion-inicio-y-pantallas-rumba.patch',CONF}
dueno={}; contenido={}; doble=set()
for p in sorted(glob.glob(P+'*.patch')):
    n=os.path.basename(p)
    if n in nuevos_parches: continue
    bs=bloques(open(p,encoding='utf-8',newline='').read()); contenido[n]=bs
    for b in bs:
        if b.startswith('diff --git'):
            f=nom(b)
            if f in dueno: doble.add(f)
            dueno[f]=n
arch={os.path.relpath(os.path.join(d,x),P+'archivos').replace('\\','/') for d,_,fs in os.walk(P+'archivos') for x in fs}
def limpio(b): return '\n'.join(l for l in b.split('\n') if not l.startswith('index '))
nuevo={n:[] for n in nuevos_parches}; tocados=set(); raros=[]
for f in g('diff','--name-only').split():
    if f=='chrome/VERSION': continue  # el número de cada publicación lo pone publicar.ps1
    if f.endswith(('.grd','.grdp','.xtb')) or f in doble: continue
    d=g('diff','--',f)
    if f in dueno:
        n=dueno[f]
        for i,b in enumerate(contenido[n]):
            if b.startswith('diff --git') and nom(b)==f and limpio(b)!=limpio(d):
                contenido[n][i]=d; tocados.add(n); print('cambia',n[:4],f)
    elif f in ESC:
        n='0018-escudos-contador-huecos-y-webs-peligrosas.patch'; contenido[n].append(d); tocados.add(n); print('anade',n[:4],f)
    elif f in arch: continue
    elif 'Binary files' in d or f.endswith(('.icon','.ico','.svg','icon.json')): raros.append(f)
    else:
        k=CONF if f.startswith((AJ,'chrome/browser/resources/extensions/','ui/webui/resources/cr_elements/','chrome/browser/ui/webui/extensions/')) else '0026-sincronizacion-inicio-y-pantallas-rumba.patch'
        nuevo[k].append(d); print('nuevo',k[:4],f)
for n in tocados: open(P+n,'w',encoding='utf-8',newline='').write(''.join(contenido[n]))
for n,bs in nuevo.items(): open(P+n,'w',encoding='utf-8',newline='').write(''.join(bs))
print('dobles',doble); print('sin tratar',raros)
for p in sorted(glob.glob(P+'*.patch')):
    r=subprocess.run(['git','-C',SRC,'apply','--reverse','--check',p],capture_output=True,text=True)
    if r.returncode: print('MAL',os.path.basename(p),r.stderr[:400])
