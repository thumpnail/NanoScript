# filename: /tools/tsc.sh

#!/bin/sh
# Sanitary TypeScript compiler launcher for cross-platform dev stacks
# Target: Nano VM, neuromorphic toolchains, Unreal/Unity/Godot build scripts

basedir=$(dirname "$(echo "$0" | sed -e 's,\\,/,g')")

case "$(uname)" in
    *CYGWIN*|*MINGW*|*MSYS*)
        basedir=$(cygpath -w "$basedir")
    ;;
esac

# Prefer local Node runtime co-located with this script when present
if [ -x "$basedir/node" ]; then
  exec "$basedir/node" "$basedir/../typescript/bin/tsc" "$@"
else
  # Fallback to PATH-resolved node
  exec node "$basedir/../typescript/bin/tsc" "$@"
fi
