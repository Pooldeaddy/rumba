#include "rumba/sincro/almacen.h"

#include <algorithm>

#include "base/base64.h"
#include "base/containers/span.h"
#include "base/strings/strcat.h"
#include "base/strings/string_number_conversions.h"
#include "crypto/hash.h"

namespace rumba::sincro {
namespace {

std::string Huella(const std::string& texto) {
  const auto resumen = crypto::hash::Sha256(base::as_byte_span(texto));
  return base::Base64Encode(base::span(resumen).first<9u>());
}

std::string HuellaDe(const Registro& registro) {
  return Huella(base::StrCat({registro.tipo, "\n", registro.id, "\n",
                              base::NumberToString(registro.marca.contador),
                              "\n", registro.marca.dispositivo}));
}

}  // namespace

Almacen::Almacen(std::string dispositivo)
    : dispositivo_(std::move(dispositivo)) {}

Almacen::~Almacen() = default;

Marca Almacen::Siguiente() {
  Marca marca{++reloj_, dispositivo_};
  Ver(marca);
  return marca;
}

void Almacen::Ver(const Marca& marca) {
  reloj_ = std::max(reloj_, marca.contador);
  uint64_t& visto = visto_[marca.dispositivo];
  visto = std::max(visto, marca.contador);
}

std::optional<Registro> Almacen::Cambiar(const std::string& tipo,
                                         const std::string& id,
                                         std::string valor) {
  Registro& registro = registros_[{tipo, id}];
  if (registro.valor == valor) {
    return std::nullopt;
  }
  registro.tipo = tipo;
  registro.id = id;
  registro.marca = Siguiente();
  registro.valor = std::move(valor);
  registro.borrado_en = base::Time();
  return registro;
}

std::optional<Registro> Almacen::Borrar(const std::string& tipo,
                                        const std::string& id,
                                        base::Time ahora) {
  const auto it = registros_.find({tipo, id});
  if (it == registros_.end() || it->second.borrado()) {
    return std::nullopt;
  }
  Registro& registro = it->second;
  registro.marca = Siguiente();
  registro.valor.reset();
  registro.borrado_en = ahora;
  return registro;
}

bool Almacen::Mezclar(const Registro& llegado) {
  Ver(llegado.marca);
  const auto it = registros_.find({llegado.tipo, llegado.id});
  // Gana la marca mayor. Con eso, si en un sitio se borra y en otro se cambia
  // después, se conserva el cambio: es el que tiene la marca mayor.
  if (it != registros_.end() && it->second.marca >= llegado.marca) {
    return false;
  }
  registros_[{llegado.tipo, llegado.id}] = llegado;
  return true;
}

const Registro* Almacen::Buscar(const std::string& tipo,
                                const std::string& id) const {
  const auto it = registros_.find({tipo, id});
  return it == registros_.end() ? nullptr : &it->second;
}

std::vector<const Registro*> Almacen::DeTipo(const std::string& tipo) const {
  std::vector<const Registro*> salida;
  for (auto it = registros_.lower_bound({tipo, std::string()});
       it != registros_.end() && it->first.first == tipo; ++it) {
    salida.push_back(&it->second);
  }
  return salida;
}

std::vector<Registro> Almacen::QueLeFalta(const Vector& suyo) const {
  std::vector<Registro> salida;
  for (const auto& [clave, registro] : registros_) {
    const auto visto = suyo.find(registro.marca.dispositivo);
    if (visto == suyo.end() || visto->second < registro.marca.contador) {
      salida.push_back(registro);
    }
  }
  // Por orden de marca: el otro los aplica en el mismo orden en que pasaron.
  std::ranges::sort(salida, {}, &Registro::marca);
  return salida;
}

std::vector<std::string> Almacen::Huellas() const {
  std::vector<std::string> huellas;
  huellas.reserve(registros_.size());
  for (const auto& [clave, registro] : registros_) {
    huellas.push_back(HuellaDe(registro));
  }
  return huellas;
}

std::string Almacen::Resumen() const {
  return Huella(base::StrCat(Huellas()));
}

std::vector<Registro> Almacen::QueNoEsta(
    const std::set<std::string>& suyas) const {
  std::vector<Registro> salida;
  for (const auto& [clave, registro] : registros_) {
    if (!suyas.contains(HuellaDe(registro))) {
      salida.push_back(registro);
    }
  }
  std::ranges::sort(salida, {}, &Registro::marca);
  return salida;
}

void Almacen::OlvidarLapidas(base::Time limite) {
  std::erase_if(registros_, [&](const auto& par) {
    return par.second.borrado() && par.second.borrado_en < limite;
  });
}

// static
base::DictValue Almacen::ValorDeRegistro(const Registro& registro) {
  base::DictValue valor;
  valor.Set("tipo", registro.tipo);
  valor.Set("id", registro.id);
  // Los contadores pueden pasar de 2^31: van en texto.
  valor.Set("contador", base::NumberToString(registro.marca.contador));
  valor.Set("dispositivo", registro.marca.dispositivo);
  if (registro.valor) {
    valor.Set("valor", *registro.valor);
  } else {
    valor.Set("borrado_en",
              base::NumberToString(
                  registro.borrado_en.ToDeltaSinceWindowsEpoch().InSeconds()));
  }
  return valor;
}

// static
std::optional<Registro> Almacen::RegistroDeValor(const base::DictValue& valor) {
  const std::string* tipo = valor.FindString("tipo");
  const std::string* id = valor.FindString("id");
  const std::string* contador = valor.FindString("contador");
  const std::string* dispositivo = valor.FindString("dispositivo");
  Registro registro;
  if (!tipo || !id || !contador || !dispositivo || dispositivo->empty() ||
      !base::StringToUint64(*contador, &registro.marca.contador)) {
    return std::nullopt;
  }
  registro.tipo = *tipo;
  registro.id = *id;
  registro.marca.dispositivo = *dispositivo;
  if (const std::string* texto = valor.FindString("valor")) {
    registro.valor = *texto;
  } else {
    int64_t segundos = 0;
    if (const std::string* borrado = valor.FindString("borrado_en")) {
      base::StringToInt64(*borrado, &segundos);
    }
    registro.borrado_en =
        base::Time::FromDeltaSinceWindowsEpoch(base::Seconds(segundos));
  }
  return registro;
}

base::DictValue Almacen::AValor() const {
  base::ListValue lista;
  for (const auto& [clave, registro] : registros_) {
    lista.Append(ValorDeRegistro(registro));
  }
  base::DictValue valor;
  valor.Set("dispositivo", dispositivo_);
  valor.Set("reloj", base::NumberToString(reloj_));
  valor.Set("registros", std::move(lista));
  return valor;
}

void Almacen::CargarDeValor(const base::DictValue& valor) {
  if (const std::string* reloj = valor.FindString("reloj")) {
    uint64_t numero = 0;
    if (base::StringToUint64(*reloj, &numero)) {
      reloj_ = std::max(reloj_, numero);
    }
  }
  if (const base::ListValue* lista = valor.FindList("registros")) {
    for (const base::Value& elemento : *lista) {
      if (!elemento.is_dict()) {
        continue;
      }
      if (std::optional<Registro> registro =
              RegistroDeValor(elemento.GetDict())) {
        Mezclar(*registro);
      }
    }
  }
}

}  // namespace rumba::sincro
