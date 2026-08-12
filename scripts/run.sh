#!/usr/bin/env bash
set -euo pipefail

project_dir="$(cd -- "$(dirname -- "${BASH_SOURCE[0]}")/.." && pwd)"
build_dir="${GEOCANVAS_BUILD_DIR:-$project_dir/build}"
dependency_prefix="${GEOCANVAS_PREFIX:-$project_dir/third_party/install}"
install_lib="$dependency_prefix/lib"

if [[ -f "$project_dir/.env" ]]; then
    set -a
    # shellcheck disable=SC1091
    source "$project_dir/.env"
    set +a
fi

if [[ -z "${OSGEARTH_CESIUM_KEY:-}" || "$OSGEARTH_CESIUM_KEY" == "paste-your-cesium-ion-token-here" ]]; then
    echo "请复制 $project_dir/.env.example 为 .env，并填写 OSGEARTH_CESIUM_KEY" >&2
    exit 2
fi

# osgEarth 3.8's Cesium nodekit reads this older variable name at startup.
export OSGEARTH_CESIUMION_KEY="$OSGEARTH_CESIUM_KEY"

if [[ -d "$install_lib" ]]; then
    export LD_LIBRARY_PATH="$install_lib${LD_LIBRARY_PATH:+:$LD_LIBRARY_PATH}"

    shopt -s nullglob
    plugin_dirs=("$install_lib"/osgPlugins-*)
    shopt -u nullglob
    if (( ${#plugin_dirs[@]} > 0 )); then
        export OSG_LIBRARY_PATH="${plugin_dirs[0]}${OSG_LIBRARY_PATH:+:$OSG_LIBRARY_PATH}"
    fi
fi

if [[ ! -x "$build_dir/GeoCanvas" ]]; then
    echo "未找到可执行文件：$build_dir/GeoCanvas" >&2
    echo "请先运行 cmake --preset default && cmake --build --preset default" >&2
    exit 2
fi

exec "$build_dir/GeoCanvas" \
    --earth "$project_dir/config/google-photorealistic.earth" "$@"
