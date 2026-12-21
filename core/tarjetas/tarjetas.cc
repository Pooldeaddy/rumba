#include "rumba/tarjetas/tarjetas.h"

#include <memory>
#include <utility>

#include "base/functional/bind.h"
#include "base/i18n/time_formatting.h"
#include "base/strings/strcat.h"
#include "base/strings/string_number_conversions.h"
#include "base/strings/utf_string_conversions.h"
#include "base/time/time.h"
#include "chrome/app/vector_icons/vector_icons.h"
#include "chrome/browser/profiles/profile.h"
#include "chrome/browser/ui/browser_tabstrip.h"
#include "chrome/browser/ui/browser_window/public/browser_window_interface.h"
#include "chrome/browser/ui/tabs/tab_strip_model.h"
#include "components/vector_icons/vector_icons.h"
#include "content/public/browser/web_contents.h"
#include "rumba/barra_lateral/iconos.h"
#include "rumba/biblioteca/abrir.h"
#include "rumba/calendario/calendario.h"
#include "rumba/idioma/idioma.h"
#include "rumba/notas/notas.h"
#include "ui/base/metadata/metadata_impl_macros.h"
#include "ui/base/models/image_model.h"
#include "ui/color/color_id.h"
#include "ui/color/color_provider.h"
#include "ui/gfx/text_constants.h"
#include "ui/views/accessibility/view_accessibility.h"
#include "ui/views/background.h"
#include "ui/views/controls/button/button.h"
#include "ui/views/controls/button/image_button.h"
#include "ui/views/controls/button/image_button_factory.h"
#include "ui/views/controls/button/md_text_button.h"
#include "ui/views/controls/image_view.h"
#include "ui/views/controls/label.h"
#include "ui/views/layout/box_layout.h"
#include "ui/views/style/typography.h"
#include "ui/views/view_class_properties.h"

namespace rumba {
namespace {

constexpr int kRadio = 10;
constexpr int kIcono = 16;
// Se avisa de la reunión desde 15 minutos antes.
constexpr base::TimeDelta kAntes = base::Minutes(15);
constexpr base::TimeDelta kCada = base::Seconds(20);

std::u16string Hora(base::Time t) {
  return base::TimeFormatTimeOfDay(t);
}

// «en 3 min», «ahora», «ahora · hasta las 10:30».
std::u16string Cuando(const calendario::Evento& e, base::Time ahora) {
  if (e.inicio > ahora) {
    const int64_t minutos =
        std::max<int64_t>(1, (e.inicio - ahora + base::Seconds(59)).InMinutes());
    return base::StrCat({idioma::Texto(u"en ", u"in "),
                         base::NumberToString16(minutos), u" min · ",
                         Hora(e.inicio)});
  }
  return base::StrCat({idioma::Texto(u"Ahora · hasta las ", u"Now · until "),
                       Hora(e.fin)});
}

// Un botón cualquiera: el constructor de views::Button es protegido.
class ZonaTarjeta : public views::Button {
  METADATA_HEADER(ZonaTarjeta, views::Button)

 public:
  explicit ZonaTarjeta(PressedCallback pulsar)
      : views::Button(std::move(pulsar)) {}
};

BEGIN_METADATA(ZonaTarjeta)
END_METADATA

}  // namespace

// Icono, título y detalle (un botón), y a la derecha lo que se añada.
class TarjetasLateral::Tarjeta : public views::View {
  METADATA_HEADER(Tarjeta, views::View)

 public:
  Tarjeta(views::Button::PressedCallback pulsar, const gfx::VectorIcon& icono) {
    auto* fila = SetLayoutManager(std::make_unique<views::BoxLayout>(
        views::BoxLayout::Orientation::kHorizontal, gfx::Insets::VH(8, 10), 6));
    fila->set_cross_axis_alignment(
        views::BoxLayout::CrossAxisAlignment::kCenter);
    // Separada del «+» de arriba y de lo de abajo; entre dos tarjetas, 8.
    SetProperty(views::kMarginsKey, gfx::Insets::VH(8, 0));
    zona_ = AddChildView(std::make_unique<ZonaTarjeta>(std::move(pulsar)));
    fila->SetFlexForView(zona_, 1);
    auto* dentro = zona_->SetLayoutManager(std::make_unique<views::BoxLayout>(
        views::BoxLayout::Orientation::kHorizontal, gfx::Insets(), 8));
    dentro->set_cross_axis_alignment(
        views::BoxLayout::CrossAxisAlignment::kCenter);
    auto* imagen = zona_->AddChildView(std::make_unique<views::ImageView>(
        ui::ImageModel::FromVectorIcon(icono, ui::kColorIcon, kIcono)));
    imagen->SetCanProcessEventsWithinSubtree(false);
    auto* textos = zona_->AddChildView(std::make_unique<views::View>());
    textos->SetLayoutManager(std::make_unique<views::BoxLayout>(
        views::BoxLayout::Orientation::kVertical));
    textos->SetCanProcessEventsWithinSubtree(false);
    dentro->SetFlexForView(textos, 1);
    titulo_ = textos->AddChildView(std::make_unique<views::Label>(
        std::u16string(), views::style::CONTEXT_LABEL,
        views::style::STYLE_BODY_4_MEDIUM));
    detalle_ = textos->AddChildView(std::make_unique<views::Label>(
        std::u16string(), views::style::CONTEXT_LABEL,
        views::style::STYLE_CAPTION));
    for (views::Label* l : {titulo_.get(), detalle_.get()}) {
      l->SetHorizontalAlignment(gfx::ALIGN_LEFT);
      l->SetElideBehavior(gfx::ELIDE_TAIL);
      // El lateral va en su propia capa, no opaca (flota).
      l->SetSubpixelRenderingEnabled(false);
    }
    detalle_->SetEnabledColor(ui::kColorLabelForegroundSecondary);
    SetVisible(false);
  }

  void Poner(const std::u16string& titulo,
             const std::u16string& detalle,
             const std::u16string& accesible) {
    titulo_->SetText(titulo);
    detalle_->SetText(detalle);
    zona_->GetViewAccessibility().SetName(accesible);
    zona_->SetTooltipText(accesible);
  }

  // views::View:
  void OnThemeChanged() override {
    views::View::OnThemeChanged();
    const SkColor tinta = GetColorProvider()->GetColor(ui::kColorIcon);
    SetBackground(
        views::CreateRoundedRectBackground(SkColorSetA(tinta, 0x16), kRadio));
  }

 private:
  raw_ptr<views::Button> zona_ = nullptr;
  raw_ptr<views::Label> titulo_ = nullptr;
  raw_ptr<views::Label> detalle_ = nullptr;
};

BEGIN_METADATA(TarjetasLateral, Tarjeta)
END_METADATA

TarjetasLateral::TarjetasLateral(BrowserWindowInterface* browser)
    : browser_(browser), modelo_(browser->GetTabStripModel()) {
  SetLayoutManager(std::make_unique<views::BoxLayout>(
                       views::BoxLayout::Orientation::kVertical))
      ->SetCollapseMarginsSpacing(true);

  reunion_ = AddChildView(std::make_unique<Tarjeta>(
      base::BindRepeating(&TarjetasLateral::AbrirCalendario,
                          base::Unretained(this)),
      vector_icons::kCalendarTodayIcon));
  unirse_ = reunion_->AddChildView(std::make_unique<views::MdTextButton>(
      base::BindRepeating(&TarjetasLateral::Unirse, base::Unretained(this)),
      idioma::Texto(u"Unirse", u"Join")));
  unirse_->SetStyle(ui::ButtonStyle::kProminent);
  auto* quitar = reunion_->AddChildView(
      views::CreateVectorImageButtonWithNativeTheme(
          base::BindRepeating(&TarjetasLateral::QuitarReunion,
                              base::Unretained(this)),
          kIconoCerrar, 14));
  quitar->SetTooltipText(idioma::Texto(u"Ocultar", u"Hide"));

  nota_ = AddChildView(std::make_unique<Tarjeta>(
      base::BindRepeating(&TarjetasLateral::AbrirNota, base::Unretained(this)),
      kNotesIcon));

  Profile* perfil = browser_->GetProfile();
  if (calendario::Calendarios* calendarios =
          calendario::Calendarios::De(perfil)) {
    aviso_calendario_ = calendarios->AlCambiar(base::BindRepeating(
        &TarjetasLateral::PintarReunion, base::Unretained(this)));
    reloj_.Start(FROM_HERE, kCada,
                 base::BindRepeating(&TarjetasLateral::PintarReunion,
                                     base::Unretained(this)));
  }
  if (!perfil->IsOffTheRecord()) {
    aviso_notas_ = notas::AlCambiar(
        perfil, base::BindRepeating(
                    [](TarjetasLateral* yo) {
                      yo->host_.clear();
                      yo->RevisarNota();
                    },
                    base::Unretained(this)));
  }
  modelo_->AddObserver(this);
  PintarReunion();
  RevisarNota();
}

TarjetasLateral::~TarjetasLateral() {
  modelo_->RemoveObserver(this);
}

void TarjetasLateral::PonerPlegado(bool plegado) {
  plegado_ = plegado;
  Pintar();
}

void TarjetasLateral::OnTabStripModelChanged(
    TabStripModel* modelo,
    const TabStripModelChange& cambio,
    const TabStripSelectionChange& seleccion) {
  if (seleccion.active_tab_changed()) {
    RevisarNota();
  }
}

void TarjetasLateral::OnTabChangedAt(tabs::TabInterface* tab,
                                     TabChangeType change_type) {
  if (tab == modelo_->GetActiveTab() && change_type == TabChangeType::kAll) {
    RevisarNota();
  }
}

void TarjetasLateral::PintarReunion() {
  calendario::Calendarios* calendarios =
      calendario::Calendarios::De(browser_->GetProfile());
  const base::Time ahora = base::Time::Now();
  std::optional<calendario::Evento> evento =
      calendarios ? calendarios->Proxima(ahora, kAntes) : std::nullopt;
  if (evento) {
    reunion_actual_ = base::StrCat(
        {evento->uid, "@",
         base::NumberToString(evento->inicio.InMillisecondsSinceUnixEpoch())});
    if (quitadas_.contains(reunion_actual_)) {
      evento.reset();
    }
  }
  if (!evento) {
    reunion_actual_.clear();
    enlace_ = GURL();
    reunion_->SetVisible(false);
    Pintar();
    return;
  }
  const std::u16string titulo =
      evento->titulo.empty() ? idioma::Texto(u"Reunión", u"Meeting")
                             : base::UTF8ToUTF16(evento->titulo);
  const std::u16string cuando = Cuando(*evento, ahora);
  reunion_->Poner(titulo, cuando,
                  base::StrCat({titulo, u", ", cuando, u". ",
                                idioma::Texto(u"Abrir el calendario",
                                              u"Open the calendar")}));
  enlace_ = GURL(evento->enlace);
  unirse_->SetVisible(enlace_.is_valid());
  unirse_->GetViewAccessibility().SetName(
      base::StrCat({idioma::Texto(u"Unirse a ", u"Join "), titulo}));
  reunion_->SetVisible(true);
  Pintar();
}

void TarjetasLateral::RevisarNota() {
  Profile* perfil = browser_->GetProfile();
  content::WebContents* web = modelo_->GetActiveWebContents();
  const GURL url = web ? web->GetLastCommittedURL() : GURL();
  const std::string host =
      url.SchemeIsHTTPOrHTTPS() ? std::string(url.host()) : std::string();
  if (host == host_ && !host.empty()) {
    return;
  }
  host_ = host;
  if (host.empty() || perfil->IsOffTheRecord()) {
    id_nota_.clear();
    nota_->SetVisible(false);
    Pintar();
    return;
  }
  notas::Obtener(perfil, base::BindOnce(&TarjetasLateral::AlTenerNotas,
                                        weak_factory_.GetWeakPtr()));
}

void TarjetasLateral::AlTenerNotas(std::vector<notas::Nota> todas) {
  id_nota_.clear();
  for (const notas::Nota& nota : todas) {
    const GURL url(nota.url);
    if (!host_.empty() && url.is_valid() && url.host() == host_) {
      id_nota_ = nota.id;
      std::u16string titulo = base::UTF8ToUTF16(nota.titulo);
      if (titulo.empty()) {
        titulo = base::UTF8ToUTF16(host_);
      }
      // Cuántas casillas quedan por marcar, si las hay.
      size_t abiertas = 0;
      size_t pos = 0;
      while ((pos = nota.texto.find("- [ ]", pos)) != std::string::npos) {
        ++abiertas;
        pos += 5;
      }
      std::u16string detalle = idioma::Texto(u"Nota de esta web",
                                             u"Note for this site");
      if (abiertas > 0) {
        detalle += base::StrCat(
            {u" · ", base::NumberToString16(abiertas),
             idioma::Texto(u" por hacer", u" to do")});
      }
      nota_->Poner(titulo, detalle,
                   base::StrCat({detalle, u": ", titulo}));
      break;
    }
  }
  nota_->SetVisible(!id_nota_.empty());
  Pintar();
}

void TarjetasLateral::Pintar() {
  // Plegado, nada: el lateral es una tira de iconos.
  SetVisible(!plegado_ && (reunion_->GetVisible() || nota_->GetVisible()));
  PreferredSizeChanged();
}

void TarjetasLateral::Unirse() {
  if (enlace_.is_valid()) {
    chrome::AddTabAt(browser_, enlace_, -1, /*foreground=*/true,
                     modelo_->GetFocusedGroup());
  }
}

void TarjetasLateral::QuitarReunion() {
  if (!reunion_actual_.empty()) {
    quitadas_.insert(reunion_actual_);
  }
  PintarReunion();
}

void TarjetasLateral::AbrirCalendario() {
  biblioteca::Abrir(browser_, "calendario");
}

void TarjetasLateral::AbrirNota() {
  if (!id_nota_.empty()) {
    biblioteca::Abrir(browser_, ("notas/" + id_nota_).c_str());
  }
}

BEGIN_METADATA(TarjetasLateral)
END_METADATA

}  // namespace rumba
