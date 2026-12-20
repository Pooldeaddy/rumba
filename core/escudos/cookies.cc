#include "rumba/escudos/cookies.h"

#include <string>
#include <string_view>

#include "base/functional/bind.h"
#include "base/functional/callback_helpers.h"
#include "base/location.h"
#include "base/strings/utf_string_conversions.h"
#include "base/task/single_thread_task_runner.h"
#include "base/time/time.h"
#include "base/values.h"
#include "chrome/browser/profiles/profile.h"
#include "chrome/common/chrome_isolated_world_ids.h"
#include "components/prefs/pref_service.h"
#include "content/public/browser/navigation_handle.h"
#include "content/public/browser/render_frame_host.h"
#include "content/public/browser/weak_document_ptr.h"
#include "content/public/browser/web_contents.h"
#include "rumba/escudos/estadisticas.h"

namespace rumba::escudos {
namespace {

// Va en un mundo aislado: la web no lo ve ni puede tocarlo. Mira la página
// cuando cambia (como mucho cada 400 ms) durante 20 s y para al pulsar.
constexpr char kScript[] = R"JS((()=>{
if (self.__rumbaCookies) return;
const estado = self.__rumbaCookies = {hecho: 0};
// Botones de rechazar de los gestores más usados.
const PROPIOS = [
 '#onetrust-reject-all-handler', '#didomi-notice-disagree-button',
 '#CybotCookiebotDialogBodyButtonDecline',
 '#CybotCookiebotDialogBodyLevelButtonLevelOptinDeclineAll',
 '.cky-btn-reject', '.cmplz-btn.cmplz-deny', '.iubenda-cs-reject-btn',
 '#truste-consent-required', '#cookie_action_close_header_reject',
 '.fc-cta-do-not-consent', 'button.sp_choice_type_REJECT_ALL',
 '#axeptio_btn_dismiss', '.osano-cm-denyAll', '#tarteaucitronAllDenied2',
 '.cmpboxbtnno', '#cookiescript_reject', '.cc-btn.cc-deny',
 '.cm-btn-decline', '[data-testid="uc-deny-all-button"]',
 'button[data-tid="banner-decline"]', '.sfc-reject-all',
 '#bnp_btn_reject', '.cookie-notice-reject', '#cn-refuse-cookie',
];
const TEXTO = new RegExp('^(' + [
 'rechazar( todo| todas?)?( las)?( cookies)?', 'rechazar y cerrar',
 'denegar( todo| todas?)?', 'no acepto', 'no aceptar',
 '(continuar|seguir) sin aceptar',
 '(aceptar |usar )?solo (las )?(cookies )?(necesarias|esenciales|imprescindibles|t[eé]cnicas)',
 'no consentir', 'reject( all)?( cookies)?', 'decline( all)?( cookies)?',
 'deny( all)?', 'refuse( all)?', 'i disagree', 'disagree',
 '(use )?(only )?(strictly )?(necessary|essential)( cookies)?( only)?',
 'continue without (accepting|agreeing)', 'refuser( tout)?', 'tout refuser',
 'continuer sans accepter', '(alle )?ablehnen',
 'nur (notwendige|erforderliche|essenzielle)( cookies)?',
 'rifiuta( tutto| tutti)?', 'continua senza accettare',
 'rejeitar( tudo| todos)?', 'recusar( tudo| todos)?',
 '(alles )?weigeren', 'rebutjar( tot| totes)?', 'baztertu',
].join('|') + ')$', 'i');
const AVISO = /cookie|consent|gdpr|rgpd|cmp|privac|didomi|onetrust|usercentrics|banner|notice|aviso/i;
const visible = e => {
  if (!e.getClientRects().length) return false;
  const s = getComputedStyle(e);
  return s.visibility !== 'hidden' && s.display !== 'none' && s.opacity !== '0';
};
const texto = e => (e.innerText || e.value || e.getAttribute('aria-label') || '')
  .replace(/[×✕✖]/g, '').replace(/\s+/g, ' ').trim();
// En un aviso: algún antepasado cercano se llama como uno, o es fijo y habla
// de cookies.
const enAviso = e => {
  for (let a = e.parentElement, i = 0; a && i < 10; a = a.parentElement, i++) {
    const nombre = (a.id || '') + ' ' + (typeof a.className === 'string' ? a.className : '') +
      ' ' + (a.getAttribute('aria-label') || '');
    if (AVISO.test(nombre)) return true;
    const p = getComputedStyle(a).position;
    if ((p === 'fixed' || p === 'sticky' || a.tagName === 'DIALOG' ||
         a.getAttribute('role') === 'dialog') && /cookie/i.test(a.textContent))
      return true;
  }
  return false;
};
// Raíces donde buscar: el documento y las sombras abiertas de los avisos
// (Usercentrics y otros van dentro de una).
const raices = () => {
  const r = [document];
  for (const e of document.querySelectorAll('body > *, [id*="usercentrics"], [id*="cmp"], [id*="consent"]'))
    if (e.shadowRoot) r.push(e.shadowRoot);
  return r;
};
const pulsar = e => { e.click(); estado.hecho = 1; parar(); };
const buscar = () => {
  for (const raiz of raices()) {
    for (const sel of PROPIOS) {
      const e = raiz.querySelector(sel);
      if (e && visible(e)) return pulsar(e);
    }
  }
  for (const raiz of raices()) {
    for (const e of raiz.querySelectorAll('button, a, [role="button"], input[type="button"], input[type="submit"]')) {
      const t = texto(e);
      if (t.length < 50 && TEXTO.test(t) && visible(e) && enAviso(e)) return pulsar(e);
    }
  }
};
let pendiente = 0, veces = 0, observador;
const parar = () => { if (observador) observador.disconnect(); observador = null; };
const pronto = () => {
  if (pendiente || estado.hecho) return;
  pendiente = setTimeout(() => { pendiente = 0; if (++veces > 50) return parar(); try { buscar(); } catch (e) {} }, 400);
};
observador = new MutationObserver(pronto);
observador.observe(document.documentElement || document, {childList: true, subtree: true});
setTimeout(parar, 20000);
pronto();
})();)JS";

// A los 21 s pregunta si se pulsó, para las estadísticas.
void Contar(content::WeakDocumentPtr documento) {
  content::RenderFrameHost* marco = documento.AsRenderFrameHostIfValid();
  if (!marco) {
    return;
  }
  marco->ExecuteJavaScriptInIsolatedWorld(
      u"self.__rumbaCookies ? self.__rumbaCookies.hecho : 0",
      base::BindOnce(
          [](content::WeakDocumentPtr documento, base::Value hecho) {
            content::RenderFrameHost* marco =
                documento.AsRenderFrameHostIfValid();
            if (!marco || hecho.GetIfInt().value_or(0) != 1) {
              return;
            }
            Profile* perfil = Profile::FromBrowserContext(
                marco->GetBrowserContext());
            if (perfil && !perfil->IsOffTheRecord()) {
              Sumar(perfil->GetPrefs(), Dato::kCookies, 1);
            }
          },
          documento),
      ISOLATED_WORLD_ID_CHROME_INTERNAL);
}

}  // namespace

void RechazarCookies(content::NavigationHandle* navegacion) {
  content::RenderFrameHost* marco = navegacion->GetRenderFrameHost();
  if (!marco) {
    return;
  }
  Profile* perfil = Profile::FromBrowserContext(
      navegacion->GetWebContents()->GetBrowserContext());
  if (!perfil || !perfil->GetPrefs()->GetBoolean(kPrefRechazarCookies)) {
    return;
  }
  marco->ExecuteJavaScriptInIsolatedWorld(base::UTF8ToUTF16(std::string_view(kScript)),
                                          base::DoNothing(),
                                          ISOLATED_WORLD_ID_CHROME_INTERNAL);
  base::SingleThreadTaskRunner::GetCurrentDefault()->PostDelayedTask(
      FROM_HERE, base::BindOnce(&Contar, marco->GetWeakDocumentPtr()),
      base::Seconds(21));
}

}  // namespace rumba::escudos
