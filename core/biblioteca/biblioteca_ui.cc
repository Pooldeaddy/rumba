#include "rumba/biblioteca/biblioteca_ui.h"

#include <algorithm>
#include <optional>
#include <string>
#include <utility>
#include <vector>

#include "base/functional/bind.h"
#include "base/memory/raw_ptr.h"
#include "base/memory/weak_ptr.h"
#include "base/base64.h"
#include "base/strings/strcat.h"
#include "base/strings/string_util.h"
#include "base/strings/stringprintf.h"
#include "base/strings/utf_string_conversions.h"
#include "mojo/public/cpp/bindings/callback_helpers.h"
#include "rumba/recordar/recordar.h"
#include "base/uuid.h"
#include "chrome/browser/platform_util.h"
#include "chrome/browser/profiles/profile.h"
#include "chrome/browser/ui/browser_window/public/browser_window_interface.h"
#include "chrome/browser/ui/navigator/browser_navigator.h"
#include "chrome/browser/ui/navigator/browser_navigator_params.h"
#include "chrome/browser/ui/tabs/tab_strip_model.h"
#include "chrome/browser/ui/webui/favicon_source.h"
#include "chrome/common/webui_url_constants.h"
#include "components/favicon_base/favicon_url_parser.h"
#include "components/prefs/pref_change_registrar.h"
#include "components/prefs/pref_service.h"
#include "content/public/browser/url_data_source.h"
#include "rumba/aspecto/aspecto.h"
#include "rumba/idioma/idioma.h"
#include "rumba/importar_arc/aviso.h"
#include "rumba/recordatorios/interpretar.h"
#include "ui/gfx/color_utils.h"
#include "rumba/atajos/atajos.h"
#include "components/tab_groups/tab_group_color.h"
#include "components/tabs/public/tab_interface.h"
#include "content/public/browser/web_contents.h"
#include "content/public/browser/web_ui.h"
#include "content/public/browser/web_ui_data_source.h"
#include "mojo/public/cpp/bindings/remote.h"
#include "rumba/archivo/archivo.h"
#include "rumba/asistente/ajustes.h"
#include "rumba/biblioteca/abrir.h"
#include "rumba/biblioteca/descargas.h"
#include "rumba/captura/captura.h"
#include "rumba/enlaces/reglas.h"
#include "rumba/escudos/cookies.h"
#include "rumba/escudos/estadisticas.h"
#include "rumba/espacios/modelo_espacios.h"
#include "rumba/grit/rumba_paginas_resources.h"
#include "rumba/grit/rumba_paginas_resources_map.h"
#include "rumba/calendario/calendario.h"
#include "rumba/notas/notas.h"
#include "rumba/preferencias/preferencias.h"
#include "rumba/recordatorios/recordatorios.h"
#include "rumba/sesiones/sesiones_ventana.h"
#include "components/qr_code_generator/qr_code_generator.h"
#include "rumba/sincro/servicio.h"
#include "ui/base/mojom/window_open_disposition.mojom.h"
#include "ui/base/page_transition_types.h"
#include "ui/webui/webui_util.h"
#include "url/gurl.h"

namespace rumba {
namespace {

namespace mojom = biblioteca::mojom;

std::string ColorCss(tab_groups::TabGroupColorId color) {
  switch (color) {
    case tab_groups::TabGroupColorId::kGrey:
      return "#8A949E";
    case tab_groups::TabGroupColorId::kBlue:
      return "#3B82F6";
    case tab_groups::TabGroupColorId::kRed:
      return "#E5484D";
    case tab_groups::TabGroupColorId::kYellow:
      return "#E2A400";
    case tab_groups::TabGroupColorId::kGreen:
      return "#2F9E5F";
    case tab_groups::TabGroupColorId::kPink:
      return "#E2559F";
    case tab_groups::TabGroupColorId::kPurple:
      return "#8E5CF0";
    case tab_groups::TabGroupColorId::kCyan:
      return "#0FA3B1";
    case tab_groups::TabGroupColorId::kOrange:
      return "#F27A3A";
    default:
      return "#8A949E";
  }
}

mojom::ColoresPtr LeerColores(const PrefService* prefs) {
  const auto css = [](SkColor color) {
    return base::StringPrintf("#%06X", color & 0xFFFFFF);
  };
  const Paleta paleta = LeerAspecto(prefs).paleta;
  // El segundo es el color del degradado que no es el acento.
  const SkColor segundo =
      paleta.inicio == paleta.acento ? paleta.fin : paleta.inicio;
  // Blanco mientras se lea, como en el resto de Rumba.
  const SkColor sobre =
      color_utils::GetContrastRatio(paleta.acento, SK_ColorWHITE) >= 3.0f
          ? SK_ColorWHITE
          : SkColorSetRGB(0x1E, 0x1B, 0x24);
  return mojom::Colores::New(css(paleta.acento), css(segundo), css(sobre));
}

class BibliotecaHandler : public mojom::PageHandler,
                          public sincro::Servicio::Observador {
 public:
  BibliotecaHandler(mojo::PendingRemote<mojom::Page> page,
                    mojo::PendingReceiver<mojom::PageHandler> receiver,
                    content::WebContents* contenido)
      : page_(std::move(page)),
        receiver_(this, std::move(receiver)),
        contenido_(contenido),
        perfil_(Profile::FromBrowserContext(contenido->GetBrowserContext())),
        descargas_(contenido, base::BindRepeating(
                                  [](mojo::Remote<mojom::Page>* page) {
                                    (*page)->CambioDescargas();
                                  },
                                  base::Unretained(&page_))) {
    aviso_archivo_ = archivo::AlCambiar(
        perfil_, base::BindRepeating(
                     [](mojo::Remote<mojom::Page>* page) {
                       (*page)->CambioArchivo();
                     },
                     base::Unretained(&page_)));
    aviso_notas_ = notas::AlCambiar(
        perfil_, base::BindRepeating(
                     [](mojo::Remote<mojom::Page>* page) {
                       (*page)->CambioNotas();
                     },
                     base::Unretained(&page_)));
    if (sincro::Servicio* servicio = Sincro()) {
      servicio->AnadirObservador(this);
    }
    preferencias_.Init(perfil_->GetPrefs());
    for (const char* pref : {kPrefPaleta, kPrefColor}) {
      preferencias_.Add(
          pref, base::BindRepeating(&BibliotecaHandler::MandarColores,
                                    base::Unretained(this)));
    }
    auto cambio_calendario = base::BindRepeating(
        [](mojo::Remote<mojom::Page>* page) { (*page)->CambioCalendario(); },
        base::Unretained(&page_));
    if (!perfil_->IsOffTheRecord()) {
      aviso_recordatorios_ =
          recordatorios::AlCambiar(perfil_, cambio_calendario);
    }
    if (calendario::Calendarios* calendarios =
            calendario::Calendarios::De(perfil_)) {
      aviso_calendario_ = calendarios->AlCambiar(cambio_calendario);
    }
  }
  BibliotecaHandler(const BibliotecaHandler&) = delete;
  BibliotecaHandler& operator=(const BibliotecaHandler&) = delete;
  ~BibliotecaHandler() override {
    if (sincro::Servicio* servicio = Sincro()) {
      servicio->QuitarObservador(this);
    }
  }

  void ObtenerSincro(ObtenerSincroCallback callback) override {
    sincro::Servicio* const servicio = Sincro();
    if (!servicio) {
      std::move(callback).Run(mojom::Sincro::New(
          0, 0, std::string(), std::vector<uint8_t>(), 0,
          std::vector<mojom::DispositivoSincroPtr>(),
          std::vector<mojom::ExtensionQueFaltaPtr>()));
      return;
    }
    std::vector<mojom::ExtensionQueFaltaPtr> extensiones;
    for (auto& [id, nombre] : servicio->ExtensionesQueFaltan()) {
      extensiones.push_back(mojom::ExtensionQueFalta::New(id, nombre));
    }
    const std::string codigo = servicio->Codigo();
    std::vector<uint8_t> qr;
    int32_t lado = 0;
    if (!codigo.empty()) {
      // El QR lleva delante «rumba-sincro:», para reconocerlo al leerlo.
      const std::string texto = "rumba-sincro:" + codigo;
      auto generado =
          qr_code_generator::GenerateCode(base::as_byte_span(texto));
      if (generado.has_value()) {
        lado = generado->qr_size;
        qr.reserve(generado->data.size());
        for (uint8_t modulo : generado->data) {
          qr.push_back(modulo & 1);
        }
      }
    }
    std::vector<mojom::DispositivoSincroPtr> dispositivos;
    if (!codigo.empty()) {
      for (const sincro::Servicio::Dispositivo& d :
           servicio->Dispositivos()) {
        dispositivos.push_back(mojom::DispositivoSincro::New(
            d.id, d.nombre, d.sistema,
            d.visto.is_null() ? 0.0 : d.visto.InMillisecondsFSinceUnixEpoch(),
            d.este, d.conectado));
      }
    }
    std::move(callback).Run(mojom::Sincro::New(
        static_cast<int32_t>(servicio->estado()), servicio->otros(), codigo,
        std::move(qr), lado, std::move(dispositivos), std::move(extensiones)));
  }

  void RenombrarDispositivo(const std::string& nombre) override {
    if (sincro::Servicio* servicio = Sincro()) {
      servicio->Renombrar(nombre);
    }
  }

  void QuitarDispositivo(const std::string& id) override {
    if (sincro::Servicio* servicio = Sincro()) {
      servicio->Quitar(id);
    }
  }

  void CrearCadena() override {
    if (sincro::Servicio* servicio = Sincro()) {
      servicio->Crear();
    }
  }

  void UnirseCadena(const std::string& codigo,
                    UnirseCadenaCallback callback) override {
    sincro::Servicio* const servicio = Sincro();
    std::move(callback).Run(servicio && servicio->Unirse(codigo));
  }

  void SalirCadena() override {
    if (sincro::Servicio* servicio = Sincro()) {
      servicio->Salir();
    }
  }

  void MostrarRegistroSincro() override {
    if (sincro::Servicio* servicio = Sincro()) {
      platform_util::ShowItemInFolder(perfil_, servicio->RutaDelRegistro());
    }
  }

  // sincro::Servicio::Observador:
  void AlCambiarEstado() override { page_->CambioSincro(); }

  void ObtenerCalendario(double desde,
                         double hasta,
                         ObtenerCalendarioCallback callback) override {
    const base::Time inicio = base::Time::FromMillisecondsSinceUnixEpoch(desde);
    const base::Time fin = base::Time::FromMillisecondsSinceUnixEpoch(hasta);
    std::vector<mojom::EventoCalendarioPtr> eventos;
    std::string error;
    if (calendario::Calendarios* calendarios =
            calendario::Calendarios::De(perfil_)) {
      for (calendario::Evento& e : calendarios->Eventos(inicio, fin)) {
        eventos.push_back(mojom::EventoCalendario::New(
            std::move(e.titulo), e.inicio.InMillisecondsFSinceUnixEpoch(),
            e.fin.InMillisecondsFSinceUnixEpoch(), e.todo_el_dia,
            std::move(e.lugar), std::move(e.enlace),
            std::move(e.calendario)));
      }
      error = calendarios->error();
    }
    if (perfil_->IsOffTheRecord()) {
      std::move(callback).Run(std::move(eventos), {}, error);
      return;
    }
    recordatorios::Obtener(
        perfil_,
        base::BindOnce(
            [](ObtenerCalendarioCallback callback,
               std::vector<mojom::EventoCalendarioPtr> eventos,
               std::string error, base::Time inicio, base::Time fin,
               std::vector<recordatorios::Recordatorio> todos) {
              std::vector<mojom::RecordatorioCalPtr> lista;
              for (recordatorios::Recordatorio& r : todos) {
                if (r.cuando < inicio || r.cuando >= fin) {
                  continue;
                }
                lista.push_back(mojom::RecordatorioCal::New(
                    std::move(r.id), std::move(r.texto),
                    r.cuando.InMillisecondsFSinceUnixEpoch(),
                    std::move(r.url), r.hecho));
              }
              std::move(callback).Run(std::move(eventos), std::move(lista),
                                      error);
            },
            std::move(callback), std::move(eventos), std::move(error), inicio,
            fin));
  }

  void GuardarRecordatorio(mojom::RecordatorioCalPtr nuevo,
                           GuardarRecordatorioCallback callback) override {
    if (perfil_->IsOffTheRecord()) {
      std::move(callback).Run(std::string());
      return;
    }
    // Se mira el que había para no perder su espacio ni si ya avisó.
    recordatorios::Obtener(
        perfil_,
        base::BindOnce(
            [](Profile* perfil, mojom::RecordatorioCalPtr nuevo,
               GuardarRecordatorioCallback callback,
               std::vector<recordatorios::Recordatorio> todos) {
              recordatorios::Recordatorio r;
              if (!nuevo->id.empty()) {
                auto antes =
                    std::ranges::find(todos, nuevo->id,
                                      &recordatorios::Recordatorio::id);
                if (antes == todos.end()) {
                  std::move(callback).Run(std::string());
                  return;
                }
                r = std::move(*antes);
              } else {
                r.url = nuevo->url;
              }
              const base::Time cuando =
                  base::Time::FromMillisecondsSinceUnixEpoch(nuevo->cuando);
              if (cuando != r.cuando && cuando > base::Time::Now()) {
                r.avisado = false;
              }
              r.texto = nuevo->texto;
              r.cuando = cuando;
              r.hecho = nuevo->hecho;
              std::move(callback).Run(
                  recordatorios::Guardar(perfil, std::move(r)));
            },
            perfil_, std::move(nuevo), std::move(callback)));
  }

  void CrearRecordatorio(const std::string& texto,
                         CrearRecordatorioCallback callback) override {
    const std::u16string escrito(base::TrimWhitespace(
        base::UTF8ToUTF16(texto.substr(0, 500)), base::TRIM_ALL));
    if (perfil_->IsOffTheRecord() || escrito.empty()) {
      std::move(callback).Run(0);
      return;
    }
    const base::Time ahora = base::Time::Now();
    // Vale con «recuérdame» delante o sin él.
    std::optional<recordatorios::Interpretado> r =
        recordatorios::Interpretar(escrito, ahora);
    if (!r) {
      r = recordatorios::Interpretar(
          base::StrCat({idioma::Texto(u"recuérdame ", u"remind me to "),
                        escrito}),
          ahora);
    }
    recordatorios::Recordatorio nuevo;
    nuevo.texto =
        base::UTF16ToUTF8(r && !r->que.empty() ? r->que : escrito);
    const std::optional<base::Time> cuando =
        r && r->cuando ? r->cuando : recordatorios::Dia(ahora, 1, 9, 0);
    if (!cuando) {
      std::move(callback).Run(0);
      return;
    }
    nuevo.cuando = *cuando;
    recordatorios::Guardar(perfil_, std::move(nuevo));
    std::move(callback).Run(cuando->InMillisecondsFSinceUnixEpoch());
  }

  void BorrarRecordatorio(const std::string& id) override {
    recordatorios::Borrar(perfil_, id);
  }

  void ObtenerEnlacesCalendario(
      ObtenerEnlacesCalendarioCallback callback) override {
    std::vector<std::string> enlaces;
    for (const base::Value& v :
         perfil_->GetPrefs()->GetList(kEnlacesCalendario)) {
      if (v.is_string()) {
        enlaces.push_back(v.GetString());
      }
    }
    std::move(callback).Run(std::move(enlaces));
  }

  void PonerEnlacesCalendario(const std::vector<std::string>& enlaces,
                              PonerEnlacesCalendarioCallback callback) override {
    base::ListValue lista;
    std::vector<std::string> buenos;
    for (const std::string& enlace : enlaces) {
      const GURL url = calendario::Calendarios::Normalizar(enlace);
      if (url.is_valid() &&
          std::ranges::find(buenos, url.spec()) == buenos.end()) {
        buenos.push_back(url.spec());
        lista.Append(url.spec());
      }
    }
    if (!perfil_->IsOffTheRecord()) {
      perfil_->GetPrefs()->SetList(kEnlacesCalendario, std::move(lista));
    }
    std::move(callback).Run(std::move(buenos));
  }

  // mojom::PageHandler:
  void ObtenerArchivo(ObtenerArchivoCallback callback) override {
    archivo::Obtener(
        perfil_,
        base::BindOnce(
            [](ObtenerArchivoCallback callback,
               std::vector<archivo::Archivada> todas) {
              std::vector<mojom::ArchivadaPtr> lista;
              for (archivo::Archivada& a : todas) {
                lista.push_back(mojom::Archivada::New(
                    std::move(a.id), std::move(a.titulo), std::move(a.url),
                    std::move(a.espacio),
                    a.fecha.InMillisecondsFSinceUnixEpoch()));
              }
              std::move(callback).Run(std::move(lista));
            },
            std::move(callback)));
  }

  void Recuperar(const std::string& id,
                 const std::string& url,
                 const std::string& espacio) override {
    if (BrowserWindowInterface* ventana = Ventana()) {
      TabStripModel* const modelo = ventana->GetTabStripModel();
      if (const auto destino =
              espacios::Buscar(modelo, base::UTF8ToUTF16(espacio));
          destino && destino != modelo->GetFocusedGroup()) {
        modelo->EnterFocusMode(*destino);
      }
      AbrirDireccion(url);
      archivo::Quitar(perfil_, {id});
    }
  }

  void QuitarArchivadas(const std::vector<std::string>& ids) override {
    archivo::Quitar(perfil_, ids);
  }

  void VaciarArchivo() override { archivo::Vaciar(perfil_); }

  void ObtenerNotas(ObtenerNotasCallback callback) override {
    notas::Obtener(
        perfil_, base::BindOnce(
                     [](ObtenerNotasCallback callback,
                        std::vector<notas::Nota> todas) {
                       std::vector<mojom::NotaPtr> lista;
                       for (notas::Nota& n : todas) {
                         lista.push_back(mojom::Nota::New(
                             std::move(n.id), std::move(n.titulo),
                             std::move(n.texto), std::move(n.url),
                             n.fecha.InMillisecondsFSinceUnixEpoch(),
                             std::move(n.imagen)));
                       }
                       std::move(callback).Run(std::move(lista));
                     },
                     std::move(callback)));
  }

  void GuardarNota(mojom::NotaPtr nota,
                   GuardarNotaCallback callback) override {
    std::move(callback).Run(notas::Guardar(
        perfil_, {.id = nota->id,
                  .titulo = nota->titulo,
                  .texto = nota->texto,
                  .url = nota->url,
                  .imagen = nota->imagen}));
  }

  void BorrarNota(const std::string& id) override {
    notas::Borrar(perfil_, id);
    // Si llevaba captura, se va con ella.
    captura::BorrarImagen(perfil_->GetPath(), id);
  }

  void ObtenerCaptura(ObtenerCapturaCallback callback) override {
    captura::LeerPendiente(
        perfil_->GetPath(),
        base::BindOnce(
            [](ObtenerCapturaCallback callback, captura::Pendiente p) {
              std::move(callback).Run(mojom::Captura::New(
                  base::Base64Encode(p.png), std::move(p.titulo),
                  std::move(p.url)));
            },
            std::move(callback)));
  }

  void GuardarCaptura(mojom::CapturaPtr datos,
                      GuardarCapturaCallback callback) override {
    std::optional<std::vector<uint8_t>> png = base::Base64Decode(datos->png);
    if (!png || png->empty() || perfil_->IsOffTheRecord()) {
      std::move(callback).Run(std::string());
      return;
    }
    const GURL url(datos->url);
    notas::Nota nota;
    // El título lo pone la página («Captura de …»), en su idioma.
    nota.titulo = datos->titulo;
    nota.url = url.SchemeIsHTTPOrHTTPS() ? url.spec() : std::string();
    // La nota y su imagen llevan el mismo id.
    nota.id = base::Uuid::GenerateRandomV4().AsLowercaseString();
    nota.imagen = nota.id;
    captura::GuardarImagen(perfil_->GetPath(), nota.id, std::move(*png));
    std::move(callback).Run(notas::Guardar(perfil_, std::move(nota)));
  }

  void ObtenerImagen(const std::string& id,
                     ObtenerImagenCallback callback) override {
    captura::LeerImagen(
        perfil_->GetPath(), id,
        base::BindOnce(
            [](ObtenerImagenCallback callback, std::vector<uint8_t> png) {
              std::move(callback).Run(base::Base64Encode(png));
            },
            std::move(callback)));
  }

  void AbrirDireccion(const std::string& direccion) override {
    const GURL url(direccion);
    BrowserWindowInterface* const ventana = Ventana();
    if (!ventana || !url.SchemeIsHTTPOrHTTPS()) {
      return;
    }
    NavigateParams params(ventana, url, ui::PAGE_TRANSITION_AUTO_BOOKMARK);
    params.disposition = ui::mojom::WindowOpenDisposition::kNewForegroundTab;
    Navigate(&params);
  }

  void ObtenerEspacios(ObtenerEspaciosCallback callback) override {
    std::vector<mojom::EspacioPtr> lista;
    if (BrowserWindowInterface* ventana = Ventana()) {
      for (const espacios::Espacio& e :
           espacios::Lista(ventana->GetTabStripModel())) {
        lista.push_back(mojom::Espacio::New(
            e.id.ToString(), base::UTF16ToUTF8(e.nombre), ColorCss(e.color),
            e.activo, e.pestanas, sesiones::TieneSesionPropia(e.id)));
      }
    }
    std::move(callback).Run(std::move(lista));
  }

  void PonerSesionPropia(const std::string& id, bool propia) override {
    BrowserWindowInterface* const ventana = Ventana();
    if (!ventana) {
      return;
    }
    TabStripModel* const modelo = ventana->GetTabStripModel();
    for (const espacios::Espacio& e : espacios::Lista(modelo)) {
      if (e.id.ToString() == id) {
        sesiones::PonerSesionPropia(modelo, e.id, propia);
        return;
      }
    }
  }

  void ObtenerReglas(ObtenerReglasCallback callback) override {
    std::move(callback).Run(LeerReglas());
  }

  void GuardarReglas(std::vector<mojom::ReglaPtr> reglas,
                     GuardarReglasCallback callback) override {
    std::vector<enlaces::Regla> lista;
    for (const mojom::ReglaPtr& r : reglas) {
      lista.push_back({r->patron, base::UTF8ToUTF16(r->espacio)});
    }
    enlaces::GuardarReglas(perfil_->GetPrefs(), lista);
    std::move(callback).Run(LeerReglas());
  }

  void ObtenerAjustes(ObtenerAjustesCallback callback) override {
    const PrefService* const p = perfil_->GetPrefs();
    std::move(callback).Run(mojom::Ajustes::New(
        p->GetInteger(archivo::kPrefHoras),
        p->GetBoolean(enlaces::kPrefVentanaPequena),
        p->GetBoolean(asistente::kPrefBoton),
        p->GetBoolean(escudos::kPrefRechazarCookies)));
  }

  void Recordar(const std::string& descripcion,
                RecordarCallback callback) override {
    recordar::Buscar(
        perfil_, descripcion.substr(0, 500),
        base::BindOnce(
            [](RecordarCallback callback, recordar::Recuerdo recuerdo) {
              std::vector<mojom::RecordadaPtr> paginas;
              for (const recordar::Pagina& p : recuerdo.paginas) {
                paginas.push_back(mojom::Recordada::New(
                    base::UTF16ToUTF8(p.titulo), p.url.spec(),
                    std::max(0, (base::Time::Now() - p.cuando).InDays())));
              }
              std::move(callback).Run(recuerdo.aviso, std::move(paginas));
            },
            mojo::WrapCallbackWithDefaultInvokeIfNotRun(
                std::move(callback), std::string(),
                std::vector<mojom::RecordadaPtr>())));
  }

  void ObtenerEscudos(ObtenerEscudosCallback callback) override {
    std::vector<mojom::DiaEscudosPtr> dias;
    for (const base::Value& v :
         escudos::Ultimos(perfil_->GetPrefs(), 30)) {
      const base::DictValue& d = v.GetDict();
      dias.push_back(mojom::DiaEscudos::New(
          *d.FindString("dia"), d.FindInt("bloqueos").value_or(0),
          d.FindInt("cookies").value_or(0),
          d.FindInt("peligrosas").value_or(0)));
    }
    std::move(callback).Run(std::move(dias));
  }

  void ObtenerDescargas(ObtenerDescargasCallback callback) override {
    std::move(callback).Run(descargas_.Lista());
  }

  void HacerDescarga(const std::string& id,
                     mojom::AccionDescarga accion) override {
    descargas_.Hacer(id, accion);
  }

  void VaciarDescargas() override { descargas_.Vaciar(); }

  void RevisarDescargas() override {
    if (BrowserWindowInterface* const ventana = Ventana()) {
      NavigateParams params(ventana, GURL("chrome://downloads/"),
                            ui::PAGE_TRANSITION_AUTO_BOOKMARK);
      params.disposition =
          ui::mojom::WindowOpenDisposition::kNewForegroundTab;
      Navigate(&params);
    }
  }

  void HacerCopia(mojom::AccionCopias accion) override {
    BrowserWindowInterface* const ventana = Ventana();
    if (!ventana) {
      return;
    }
    switch (accion) {
      case mojom::AccionCopias::kExportarHtml:
        importar_arc::ExportarHtml(ventana);
        return;
      case mojom::AccionCopias::kExportarRumba:
        importar_arc::ExportarArchivo(ventana);
        return;
      case mojom::AccionCopias::kImportarRumba:
        importar_arc::ImportarArchivo(ventana);
        return;
      case mojom::AccionCopias::kRecuperar:
        importar_arc::RecuperarArchivo(ventana);
        return;
      case mojom::AccionCopias::kTraerMarcadores:
        importar_arc::TraerMarcadores(ventana);
        return;
    }
  }

  void ObtenerAtajos(ObtenerAtajosCallback callback) override {
    const PrefService* const p = perfil_->GetPrefs();
    const std::vector<atajos::Atajo> puestos = atajos::Leer(p);
    std::vector<mojom::AtajoPtr> lista;
    for (const base::Value& v : p->GetList(atajos::kPrefAcciones)) {
      const base::DictValue* d = v.GetIfDict();
      const std::optional<int> c = d ? d->FindInt("c") : std::nullopt;
      if (!c) {
        continue;
      }
      const std::string* es = d->FindString("es");
      const std::string* en = d->FindString("en");
      auto atajo = mojom::Atajo::New(*c, es ? *es : "", en ? *en : "", 0, 0);
      for (const atajos::Atajo& a : puestos) {
        if (a.comando == *c) {
          atajo->tecla = a.tecla;
          atajo->mods = a.mods;
        }
      }
      lista.push_back(std::move(atajo));
    }
    std::move(callback).Run(std::move(lista));
  }

  void PonerAtajo(int32_t comando,
                  int32_t tecla,
                  int32_t mods,
                  PonerAtajoCallback callback) override {
    std::move(callback).Run(
        atajos::Poner(perfil_->GetPrefs(), comando, tecla, mods));
  }

  void QuitarAtajo(int32_t comando) override {
    atajos::Quitar(perfil_->GetPrefs(), comando);
  }

  void PonerAjustes(mojom::AjustesPtr ajustes) override {
    PrefService* const p = perfil_->GetPrefs();
    if (p->GetInteger(archivo::kPrefHoras) == 0 && ajustes->horas_archivo > 0) {
      // Al encenderlo se empieza a contar desde ahora.
      p->SetTime(archivo::kPrefDesde, base::Time::Now());
    }
    p->SetInteger(archivo::kPrefHoras, std::max(0, ajustes->horas_archivo));
    p->SetBoolean(enlaces::kPrefVentanaPequena, ajustes->ventana_pequena);
    p->SetBoolean(asistente::kPrefBoton, ajustes->boton_asistente);
    p->SetBoolean(escudos::kPrefRechazarCookies, ajustes->rechazar_cookies);
  }

 private:
  void MandarColores() {
    page_->CambioColores(LeerColores(perfil_->GetPrefs()));
  }

  sincro::Servicio* Sincro() {
    return perfil_->IsOffTheRecord() ? nullptr
                                     : sincro::Servicio::De(perfil_);
  }

  BrowserWindowInterface* Ventana() {
    tabs::TabInterface* const pestana =
        tabs::TabInterface::MaybeGetFromContents(contenido_);
    return pestana ? pestana->GetBrowserWindowInterface() : nullptr;
  }

  std::vector<mojom::ReglaPtr> LeerReglas() {
    std::vector<mojom::ReglaPtr> lista;
    for (const enlaces::Regla& r : enlaces::Reglas(perfil_->GetPrefs())) {
      lista.push_back(
          mojom::Regla::New(r.patron, base::UTF16ToUTF8(r.espacio)));
    }
    return lista;
  }

  mojo::Remote<mojom::Page> page_;
  mojo::Receiver<mojom::PageHandler> receiver_;
  // La página de la biblioteca, dueña de este objeto a través de BibliotecaUI.
  const raw_ptr<content::WebContents> contenido_;
  const raw_ptr<Profile> perfil_;
  biblioteca::Descargas descargas_;
  PrefChangeRegistrar preferencias_;
  base::CallbackListSubscription aviso_archivo_;
  base::CallbackListSubscription aviso_notas_;
  base::CallbackListSubscription aviso_recordatorios_;
  base::CallbackListSubscription aviso_calendario_;
};

}  // namespace

BibliotecaUIConfig::BibliotecaUIConfig()
    : DefaultWebUIConfig(content::kChromeUIScheme, biblioteca::kHost) {}

bool BibliotecaUIConfig::IsWebUIEnabled(content::BrowserContext* contexto) {
  return !contexto->IsOffTheRecord();
}

BibliotecaUI::BibliotecaUI(content::WebUI* web_ui)
    : ui::MojoWebUIController(web_ui, /*enable_chrome_send=*/false) {
  Profile* const perfil = Profile::FromWebUI(web_ui);
  content::WebUIDataSource* source =
      content::WebUIDataSource::CreateAndAdd(perfil, biblioteca::kHost);
  // Los colores van ya en el HTML, para que no se vea cambiar al abrir.
  const mojom::ColoresPtr colores = LeerColores(perfil->GetPrefs());
  source->AddString("rumbaAcento", colores->acento);
  source->AddString("rumbaSegundo", colores->segundo);
  source->AddString("rumbaSobre", colores->sobre);
  // Los iconos de las webs, del historial de este equipo.
  content::URLDataSource::Add(
      perfil, std::make_unique<FaviconSource>(
                  perfil, chrome::FaviconUrlFormat::kFavicon2));
  webui::SetupWebUIDataSource(source, kRumbaPaginasResources,
                              IDR_RUMBA_PAGINAS_BIBLIOTECA_HTML);
}

BibliotecaUI::~BibliotecaUI() = default;

void BibliotecaUI::BindInterface(
    mojo::PendingReceiver<biblioteca::mojom::PageHandlerFactory> receiver) {
  page_factory_receiver_.reset();
  page_factory_receiver_.Bind(std::move(receiver));
}

void BibliotecaUI::CreatePageHandler(
    mojo::PendingRemote<biblioteca::mojom::Page> page,
    mojo::PendingReceiver<biblioteca::mojom::PageHandler> receiver) {
  page_handler_ = std::make_unique<BibliotecaHandler>(
      std::move(page), std::move(receiver), web_ui()->GetWebContents());
}

WEB_UI_CONTROLLER_TYPE_IMPL(BibliotecaUI)

}  // namespace rumba
