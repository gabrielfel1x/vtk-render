#include <vtkActor.h>
#include <vtkNamedColors.h>
#include <vtkNew.h>
#include <vtkPLYReader.h>
#include <vtkPointData.h>
#include <vtkPointGaussianMapper.h>
#include <vtkPolyDataMapper.h>
#include <vtkProperty.h>
#include <vtkRenderWindow.h>
#include <vtkRenderWindowInteractor.h>
#include <vtkRenderer.h>
#include <emscripten/bind.h>

#include <map>
#include <string>
#include <vector>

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

std::vector<double> getBackgroundColor()
{
  std::vector<double> color(3, 0.0);
  if (renderer) {
    renderer->GetBackground(color.data());
  }
  return color;
}

std::vector<double> getModelColor()
{
  std::vector<double> color(3, 0.0);
  if (actor) {
    actor->GetProperty()->GetColor(color.data());
  }
  return color;
}

std::map<std::string, double> getModelStats()
{
  std::map<std::string, double> stats;
  if (mapper && mapper->GetInput()) {
    auto* polyData = mapper->GetInput();
    stats["numPoints"] = static_cast<double>(polyData->GetNumberOfPoints());
    stats["numCells"] = static_cast<double>(polyData->GetNumberOfCells());
    stats["numArrays"] = static_cast<double>(polyData->GetPointData()->GetNumberOfArrays());
    
    double bounds[6];
    polyData->GetBounds(bounds);
    stats["minX"] = bounds[0];
    stats["maxX"] = bounds[1];
    stats["minY"] = bounds[2];
    stats["maxY"] = bounds[3];
    stats["minZ"] = bounds[4];
    stats["maxZ"] = bounds[5];
  }
  return stats;
}

std::vector<std::string> getPointArrayNames()
{
  std::vector<std::string> names;
  if (mapper && mapper->GetInput()) {
    auto* pointData = mapper->GetInput()->GetPointData();
    for (int i = 0; i < pointData->GetNumberOfArrays(); ++i) {
      names.push_back(pointData->GetArrayName(i));
    }
  }
  return names;
}

EMSCRIPTEN_BINDINGS(readply_module)
{
  emscripten::register_vector<double>("VectorDouble");
  emscripten::register_vector<std::string>("VectorString");
  emscripten::register_map<std::string, double>("MapStringDouble");

  emscripten::function("setPointSize", &setPointSize);
  emscripten::function("setScaleFactor", &setScaleFactor);
  emscripten::function("setBackgroundColor", &setBackgroundColor);
  emscripten::function("setModelColor", &setModelColor);
  emscripten::function("setOpacity", &setOpacity);
  emscripten::function("render", &render);
  emscripten::function("resetCamera", &resetCamera);
  emscripten::function("getModelInfo", &getModelInfo);

  emscripten::function("getBackgroundColor", &getBackgroundColor);
  emscripten::function("getModelColor", &getModelColor);
  emscripten::function("getModelStats", &getModelStats);
  emscripten::function("getPointArrayNames", &getPointArrayNames);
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