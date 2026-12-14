// Copyright 2026 Codingvibe. Rumba.
//
// Escudos de Rumba, parte de webs peligrosas: avisa antes de abrir una web
// que aparece en listas públicas de malware o de suplantación (phishing), sin
// preguntar a Google (no usa Navegación segura). La lista va junto al
// ejecutable (rumba_peligrosas.txt). Ver docs/escudos.md.

#ifndef RUMBA_ESCUDOS_PELIGROSAS_H_
#define RUMBA_ESCUDOS_PELIGROSAS_H_

namespace content {
class NavigationThrottleRegistry;
}

namespace rumba::escudos {

// Añade el aviso a una navegación del marco principal. Lo llama
// ChromeContentBrowserClient::CreateThrottlesForNavigation (parche 0008).
void AvisarDeWebsPeligrosas(content::NavigationThrottleRegistry& registro);

// Vuelve a leer la lista (tras descargar una nueva).
void RecargarPeligrosas();

}  // namespace rumba::escudos

#endif  // RUMBA_ESCUDOS_PELIGROSAS_H_
