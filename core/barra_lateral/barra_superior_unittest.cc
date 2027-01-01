// Los botones que no caben en la barra superior: el panel de «»», ordenarlos en
// él y arrastrarlos hasta la barra. Ver docs/barra-lateral.md.
#include "rumba/barra_lateral/barra_superior.h"

#include <algorithm>
#include <memory>
#include <string>
#include <utility>
#include <vector>

#include "base/memory/weak_ptr.h"
#include "base/run_loop.h"
#include "base/strings/string_number_conversions.h"
#include "base/values.h"
#include "components/prefs/pref_registry_simple.h"
#include "components/prefs/testing_pref_service.h"
#include "rumba/aspecto/aspecto.h"
#include "rumba/idioma/idioma.h"
#include "rumba/preferencias/preferencias.h"
#include "testing/gtest/include/gtest/gtest.h"
#include "ui/base/metadata/metadata_header_macros.h"
#include "ui/base/metadata/metadata_impl_macros.h"
#include "ui/base/ui_base_types.h"
#include "ui/compositor/layer.h"
#include "ui/events/base_event_utils.h"
#include "ui/events/event.h"
#include "ui/gfx/geometry/vector2d_conversions.h"
#include "ui/gfx/geometry/vector2d_f.h"
#include "ui/views/controls/button/label_button.h"
#include "ui/views/test/views_test_base.h"
#include "ui/views/view.h"
#include "ui/views/widget/widget.h"

namespace rumba {

namespace idioma {
const char16_t* Texto(const char16_t* es, const char16_t* en) {
  return es;
}
}  // namespace idioma

namespace {

constexpr int kAncho = 900;

class BarraDePrueba : public views::View {
  METADATA_HEADER(BarraDePrueba, views::View)

 public:
  void Layout(PassKey) override {
    if (barra) {
      barra->Colocar();
    }
  }
  std::unique_ptr<BarraSuperior> barra;
};

BEGIN_METADATA(BarraDePrueba)
END_METADATA

// El parámetro: lo que baja la fila de encima del lateral (0, o la segunda fila
// de Mac).
class BarraSuperiorTest : public views::ViewsTestBase,
                          public testing::WithParamInterface<int> {
 public:
  void SetUp() override {
    ViewsTestBase::SetUp();
    for (const char* lista :
         {kOrdenBotonesBarraSuperior, kOrdenBotonesEncimaDeLaWeb,
          kOrdenBotonesAntesDireccion, kOrdenBotonesTrasDireccion,
          kOrdenBotonesDerecha}) {
      preferencias_.registry()->RegisterListPref(lista);
    }
    preferencias_.registry()->RegisterBooleanPref(kPrefDireccionEnLaWeb, true);
    preferencias_.registry()->RegisterBooleanPref(kPrefSombraIconos, false);
    preferencias_.registry()->RegisterBooleanPref(kPrefIconosBajoSemaforo,
                                                  true);

    ventana_ = CreateTestWidget(views::Widget::InitParams::CLIENT_OWNS_WIDGET);
    ventana_->SetBounds(gfx::Rect(100, 100, kAncho, 500));
    auto* raiz = ventana_->SetContentsView(std::make_unique<views::View>());
    vista_ = raiz->AddChildView(std::make_unique<BarraDePrueba>());
    auto* direccion = vista_->AddChildView(std::make_unique<views::View>());
    direccion->SetID(102);
    direccion->SetPreferredSize(gfx::Size(300, 28));
    views::View* const menu = Boton(100);
    desborde_ = Boton(101);
    desborde_->SetCallback(base::BindRepeating(
        [](BarraDePrueba* v) { v->barra->MostrarDesborde(); }, vista_.get()));
    // Seis botones; sobre el lateral caben cuatro y «»».
    for (int id = 1; id <= 6; ++id) {
      botones_.push_back(Boton(id));
    }
    vista_->barra = std::make_unique<BarraSuperior>(
        vista_, direccion, menu, desborde_, nullptr,
        std::vector<views::View*>(), std::vector<views::View*>(), nullptr,
        &preferencias_);
    vista_->AddPreTargetHandler(vista_->barra.get());
    vista_->barra->SetActiva(true);
    vista_->SetProperty(kAnchoZonaBotones, 236);
    vista_->SetProperty(kInicioWeb, 240);
    vista_->SetProperty(kFinWeb, kAncho - 8);
    vista_->SetProperty(kBajadaBotones, GetParam());
    vista_->SetBounds(0, 0, kAncho, kAltoBarraSuperior + GetParam());
    vista_->DeprecatedLayoutImmediately();
    ventana_->Show();
  }

  void TearDown() override {
    if (vista_->barra) {
      vista_->RemovePreTargetHandler(vista_->barra.get());
      vista_->barra.reset();
    }
    botones_.clear();
    desborde_ = nullptr;
    vista_ = nullptr;
    base::RunLoop().RunUntilIdle();
    ventana_.reset();
    ViewsTestBase::TearDown();
  }

 protected:
  views::LabelButton* Boton(int id) {
    auto* boton =
        vista_->AddChildView(std::make_unique<views::LabelButton>());
    boton->SetID(id);
    boton->SetPreferredSize(gfx::Size(34, 34));
    boton->SetTooltipText(u"Botón " + base::NumberToString16(id));
    return boton;
  }

  // Como las que pone ExtensionsToolbarDesktop: justo antes de su vecino.
  views::LabelButton* Extension(int id, views::View* vecino) {
    views::LabelButton* const boton = Boton(id);
    boton->SetProperty(kClaveBoton, std::make_unique<std::string>(
                                        "Extension:" + base::NumberToString(id)));
    boton->SetProperty(kClaveVecino, std::make_unique<std::string>(
                                         BarraSuperior::Clave(vecino)));
    vista_->ReorderChildView(boton, vista_->GetIndexOf(vecino).value());
    botones_.push_back(boton);
    return boton;
  }

  // Los que se ven en la barra, de izquierda a derecha.
  std::string SeVen() {
    vista_->DeprecatedLayoutImmediately();
    std::vector<std::pair<int, int>> puestos;
    for (views::LabelButton* boton : botones_) {
      if (boton->width() > 0) {
        puestos.emplace_back(boton->x(), boton->GetID());
      }
    }
    std::ranges::sort(puestos);
    std::string texto;
    for (const auto& [x, id] : puestos) {
      texto += base::NumberToString(id);
    }
    return texto;
  }

  std::string Guardado(const char* lista) {
    std::string texto;
    for (const base::Value& clave : preferencias_.GetList(lista)) {
      texto += clave.GetString().back();
    }
    return texto;
  }

  views::Widget* AbrirPanel() {
    vista_->barra->MostrarDesborde();
    views::Widget::Widgets hijas =
        views::Widget::GetAllOwnedWidgets(ventana_->GetNativeView());
    return hijas.empty() ? nullptr : (*hijas.begin()).get();
  }

  // Las filas del panel, de arriba abajo.
  std::vector<views::LabelButton*> Filas(views::Widget* panel) {
    std::vector<views::LabelButton*> filas;
    Buscar(panel->GetContentsView(), filas);
    return filas;
  }

  std::string EnPanel(views::Widget* panel) {
    std::string texto;
    for (views::LabelButton* fila : Filas(panel)) {
      texto += static_cast<char>(fila->GetText().back());
    }
    return texto;
  }

  gfx::Point EnBarra(int x, int y) {
    gfx::Point punto(x, y);
    views::View::ConvertPointToScreen(vista_, &punto);
    return punto;
  }

  static gfx::Point Centro(views::View* vista) {
    return vista->GetBoundsInScreen().CenterPoint();
  }

  // Pulsa en `de` (de la ventana `ventana`), va hasta `a` y suelta.
  void Arrastrar(views::Widget* ventana, gfx::Point de, gfx::Point a) {
    Raton(ventana, ui::EventType::kMousePressed, de);
    for (int paso = 1; paso <= 8; ++paso) {
      Raton(ventana, ui::EventType::kMouseDragged,
            de + gfx::ToRoundedVector2d(gfx::ScaleVector2d(
                     gfx::Vector2dF(a - de), paso / 8.0f)));
      vista_->DeprecatedLayoutImmediately();
    }
    // Quieto en el sitio: no debe ir y venir entre dos órdenes.
    Raton(ventana, ui::EventType::kMouseDragged, a);
    vista_->DeprecatedLayoutImmediately();
    Raton(ventana, ui::EventType::kMouseReleased, a);
    // Sacar el último cierra el panel, y su ventana se borra.
    const base::WeakPtr<views::Widget> sigue = ventana->GetWeakPtr();
    base::RunLoop().RunUntilIdle();
    if (sigue && !sigue->IsClosed()) {
      ventana->LayoutRootViewIfNecessary();
    }
  }

  void Raton(views::Widget* ventana, ui::EventType tipo, gfx::Point pantalla) {
    const gfx::Point dentro =
        pantalla - ventana->GetClientAreaBoundsInScreen().OffsetFromOrigin();
    ui::MouseEvent evento(tipo, dentro, dentro, ui::EventTimeForNow(),
                          ui::EF_LEFT_MOUSE_BUTTON, ui::EF_LEFT_MOUSE_BUTTON);
    // A la vista raíz, no a la ventana: en Mac, la ventana solo arrastra si el
    // botón del ratón de verdad está pulsado.
    views::View* const raiz = ventana->GetRootView();
    if (tipo == ui::EventType::kMousePressed) {
      raiz->OnMousePressed(evento);
    } else if (tipo == ui::EventType::kMouseDragged) {
      raiz->OnMouseDragged(evento);
    } else {
      raiz->OnMouseReleased(evento);
    }
  }

  int CentroFila() { return kAltoBarraSuperior / 2 + GetParam(); }

  TestingPrefServiceSimple preferencias_;
  std::unique_ptr<views::Widget> ventana_;
  raw_ptr<BarraDePrueba> vista_ = nullptr;
  raw_ptr<views::LabelButton> desborde_ = nullptr;
  std::vector<raw_ptr<views::LabelButton>> botones_;

 private:
  static void Buscar(views::View* en, std::vector<views::LabelButton*>& filas) {
    for (views::View* hijo : en->children()) {
      if (std::string(hijo->GetClassName()) == "FilaDelPanel") {
        filas.push_back(static_cast<views::LabelButton*>(hijo));
      }
      Buscar(hijo, filas);
    }
  }
};

TEST_P(BarraSuperiorTest, LosQueNoCabenVanAlPanel) {
  EXPECT_EQ("1234", SeVen());
  views::Widget* panel = AbrirPanel();
  ASSERT_TRUE(panel);
  EXPECT_EQ("56", EnPanel(panel));
}

TEST_P(BarraSuperiorTest, SeSacaUnoALaBarra) {
  views::Widget* panel = AbrirPanel();
  ASSERT_TRUE(panel);
  Arrastrar(panel, Centro(Filas(panel)[0]),
            EnBarra(botones_[1]->x() + 4, CentroFila()));
  EXPECT_EQ("1523", SeVen());
  EXPECT_EQ("152346", Guardado(kOrdenBotonesBarraSuperior));
  // El panel sigue abierto, con el que ha salido para hacerle sitio.
  EXPECT_EQ("46", EnPanel(panel));
}

TEST_P(BarraSuperiorTest, ElSacadoSeVe) {
  // Como el icono de un botón de verdad, que pinta en su propia capa.
  auto* const dentro =
      botones_[4]->AddChildView(std::make_unique<views::View>());
  dentro->SetPaintToLayer();
  vista_->DeprecatedLayoutImmediately();
  EXPECT_EQ(0.0f, dentro->layer()->opacity());
  views::Widget* panel = AbrirPanel();
  ASSERT_TRUE(panel);
  Arrastrar(panel, Centro(Filas(panel)[0]),
            EnBarra(botones_[1]->x() + 4, CentroFila()));
  EXPECT_EQ("1523", SeVen());
  EXPECT_EQ(1.0f, dentro->layer()->opacity());
}

TEST_P(BarraSuperiorTest, JustoAntesDeLaFlechaTambienSale) {
  views::Widget* panel = AbrirPanel();
  ASSERT_TRUE(panel);
  Arrastrar(panel, Centro(Filas(panel)[1]),
            EnBarra(desborde_->x() - 3, CentroFila()));
  EXPECT_EQ("1236", SeVen());
  EXPECT_EQ("45", EnPanel(panel));
}

TEST_P(BarraSuperiorTest, SeSacaALaZonaDeLaWeb) {
  views::Widget* panel = AbrirPanel();
  ASSERT_TRUE(panel);
  const base::WeakPtr<views::Widget> sigue = panel->GetWeakPtr();
  Arrastrar(panel, Centro(Filas(panel)[1]),
            EnBarra(260, kAltoBarraSuperior / 2));
  EXPECT_EQ("6", Guardado(kOrdenBotonesEncimaDeLaWeb));
  // El otro ocupa el sitio de «»», que ya no hace falta, y el panel se cierra.
  EXPECT_EQ("123456", SeVen());
  EXPECT_FALSE(desborde_->GetVisible() && desborde_->width() > 0);
  EXPECT_TRUE(!sigue || sigue->IsClosed());
}

TEST_P(BarraSuperiorTest, SeOrdenaEnElPanel) {
  views::Widget* panel = AbrirPanel();
  ASSERT_TRUE(panel);
  gfx::Point arriba = Centro(Filas(panel)[0]);
  arriba.Offset(0, -12);
  Arrastrar(panel, Centro(Filas(panel)[1]), arriba);
  EXPECT_EQ("1234", SeVen());
  EXPECT_EQ("65", EnPanel(panel));
  EXPECT_EQ("123465", Guardado(kOrdenBotonesBarraSuperior));
  // Y de vuelta, al final.
  gfx::Point abajo = Centro(Filas(panel)[1]);
  abajo.Offset(0, 12);
  Arrastrar(panel, Centro(Filas(panel)[0]), abajo);
  EXPECT_EQ("56", EnPanel(panel));
}

TEST_P(BarraSuperiorTest, SoltadoLejosNoCambiaNada) {
  views::Widget* panel = AbrirPanel();
  ASSERT_TRUE(panel);
  Arrastrar(panel, Centro(Filas(panel)[0]), EnBarra(700, 400));
  EXPECT_EQ("1234", SeVen());
  EXPECT_EQ("56", EnPanel(panel));
  EXPECT_EQ("", Guardado(kOrdenBotonesBarraSuperior));
}

TEST_P(BarraSuperiorTest, UnoDeLaBarraSeGuardaEnLaFlecha) {
  Arrastrar(ventana_.get(), Centro(botones_[0]),
            EnBarra(desborde_->bounds().CenterPoint().x(), CentroFila()));
  EXPECT_EQ("2345", SeVen());
  EXPECT_EQ("234561", Guardado(kOrdenBotonesBarraSuperior));
}

TEST_P(BarraSuperiorTest, PulsarUnaFilaPulsaElBoton) {
  int pulsado = 0;
  botones_[5]->SetCallback(
      base::BindRepeating([](int* n) { ++*n; }, &pulsado));
  views::Widget* panel = AbrirPanel();
  ASSERT_TRUE(panel);
  const gfx::Point centro = Centro(Filas(panel)[1]);
  Raton(panel, ui::EventType::kMousePressed, centro);
  Raton(panel, ui::EventType::kMouseReleased, centro);
  base::RunLoop().RunUntilIdle();
  EXPECT_EQ(1, pulsado);
  EXPECT_EQ("1234", SeVen());
}

TEST_P(BarraSuperiorTest, MientrasSeSacaSeVeBajoElRaton) {
  views::Widget* panel = AbrirPanel();
  ASSERT_TRUE(panel);
  EXPECT_EQ(0, botones_[5]->width());
  const gfx::Point destino = EnBarra(desborde_->x() + 6, CentroFila());
  const gfx::Point origen = Centro(Filas(panel)[1]);
  Raton(panel, ui::EventType::kMousePressed, origen);
  Raton(panel, ui::EventType::kMouseDragged, origen + gfx::Vector2d(0, 9));
  Raton(panel, ui::EventType::kMouseDragged, destino);
  vista_->DeprecatedLayoutImmediately();
  EXPECT_EQ(34, botones_[5]->width());
  EXPECT_EQ(1.0f, botones_[5]->layer()->opacity());
  EXPECT_TRUE(botones_[5]->GetBoundsInScreen().Contains(destino));
  Raton(panel, ui::EventType::kMouseReleased, destino);
}

TEST_P(BarraSuperiorTest, CerrarElPanelAMedioArrastreLoCancela) {
  views::Widget* panel = AbrirPanel();
  ASSERT_TRUE(panel);
  const gfx::Point origen = Centro(Filas(panel)[0]);
  Raton(panel, ui::EventType::kMousePressed, origen);
  Raton(panel, ui::EventType::kMouseDragged, origen + gfx::Vector2d(0, 9));
  Raton(panel, ui::EventType::kMouseDragged, EnBarra(60, CentroFila()));
  panel->CloseNow();
  EXPECT_EQ("1234", SeVen());
  EXPECT_EQ("", Guardado(kOrdenBotonesBarraSuperior));
}

TEST_P(BarraSuperiorTest, QuitarUnBotonConElPanelAbierto) {
  views::Widget* panel = AbrirPanel();
  ASSERT_TRUE(panel);
  views::LabelButton* const ultimo = botones_.back();
  botones_.pop_back();
  vista_->RemoveChildViewT(ultimo);
  vista_->DeprecatedLayoutImmediately();
  // Su fila ya no lleva a ninguna parte, ni pulsada ni arrastrada.
  Arrastrar(panel, Centro(Filas(panel)[1]), EnBarra(60, CentroFila()));
  EXPECT_EQ("12345", SeVen());
}

// Una extensión sin sitio propio va delante de su vecino, y no de los demás.
TEST_P(BarraSuperiorTest, UnaExtensionNuevaVaConSuVecino) {
  base::ListValue web;
  web.Append(BarraSuperior::Clave(botones_[1]));
  web.Append(BarraSuperior::Clave(botones_[0]));
  preferencias_.SetList(kOrdenBotonesEncimaDeLaWeb, std::move(web));
  Extension(7, /*vecino=*/botones_[0]);
  EXPECT_EQ("3456271", SeVen());
  // También en el lateral.
  base::ListValue lateral;
  lateral.Append(BarraSuperior::Clave(botones_[5]));
  lateral.Append(BarraSuperior::Clave(botones_[4]));
  preferencias_.SetList(kOrdenBotonesBarraSuperior, std::move(lateral));
  Extension(8, /*vecino=*/botones_[5]);
  EXPECT_EQ("865", SeVen().substr(0, 3));
}

// Con el vecino oculto (el botón de las extensiones), siguen en su sitio.
TEST_P(BarraSuperiorTest, LaExtensionSigueSinSuVecino) {
  base::ListValue web;
  web.Append(BarraSuperior::Clave(botones_[1]));
  web.Append(BarraSuperior::Clave(botones_[0]));
  preferencias_.SetList(kOrdenBotonesEncimaDeLaWeb, std::move(web));
  Extension(7, /*vecino=*/botones_[0]);
  botones_[0]->SetVisible(false);
  EXPECT_EQ("345627", SeVen());
}

// Se arrastra sola: su vecino y las otras se quedan.
TEST_P(BarraSuperiorTest, UnaExtensionSeMueveSola) {
  base::ListValue web;
  web.Append(BarraSuperior::Clave(botones_[0]));
  preferencias_.SetList(kOrdenBotonesEncimaDeLaWeb, std::move(web));
  Extension(7, /*vecino=*/botones_[0]);
  views::View* const otra = Extension(8, /*vecino=*/botones_[0]);
  EXPECT_EQ("23456781", SeVen());
  Arrastrar(ventana_.get(), Centro(otra),
            EnBarra(botones_[1]->x() + 4, CentroFila()));
  // Con uno más delante, los dos últimos ya no caben.
  EXPECT_EQ("823471", SeVen());
  EXPECT_EQ("71", Guardado(kOrdenBotonesEncimaDeLaWeb));
  EXPECT_EQ("Extension:8",
            preferencias_.GetList(kOrdenBotonesBarraSuperior)[0].GetString());
}

// Descargas, historial, incógnito…: salen de una caja vacía que va con la web, y
// cada uno se mueve solo.
TEST_P(BarraSuperiorTest, LosDeUnaCajaSeMuevenSueltos) {
  views::View* const caja = vista_->AddChildView(std::make_unique<views::View>());
  caja->SetID(9);
  vista_->RemovePreTargetHandler(vista_->barra.get());
  vista_->barra.reset();
  vista_->barra = std::make_unique<BarraSuperior>(
      vista_, vista_->GetViewByID(102), vista_->GetViewByID(100), desborde_,
      nullptr, std::vector<views::View*>{caja},
      std::vector<views::View*>(), nullptr, &preferencias_);
  vista_->AddPreTargetHandler(vista_->barra.get());
  vista_->barra->SetActiva(true);
  Extension(7, caja);
  views::View* const medio = Extension(8, caja);
  Extension(9, caja);
  // Sin haber movido nada, los tres con la web, en su orden.
  EXPECT_EQ("1234789", SeVen());
  // El de en medio, solo, al principio del lateral.
  Arrastrar(ventana_.get(), Centro(medio),
            EnBarra(botones_[0]->x() + 4, CentroFila()));
  EXPECT_EQ("812379", SeVen());
  EXPECT_EQ("Extension:8",
            preferencias_.GetList(kOrdenBotonesBarraSuperior)[0].GetString());
  // Uno nuevo sale donde los demás de la caja, no en el lateral.
  views::LabelButton* const nuevo = Extension(5, caja);
  nuevo->SetProperty(kClaveBoton, std::make_unique<std::string>("Extension:n"));
  EXPECT_EQ("8123795", SeVen());
}

// Quitar una extensión mientras se arrastra su botón.
TEST_P(BarraSuperiorTest, QuitarLaQueSeArrastra) {
  views::LabelButton* const primero = botones_[0];
  Raton(ventana_.get(), ui::EventType::kMousePressed, Centro(primero));
  Raton(ventana_.get(), ui::EventType::kMouseDragged,
        EnBarra(120, CentroFila()));
  Raton(ventana_.get(), ui::EventType::kMouseDragged,
        EnBarra(300, kAltoBarraSuperior / 2));
  botones_.erase(botones_.begin());
  vista_->RemoveChildViewT(primero);
  EXPECT_EQ("23456", SeVen());
  EXPECT_EQ("", Guardado(kOrdenBotonesBarraSuperior));
}

TEST_P(BarraSuperiorTest, LaSegundaFilaEsOpcional) {
  EXPECT_TRUE(vista_->GetProperty(kQuiereSegundaFila));
  preferencias_.SetBoolean(kPrefIconosBajoSemaforo, false);
  EXPECT_FALSE(vista_->GetProperty(kQuiereSegundaFila));
}

// A pantalla completa en Mac la barra tiene capa propia: al quedarse sin forma
// no puede quedar una máscara, que la tapaba entera.
TEST_P(BarraSuperiorTest, SinFormaNoQuedaMascara) {
  views::View barra;
  barra.SetBounds(0, 0, 800, 68);
  DarForma(&barra, 34, 240);
  barra.SetPaintToLayer();
  EXPECT_TRUE(barra.layer()->layer_mask_layer());
  DarForma(&barra, 0, 240);
  EXPECT_FALSE(barra.layer()->layer_mask_layer());
  EXPECT_TRUE(barra.clip_path().isEmpty());
}

INSTANTIATE_TEST_SUITE_P(Filas,
                         BarraSuperiorTest,
                         testing::Values(0, kAltoBarraSuperior));

}  // namespace
}  // namespace rumba
