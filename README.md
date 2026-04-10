# Face Extraction Pipeline (GStreamer + OpenCV C++17)

This project is a complete two-part solution for the assignment:

1. Part 1: Extract video frames from `input.mp4` as JPEG images (`640x640`) using GStreamer.
2. Part 2: Detect faces from extracted frames with OpenCV Haar Cascade and save crops into per-frame folders.

## Assignment Requirements Coverage

| Requirement | Implemented |
|---|---|
| Read MP4 file | Yes (`filesrc location=input.mp4`) |
| Decode video stream | Yes (`qtdemux -> decodebin`) |
| Resize to 640x640 | Yes (`videoscale` + `video/x-raw,width=640,height=640`) |
| Convert frames to JPEG | Yes (`jpegenc`) |
| Save sequentially as `frame_0001.jpg...` | Yes (`multifilesink location="frames/frame_%04d.jpg" index=1`) |
| Read JPEGs in sorted order | Yes (numeric sort in C++ using extracted trailing frame number) |
| Load Haar cascade XML | Yes (`haarcascade_frontalface_default.xml`) |
| Detect all faces, crop each | Yes (`detectMultiScale` + `imwrite` per face) |
| Per-frame output folders (`output/frame_1/...`) | Yes |
| Save as `face_1.jpg`, `face_2.jpg` | Yes |
| Modern C++17 modular design | Yes (`FaceExtractor` class + config struct) |
| Error handling | Yes (exceptions + validation checks) |
| Use `std::filesystem` | Yes |
| CMake build file included | Yes (`CMakeLists.txt`) |

## Project Features

- C++17 codebase with modular structure (`main.cpp`, `face_extractor.cpp`, `face_extractor.hpp`).
- Strong input validation (missing folders/files, unreadable images, write failures).
- Stable frame ordering via numeric file sort.
- Configurable paths via CLI arguments:
  - `frames_dir`
  - `output_dir`
  - `cascade_xml`
- End-to-end automation script available: `run_pipeline.cmd`.

## Part 1: GStreamer Pipeline Command

Use this command from project root:

```bash
gst-launch-1.0 -e filesrc location=input.mp4 ! qtdemux name=demux demux.video_0 ! queue ! decodebin ! videoconvert ! videoscale ! video/x-raw,width=640,height=640 ! jpegenc ! multifilesink location="frames/frame_%04d.jpg" index=1
```

### Why each element is used

- `filesrc location=input.mp4`: reads the MP4 file from disk.
- `qtdemux name=demux demux.video_0`: demuxes MP4 and explicitly links the video pad.
- `queue`: buffering boundary to stabilize scheduling between demux and decode.
- `decodebin`: auto-selects the correct video decoder.
- `videoconvert`: converts color/pixel format as needed by downstream elements.
- `videoscale`: enables scaling operation.
- `video/x-raw,width=640,height=640`: enforces fixed output frame resolution.
- `jpegenc`: encodes each raw frame to JPEG.
- `multifilesink location="frames/frame_%04d.jpg" index=1`: saves sequentially padded names starting at `frame_0001.jpg`.

## Part 2: C++ OpenCV Application

### Processing flow

1. Collect `*.jpg` / `*.jpeg` files from `frames`.
2. Sort by numeric suffix (`frame_2` before `frame_10`).
3. Load Haar cascade XML classifier.
4. For each frame:
   - read image,
   - convert to grayscale,
   - equalize histogram,
   - detect faces via `detectMultiScale`,
   - crop each face region,
   - save into `output/frame_N/face_M.jpg`.

### Haar Cascade detection summary

Haar Cascade works using a boosted cascade classifier:

1. Integral image allows fast rectangular feature computation.
2. Haar-like features model contrast patterns common in faces.
3. AdaBoost selects useful weak features and combines them.
4. Cascade rejects non-face windows early for speed.
5. Multi-scale scanning detects faces at different sizes.

## Prerequisites

- Windows with:
  - CMake 3.16+
  - MinGW GCC toolchain (`g++`, `mingw32-make`)
  - OpenCV for MinGW (`core`, `imgcodecs`, `imgproc`, `objdetect`)
  - GStreamer + plugins with `jpegenc` support
- Input files in project root:
  - `input.mp4`
  - `haarcascade_frontalface_default.xml`

## How To Execute

### Option A (recommended): one-command full pipeline

```cmd
run_pipeline.cmd
```

This script will:

1. Validate dependencies and input files.
2. Configure and build the C++ project.
3. Run Part 1 frame extraction pipeline.
4. Run Part 2 face detection/cropping.

### Option B: manual commands

#### Step 1: Build C++ app

```cmd
cmake -S . -B build -G "MinGW Makefiles" -DCMAKE_C_COMPILER=gcc -DCMAKE_CXX_COMPILER=g++ -DOpenCV_DIR=C:/msys64/mingw64/lib/cmake/opencv4
cmake --build build -j
```

#### Step 2: Run Part 1 (extract frames)

```cmd
if not exist frames mkdir frames
gst-launch-1.0 -e filesrc location="input.mp4" ! qtdemux name=demux demux.video_0 ! queue ! decodebin ! videoconvert ! videoscale ! video/x-raw,width=640,height=640 ! jpegenc ! multifilesink location="frames/frame_%04d.jpg" index=1
```

#### Step 3: Run Part 2 (face extraction)

```cmd
build\face_cropper.exe frames output haarcascade_frontalface_default.xml
```

## Expected Output

### Part 1 output

- Folder: `frames/`
- Files:
  - `frame_0001.jpg`
  - `frame_0002.jpg`
  - ...
- Resolution: each frame should be `640x640`.

### Part 2 output

- Folder: `output/`
- Per-frame subfolders:
  - `output/frame_1/`
  - `output/frame_2/`
  - ...
- Face crops:
  - `face_1.jpg`
  - `face_2.jpg`
  - ...


```

## Known Troubleshooting

- Error: `no element "jpegenc"`
  - Install GStreamer good plugins / ensure correct `gst-launch` binary is used.
- Error: `reason not-linked (-1)` from `filesrc`
  - Use explicit demux video pad linking (`qtdemux name=demux demux.video_0`).
- Batch file parsing errors around pipeline `!`
  - Ensure delayed expansion is disabled in CMD scripts.

## Project Structure

```text
.
|-- CMakeLists.txt
|-- README.md
|-- run_pipeline.cmd
|-- include/
|   `-- face_extractor.hpp
`-- src/
    |-- face_extractor.cpp
    `-- main.cpp
```
