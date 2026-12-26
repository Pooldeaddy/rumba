#include "rumba/novedades/ventana.h"

#include <memory>
#include <string>
#include <utility>
#include <vector>

#include "base/functional/bind.h"
#include "base/memory/weak_ptr.h"
#include "base/strings/string_number_conversions.h"
#include "base/strings/string_util.h"
#include "base/strings/utf_string_conversions.h"
#include "base/task/single_thread_task_runner.h"
#include "base/time/time.h"
#include "chrome/browser/profiles/profile.h"
#include "chrome/browser/ui/browser_window/public/browser_window_interface.h"
#include "chrome/browser/ui/views/frame/browser_view.h"
#include "chrome/browser/ui/views/frame/multi_contents_view.h"
#include "chrome/common/pref_names.h"
#include "chrome/grit/theme_resources.h"
#include "components/prefs/pref_service.h"
#include "components/vector_icons/vector_icons.h"
#include "components/version_info/version_info.h"
#include "rumba/barra_lateral/panel_cristal.h"
#include "rumba/idioma/idioma.h"
#include "rumba/novedades/abrir.h"
#include "rumba/novedades/versiones.h"
#include "rumba/preferencias/preferencias.h"
#include "ui/base/models/image_model.h"
#include "ui/base/mojom/dialog_button.mojom.h"
#include "ui/base/resource/resource_bundle.h"
#include "ui/base/ui_base_types.h"
#include "ui/color/color_id.h"
#include "ui/gfx/geometry/insets.h"
#include "ui/gfx/geometry/rect.h"
#include "ui/views/accessibility/view_accessibility.h"
#include "ui/views/bubble/bubble_border.h"
#include "ui/views/bubble/bubble_dialog_delegate_view.h"
#include "ui/views/controls/button/image_button.h"
#include "ui/views/controls/button/image_button_factory.h"
#include "ui/views/controls/button/md_text_button.h"
#include "ui/views/controls/image_view.h"
#include "ui/views/controls/label.h"
#include "ui/views/controls/separator.h"
#include "ui/views/layout/box_layout.h"
#include "ui/views/style/typography.h"
#include "ui/views/widget/widget.h"

namespace rumba::novedades {
namespace {

// Lo que tarda en salir: que se vea antes lo que había abierto.
constexpr base::TimeDelta kEspera = base::Seconds(3);
// Con la ventana minimizada o a pantalla completa se vuelve a mirar.
constexpr base::TimeDelta kOtraVez = base::Seconds(15);
constexpr int kAncho = 372;
constexpr int kMargen = 18;
constexpr int kLadoLogo = 34;

const char16_t* EnSuIdioma(const Textos& textos) {
  const std::string codigo = idioma::Codigo();
  return codigo == "es"   ? textos.es
         : codigo == "pt" ? textos.pt
         : codigo == "fr" ? textos.fr
                          : textos.en;
}

std::unique_ptr<views::Label> Etiqueta(const std::u16string& texto,
                                       int estilo) {
  auto etiqueta = std::make_unique<views::Label>(
      texto, views::style::CONTEXT_LABEL, estilo);
  etiqueta->SetHorizontalAlignment(gfx::ALIGN_LEFT);
  etiqueta->SetMultiLine(true);
  // Va sobre cristal: el suavizado por subpíxel necesita un fondo liso.
  etiqueta->SetSubpixelRenderingEnabled(false);
  return etiqueta;
}

// Lo que no ha cabido: «Y 2 correcciones». Vacío si está todo.
std::u16string Resto(const Resumen& resumen) {
  const int cuantas = resumen.mas_nuevo + resumen.mas_corregido;
  if (!cuantas) {
    return {};
  }
  const std::vector<std::u16string> numero = {base::NumberToString16(cuantas)};
  if (resumen.mas_nuevo) {
    return cuantas == 1 ? idioma::Texto(u"Y un cambio más", u"And one more change")
                        : base::ReplaceStringPlaceholders(
                              idioma::Texto(u"Y $1 cambios más",
                                            u"And $1 more changes"),
                              numero, nullptr);
  }
  return cuantas == 1 ? idioma::Texto(u"Y una corrección", u"And one fix")
                      : base::ReplaceStringPlaceholders(
                            idioma::Texto(u"Y $1 correcciones", u"And $1 fixes"),
                            numero, nullptr);
}

// En la esquina de abajo a la derecha de las webs; las sigue al mover la
// ventana o cambiarla de tamaño.
class Delegado : public views::BubbleDialogDelegate {
 public:
  explicit Delegado(BrowserView* vista)
      : views::BubbleDialogDelegate(vista->multi_contents_view(),
                                    views::BubbleBorder::BOTTOM_RIGHT,
                                    views::BubbleBorder::DIALOG_SHADOW,
                                    /*autosize=*/true),
        vista_(vista->GetAsWeakPtr()) {}

  // views::BubbleDialogDelegate:
  gfx::Rect GetAnchorRect() const override {
    if (!vista_ || !vista_->multi_contents_view()) {
      return views::BubbleDialogDelegate::GetAnchorRect();
    }
    const gfx::Rect web = vista_->multi_contents_view()->GetBoundsInScreen();
    return gfx::Rect(web.right() - kMargen, web.bottom() - kMargen, 0, 0);
  }

  void OnAnchorBoundsChanged() override {
    // Un vídeo a pantalla completa: que no se quede encima.
    if (GetWidget() && vista_ && vista_->IsFullscreen()) {
      GetWidget()->Close();
      return;
    }
    views::BubbleDialogDelegate::OnAnchorBoundsChanged();
  }

 private:
  base::WeakPtr<BrowserView> vista_;
};

void Mostrar(BrowserView* vista,
             const std::string& version,
             const std::vector<const Version*>& pendientes) {
  const std::u16string titulo =
      idioma::Texto(u"Rumba se ha actualizado", u"Rumba has been updated");
  const Resumen resumen = Resumir(pendientes);

  auto panel = std::make_unique<PanelDeCristal>();
  panel
      ->SetLayoutManager(std::make_unique<views::BoxLayout>(
          views::BoxLayout::Orientation::kVertical, gfx::Insets(), 10))
      ->set_cross_axis_alignment(
          views::BoxLayout::CrossAxisAlignment::kStretch);

  auto* cabeza = panel->AddChildView(std::make_unique<views::View>());
  auto* reparto = cabeza->SetLayoutManager(std::make_unique<views::BoxLayout>(
      views::BoxLayout::Orientation::kHorizontal, gfx::Insets(), 12));
  reparto->set_cross_axis_alignment(
      views::BoxLayout::CrossAxisAlignment::kCenter);
  cabeza
      ->AddChildView(std::make_unique<views::ImageView>(
          ui::ImageModel::FromImageSkia(
              *ui::ResourceBundle::GetSharedInstance().GetImageSkiaNamed(
                  IDR_PRODUCT_LOGO_32))))
      ->SetImageSize(gfx::Size(kLadoLogo, kLadoLogo));
  auto* nombres = cabeza->AddChildView(std::make_unique<views::View>());
  nombres->SetLayoutManager(std::make_unique<views::BoxLayout>(
      views::BoxLayout::Orientation::kVertical));
  nombres->AddChildView(Etiqueta(titulo, views::style::STYLE_BODY_2_EMPHASIS));
  nombres->AddChildView(Etiqueta(
      base::ReplaceStringPlaceholders(
          idioma::Texto(u"Versión $1", u"Version $1"),
          std::vector<std::u16string>{base::ASCIIToUTF16(NombreCorto(version))},
          nullptr),
      views::style::STYLE_SECONDARY));
  reparto->SetFlexForView(nombres, 1);
  auto* cerrar =
      cabeza->AddChildView(views::CreateVectorImageButtonWithNativeTheme(
          views::Button::PressedCallback(), vector_icons::kCloseIcon, 16));
  const std::u16string nombre_cerrar = idioma::Texto(u"Cerrar", u"Close");
  cerrar->SetTooltipText(nombre_cerrar);
  cerrar->GetViewAccessibility().SetName(nombre_cerrar);

  for (const Punto* punto : resumen.puntos) {
    panel->AddChildView(std::make_unique<views::Separator>())
        ->SetColorId(ui::kColorMenuSeparator);
    auto* caja = panel->AddChildView(std::make_unique<views::View>());
    caja->SetLayoutManager(std::make_unique<views::BoxLayout>(
                               views::BoxLayout::Orientation::kVertical,
                               gfx::Insets(), 2))
        ->set_cross_axis_alignment(
            views::BoxLayout::CrossAxisAlignment::kStretch);
    const std::u16string nombre = EnSuIdioma(punto->titulo);
    if (!nombre.empty()) {
      caja->AddChildView(
          Etiqueta(nombre, views::style::STYLE_BODY_3_EMPHASIS));
    }
    caja->AddChildView(
        Etiqueta(EnSuIdioma(punto->texto), nombre.empty()
                                               ? views::style::STYLE_PRIMARY
                                               : views::style::STYLE_SECONDARY));
  }

  panel->AddChildView(std::make_unique<views::Separator>())
      ->SetColorId(ui::kColorMenuSeparator);
  auto* pie = panel->AddChildView(std::make_unique<views::View>());
  auto* reparto_pie = pie->SetLayoutManager(std::make_unique<views::BoxLayout>(
      views::BoxLayout::Orientation::kHorizontal, gfx::Insets(), 12));
  reparto_pie->set_cross_axis_alignment(
      views::BoxLayout::CrossAxisAlignment::kCenter);
  auto* resto = pie->AddChildView(
      Etiqueta(Resto(resumen), views::style::STYLE_SECONDARY));
  reparto_pie->SetFlexForView(resto, 1);
  auto* ver = pie->AddChildView(std::make_unique<views::MdTextButton>(
      views::Button::PressedCallback(), idioma::Texto(u"Ver todo", u"See all")));
  ver->SetStyle(ui::ButtonStyle::kProminent);
  // En Mac, los botones de una ventana sin el foco salen apagados, y esta no lo
  // tiene nunca.
  ver->SetAppearDisabledInInactiveWidget(false);

  auto delegado = std::make_unique<Delegado>(vista);
  delegado->SetButtons(static_cast<int>(ui::mojom::DialogButton::kNone));
  delegado->SetShowCloseButton(false);
  delegado->set_close_on_deactivate(false);
  delegado->set_adjust_if_offscreen(false);
  delegado->set_fixed_width(kAncho);
  delegado->set_margins(gfx::Insets::TLBR(16, 18, 14, 18));
  delegado->SetAccessibleTitle(titulo);
  delegado->set_corner_radius(PanelDeCristal::kRadio);
  PanelDeCristal* const contenido = delegado->SetContentsView(std::move(panel));
  views::BubbleDialogDelegate* const burbuja = delegado.get();
  views::Widget* const suya =
      views::BubbleDialogDelegate::CreateBubbleDeprecated(
          std::move(delegado),
          views::Widget::InitParams::NATIVE_WIDGET_OWNS_WIDGET);
  const auto quitar = [](base::WeakPtr<views::Widget> suya) {
    if (suya) {
      suya->Close();
    }
  };
  cerrar->SetCallback(base::BindRepeating(quitar, suya->GetWeakPtr()));
  ver->SetCallback(
      base::BindRepeating(quitar, suya->GetWeakPtr())
          .Then(base::BindRepeating(
              [](base::WeakPtr<BrowserView> vista) {
                if (vista) {
                  Abrir(vista->browser());
                }
              },
              vista->GetAsWeakPtr())));
  contenido->PonerCristal(burbuja);
  // Sin quitarle el teclado a lo que se esté haciendo.
  suya->ShowInactive();
}

std::vector<const Version*> SinVer(PrefService* preferencias,
                                   const std::string& actual) {
  const std::string este(version_info::GetVersionNumber());
  std::string creado = preferencias->GetString(prefs::kProfileCreatedByVersion);
  if (creado == este) {
    creado = actual;
  }
  return Pendientes(Todas(), preferencias->GetString(kNovedadesVistas), creado,
                    actual);
}

void Intentar(base::WeakPtr<BrowserView> vista) {
  if (!vista || !vista->GetWidget() || vista->GetWidget()->IsClosed()) {
    return;
  }
  PrefService* const preferencias = vista->browser()->GetProfile()->GetPrefs();
  const std::string actual =
      VersionActual(Todas(), version_info::GetVersionNumber());
  // Otra ventana puede haberlas enseñado ya.
  const std::vector<const Version*> pendientes = SinVer(preferencias, actual);
  if (pendientes.empty()) {
    return;
  }
  if (!vista->GetWidget()->IsVisible() || vista->GetWidget()->IsMinimized() ||
      vista->IsFullscreen()) {
    base::SingleThreadTaskRunner::GetCurrentDefault()->PostDelayedTask(
        FROM_HERE, base::BindOnce(&Intentar, vista), kOtraVez);
    return;
  }
  const std::string desde = preferencias->GetString(kNovedadesVistas);
  preferencias->SetString(kNovedadesVistas, actual);
  Mostrar(vista.get(), actual, pendientes);
  Abrir(vista->browser(), /*detras=*/true, desde);
}

}  // namespace

void Vigilar(BrowserView* vista) {
  BrowserWindowInterface* const ventana = vista->browser();
  Profile* const perfil = ventana->GetProfile();
  if (ventana->GetType() != BrowserWindowInterface::TYPE_NORMAL ||
      !perfil->IsRegularProfile()) {
    return;
  }
  const std::string actual =
      VersionActual(Todas(), version_info::GetVersionNumber());
  if (SinVer(perfil->GetPrefs(), actual).empty()) {
    if (perfil->GetPrefs()->GetString(kNovedadesVistas) != actual) {
      perfil->GetPrefs()->SetString(kNovedadesVistas, actual);
    }
    return;
  }
  base::SingleThreadTaskRunner::GetCurrentDefault()->PostDelayedTask(
      FROM_HERE, base::BindOnce(&Intentar, vista->GetAsWeakPtr()), kEspera);
}

}  // namespace rumba::novedades
