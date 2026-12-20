#ifndef RUMBA_CONCENTRACION_FRENO_H_
#define RUMBA_CONCENTRACION_FRENO_H_

namespace content {
class NavigationThrottleRegistry;
}

namespace rumba::concentracion {

// Durante el modo concentración, las webs de la lista que distraen enseñan
// «Estás concentrado» con «Entrar igual». Para
// ChromeContentBrowserClient::CreateThrottlesForNavigation().
void FrenarDistracciones(content::NavigationThrottleRegistry& registro);

}  // namespace rumba::concentracion

#endif  // RUMBA_CONCENTRACION_FRENO_H_
