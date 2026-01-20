# VTK WebAssembly - Documentação

## O que é isso

Esse projeto compila código C++ (usando VTK) para WebAssembly, permitindo rodar visualizações 3D no navegador. O C++ não roda direto no browser - ele é compilado para um formato binário (.wasm) que o navegador consegue executar.

## Arquitetura

### Arquivos gerados na compilação

Quando você compila um projeto, o Emscripten gera dois arquivos:

```
MeuApp.js   -> Código JavaScript que carrega e gerencia o .wasm
MeuApp.wasm -> Código C++ compilado em binário
```

O `.js` é o intermediário entre o navegador e o código compilado. Ele:
- Faz download do `.wasm`
- Compila o binário para código de máquina
- Expõe as funções C++ como `Module.nomeDaFuncao()`

O `.wasm` contém a lógica real - seu código C++, VTK, OpenGL, tudo compilado.

### Fluxo de execução

```
1. Navegador carrega index.html
2. HTML carrega MeuApp.js
3. MeuApp.js faz fetch do MeuApp.wasm
4. Navegador compila o .wasm (leva alguns ms/segundos)
5. Módulo fica pronto
6. JavaScript pode chamar Module.funcao()
7. Chamada vai pro .wasm, C++ executa, resultado volta
```

## Compilação

### Pré-requisitos

- Docker com a imagem `kitware/vtk-wasm-sdk`
- CMake 3.13+

### Comando de build

```bash
# entrar no container
docker run -it --rm -v $(pwd):/src kitware/vtk-wasm-sdk:wasm64

# dentro do container
cd /src/Cone
mkdir build && cd build
emcmake cmake .. -DVTK_DIR=/VTK-install/Release/wasm64/lib/cmake/vtk
cmake --build .
```

O `emcmake` é um wrapper do CMake que configura o Emscripten como compilador.

### Flags importantes no CMakeLists.txt

```cmake
target_link_options(MeuApp PRIVATE
  "-lembind"                # ativa o Embind (binding C++ <-> JS)
  "-sALLOW_MEMORY_GROWTH=1" # permite alocar mais memória em runtime
  "-sMEMORY64=1"            # usa ponteiros de 64 bits
  "-sWASM_BIGINT=1"         # suporte a BigInt no JS
)
```

Para projetos que leem arquivos (como ReadPLY):

```cmake
target_link_options(ReadPLY PRIVATE
  "-lembind"
  "-sALLOW_MEMORY_GROWTH=1"
  "-sMEMORY64=1"
  "-sWASM_BIGINT=1"
  "-sINITIAL_MEMORY=256MB"                        # memória inicial maior
  "-sMAXIMUM_MEMORY=4GB"                          # limite de memória
  "-sEXPORTED_RUNTIME_METHODS=['callMain','FS']"  # exporta FS e callMain
  "-sFORCE_FILESYSTEM=1"                          # ativa filesystem virtual
)
```

## Embind - Expondo C++ para JavaScript

### O que é

Embind é a biblioteca do Emscripten que permite expor funções C++ para JavaScript. Sem ele, o JS não consegue chamar seu código.

### Como usar

No C++:

```cpp
#include <emscripten/bind.h>

void setResolution(int res) {
  // lógica
}

int getResolution() {
  return 42;
}

EMSCRIPTEN_BINDINGS(meu_modulo) {
  emscripten::function("setResolution", &setResolution);
  emscripten::function("getResolution", &getResolution);
}
```

No JavaScript:

```javascript
Module.setResolution(10);
let res = Module.getResolution(); // 42
```

### Tipos suportados

**Primitivos (funcionam direto):**
- int, float, double
- bool
- std::string

**Containers (precisam ser registrados):**

```cpp
#include <vector>
#include <map>
#include <array>

EMSCRIPTEN_BINDINGS(meu_modulo) {
  // std::vector
  emscripten::register_vector<double>("VectorDouble");
  emscripten::register_vector<std::string>("VectorString");

  // std::map
  emscripten::register_map<std::string, double>("MapStringDouble");

  // std::array (value_array)
  emscripten::value_array<std::array<double, 3>>("Array3d")
    .element(emscripten::index<0>())
    .element(emscripten::index<1>())
    .element(emscripten::index<2>());
}
```

**Usando no JS:**

```javascript
// vector
let vec = Module.getColors(); // retorna VectorDouble
let r = vec.get(0);
let g = vec.get(1);
let size = vec.size();
vec.delete(); // IMPORTANTE: libera memória

// map
let stats = Module.getStats(); // retorna MapStringDouble
let keys = stats.keys();
for (let i = 0; i < keys.size(); i++) {
  let key = keys.get(i);
  let value = stats.get(key);
}
keys.delete();
stats.delete();

// array (vira array JS normal)
let center = Module.getCenter(); // [x, y, z]
```

## Sistema de arquivos virtual

O Emscripten tem um filesystem virtual. Útil pra ler arquivos que o usuário faz upload.

### Escrevendo arquivo

```javascript
// Usuário seleciona arquivo
let file = input.files[0];
let reader = new FileReader();

reader.onload = function(e) {
  let data = new Uint8Array(e.target.result);
  FS.writeFile('input.ply', data); // escreve no FS virtual
  Module.callMain([]);              // executa main() do C++
};

reader.readAsArrayBuffer(file);
```

### No C++

```cpp
int main() {
  vtkNew<vtkPLYReader> reader;
  reader->SetFileName("input.ply"); // lê do FS virtual
  // ...
}
```

### Flags necessárias

```cmake
"-sEXPORTED_RUNTIME_METHODS=['callMain','FS']"
"-sFORCE_FILESYSTEM=1"
```

## Inicialização do módulo

### Modo padrão (sem MODULARIZE)

O módulo carrega automaticamente quando o JS é incluído.

```html
<script>
  var Module = {
    canvas: document.getElementById('canvas'),
    onRuntimeInitialized: function() {
      // módulo pronto
    }
  };
</script>
<script src="MeuApp.js"></script>
```

Para não executar o main() automaticamente:

```javascript
var Module = {
  noInitialRun: true,
  onRuntimeInitialized: function() {
    // pronto, mas main() não rodou ainda
  }
};

// depois, quando quiser:
Module.callMain([]);
```

### Modo MODULARIZE (async/await)

Adiciona no CMake:

```cmake
"-sMODULARIZE=1"
"-sEXPORT_NAME=createMeuApp"
```

No JS:

```javascript
const Module = await createMeuApp({
  canvas: document.getElementById('canvas')
});

// pronto pra usar
Module.setResolution(10);
```

Vantagens:
- Código mais limpo com async/await
- Pode criar múltiplas instâncias
- Controle explícito de quando inicializa

## Estrutura de um projeto

```
MeuProjeto/
├── CMakeLists.txt
├── MeuApp.cxx
├── index.html
└── build/           (gerado)
    ├── MeuApp.js
    ├── MeuApp.wasm
    └── index.html
```

### CMakeLists.txt mínimo

```cmake
cmake_minimum_required(VERSION 3.13)
project(MeuApp)

if(NOT EMSCRIPTEN)
  message(FATAL_ERROR "Use emcmake")
endif()

find_package(VTK COMPONENTS
  CommonCore
  RenderingOpenGL2
  InteractionStyle
  # outros módulos que precisar
)

add_executable(MeuApp MeuApp.cxx)
target_link_libraries(MeuApp PRIVATE ${VTK_LIBRARIES})

target_link_options(MeuApp PRIVATE
  "-lembind"
  "-sALLOW_MEMORY_GROWTH=1"
)

vtk_module_autoinit(
  TARGETS MeuApp
  MODULES ${VTK_LIBRARIES}
)

# copia HTML pro build
add_custom_command(
  TARGET MeuApp POST_BUILD
  COMMAND ${CMAKE_COMMAND} -E copy_if_different
    "${CMAKE_CURRENT_SOURCE_DIR}/index.html"
    $<TARGET_FILE_DIR:MeuApp>
)
```

### HTML mínimo

```html
<!DOCTYPE html>
<html>
<body>
  <canvas id="canvas"></canvas>

  <script>
    var Module = {
      canvas: document.getElementById('canvas')
    };
  </script>
  <script src="MeuApp.js"></script>
</body>
</html>
```

## Padrão de código C++

### Variáveis globais para acesso via Embind

```cpp
namespace {
  vtkRenderWindow* renderWindow = nullptr;
  vtkRenderer* renderer = nullptr;
  // outros objetos que precisam ser acessados
}
```

### Funções expostas

```cpp
void render() {
  if (renderWindow) {
    renderWindow->Render();
  }
}

void setBackgroundColor(double r, double g, double b) {
  if (renderer) {
    renderer->SetBackground(r, g, b);
    render();
  }
}
```

### Main inicializa e guarda referências

```cpp
int main() {
  renderer = vtkRenderer::New();
  renderWindow = vtkRenderWindow::New();
  renderWindow->AddRenderer(renderer);

  // setup da cena...

  vtkNew<vtkRenderWindowInteractor> interactor;
  interactor->SetRenderWindow(renderWindow);

  renderWindow->Render();
  interactor->Start();

  return 0;
}
```

## Comunicação JS -> C++

```
JavaScript                          WebAssembly
    |                                   |
Module.setColor(1.0, 0.0, 0.0)          |
    |                                   |
    v                                   |
Embind converte args -----------------> setColor(1.0, 0.0, 0.0)
                                        |
                                        v
                                    C++ executa
                                    VTK atualiza
                                    OpenGL renderiza
                                        |
    <-----------------------------------|
    resultado (se tiver)
```

## Servindo localmente

Precisa de um servidor HTTP (CORS):

```bash
# Python
python -m http.server 8000

# Node
npx serve .
```

Abre `http://localhost:8000` no navegador.

## Diferenças entre mappers VTK

| Mapper | Uso | Tamanho do ponto |
|--------|-----|------------------|
| vtkPolyDataMapper | Geometria geral | actor->GetProperty()->SetPointSize() |
| vtkPointGaussianMapper | Nuvens de pontos | mapper->SetScaleFactor() |

Não misture os métodos - cada mapper tem seu jeito de configurar.

## Memória

Containers retornados pelo Embind precisam ser liberados manualmente:

```javascript
let vec = Module.getData();
// usa vec...
vec.delete(); // libera memória no WASM
```

Se não liberar, vaza memória.

## Debug

Build em modo Debug:

```bash
emcmake cmake .. -DCMAKE_BUILD_TYPE=Debug
```

Gera source maps e permite debug no DevTools do navegador.

## Arquiteturas suportadas

| Arquitetura | Descrição | Flag |
|-------------|-----------|------|
| wasm32 | 32 bits, sem threads | (padrão) |
| wasm32-threads | 32 bits, com threads | -pthread |
| wasm64 | 64 bits, sem threads | -sMEMORY64=1 |
| wasm64-threads | 64 bits, com threads | -sMEMORY64=1 -pthread |

Esse projeto usa wasm64 por padrão (ponteiros de 64 bits, mais memória disponível).
