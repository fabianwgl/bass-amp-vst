#!/bin/zsh
set -euo pipefail

project_dir="${0:A:h:h}"
build_dir="${project_dir}/build"

cmake -S "${project_dir}" -B "${build_dir}" -DCMAKE_BUILD_TYPE=Release -DBASSAMP_BUILD_UNIVERSAL=ON
cmake --build "${build_dir}" --config Release --parallel 6
ctest --test-dir "${build_dir}" --build-config Release --output-on-failure

plugin_path="${build_dir}/BassAmpPrototype_artefacts/Release/VST3/Bass Amp Prototype.vst3"
codesign --verify --deep --strict "${plugin_path}"
echo "Built and tested: ${plugin_path}"
echo "Offline renders: ${build_dir}/test-renders"
