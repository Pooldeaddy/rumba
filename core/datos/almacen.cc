#include "rumba/datos/almacen.h"

#include <map>
#include <memory>
#include <utility>

#include "base/files/file_path.h"
#include "base/files/file_util.h"
#include "base/functional/bind.h"
#include "base/json/json_reader.h"
#include "base/json/json_writer.h"
#include "base/supports_user_data.h"
#include "base/task/sequenced_task_runner.h"
#include "base/task/thread_pool.h"
#include "base/time/time.h"
#include "content/public/browser/browser_context.h"

namespace rumba {
namespace {

constexpr base::TaskTraits kTareas = {
    base::MayBlock(), base::TaskPriority::USER_VISIBLE,
    base::TaskShutdownBehavior::BLOCK_SHUTDOWN};

std::optional<std::string> Leer(const base::FilePath& ruta) {
  std::string texto;
  if (!base::ReadFileToString(ruta, &texto)) {
    return std::nullopt;
  }
  return texto;
}

// Los almacenes de un perfil, por nombre.
constexpr char kClave[] = "rumba.almacenes";

struct Almacenes : public base::SupportsUserData::Data {
  std::map<std::string, std::unique_ptr<Almacen>> por_nombre;
};

}  // namespace

// static
Almacen* Almacen::Para(content::BrowserContext* contexto,
                       const std::string& nombre) {
  if (!contexto || contexto->IsOffTheRecord()) {
    return nullptr;
  }
  auto* todos = static_cast<Almacenes*>(contexto->GetUserData(kClave));
  if (!todos) {
    auto nuevos = std::make_unique<Almacenes>();
    todos = nuevos.get();
    contexto->SetUserData(kClave, std::move(nuevos));
  }
  std::unique_ptr<Almacen>& almacen = todos->por_nombre[nombre];
  if (!almacen) {
    almacen = std::make_unique<Almacen>(
        contexto->GetPath().AppendASCII("Rumba " + nombre + ".json"));
  }
  return almacen.get();
}

Almacen::Almacen(const base::FilePath& ruta)
    : escritor_(ruta,
                base::ThreadPool::CreateSequencedTaskRunner(kTareas),
                base::Seconds(2)) {
  base::ThreadPool::PostTaskAndReplyWithResult(
      FROM_HERE, kTareas, base::BindOnce(&Leer, ruta),
      base::BindOnce(&Almacen::Leido, weak_factory_.GetWeakPtr()));
}

Almacen::~Almacen() {
  if (escritor_.HasPendingWrite()) {
    escritor_.DoScheduledWrite();
  }
}

void Almacen::AlCargar(base::OnceClosure listo) {
  if (cargado_) {
    std::move(listo).Run();
  } else {
    esperando_.push_back(std::move(listo));
  }
}

void Almacen::Cambiar(base::OnceCallback<void(base::ListValue&)> cambio) {
  if (!cargado_) {
    esperando_.push_back(base::BindOnce(
        &Almacen::Cambiar, base::Unretained(this), std::move(cambio)));
    return;
  }
  std::move(cambio).Run(lista_);
  escritor_.ScheduleWrite(this);
  avisos_.Notify();
}

base::CallbackListSubscription Almacen::AlCambiar(
    base::RepeatingClosure aviso) {
  return avisos_.Add(std::move(aviso));
}

std::optional<std::string> Almacen::SerializeData() {
  return base::WriteJson(lista_);
}

void Almacen::Leido(std::optional<std::string> texto) {
  if (texto) {
    if (std::optional<base::ListValue> leida =
            base::JSONReader::ReadList(*texto, base::JSON_PARSE_RFC)) {
      lista_ = std::move(*leida);
      lista_.EraseIf([](const base::Value& v) { return !v.is_dict(); });
    }
  }
  cargado_ = true;
  std::vector<base::OnceClosure> esperando = std::move(esperando_);
  esperando_.clear();
  for (base::OnceClosure& listo : esperando) {
    std::move(listo).Run();
  }
}

}  // namespace rumba
