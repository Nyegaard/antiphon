#!/bin/sh
# ./build.sh [target ...]     Together, AntiphonHost, Antiphon_VST3
CM="/c/Program Files (x86)/Microsoft Visual Studio/2022/BuildTools/Common7/IDE/CommonExtensions/Microsoft/CMake/CMake/bin/cmake.exe"
cd "$(dirname "$0")" && "$CM" --build build --config Release --target "${@:-Together}" -- -v:m -nologo
