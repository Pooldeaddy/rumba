# Vídeo: códecs y Widevine

Sin los códecs H.264 y AAC, muchas webs de vídeo no reproducen nada: solo sirven sus vídeos en MP4 con esos formatos. YouTube sí funciona porque también los ofrece en VP9 y AV1, que Chromium trae de serie.

## Qué lleva Rumba

Las versiones de distribución (`compilar-chromium.ps1 -Distribucion`) añaden a `args.gn`:

| Ajuste | Para qué |
| --- | --- |
| `proprietary_codecs = true` | Acepta MP4, H.264, AAC y HEVC en las webs. |
| `ffmpeg_branding = "Chrome"` | Incluye en ffmpeg los decodificadores de H.264 y AAC. |
| `enable_widevine = true` | Vídeo protegido (Netflix, Disney+, Prime Video, Spotify web). |

Las compilaciones de desarrollo no los llevan, porque cambiarlos obliga a recompilar buena parte de Chromium.

## Decodificadores del sistema

En Windows, Chromium decodifica H.264 y HEVC con la tarjeta gráfica (Media Foundation y D3D11) siempre que puede. ffmpeg solo se usa cuando el equipo no tiene decodificación por hardware para ese vídeo, y siempre para el audio AAC.

En Mac pasa lo mismo con VideoToolbox.

## Widevine

El módulo de Widevine no va dentro del instalador. Lo descarga el actualizador de componentes de Chromium de los servidores de Google, igual que en Chrome (ver [privacidad.md](privacidad.md)). Así lo hacen también otros navegadores basados en Chromium; meterlo dentro del instalador sí exigiría un acuerdo con Google.

Para que Netflix y similares den vídeo en alta calidad, Widevine exige que el navegador esté firmado con un certificado de VMP (Verified Media Path). Rumba lo hará con el servicio EVS de castLabs, gratuito, en el mismo paso que la firma de código de Windows y Mac. Sin esa firma, algunos servicios reproducen en baja calidad o no reproducen.

## Patentes

H.264, AAC y HEVC tienen patentes. Los navegadores basados en Chromium que los distribuyen suelen apoyarse en los decodificadores del sistema operativo y en ffmpeg. Lo que dicen los programas de licencias a 16 de diciembre de 2026:

| Códec | Condiciones publicadas | Para Rumba |
| --- | --- | --- |
| H.264 ([Via LA](https://www.via-la.com/licensing-programs/avc-h-264/)) | Gratis las primeras 100 000 unidades al año; después, 0,20 $ por unidad | Sin coste al principio, pero hay que firmar la licencia. |
| AAC ([Via LA](https://www.via-la.com/licensing-programs/aac/)) | 0,98 $ por unidad desde la primera, más 15 000 $ al entrar (1 000 $ para empresas de hasta 15 personas y menos de 1 M$ de ingresos). El precio para programas de ordenador hay que pedirlo | Es el punto delicado. No dicen si una descarga gratuita cuenta como venta. |
| HEVC | Sin revisar | Rumba solo usa el decodificador del equipo, no lleva uno propio. |

Antes de publicar hay que preguntar a Via LA por un navegador gratuito, o a un abogado. Alternativa que hay que estudiar: usar también para AAC el decodificador del sistema (Media Foundation en Windows, AudioToolbox en Mac) y quitar el de ffmpeg.

## Comprobado

El 15 de diciembre de 2026, con la compilación de distribución:

- un MP4 de 1280×720 (H.264 con AAC) se reproduce sin perder fotogramas;
- las webs reciben que H.264, AAC y HEVC están admitidos;
- Widevine se descarga desde `rumba://components` (4.10.3112.0) y deja abrir una sesión de vídeo protegido. No se ha probado con una cuenta de Netflix o similar.

## Pendiente

- Firma VMP con castLabs EVS (junto a la firma de código).
- Preguntar a Via LA por las licencias de AAC y H.264 antes de publicar, y estudiar el AAC del sistema.
