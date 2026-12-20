#include "rumba/reproductor/mini_reproductor.h"

#include <memory>
#include <string>
#include <utility>
#include <vector>

#include "base/functional/bind.h"
#include "base/strings/string_util.h"
#include "base/strings/utf_string_conversions.h"
#include "base/time/time.h"
#include "chrome/browser/browser_process.h"
#include "chrome/browser/ui/browser_window/public/browser_window_interface.h"
#include "chrome/browser/ui/tabs/tab_strip_model.h"
#include "components/favicon/content/content_favicon_driver.h"
#include "content/public/browser/media_session.h"
#include "content/public/browser/web_contents.h"
#include "rumba/barra_lateral/iconos.h"
#include "services/media_session/public/cpp/media_metadata.h"
#include "services/media_session/public/mojom/media_session.mojom.h"
#include "ui/base/metadata/metadata_impl_macros.h"
#include "ui/color/color_id.h"
#include "ui/color/color_provider.h"
#include "ui/gfx/geometry/insets.h"
#include "ui/gfx/image/image.h"
#include "ui/gfx/text_constants.h"
#include "ui/views/accessibility/view_accessibility.h"
#include "ui/views/background.h"
#include "ui/views/controls/button/button.h"
#include "ui/views/controls/button/image_button.h"
#include "ui/views/controls/button/image_button_factory.h"
#include "ui/views/controls/image_view.h"
#include "ui/views/controls/label.h"
#include "ui/views/layout/box_layout.h"
#include "ui/views/layout/flex_layout.h"
#include "ui/views/style/typography.h"

namespace rumba {
namespace {

using media_session::mojom::MediaPlaybackState;
using media_session::mojom::MediaSessionAction;
using media_session::mojom::MediaSessionInfo;

constexpr int kRadio = 10;
constexpr int kIcono = 16;
constexpr int kBoton = 16;

std::u16string Texto(const char* es, const char* en) {
  return base::UTF8ToUTF16(
      base::StartsWith(g_browser_process->GetApplicationLocale(), "es") ? es
                                                                         : en);
}

content::MediaSession* Sesion(content::WebContents* web) {
  return web ? content::MediaSession::GetIfExists(web) : nullptr;
}

// Suena ahora mismo.
bool Sonando(content::WebContents* web) {
  content::MediaSession* sesion = Sesion(web);
  if (!sesion) {
    return false;
  }
  const auto info = sesion->GetMediaSessionInfoSync();
  return info &&
         info->playback_state == MediaPlaybackState::kPlaying &&
         (info->state == MediaSessionInfo::SessionState::kActive ||
          info->state == MediaSessionInfo::SessionState::kDucking);
}

// Tiene algo que se puede volver a poner (sonando o en pausa).
bool ConMedios(content::WebContents* web) {
  content::MediaSession* sesion = Sesion(web);
  if (!sesion) {
    return false;
  }
  const auto info = sesion->GetMediaSessionInfoSync();
  return info && info->state != MediaSessionInfo::SessionState::kInactive;
}

bool Admite(content::MediaSession* sesion, MediaSessionAction accion) {
  for (MediaSessionAction a : sesion->GetMediaSessionActionsSync()) {
    if (a == accion) {
      return true;
    }
  }
  return false;
}

}  // namespace

// La parte de arriba (icono, título y web): un botón que vuelve a la pestaña.
class MiniReproductor::Titulo : public views::Button {
  METADATA_HEADER(Titulo, views::Button)

 public:
  explicit Titulo(PressedCallback callback)
      : views::Button(std::move(callback)) {
    auto* fila = SetLayoutManager(std::make_unique<views::BoxLayout>(
        views::BoxLayout::Orientation::kHorizontal, gfx::Insets(), 8));
    fila->set_cross_axis_alignment(
        views::BoxLayout::CrossAxisAlignment::kCenter);
    icono = AddChildView(std::make_unique<views::ImageView>());
    icono->SetImageSize({kIcono, kIcono});
    icono->SetCanProcessEventsWithinSubtree(false);
    auto* textos = AddChildView(std::make_unique<views::View>());
    textos->SetLayoutManager(std::make_unique<views::BoxLayout>(
        views::BoxLayout::Orientation::kVertical));
    textos->SetCanProcessEventsWithinSubtree(false);
    fila->SetFlexForView(textos, 1);
    titulo = textos->AddChildView(std::make_unique<views::Label>(
        std::u16string(), views::style::CONTEXT_LABEL,
        views::style::STYLE_BODY_4_MEDIUM));
    fuente = textos->AddChildView(std::make_unique<views::Label>(
        std::u16string(), views::style::CONTEXT_LABEL,
        views::style::STYLE_CAPTION));
    for (views::Label* l : {titulo, fuente}) {
      l->SetHorizontalAlignment(gfx::ALIGN_LEFT);
      l->SetElideBehavior(gfx::ELIDE_TAIL);
      // El lateral va en su propia capa, no opaca (flota).
      l->SetSubpixelRenderingEnabled(false);
    }
    fuente->SetEnabledColor(ui::kColorLabelForegroundSecondary);
    GetViewAccessibility().SetName(Texto("Volver a la pestaña", "Go to the tab"));
  }

  raw_ptr<views::ImageView> icono = nullptr;
  raw_ptr<views::Label> titulo = nullptr;
  raw_ptr<views::Label> fuente = nullptr;
};

BEGIN_METADATA(MiniReproductor, Titulo)
END_METADATA

MiniReproductor::MiniReproductor(BrowserWindowInterface* browser)
    : browser_(browser), modelo_(browser->GetTabStripModel()) {
  SetLayoutManager(std::make_unique<views::BoxLayout>(
      views::BoxLayout::Orientation::kVertical, gfx::Insets::VH(8, 10), 6));
  SetProperty(views::kMarginsKey, gfx::Insets::TLBR(0, 0, 8, 0));
  GetViewAccessibility().SetRole(ax::mojom::Role::kGroup);
  GetViewAccessibility().SetName(Texto("Mini reproductor", "Mini player"));

  auto* titulo = AddChildView(std::make_unique<Titulo>(base::BindRepeating(
      &MiniReproductor::IrALaPestana, base::Unretained(this))));
  zona_ = titulo;
  icono_ = titulo->icono;
  titulo_ = titulo->titulo;
  fuente_ = titulo->fuente;

  auto* controles = AddChildView(std::make_unique<views::View>());
  auto* fila = controles->SetLayoutManager(std::make_unique<views::BoxLayout>(
      views::BoxLayout::Orientation::kHorizontal, gfx::Insets(), 2));
  fila->set_main_axis_alignment(views::BoxLayout::MainAxisAlignment::kCenter);
  auto boton = [&](void (MiniReproductor::*accion)(),
                   const gfx::VectorIcon& icono, const char* es,
                   const char* en) {
    auto* b = controles->AddChildView(views::CreateVectorImageButtonWithNativeTheme(
        base::BindRepeating(accion, base::Unretained(this)), icono, kBoton));
    b->SetTooltipText(Texto(es, en));
    return b;
  };
  anterior_ = boton(&MiniReproductor::Anterior, kIconoAnterior, "Anterior",
                    "Previous");
  reproducir_ = boton(&MiniReproductor::ReproducirOPausar, kIconoPausa,
                      "Pausa", "Pause");
  siguiente_ = boton(&MiniReproductor::Siguiente, kIconoSiguiente, "Siguiente",
                     "Next");
  flotar_ = boton(&MiniReproductor::Flotar, kIconoFlotante,
                  "Ver en una ventana flotante", "Picture in picture");
  cerrar_ = boton(&MiniReproductor::Cerrar, kIconoCerrar, "Parar y cerrar",
                  "Stop and close");

  SetVisible(false);
  modelo_->AddObserver(this);
}

MiniReproductor::~MiniReproductor() {
  if (modelo_) {
    modelo_->RemoveObserver(this);
  }
}

void MiniReproductor::PonerPlegado(bool plegado) {
  plegado_ = plegado;
  Pintar();
}

void MiniReproductor::OnTabStripModelChanged(
    TabStripModel* modelo,
    const TabStripModelChange& cambio,
    const TabStripSelectionChange& seleccion) {
  Revisar();
}

void MiniReproductor::OnTabAudioChanged(tabs::TabInterface* tab) {
  // Una pestaña empieza o deja de sonar.
  Revisar();
}

void MiniReproductor::OnTabChangedAt(tabs::TabInterface* tab,
                                     TabChangeType change_type) {
  Revisar();
}

void MiniReproductor::OnThemeChanged() {
  views::View::OnThemeChanged();
  const SkColor tinta = GetColorProvider()->GetColor(ui::kColorIcon);
  SetBackground(
      views::CreateRoundedRectBackground(SkColorSetA(tinta, 0x16), kRadio));
}

void MiniReproductor::Revisar() {
  content::WebContents* activa = modelo_->GetActiveWebContents();
  content::WebContents* elegida = pestana_.get();
  if (elegida &&
      (modelo_->GetIndexOfWebContents(elegida) == TabStripModel::kNoTab ||
       !ConMedios(elegida))) {
    elegida = nullptr;
  }
  if (!elegida || !Sonando(elegida)) {
    // Si otra pestaña suena, manda esa.
    for (int i = 0; i < modelo_->count(); ++i) {
      content::WebContents* web = modelo_->GetWebContentsAt(i);
      if (web != activa && Sonando(web)) {
        elegida = web;
        break;
      }
    }
  }
  if (elegida == activa) {
    // Estás en ella: no hace falta. Al irte, si sigue sonando, vuelve.
    elegida = nullptr;
  }
  pestana_ = elegida ? elegida->GetWeakPtr() : nullptr;
  Pintar();
}

void MiniReproductor::Pintar() {
  content::WebContents* web = pestana_.get();
  content::MediaSession* sesion = Sesion(web);
  const bool ver = sesion && !plegado_;
  if (!ver) {
    refresco_.Stop();
    if (GetVisible()) {
      SetVisible(false);
      PreferredSizeChanged();
    }
    return;
  }
  if (!refresco_.IsRunning()) {
    // Mientras se ve, el título y la pausa se ponen al día cada segundo.
    refresco_.Start(FROM_HERE, base::Seconds(1),
                    base::BindRepeating(&MiniReproductor::Revisar,
                                        base::Unretained(this)));
  }

  const media_session::MediaMetadata& datos = sesion->GetMediaSessionMetadata();
  std::u16string titulo = datos.title;
  if (titulo.empty()) {
    titulo = web->GetTitle();
  }
  std::u16string fuente = datos.artist;
  if (fuente.empty()) {
    fuente = datos.source_title;
  }
  if (fuente.empty()) {
    fuente = base::UTF8ToUTF16(web->GetLastCommittedURL().host());
  }
  titulo_->SetText(titulo);
  fuente_->SetText(fuente);
  zona_->GetViewAccessibility().SetName(Texto("Volver a ", "Go back to ") +
                                        titulo);
  zona_->SetTooltipText(Texto("Volver a la pestaña", "Go back to the tab"));
  if (auto* favicon = favicon::ContentFaviconDriver::FromWebContents(web)) {
    icono_->SetImage(ui::ImageModel::FromImage(favicon->GetFavicon()));
  }

  const bool sonando = Sonando(web);
  if (sonando != sonando_ || !GetVisible()) {
    sonando_ = sonando;
    views::SetImageFromVectorIconWithColor(
        reproducir_, sonando ? kIconoPausa : kIconoReproducir, kBoton,
        views::IconColors(ui::kColorIcon, ui::kColorIconDisabled));
    reproducir_->SetTooltipText(sonando ? Texto("Pausa", "Pause")
                                        : Texto("Reproducir", "Play"));
  }
  anterior_->SetVisible(Admite(sesion, MediaSessionAction::kPreviousTrack));
  siguiente_->SetVisible(Admite(sesion, MediaSessionAction::kNextTrack));
  flotar_->SetVisible(
      Admite(sesion, MediaSessionAction::kEnterPictureInPicture) &&
      !web->HasPictureInPictureVideo());

  if (!GetVisible()) {
    SetVisible(true);
    PreferredSizeChanged();
  }
}

void MiniReproductor::IrALaPestana() {
  content::WebContents* web = pestana_.get();
  const int indice =
      web ? modelo_->GetIndexOfWebContents(web) : TabStripModel::kNoTab;
  if (indice == TabStripModel::kNoTab) {
    return;
  }
  // Si está en otro espacio, se cambia a ese espacio.
  if (const auto grupo = modelo_->GetTabGroupForTab(indice);
      grupo && modelo_->GetFocusedGroup() != grupo) {
    modelo_->EnterFocusMode(*grupo);
  }
  modelo_->ActivateTabAt(modelo_->GetIndexOfWebContents(web));
}

void MiniReproductor::ReproducirOPausar() {
  if (content::MediaSession* sesion = Sesion(pestana_.get())) {
    if (Sonando(pestana_.get())) {
      sesion->Suspend(content::MediaSession::SuspendType::kUI);
    } else {
      sesion->Resume(content::MediaSession::SuspendType::kUI);
    }
    Pintar();
  }
}

void MiniReproductor::Anterior() {
  if (content::MediaSession* sesion = Sesion(pestana_.get())) {
    sesion->PreviousTrack();
  }
}

void MiniReproductor::Siguiente() {
  if (content::MediaSession* sesion = Sesion(pestana_.get())) {
    sesion->NextTrack();
  }
}

void MiniReproductor::Flotar() {
  if (content::MediaSession* sesion = Sesion(pestana_.get())) {
    sesion->EnterPictureInPicture();
  }
}

void MiniReproductor::Cerrar() {
  if (content::MediaSession* sesion = Sesion(pestana_.get())) {
    sesion->Suspend(content::MediaSession::SuspendType::kUI);
  }
  pestana_ = nullptr;
  Pintar();
}

BEGIN_METADATA(MiniReproductor)
END_METADATA

}  // namespace rumba
