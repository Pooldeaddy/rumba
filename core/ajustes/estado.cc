#include "rumba/ajustes/estado.h"

#include "base/functional/bind.h"
#include "chrome/browser/profiles/profile.h"
#include "content/public/browser/web_ui.h"
#include "rumba/escudos/estadisticas.h"
#include "rumba/sincro/servicio.h"

namespace rumba {

void EstadoAjustes::RegisterMessages() {
  web_ui()->RegisterMessageCallback(
      "rumbaEstado",
      base::BindRepeating(&EstadoAjustes::Leer, base::Unretained(this)));
}

void EstadoAjustes::Leer(const base::ListValue& args) {
  if (args.empty()) {
    return;
  }
  AllowJavascript();
  Profile* const perfil = Profile::FromWebUI(web_ui());
  int parados = 0;
  for (const base::Value& dia : escudos::Ultimos(perfil->GetPrefs(), 7)) {
    parados += dia.GetDict().FindInt("bloqueos").value_or(0);
  }
  sincro::Servicio* const sincro =
      perfil->IsOffTheRecord() ? nullptr : sincro::Servicio::De(perfil);
  const bool sincronizada =
      sincro && sincro->estado() != sincro::Servicio::Estado::kApagada;
  ResolveJavascriptCallback(
      args[0],
      base::DictValue()
          .Set("parados", parados)
          .Set("sincronizada", sincronizada)
          .Set("dispositivos",
               sincronizada ? static_cast<int>(sincro->Dispositivos().size())
                            : 0));
}

}  // namespace rumba
