#!/bin/zsh
set -euo pipefail

project_dir="${0:A:h:h}"
build_dir="${project_dir}/build"
strictness="${1:-5}"
plugin_path="${2:-${build_dir}/BassAmpPrototype_artefacts/Release/VST3/Bass Amp Prototype.vst3}"
tool_dir="${build_dir}/tools/pluginval-1.0.4"
validator="${tool_dir}/pluginval.app/Contents/MacOS/pluginval"

if [[ ! -x "${validator}" ]]; then
    mkdir -p "${tool_dir}"
    archive="${tool_dir}/pluginval_macOS.zip"
    curl -fL "https://github.com/Tracktion/pluginval/releases/download/v1.0.4/pluginval_macOS.zip" -o "${archive}"
    ditto -x -k "${archive}" "${tool_dir}"
    xattr -dr com.apple.quarantine "${tool_dir}/pluginval.app" 2>/dev/null || true
fi

if [[ ! -d "${plugin_path}" ]]; then
    echo "Plugin not found: ${plugin_path}" >&2
    exit 2
fi

mkdir -p "${build_dir}/pluginval-logs"
"${validator}" --strictness-level "${strictness}" --output-dir "${build_dir}/pluginval-logs" "${plugin_path}"
