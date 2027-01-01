#ifndef RUMBA_CARPETAS_PROTEGER_FIJADA_H_
#define RUMBA_CARPETAS_PROTEGER_FIJADA_H_

namespace content {
class NavigationThrottleRegistry;
}

namespace rumba::carpetas {

// Un favorito o un pin no cambia de página: lo que la cambiaría se abre en una
// pestaña del día. Para
// ChromeContentBrowserClient::CreateThrottlesForNavigation().
void ProtegerFijadas(content::NavigationThrottleRegistry& registro);

}  // namespace rumba::carpetas

#endif  // RUMBA_CARPETAS_PROTEGER_FIJADA_H_
