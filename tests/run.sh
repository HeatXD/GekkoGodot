#!/usr/bin/env bash
set -uo pipefail

godot="$1"
root="$(cd "$(dirname "$0")/.." && pwd)"
logs="$(mktemp -d)"
failures=0

run() {
    local project="$1"
    shift
    timeout 120 "$godot" --headless --path "$project" "$@"
}

check() {
    local name="$1"
    shift
    if "$@"; then
        echo "PASS $name"
    else
        echo "FAIL $name"
        failures=$((failures + 1))
    fi
}

unsynced="is not saved"
idle="while its GekkoSync was inactive"

single() {
    local log="$logs/single.log"
    run "$@" >"$log" 2>&1
    local status=$?
    tail -n 3 "$log" | grep -vE "^\s*$"
    grep -E "$unsynced|$idle" "$log" && status=1
    return $status
}

detects_unsynced() {
    local log="$logs/unsynced.log"
    run "$@" >"$log" 2>&1 || return 1
    grep "$unsynced" "$log" | grep -q "combo" && ! grep "$unsynced" "$log" | grep -vq "combo"
}

detects_idle_change() {
    local log="$logs/idle.log"
    run "$@" >"$log" 2>&1 || return 1
    grep "$idle" "$log" | grep -q "cell"
}

online() {
    local project="$1" script="$2"
    shift 2
    local pids=() index=0

    for args in "$@"; do
        run "$project" -s "$script" -- $args >"$logs/peer$index.log" 2>&1 &
        pids+=($!)
        index=$((index + 1))
        sleep 2
    done

    local status=0
    for pid in "${pids[@]}"; do
        wait "$pid" || status=1
    done

    tail -qn 3 "$logs"/peer*.log | grep -vE "^\s*$|^fingerprint="
    grep -h "$unsynced" "$logs"/peer*.log && status=1
    local fingerprints
    fingerprints=$(grep -h "^fingerprint=" "$logs"/peer*.log | sort -u | wc -l)
    rm -f "$logs"/peer*.log
    [ "$status" -eq 0 ] && [ "$fingerprints" -le 1 ]
}

for project in "$root"/tests/* "$root"/examples/*; do
    if [ -f "$project/project.godot" ]; then
        run "$project" --import >/dev/null 2>&1
        run "$project" --import >/dev/null 2>&1
    fi
done

smoke="$root/tests/smoke"
match="$root/tests/example_match.gd"

for test in "$smoke"/*_test.gd; do
    name="$(basename "$test" .gd)"
    case "$name" in
    online_* | spectator_*) continue ;;
    esac
    check "smoke $name" single "$smoke" -s "res://$name.gd"
done
check "smoke unsynced detector" detects_unsynced "$smoke" -s res://unsynced_check.gd
check "smoke inactive change detector" detects_idle_change "$smoke" -s res://idle_check.gd
check "smoke online" online "$smoke" res://online_test.gd "--host" ""
check "smoke online with 100 ms and 5% loss" online "$smoke" res://online_test.gd "--host --lag" "--lag"
check "smoke online with 300 ms ping and 5 ticks of delay" online "$smoke" res://online_test.gd "--host --lag --latency=150 --delay=5" "--lag --latency=150 --delay=5"
check "smoke online with 300 ms ping and a window of 16" online "$smoke" res://online_test.gd "--host --lag --latency=150 --window=16" "--lag --latency=150 --window=16"
check "smoke online with limited saving" online "$smoke" res://online_test.gd "--host --lag --limited" "--lag --limited"
check "smoke online with different local settings" online "$smoke" res://online_test.gd "--host --lag --mixed" "--lag --mixed"
check "smoke online with runahead" online "$smoke" res://online_test.gd "--host --lag --runahead" "--lag --runahead"
check "smoke online with two players on the host" online "$smoke" res://online_test.gd "--host --couch" "--couch"
check "smoke online retuned mid-match" online "$smoke" res://online_test.gd "--host --lag --retune" "--lag --retune"
check "smoke online kick" online "$smoke" res://online_test.gd "--host --kick" "--kick"
check "smoke online desync" online "$smoke" res://online_desync_test.gd "--host" ""
check "smoke match log finds the desync" single "$smoke" -s res://match_log_check.gd
check "smoke spectator" online "$smoke" res://spectator_test.gd "--host" "" "--spectator"

check "pong local 4 players" single "$root/examples/2d" -s "$match" -- local 4 900
check "pong online 4 players" online "$root/examples/2d" "$match" "host 4 900" "join 4 900" "join 4 900" "join 4 900"

check "3d local 8 players" single "$root/examples/3d" -s "$match" -- local 8 900
check "3d online 8 players" online "$root/examples/3d" "$match" "host 8 900" \
    "join 8 900" "join 8 900" "join 8 900" "join 8 900" "join 8 900" "join 8 900" "join 8 900"

check "physics local 2 players" single "$root/examples/physics" -s "$match" -- local 2 900
check "physics online 2 players" online "$root/examples/physics" "$match" "host 2 900" "join 2 900"

check "physics 3d local 4 players" single "$root/examples/physics_3d" -s "$match" -- local 4 900
check "physics 3d online 4 players" online "$root/examples/physics_3d" "$match" "host 4 900" "join 4 900" "join 4 900" "join 4 900"
check "physics 3d online 4 players with 300 ms ping" online "$root/examples/physics_3d" "$match" \
    "host 4 900 150" "join 4 900 150" "join 4 900 150" "join 4 900 150"

rm -rf "$logs"
echo "$failures failed"
[ "$failures" -eq 0 ]
