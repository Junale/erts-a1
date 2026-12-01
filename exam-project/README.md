# Secret-message project

## Designs

The architecture, class, and behaviour diagrams are in
[docs/mermaid -diagrams.md](docs/mermaid%20-diagrams.md).

## Build and run

Run these commands from the repository root with CMake, Git, and a C++17 compiler
installed. Initial configuration downloads cppcodec.

```powershell
cmake -S .\exam-project -B .\exam-project\build -G "MinGW Makefiles" -DCMAKE_BUILD_TYPE=Debug -DBUILD_TESTING=ON
cmake --build .\exam-project\build
.\exam-project\build\secret_message_demo.exe
```

Stop the demo with Ctrl+C. Algorithm execution is not implemented yet, so its
current output is `ERROR: AlgorithmPipe::executeSoftware is not implemented`.

## Run tests

```powershell
ctest --test-dir .\exam-project\build --output-on-failure
```

To see each validation case:

```powershell
.\exam-project\build\pipeline_validation.exe
```

In VS Code, select **Exam project: run demo** or **Exam project: run tests** in
Run and Debug, then press F5. Both profiles build the project before running.
