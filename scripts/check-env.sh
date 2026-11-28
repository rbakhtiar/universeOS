
#!/usr/bin/env bash

set -euo pipefail

echo "UNIVERSEOS DEVELOPMENT ENVIRONMENT"
echo "=================================="

REQUIRED=(
    git
    make
    clang
    xorriso
    ruby
    java
    dotnet
    sbcl
)

MISSING=0

for TOOL in "${REQUIRED[@]}"; do
    if command -v "$TOOL" >/dev/null 2>&1; then
        echo "[OK]      $TOOL"
    else
        echo "[MISSING] $TOOL"
        MISSING=1
    fi
done

if [[ "$MISSING" -ne 0 ]]; then
    echo
    echo "Development environment is incomplete."
    exit 1
fi

echo
echo "Environment check successful."
