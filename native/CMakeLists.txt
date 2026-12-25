cmake_minimum_required(VERSION 3.28)
project(LightSyncStudio LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 23)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

if(MSVC)
  add_compile_options(/nologo /permissive- /W4 /WX /sdl /D_UNICODE /DUNICODE)
endif()

add_executable(LightSyncStudio WIN32
  app/main.cpp
  app/application.cpp
  app/application.h
  platform/windows/window.cpp
  platform/windows/window.h
  rendering/renderer.cpp
  rendering/renderer.h
  networking/named_pipe_ipc.cpp
  networking/named_pipe_ipc.h
  engine/process_supervisor.cpp
  engine/process_supervisor.h
  storage/show_repository.cpp
  storage/show_repository.h
  models/effect_sampler.cpp
  models/effect_sampler.h
  engine/process_supervisor.cpp
  engine/process_supervisor.h
)

target_include_directories(LightSyncStudio PRIVATE
  ${CMAKE_CURRENT_SOURCE_DIR}
)

target_link_libraries(LightSyncStudio PRIVATE
  d2d1
  d3d11
  dcomp
  dwrite
  dxgi
  dwmapi
  comctl32
  ole32
  shell32
  uuid
  advapi32
  bcrypt
)

enable_testing()

add_executable(NamedPipeIpcTests
  tests/ipc_protocol_test.cpp
)

target_include_directories(NamedPipeIpcTests PRIVATE
  ${CMAKE_CURRENT_SOURCE_DIR}
)

add_test(NAME NamedPipeIpcTests COMMAND NamedPipeIpcTests)

add_executable(ShowRepositoryTests
  tests/show_repository_test.cpp
  storage/show_repository.cpp
  storage/show_repository.h
)

target_include_directories(ShowRepositoryTests PRIVATE
  ${CMAKE_CURRENT_SOURCE_DIR}
)

add_test(NAME ShowRepositoryTests COMMAND ShowRepositoryTests)

add_executable(EffectSamplerTests
  tests/effect_sampler_test.cpp
  models/effect_sampler.cpp
  models/effect_sampler.h
)

target_include_directories(EffectSamplerTests PRIVATE
  ${CMAKE_CURRENT_SOURCE_DIR}
)

add_test(NAME EffectSamplerTests COMMAND EffectSamplerTests)
