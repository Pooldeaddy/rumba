#include "rumba/asistente/pagina.h"

#include <string_view>
#include <utility>

#include "base/functional/bind.h"
#include "base/json/json_writer.h"
#include "base/strings/strcat.h"
#include "base/strings/string_number_conversions.h"
#include "base/strings/utf_string_conversions.h"
#include "base/strings/string_util.h"
#include "chrome/common/chrome_isolated_world_ids.h"
#include "components/pdf/browser/pdf_document_helper.h"
#include "content/public/browser/render_frame_host.h"
#include "content/public/browser/web_contents.h"
#include "url/gurl.h"

namespace rumba::asistente {
namespace {

// Los elementos leídos se guardan en el mundo aparte, en rumbaElementos, para
// actuar luego justo sobre ellos. `sensible` decide qué no se toca nunca.
constexpr char kComun[] = R"js(
  const limpio = (t, n) => String(t || '').replace(/\s+/g, ' ').trim()
      .slice(0, n);
  const sensible = e => {
    if (!(e instanceof HTMLInputElement)) return false;
    const auto = (e.autocomplete || '').toLowerCase();
    const pistas = [e.name, e.id, e.placeholder, auto].join(' ').toLowerCase();
    return ['password', 'file', 'hidden'].includes(e.type) ||
        /\bcc-|password|one-time-code/.test(auto) ||
        /passw|contrase|cvv|cvc|card.?num|num.?tarjeta|\biban\b|\bpin\b/
            .test(pistas);
  };
  const nombre = e => {
    const porId = (e.getAttribute('aria-labelledby') || '').split(/\s+/)
        .map(i => i && document.getElementById(i)?.innerText).join(' ');
    const etiqueta = e.labels && e.labels.length ? e.labels[0].innerText : '';
    const boton = e instanceof HTMLInputElement &&
        ['submit', 'button', 'reset'].includes(e.type) ? e.value : '';
    const campo = e.matches('input,textarea,select');
    return limpio(e.getAttribute('aria-label') || limpio(porId, 120) ||
        etiqueta || boton || (campo ? '' : e.innerText) || e.placeholder ||
        e.title || e.querySelector?.('img[alt]')?.alt || e.name, 100);
  };
)js";

constexpr char kLeer[] = R"js(
  const visible = e => {
    const c = e.getBoundingClientRect();
    return c.width > 1 && c.height > 1 &&
        (!e.checkVisibility || e.checkVisibility({visibilityProperty: true}));
  };
  const tipo = e => {
    const rol = e.getAttribute('role') || '';
    if (e.isContentEditable || e.matches('textarea')) return 'campo de texto';
    if (e instanceof HTMLInputElement) {
      if (['submit', 'button', 'reset', 'image'].includes(e.type))
        return 'botón';
      if (['checkbox', 'radio'].includes(e.type))
        return 'casilla' + (e.checked ? ' marcada' : '');
      return 'campo de texto';
    }
    if (e.matches('select')) return 'lista';
    if (e.matches('a[href]') || rol === 'link') return 'enlace';
    return 'botón';
  };
  const cerca = [], lejos = [];
  let vistos = 0;
  for (const e of document.querySelectorAll(
      'a[href],button,input,textarea,select,summary,[contenteditable=""],' +
      '[contenteditable=true],[role=button],[role=link],[role=tab],' +
      '[role=menuitem],[role=checkbox],[role=option]')) {
    if (cerca.length >= 150 || ++vistos > 3000) break;
    if (e.disabled || sensible(e) || !visible(e) || !nombre(e)) continue;
    const c = e.getBoundingClientRect();
    (c.bottom > 0 && c.top < innerHeight ? cerca : lejos).push(e);
  }
  globalThis.rumbaElementos = cerca.concat(lejos).slice(0, 150);
  const conValor = e => e.matches('input,textarea,select') && e.value &&
      tipo(e) !== 'botón' && !tipo(e).startsWith('casilla');
  const elementos = globalThis.rumbaElementos.map((e, i) => ({
    id: i + 1,
    tipo: tipo(e),
    texto: nombre(e) + (conValor(e) ? ' = ' + limpio(e.value, 60) : ''),
  }));
  // Lo principal de la página, si está marcado y es una parte grande.
  const todo = document.body ? document.body.innerText : '';
  let texto = todo;
  for (const s of ['article', 'main', '[role=main]']) {
    const partes = document.querySelectorAll(s);
    if (partes.length === 1 &&
        partes[0].innerText.length > Math.max(600, todo.length * 0.3)) {
      texto = partes[0].innerText;
      break;
    }
  }
  return {
    titulo: limpio(document.title, 300),
    url: location.href,
    seleccion: String(getSelection() || '').slice(0, 20000),
    texto: texto.replace(/[ \t ]+/g, ' ')
        .replace(/\s*\n\s*\n\s*/g, '\n\n').trim().slice(0, 200000),
    elementos,
  };
)js";

constexpr char kBuscar[] = R"js(
  const e = (globalThis.rumbaElementos || [])[NUMERO - 1];
  if (!e || !e.isConnected)
    return {resultado: 'Ese elemento ya no está en la página. Vuelve a leerla.'};
  if (sensible(e))
    return {resultado: 'Es un dato delicado: tiene que hacerlo el usuario.'};
  e.scrollIntoView({block: 'center'});
)js";

constexpr char kPulsar[] = R"js(
  const enlace = e.closest('a[href]');
  if (enlace && /^https?:/.test(enlace.href) && enlace.target &&
      !['_self', '_top', '_parent'].includes(enlace.target)) {
    return {resultado: 'Abierto en una pestaña nueva: ' + enlace.href,
            abrir: enlace.href};
  }
  e.focus?.();
  e.click();
  return {resultado: 'Pulsado: ' + nombre(e)};
)js";

constexpr char kEscribir[] = R"js(
  const enviar = ENVIAR, texto = TEXTO;
  e.focus();
  if (e instanceof HTMLSelectElement) {
    const buscado = texto.trim().toLowerCase();
    const opciones = [...e.options];
    const o = opciones.find(o => o.value === texto) ||
        opciones.find(o => limpio(o.text, 200).toLowerCase() === buscado) ||
        opciones.find(o => o.text.toLowerCase().includes(buscado));
    if (!o) return {resultado: 'Esa opción no está. Hay: ' +
        opciones.slice(0, 40).map(o => limpio(o.text, 60)).join(' | ')};
    e.value = o.value;
  } else if (e.isContentEditable) {
    document.execCommand('selectAll');
    document.execCommand('insertText', false, texto);
  } else if (e.matches('input,textarea')) {
    if (e.readOnly) return {resultado: 'Ese campo no se puede escribir.'};
    e.value = texto;
  } else {
    return {resultado: 'Eso no es un campo de texto.'};
  }
  e.dispatchEvent(new InputEvent('input', {bubbles: true}));
  e.dispatchEvent(new Event('change', {bubbles: true}));
  if (enviar) {
    const tecla = {key: 'Enter', code: 'Enter', keyCode: 13, which: 13,
                   bubbles: true, cancelable: true};
    const sigue = e.dispatchEvent(new KeyboardEvent('keydown', tecla));
    e.dispatchEvent(new KeyboardEvent('keyup', tecla));
    if (sigue && e.form) e.form.requestSubmit();
  }
  return {resultado: 'Escrito en ' + nombre(e) + (enviar ? ' y enviado' : '')};
)js";

constexpr char kDesplazar[] = R"js(
  const antes = scrollY;
  scrollBy({top: SENTIDO * innerHeight * 0.85, behavior: 'instant'});
  if (scrollY === antes) return {resultado: 'No se puede bajar o subir más.'};
  const alto = Math.max(1, document.documentElement.scrollHeight);
  return {resultado: 'Desplazada. Se ve del ' +
      Math.round(100 * scrollY / alto) + ' % al ' +
      Math.round(100 * (scrollY + innerHeight) / alto) + ' %.'};
)js";

std::string Con(std::string codigo,
                std::string_view marca,
                std::string_view valor) {
  const size_t sitio = codigo.find(marca);
  if (sitio != std::string::npos) {
    codigo.replace(sitio, marca.size(), valor);
  }
  return codigo;
}

base::DictValue Resultado(std::string_view texto) {
  base::DictValue datos;
  datos.Set("resultado", texto);
  return datos;
}

}  // namespace

Pagina::Pagina() = default;
Pagina::~Pagina() = default;

// static
bool Pagina::SePuedeLeer(content::WebContents* contenido) {
  if (!contenido) {
    return false;
  }
  const GURL& url = contenido->GetLastCommittedURL();
  return (url.SchemeIsHTTPOrHTTPS() || url.SchemeIsFile()) &&
         contenido->GetPrimaryMainFrame()->IsRenderFrameLive() &&
         !contenido->GetPrimaryMainFrame()->IsErrorDocument();
}

// static
bool Pagina::EsPdf(content::WebContents* contenido) {
  return contenido && contenido->GetContentsMimeType() == "application/pdf";
}

namespace {

// Un PDF se lee página a página con el visor de PDF de Chromium, hasta 150
// páginas o 200.000 letras. Tres páginas seguidas vacías (o el final) cortan.
constexpr int kMaxPaginasPdf = 150;
constexpr size_t kMaxTextoPdf = 200000;

struct LecturaPdf {
  base::WeakPtr<content::WebContents> contenido;
  std::u16string texto;
  int pagina = 0;
  int vacias = 0;
  base::OnceCallback<void(base::DictValue)> listo;
};

void TerminarPdf(std::unique_ptr<LecturaPdf> lectura) {
  base::DictValue datos;
  if (lectura->contenido) {
    datos.Set("titulo", base::UTF16ToUTF8(lectura->contenido->GetTitle()));
    datos.Set("url", lectura->contenido->GetLastCommittedURL().spec());
  }
  std::string texto = base::UTF16ToUTF8(lectura->texto);
  if (texto.size() > kMaxTextoPdf) {
    texto.resize(kMaxTextoPdf);
  }
  datos.Set("seleccion", "");
  datos.Set("texto", std::move(texto));
  datos.Set("elementos", base::ListValue());
  datos.Set("pdf", lectura->pagina);
  std::move(lectura->listo).Run(std::move(datos));
}

void SiguientePagina(std::unique_ptr<LecturaPdf> lectura) {
  pdf::PDFDocumentHelper* ayudante =
      lectura->contenido ? pdf::PDFDocumentHelper::MaybeGetForFullPagePdf(
                               *lectura->contenido)
                         : nullptr;
  if (!ayudante || lectura->pagina >= kMaxPaginasPdf ||
      lectura->vacias >= 3 || lectura->texto.size() >= kMaxTextoPdf) {
    TerminarPdf(std::move(lectura));
    return;
  }
  const int pagina = lectura->pagina;
  ayudante->GetPageText(
      pagina, base::BindOnce(
                  [](std::unique_ptr<LecturaPdf> lectura,
                     const std::u16string& texto) {
                    ++lectura->pagina;
                    if (base::TrimWhitespace(texto, base::TRIM_ALL).empty()) {
                      ++lectura->vacias;
                    } else {
                      lectura->vacias = 0;
                      lectura->texto += u"\n\n[Página " +
                                        base::NumberToString16(lectura->pagina) +
                                        u"]\n" + texto;
                    }
                    SiguientePagina(std::move(lectura));
                  },
                  std::move(lectura)));
}

}  // namespace

void Pagina::Leer(content::WebContents* contenido,
                  base::OnceCallback<void(base::DictValue)> listo) {
  if (!SePuedeLeer(contenido)) {
    std::move(listo).Run({});
    return;
  }
  if (EsPdf(contenido)) {
    // En un PDF no se puede pulsar ni escribir: solo leer.
    leido_ = content::WeakDocumentPtr();
    pdf::PDFDocumentHelper* ayudante =
        pdf::PDFDocumentHelper::MaybeGetForFullPagePdf(*contenido);
    auto lectura = std::make_unique<LecturaPdf>();
    lectura->contenido = contenido->GetWeakPtr();
    lectura->listo = std::move(listo);
    if (!ayudante) {
      TerminarPdf(std::move(lectura));
      return;
    }
    // Espera a que el PDF termine de cargar (si ya está, sigue al momento).
    ayudante->RegisterForDocumentLoadComplete(
        base::BindOnce(&SiguientePagina, std::move(lectura)));
    return;
  }
  content::RenderFrameHost* const marco = contenido->GetPrimaryMainFrame();
  leido_ = marco->GetWeakDocumentPtr();
  Ejecutar(marco, kLeer, std::move(listo));
}

void Pagina::Pulsar(content::WebContents* contenido,
                    int elemento,
                    AlActuar listo) {
  Actuar(contenido,
         base::StrCat({Con(kBuscar, "NUMERO", base::NumberToString(elemento)),
                       kPulsar}),
         std::move(listo));
}

void Pagina::Escribir(content::WebContents* contenido,
                      int elemento,
                      const std::string& texto,
                      bool enviar,
                      AlActuar listo) {
  // Como JSON: un literal de JavaScript seguro, sea cual sea el texto.
  const std::string literal =
      base::WriteJson(base::Value(texto)).value_or("\"\"");
  Actuar(contenido,
         base::StrCat(
             {Con(kBuscar, "NUMERO", base::NumberToString(elemento)),
              Con(Con(kEscribir, "ENVIAR", enviar ? "true" : "false"), "TEXTO",
                  literal)}),
         std::move(listo));
}

void Pagina::Desplazar(content::WebContents* contenido,
                       bool abajo,
                       AlActuar listo) {
  Actuar(contenido, Con(kDesplazar, "SENTIDO", abajo ? "1" : "-1"),
         std::move(listo));
}

void Pagina::Actuar(content::WebContents* contenido,
                    const std::string& codigo,
                    AlActuar listo) {
  content::RenderFrameHost* const leido = leido_.AsRenderFrameHostIfValid();
  if (!leido || !SePuedeLeer(contenido) || EsPdf(contenido) ||
      contenido->GetPrimaryMainFrame() != leido) {
    std::move(listo).Run(Resultado(
        "La página ha cambiado desde que se leyó. Vuelve a leerla."));
    return;
  }
  Ejecutar(leido, codigo, std::move(listo));
}

void Pagina::Ejecutar(content::RenderFrameHost* marco,
                      const std::string& codigo,
                      AlActuar listo) {
  marco->ExecuteJavaScriptInIsolatedWorld(
      base::UTF8ToUTF16(
          base::StrCat({"(() => {'use strict';", kComun, codigo, "})()"})),
      base::BindOnce(
          [](AlActuar listo, base::Value valor) {
            std::move(listo).Run(valor.is_dict()
                                     ? std::move(valor).TakeDict()
                                     : Resultado("No se ha podido hacer."));
          },
          std::move(listo)),
      ISOLATED_WORLD_ID_CHROME_INTERNAL);
}

}  // namespace rumba::asistente
