// r6v - the shader library on the console: which translated shader each IM_LOAD is.
//
// The library (r6v_shaders.dslib next to the NRO) is built by shaders/build_library.sh from shaders_dump/:
// each original container with its SPIR-V. Each entry becomes the rex::x360::EntradaShader the deko3d
// renderer draws with.

#pragma once

#include <cstdint>
#include <filesystem>
#include <memory>
#include <span>
#include <vector>

#include <rex/x360/shader_entry.h>

namespace rex::memory {
class Memory;
}

namespace r6v::shaders {

struct Estadisticas {
  uint64_t cargas = 0;               // IM_LOAD / IM_LOAD_IMMEDIATE of a shader
  uint64_t por_direccion = 0;        // step 1
  uint64_t direccion_rechazada = 0;  // step 1 address known, but other code there now
  uint64_t por_aprendizaje = 0;      // step 2
  uint64_t por_microcodigo = 0;      // step 3
  uint64_t por_parecido = 0;         // step 4: distinct patched VS matched by similarity
  uint64_t desconocidas = 0;
  uint64_t objetos = 0;                // shaders created by the game (create hooks)
  uint64_t objetos_sin_entrada = 0;    // their container is not in the library
  uint64_t objetos_sin_direccion = 0;  // no pointer to the microcode found in the object
};

class Biblioteca {
 public:
  Biblioteca();
  ~Biblioteca();

  bool Cargar(const std::filesystem::path& archivo);
  bool cargada() const;

  const rex::x360::EntradaShader* PorContenedor(std::span<const uint8_t> contenedor) const;

  void RegistrarObjeto(rex::memory::Memory* memoria, uint32_t objeto, const rex::x360::EntradaShader* entrada);

  const rex::x360::EntradaShader* Identificar(bool vertices, uint32_t fisica, std::span<const uint32_t> microcodigo);

  Estadisticas estadisticas() const;

 private:
  struct Datos;
  std::unique_ptr<Datos> datos_;
};

Biblioteca& Global();

}  // namespace r6v::shaders
