#include "rumba/carpetas/casilla_nombre.h"

#include <memory>
#include <utility>

#include "base/functional/bind.h"
#include "base/functional/callback_helpers.h"
#include "base/memory/ptr_util.h"
#include "base/task/single_thread_task_runner.h"
#include "content/public/browser/web_contents.h"
#include "rumba/carpetas/carpetas.h"
#include "rumba/carpetas/datos_carpeta.h"
#include "rumba/idioma/idioma.h"
#include "ui/base/interaction/element_identifier.h"
#include "ui/base/metadata/metadata_impl_macros.h"
#include "ui/base/models/dialog_model.h"
#include "ui/base/models/dialog_model_field.h"
#include "ui/events/event.h"
#include "ui/events/keycodes/keyboard_codes.h"
#include "ui/gfx/geometry/insets.h"
#include "ui/views/accessibility/view_accessibility.h"
#include "ui/views/border.h"
#include "ui/views/bubble/bubble_dialog_model_host.h"
#include "ui/views/widget/widget.h"

namespace rumba {
namespace {

DEFINE_LOCAL_ELEMENT_IDENTIFIER_VALUE(kCasillaCuadro);

content::WebContents* WebDe(tabs::TabHandle pestana) {
  tabs::TabInterface* const interfaz = pestana.Get();
  return interfaz ? interfaz->GetContents() : nullptr;
}

std::u16string Etiqueta() {
  return idioma::Texto(u"Nombre de la pestaña", u"Tab name");
}

}  // namespace

CasillaNombre::CasillaNombre(tabs::TabHandle pestana, AlTerminar al_terminar)
    : al_terminar_(std::move(al_terminar)) {
  if (content::WebContents* const web = WebDe(pestana)) {
    SetText(carpetas::TituloDe(web));
    SetPlaceholderText(web->GetTitle());
  }
  set_controller(this);
  SetBorder(views::CreateEmptyBorder(gfx::Insets::VH(0, 4)));
  GetViewAccessibility().SetName(Etiqueta());
}

CasillaNombre::~CasillaNombre() {
  set_controller(nullptr);
}

void CasillaNombre::OnBlur() {
  views::Textfield::OnBlur();
  Terminar(/*guardar=*/true);
}

bool CasillaNombre::HandleKeyEvent(views::Textfield* casilla,
                                   const ui::KeyEvent& evento) {
  if (evento.type() != ui::EventType::kKeyPressed ||
      (evento.key_code() != ui::VKEY_RETURN &&
       evento.key_code() != ui::VKEY_ESCAPE)) {
    return false;
  }
  Terminar(/*guardar=*/evento.key_code() == ui::VKEY_RETURN);
  return true;
}

void CasillaNombre::Terminar(bool guardar) {
  if (!al_terminar_) {
    return;
  }
  // Fuera del evento, que aún la usa.
  base::SingleThreadTaskRunner::GetCurrentDefault()->PostTask(
      FROM_HERE,
      base::BindOnce(std::move(al_terminar_),
                     guardar ? std::make_optional(std::u16string(GetText()))
                             : std::nullopt));
}

BEGIN_METADATA(CasillaNombre)
END_METADATA

void PreguntarNombre(views::View* ancla, tabs::TabHandle pestana) {
  content::WebContents* const web = WebDe(pestana);
  if (!web || !ancla->GetWidget()) {
    return;
  }
  ui::DialogModel::Builder cuadro;
  ui::DialogModel* const modelo = cuadro.model();
  cuadro.SetTitle(idioma::Texto(u"Cambiar el nombre", u"Rename"))
      .AddTextfield(kCasillaCuadro, std::u16string(), carpetas::TituloDe(web),
                    ui::DialogModelTextfield::Params().SetAccessibleName(
                        Etiqueta()))
      .AddOkButton(base::BindOnce(
          [](ui::DialogModel* modelo, tabs::TabHandle pestana) {
            if (content::WebContents* const web = WebDe(pestana)) {
              carpetas::RenombrarPestana(
                  web, modelo->GetTextfieldByUniqueId(kCasillaCuadro)->text());
            }
          },
          // El botón es del modelo: no le sobrevive.
          base::Unretained(modelo), pestana))
      .AddCancelButton(base::DoNothing())
      .SetInitiallyFocusedField(kCasillaCuadro);
  auto burbuja = std::make_unique<views::BubbleDialogModelHost>(
      cuadro.Build(), ancla, views::BubbleBorder::TOP_LEFT);
  views::BubbleDialogDelegate::CreateBubbleDeprecated(
      std::move(burbuja), views::Widget::InitParams::NATIVE_WIDGET_OWNS_WIDGET)
      ->Show();
}

}  // namespace rumba
