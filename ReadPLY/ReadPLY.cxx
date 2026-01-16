#include <vtkActor.h>
#include <vtkNamedColors.h>
#include <vtkNew.h>
#include <vtkPLYReader.h>
#include <vtkPolyDataMapper.h>
#include <vtkProperty.h>
#include <vtkRenderWindow.h>
#include <vtkRenderWindowInteractor.h>
#include <vtkRenderer.h>
#include <vtkPointGaussianMapper.h>

int main(int argc, char* argv[])
{
  vtkNew<vtkNamedColors> colors;

  std::string inputFilename = "nuvem_de_pontos.ply";

  vtkNew<vtkPLYReader> reader;
  reader->SetFileName(inputFilename.c_str());

  vtkNew<vtkPointGaussianMapper> mapper;
    mapper->EmissiveOff();
    mapper->SetScaleFactor(0.0);
    mapper->ScalarVisibilityOn();
    mapper->SetScalarModeToUsePointData();
  mapper->SetInputConnection(reader->GetOutputPort());

  vtkNew<vtkActor> actor;
  actor->SetMapper(mapper);
  actor->GetProperty()->SetColor(colors->GetColor3d("DarkGray").GetData());

  vtkNew<vtkRenderer> renderer;
  vtkNew<vtkRenderWindow> renderWindow;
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
