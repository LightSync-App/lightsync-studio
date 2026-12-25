#include <objbase.h>
#include <windows.h>

#include "app/application.h"

int WINAPI wWinMain(HINSTANCE, HINSTANCE, PWSTR, int) {
  const HRESULT comResult = CoInitializeEx(nullptr, COINIT_APARTMENTTHREADED);
  if (FAILED(comResult)) {
    return 1;
  }

  lightsync::Application application;
  const int result = application.Run();

  CoUninitialize();
  return result;
}
