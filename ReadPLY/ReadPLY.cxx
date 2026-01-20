#include <vtkActor.h>
#include <vtkNamedColors.h>
#include <vtkNew.h>
#include <vtkPLYReader.h>
#include <vtkPointGaussianMapper.h>
#include <vtkPolyDataMapper.h>
#include <vtkProperty.h>
#include <vtkRenderWindow.h>
#include <vtkRenderWindowInteractor.h>
#include <vtkRenderer.h>
#include <emscripten/bind.h>
#include <string>

namespace {
  vtkActor* actor = nullptr;
  vtkRenderWindow* renderWindow = nullptr;
  vtkRenderer* renderer = nullptr;
  vtkPointGaussianMapper* mapper = nullptr;
}

void setPointSize(double size)
{
  if (actor) {
    actor->GetProperty()->SetPointSize(size);
    if (renderWindow)
      renderWindow->Render();
  }
}

void setScaleFactor(double factor)
{
  if (mapper) {
    mapper->SetScaleFactor(factor);
    if (renderWindow)
      renderWindow->Render();
  }
}

void setBackgroundColor(double r, double g, double b)
{
  if (renderer) {
    renderer->SetBackground(r, g, b);
    if (renderWindow)
      renderWindow->Render();
  }
}

void setModelColor(double r, double g, double b)
{
  if (actor) {
    actor->GetProperty()->SetColor(r, g, b);
    if (renderWindow)
      renderWindow->Render();
  }
}

void setOpacity(double opacity)
{
  if (actor) {
    actor->GetProperty()->SetOpacity(opacity);
    if (renderWindow)
      renderWindow->Render();
  }
}

void render()
{
  if (renderWindow) {
    renderWindow->Render();
  }
}

void resetCamera()
{
  if (renderer) {
    renderer->ResetCamera();
    if (renderWindow)
      renderWindow->Render();
  }
}

std::string getModelInfo()
{
  if (mapper && mapper->GetInput()) {
    auto* polyData = mapper->GetInput();
    std::string info = "points: " + std::to_string(polyData->GetNumberOfPoints()) + ", cells: " + std::to_string(polyData->GetNumberOfCells());
    return info;
  }
  return "no model loaded";
}

EMSCRIPTEN_BINDINGS(readply_module)
{
  emscripten::function("setPointSize", &setPointSize);
  emscripten::function("setScaleFactor", &setScaleFactor);
  emscripten::function("setBackgroundColor", &setBackgroundColor);
  emscripten::function("setModelColor", &setModelColor);
  emscripten::function("setOpacity", &setOpacity);
  emscripten::function("render", &render);
  emscripten::function("resetCamera", &resetCamera);
  emscripten::function("getModelInfo", &getModelInfo);
}

int main(int argc, char* argv[])
{
  vtkNew<vtkNamedColors> colors;

  std::string inputFilename = "input.ply";

  vtkNew<vtkPLYReader> reader;
  reader->SetFileName(inputFilename.c_str());

  mapper = vtkPointGaussianMapper::New();
  mapper->EmissiveOff();
  mapper->SetScaleFactor(0.0);
  mapper->ScalarVisibilityOn();
  mapper->SetScalarModeToUsePointData();
  mapper->SetInputConnection(reader->GetOutputPort());

  actor = vtkActor::New();
  actor->SetMapper(mapper);
  actor->GetProperty()->SetColor(colors->GetColor3d("DarkGray").GetData());

  renderer = vtkRenderer::New();

  renderWindow = vtkRenderWindow::New();
  renderWindow->AddRenderer(renderer);

  vtkNew<vtkRenderWindowInteractor> renderWindowInteractor;
  renderWindowInteractor->SetRenderWindow(renderWindow);

  renderer->AddActor(actor);
  renderer->SetBackground(colors->GetColor3d("SeaGreen").GetData());

  renderWindow->SetWindowName("ReadPLY");
  renderWindow->Render();
  renderWindowInteractor->Start();

  return EXIT_SUCCESS;
}