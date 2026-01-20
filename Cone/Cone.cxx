#include "vtkCallbackCommand.h"
#include "vtkConeSource.h"
#include "vtkInteractorStyleTrackballCamera.h"
#include "vtkNew.h"
#include "vtkPolyData.h"
#include "vtkPolyDataMapper.h"
#include "vtkProperty.h"
#include "vtkRenderWindow.h"
#include "vtkRenderWindowInteractor.h"
#include "vtkRenderer.h"
#include "vtkRendererCollection.h"

#include <emscripten/bind.h>

#include <array>
#include <cstdlib>
#include <iostream>
#include <string>

namespace {
  vtkConeSource* coneSource = nullptr;
  vtkRenderWindow* renderWindow = nullptr;
}

void setConeResolution(int resolution) {
  if (coneSource) {
    coneSource->SetResolution(resolution);
    if (renderWindow) renderWindow->Render();
  }
}

void setConeHeight(double height) {
  if (coneSource) {
    coneSource->SetHeight(height);
    if (renderWindow) renderWindow->Render();
  }
}

void setConeRadius(double radius) {
  if (coneSource) {
    coneSource->SetRadius(radius);
    if (renderWindow) renderWindow->Render();
  }
}

void render() {
  if (renderWindow) {
    renderWindow->Render();
  }
}

std::string getConeInfo() {
  if (coneSource) {
    std::string info = "resolution: " + std::to_string(coneSource->GetResolution()) + ", height: " + std::to_string(coneSource->GetHeight()) + ", radius: " + std::to_string(coneSource->GetRadius());
    return info;
  }
  return "cone not initialized";
}

std::array<double, 3> getConeCenter() {
  std::array<double, 3> center = {0.0, 0.0, 0.0};
  if (coneSource) {
    double* c = coneSource->GetCenter();
    center[0] = c[0];
    center[1] = c[1];
    center[2] = c[2];
  }
  return center;
}

void setConeCenter(double x, double y, double z) {
  if (coneSource) {
    coneSource->SetCenter(x, y, z);
    if (renderWindow) renderWindow->Render();
  }
}

void setBackgroundColor(double r, double g, double b) {
  if (renderWindow && renderWindow->GetRenderers()->GetFirstRenderer()) {
    renderWindow->GetRenderers()->GetFirstRenderer()->SetBackground(r, g, b);
    renderWindow->Render();
  }
}

int getResolution() {
  if (coneSource) {
    return coneSource->GetResolution();
  }
  return 0;
}

double getHeight() {
  if (coneSource) {
    return coneSource->GetHeight();
  }
  return 0.0;
}

double getRadius() {
  if (coneSource) {
    return coneSource->GetRadius();
  }
  return 0.0;
}

EMSCRIPTEN_BINDINGS(cone_module) {
  emscripten::value_array<std::array<double, 3>>("Array3d")
    .element(emscripten::index<0>())
    .element(emscripten::index<1>())
    .element(emscripten::index<2>())
    ;

  emscripten::function("setConeResolution", &setConeResolution);
  emscripten::function("setConeHeight", &setConeHeight);
  emscripten::function("setConeRadius", &setConeRadius);
  emscripten::function("render", &render);
  emscripten::function("getConeInfo", &getConeInfo);
  emscripten::function("getConeCenter", &getConeCenter);
  emscripten::function("setConeCenter", &setConeCenter);
  emscripten::function("setBackgroundColor", &setBackgroundColor);
  emscripten::function("getResolution", &getResolution);
  emscripten::function("getHeight", &getHeight);
  emscripten::function("getRadius", &getRadius);
}


int main(int argc, char* argv[])
{
  vtkNew<vtkRenderer> renderer;
  
  renderWindow = vtkRenderWindow::New();
  renderWindow->SetMultiSamples(0);
  renderWindow->AddRenderer(renderer);
  
  vtkNew<vtkRenderWindowInteractor> renderWindowInteractor;
  renderWindowInteractor->SetRenderWindow(renderWindow);

  vtkNew<vtkInteractorStyleTrackballCamera> style;
  renderWindowInteractor->SetInteractorStyle(style);
  style->SetDefaultRenderer(renderer);

  coneSource = vtkConeSource::New();
  coneSource->SetResolution(8);
  coneSource->SetHeight(1.0);
  coneSource->SetRadius(0.5);
  coneSource->Update();

  vtkNew<vtkPolyDataMapper> mapper;
  mapper->SetInputConnection(coneSource->GetOutputPort());

  vtkNew<vtkActor> actor;
  actor->SetMapper(mapper);
  actor->GetProperty()->SetEdgeVisibility(1);
  actor->GetProperty()->SetEdgeColor(1, 0, 1);

  renderer->AddActor(actor);

  
  renderer->SetBackground(0.2, 0.3, 0.4);
  renderWindow->SetSize(300, 300);
  
  vtkNew<vtkCallbackCommand> onDeleteCallback;
  onDeleteCallback->SetCallback(
    [](vtkObject* caller, unsigned long, void*, void*) {
      if (coneSource != nullptr) {
        coneSource->Delete();
        coneSource = nullptr;
      }
      if (renderWindow != nullptr) {
        renderWindow->Delete();
        renderWindow = nullptr;
      }
    });
  renderWindowInteractor->AddObserver(vtkCommand::DeleteEvent, onDeleteCallback);
  
  renderWindow->Render();

  renderWindowInteractor->Start();

  return 0;
}
