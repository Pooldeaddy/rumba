#include "rumba/icono_mac/icono_mac.h"

#import <AppKit/AppKit.h>

namespace rumba::icono_mac {
namespace {

Icono g_elegido = Icono::kAutomatico;

// La rejilla de Apple: 824 de 1024 píxeles, con sitio para la sombra. Los
// dibujos van en unidades de 0 a 100 dentro de ella, como en core/marca.
constexpr CGFloat kLado = 1024;
constexpr CGFloat kMargen = 100;
constexpr CGFloat kEscala = 8.24;

NSColor* Color(int rojo, int verde, int azul) {
  return [NSColor colorWithSRGBRed:rojo / 255.0
                             green:verde / 255.0
                              blue:azul / 255.0
                             alpha:1];
}

// En los SVG la vertical crece hacia abajo; aquí, hacia arriba.
NSPoint Punto(CGFloat x, CGFloat y) {
  return NSMakePoint(x, 100 - y);
}

// La mitad violeta de la ola, hasta abajo.
NSBezierPath* Ola() {
  NSBezierPath* ola = [NSBezierPath bezierPath];
  [ola moveToPoint:Punto(0, 56)];
  [ola curveToPoint:Punto(50, 56)
      controlPoint1:Punto(17, 40)
      controlPoint2:Punto(33, 40)];
  [ola curveToPoint:Punto(100, 56)
      controlPoint1:Punto(67, 72)
      controlPoint2:Punto(83, 72)];
  [ola lineToPoint:Punto(100, 100)];
  [ola lineToPoint:Punto(0, 100)];
  [ola closePath];
  return ola;
}

// El cuadrado redondeado. Desde macOS 26 las esquinas son más abiertas y su
// curva entra poco a poco en los lados: con un arco normal, el icono se ve más
// cuadrado que los del sistema. Medido sobre el de Safari.
NSBezierPath* Forma() {
  if (@available(macOS 26, *)) {
    constexpr CGFloat kRadio = 26.335;
    NSBezierPath* forma = [NSBezierPath bezierPath];
    // Las cuatro esquinas, girando un cuarto de vuelta cada vez.
    for (int esquina = 0; esquina < 4; ++esquina) {
      // A `a` radios de la esquina por un lado y `b` por el siguiente.
      auto punto = [esquina](CGFloat a, CGFloat b) {
        const CGFloat x = 100 - a * kRadio;
        const CGFloat y = 100 - b * kRadio;
        switch (esquina) {
          case 0:
            return NSMakePoint(x, y);
          case 1:
            return NSMakePoint(y, 100 - x);
          case 2:
            return NSMakePoint(100 - x, 100 - y);
          default:
            return NSMakePoint(100 - y, x);
        }
      };
      if (esquina == 0) {
        [forma moveToPoint:punto(1.52866, 0)];
      } else {
        [forma lineToPoint:punto(1.52866, 0)];
      }
      [forma curveToPoint:punto(0.63149, 0.07491)
            controlPoint1:punto(1.08849, 0)
            controlPoint2:punto(0.86841, 0)];
      [forma curveToPoint:punto(0.07491, 0.63149)
            controlPoint1:punto(0.37282, 0.16906)
            controlPoint2:punto(0.16906, 0.37282)];
      [forma curveToPoint:punto(0, 1.52866)
            controlPoint1:punto(0, 0.86841)
            controlPoint2:punto(0, 1.08849)];
    }
    [forma closePath];
    return forma;
  }
  return [NSBezierPath bezierPathWithRoundedRect:NSMakeRect(0, 0, 100, 100)
                                         xRadius:22.5
                                         yRadius:22.5];
}

NSImage* Dibujar(Icono icono) {
  NSBitmapImageRep* mapa =
      [[NSBitmapImageRep alloc] initWithBitmapDataPlanes:nullptr
                                              pixelsWide:kLado
                                              pixelsHigh:kLado
                                           bitsPerSample:8
                                         samplesPerPixel:4
                                                hasAlpha:YES
                                                isPlanar:NO
                                          colorSpaceName:NSDeviceRGBColorSpace
                                             bytesPerRow:0
                                            bitsPerPixel:0];
  if (!mapa) {
    return nil;
  }
  [NSGraphicsContext saveGraphicsState];
  NSGraphicsContext.currentContext =
      [NSGraphicsContext graphicsContextWithBitmapImageRep:mapa];

  NSAffineTransform* rejilla = [NSAffineTransform transform];
  [rejilla translateXBy:kMargen yBy:kMargen];
  [rejilla scaleBy:kEscala];
  [rejilla concat];

  NSBezierPath* forma = Forma();
  NSColor* coral = Color(0xFF, 0x6B, 0x57);
  NSColor* fondo = icono == Icono::kOriginal ? coral
                   : icono == Icono::kOscuro ? Color(0x1B, 0x19, 0x22)
                                             : NSColor.whiteColor;

  // La sombra no sigue la escala: va en píxeles.
  [NSGraphicsContext saveGraphicsState];
  NSShadow* sombra = [[NSShadow alloc] init];
  sombra.shadowOffset = NSMakeSize(0, -10);
  sombra.shadowBlurRadius = 23;
  sombra.shadowColor = [NSColor colorWithWhite:0 alpha:0.28];
  [sombra set];
  [fondo set];
  [forma fill];
  [NSGraphicsContext restoreGraphicsState];

  if (icono == Icono::kOriginal) {
    [forma addClip];
  } else {
    // La esfera, centrada: 80 de cada 100, como la brújula de Safari.
    constexpr CGFloat lado = 80;
    NSAffineTransform* esfera = [NSAffineTransform transform];
    [esfera translateXBy:(100 - lado) / 2 yBy:(100 - lado) / 2];
    [esfera scaleBy:lado / 100];
    [esfera concat];
    NSBezierPath* circulo =
        [NSBezierPath bezierPathWithOvalInRect:NSMakeRect(0, 0, 100, 100)];
    [circulo addClip];
    [coral set];
    [circulo fill];
  }
  [Color(0x6E, 0x56, 0xF7) set];
  [Ola() fill];
  [NSGraphicsContext restoreGraphicsState];

  NSImage* imagen = [[NSImage alloc] initWithSize:NSMakeSize(512, 512)];
  mapa.size = imagen.size;
  [imagen addRepresentation:mapa];
  return imagen;
}

// `applicationIconImage` solo le llega al Dock de Apple. Dock+, su sustituto,
// lee el icono de un PNG con el identificador de la app; vale mientras esté
// abierta. Con nil se borra, y vuelve a enseñar el del paquete. Si Dock+ no
// está en este Mac, no se escribe nada.
void CompartirConDockPlus(NSImage* imagen) {
  static dispatch_queue_t cola = dispatch_queue_create(
      "com.codingvibe.rumba.icono",
      dispatch_queue_attr_make_with_qos_class(DISPATCH_QUEUE_SERIAL,
                                              QOS_CLASS_UTILITY, 0));
  NSString* identificador = NSBundle.mainBundle.bundleIdentifier;
  if (!identificador) {
    return;
  }
  CGImageRef dibujo = [imagen CGImageForProposedRect:nullptr
                                             context:nil
                                               hints:nil];
  NSBitmapImageRep* mapa =
      dibujo ? [[NSBitmapImageRep alloc] initWithCGImage:dibujo] : nil;
  dispatch_async(cola, ^{
    NSFileManager* archivos = NSFileManager.defaultManager;
    NSURL* soporte = [archivos URLsForDirectory:NSApplicationSupportDirectory
                                      inDomains:NSUserDomainMask]
                         .firstObject;
    NSURL* dock_plus = [soporte URLByAppendingPathComponent:@"DockPlus"];
    if (![dock_plus checkResourceIsReachableAndReturnError:nil]) {
      return;
    }
    NSURL* carpeta = [dock_plus URLByAppendingPathComponent:@"Iconos"];
    NSURL* destino = [carpeta
        URLByAppendingPathComponent:[identificador
                                        stringByAppendingString:@".png"]];
    if (!mapa) {
      [archivos removeItemAtURL:destino error:nil];
      return;
    }
    [archivos createDirectoryAtURL:carpeta
        withIntermediateDirectories:YES
                         attributes:nil
                              error:nil];
    [[mapa representationUsingType:NSBitmapImageFileTypePNG properties:@{}]
        writeToURL:destino
        atomically:YES];
  });
}

void Actualizar() {
  Icono icono = g_elegido;
  if (icono == Icono::kAutomatico) {
    if (@available(macOS 26, *)) {
      // El sistema ya lo cambia solo, con sus luces.
      NSApp.applicationIconImage = nil;
      CompartirConDockPlus(nil);
      return;
    }
    NSAppearanceName aspecto = [NSApp.effectiveAppearance
        bestMatchFromAppearancesWithNames:@[
          NSAppearanceNameAqua, NSAppearanceNameDarkAqua
        ]];
    icono = [aspecto isEqualToString:NSAppearanceNameDarkAqua]
                ? Icono::kOscuro
                : Icono::kBlanco;
  }
  NSImage* imagen = Dibujar(icono);
  NSApp.applicationIconImage = imagen;
  CompartirConDockPlus(imagen);
}

}  // namespace
}  // namespace rumba::icono_mac

// Avisa de que el sistema ha pasado a claro o a oscuro.
@interface RumbaAspectoDelSistema : NSObject
@end

@implementation RumbaAspectoDelSistema
- (void)observeValueForKeyPath:(NSString*)clave
                      ofObject:(id)objeto
                        change:(NSDictionary*)cambio
                       context:(void*)contexto {
  rumba::icono_mac::Actualizar();
}
@end

namespace rumba::icono_mac {

void Poner(int icono) {
  static RumbaAspectoDelSistema* vigia = nil;
  if (!vigia) {
    vigia = [[RumbaAspectoDelSistema alloc] init];
    [NSApp addObserver:vigia
            forKeyPath:@"effectiveAppearance"
               options:0
               context:nullptr];
  }
  g_elegido = icono >= static_cast<int>(Icono::kBlanco) &&
                      icono <= static_cast<int>(Icono::kOriginal)
                  ? static_cast<Icono>(icono)
              : icono == 4 ? Icono::kBlanco
                           : Icono::kAutomatico;
  Actualizar();
}

}  // namespace rumba::icono_mac
