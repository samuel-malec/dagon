# Sourced by the test scripts: finding the binaries under test.

# find_bin <name> <override> -- prints the path of a built binary
find_bin()
{
    local name="$1"
    local override="$2"
    local root
    root="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"

    local candidates=("$root/build/$name" "$root/out/build/qthu/$name" "$root/cmake-build-debug/$name")
    if [[ -n "$override" ]]; then
        if [[ ! -x "$override" ]]; then
            echo "error: $name override '$override' is not an executable file" >&2
            return 1
        fi
        candidates=("$override")
    fi

    local candidate
    for candidate in "${candidates[@]}"; do
        if [[ -x "$candidate" ]]; then
            if [[ -d "$root/src/$name" && -n "$(find "$root/src/$name" -type f -newer "$candidate" -print -quit)" ]]; then
                echo "warning: $candidate is older than src/$name -- rebuild it" >&2
            fi
            echo "$candidate"
            return 0
        fi
    done

    return 1
}
