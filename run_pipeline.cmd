@echo off
setlocal EnableExtensions DisableDelayedExpansion

REM ------------------------------------------------------------
REM End-to-end pipeline runner for this project (Windows CMD)
REM 1) Build C++ app with CMake + MinGW
REM 2) Extract frames from input.mp4 using GStreamer
REM 3) Run face cropper
REM ------------------------------------------------------------

set "PROJECT_DIR=%~dp0"
cd /d "%PROJECT_DIR%"

set "INPUT_VIDEO=input.mp4"
set "CASCADE_XML=haarcascade_frontalface_default.xml"
set "FRAMES_DIR=frames"
set "OUTPUT_DIR=output"
set "BUILD_DIR=build"
set "OPEN_CV_DIR=C:/msys64/mingw64/lib/cmake/opencv4"
set "PACMAN_EXE=C:\msys64\usr\bin\pacman.exe"
set "MSYS_BASH_EXE=C:\msys64\usr\bin\bash.exe"
set "CMAKE_EXE=cmake"
set "GST_EXE=gst-launch-1.0"

if not exist "%INPUT_VIDEO%" (
  echo [ERROR] Missing %INPUT_VIDEO% in project root.
  exit /b 1
)

if not exist "%CASCADE_XML%" (
  echo [ERROR] Missing %CASCADE_XML% in project root.
  exit /b 1
)

where %CMAKE_EXE% >nul 2>nul
if errorlevel 1 (
  if exist "C:\Program Files\CMake\bin\cmake.exe" (
    set "CMAKE_EXE=C:\Program Files\CMake\bin\cmake.exe"
  ) else (
    echo [ERROR] CMake not found. Install with:
    echo         winget install --id Kitware.CMake -e --source winget
    exit /b 1
  )
)

where g++ >nul 2>nul
if errorlevel 1 (
  echo [ERROR] g++ not found in PATH. Install MSYS2 MinGW toolchain first.
  exit /b 1
)

where mingw32-make >nul 2>nul
if errorlevel 1 (
  echo [ERROR] mingw32-make not found in PATH.
  exit /b 1
)

where %GST_EXE% >nul 2>nul
if errorlevel 1 (
  if exist "C:\gstreamer\1.0\msvc_x86_64\bin\gst-launch-1.0.exe" (
    set "GST_EXE=C:\gstreamer\1.0\msvc_x86_64\bin\gst-launch-1.0.exe"
  ) else if exist "C:\msys64\mingw64\bin\gst-launch-1.0.exe" (
    set "GST_EXE=C:\msys64\mingw64\bin\gst-launch-1.0.exe"
  ) else (
    echo [ERROR] gst-launch-1.0 not found. Install with:
    echo         winget install --id gstreamerproject.gstreamer -e --source winget
    echo         OR install MSYS2 packages:
    echo         pacman -S mingw-w64-x86_64-gstreamer mingw-w64-x86_64-gst-plugins-good mingw-w64-x86_64-gst-libav
    exit /b 1
  )
)

if not exist "%OPEN_CV_DIR%\OpenCVConfig.cmake" (
  if exist "%PACMAN_EXE%" (
    if not exist "%MSYS_BASH_EXE%" (
      echo [ERROR] MSYS2 bash not found at %MSYS_BASH_EXE%
      exit /b 1
    )

    echo [INFO] OpenCV CMake config not found. Repairing MSYS2 package state...
    "%MSYS_BASH_EXE%" -lc "pacman -Syu --noconfirm"
    if errorlevel 1 (
      echo [WARN] Full system upgrade returned a non-zero code. Continuing with targeted repair...
    )

    "%MSYS_BASH_EXE%" -lc "pacman -Su --noconfirm"
    if errorlevel 1 (
      echo [WARN] Secondary upgrade step returned a non-zero code. Continuing with targeted repair...
    )

    echo [INFO] Ensuring GCC runtime/toolchain consistency...
    "%MSYS_BASH_EXE%" -lc "pacman -S --noconfirm --overwrite '*' mingw-w64-x86_64-crt mingw-w64-x86_64-headers mingw-w64-x86_64-winpthreads mingw-w64-x86_64-gcc mingw-w64-x86_64-gcc-libs mingw-w64-x86_64-binutils"
    if errorlevel 1 (
      echo [ERROR] Failed to repair MinGW GCC/CRT packages via pacman.
      exit /b 1
    )

    echo [INFO] Installing OpenCV package...
    "%MSYS_BASH_EXE%" -lc "pacman -S --needed --noconfirm --overwrite '*' mingw-w64-x86_64-opencv"
    if errorlevel 1 (
      echo [ERROR] Failed to install OpenCV via pacman.
      exit /b 1
    )

    if not exist "%OPEN_CV_DIR%\OpenCVConfig.cmake" (
      echo [ERROR] OpenCV install finished but CMake config still not found.
      echo         Expected: %OPEN_CV_DIR%\OpenCVConfig.cmake
      exit /b 1
    )
  ) else (
    echo [ERROR] OpenCV not found and pacman unavailable.
    echo         Expected: %OPEN_CV_DIR%\OpenCVConfig.cmake
    exit /b 1
  )
)

if exist "%BUILD_DIR%" (
  echo [INFO] Removing old build directory...
  rmdir /s /q "%BUILD_DIR%"
)

echo [INFO] Configuring project with CMake...
"%CMAKE_EXE%" -S . -B "%BUILD_DIR%" -G "MinGW Makefiles" -DCMAKE_C_COMPILER=gcc -DCMAKE_CXX_COMPILER=g++ -DOpenCV_DIR=%OPEN_CV_DIR%
if errorlevel 1 (
  echo [ERROR] CMake configure failed.
  exit /b 1
)

echo [INFO] Building project...
"%CMAKE_EXE%" --build "%BUILD_DIR%" -j
if errorlevel 1 (
  echo [ERROR] Build failed.
  exit /b 1
)

if not exist "%FRAMES_DIR%" mkdir "%FRAMES_DIR%"
del /q "%FRAMES_DIR%\*.jpg" >nul 2>nul

echo [INFO] Extracting frames from %INPUT_VIDEO%...
"%GST_EXE%" -e filesrc location="%INPUT_VIDEO%" ! qtdemux name=demux demux.video_0 ! queue ! decodebin ! videoconvert ! videoscale ! video/x-raw,width=640,height=640 ! jpegenc ! multifilesink location="%FRAMES_DIR%/frame_%%04d.jpg" index=1
if errorlevel 1 (
  echo [ERROR] Frame extraction failed.
  exit /b 1
)

echo [INFO] Running face cropper...
if exist "%BUILD_DIR%\face_cropper.exe" (
  "%BUILD_DIR%\face_cropper.exe" "%FRAMES_DIR%" "%OUTPUT_DIR%" "%CASCADE_XML%"
) else (
  echo [ERROR] Executable not found at %BUILD_DIR%\face_cropper.exe
  exit /b 1
)

if errorlevel 1 (
  echo [ERROR] face_cropper execution failed.
  exit /b 1
)

echo [SUCCESS] Pipeline completed.
echo [SUCCESS] Cropped faces are available under %OUTPUT_DIR%\frame_*
exit /b 0
