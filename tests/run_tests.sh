#!/usr/bin/env bash
set -euo pipefail

ROOT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"
cd "$ROOT_DIR"

TEST_DIR="$(mktemp -d)"
trap 'rm -rf "$TEST_DIR"' EXIT

PASS=0
FAIL=0

run_test() {
    local description="$1"
    shift
    if "$@"; then
        echo "[PASS] $description"
        PASS=$((PASS + 1))
    else
        echo "[FAIL] $description"
        FAIL=$((FAIL + 1))
    fi
}

view_contains() {
    local file="$1"
    local expected="$2"
    ./mp3tag -v "$file" | grep -Fq "$expected"
}

edit_and_check() {
    local option="$1"
    local value="$2"
    local expected="$3"
    local file="$4"
    printf '%s\n' "$value" | ./mp3tag -e "$option" "$file" >"$TEST_DIR/edit.log" 2>&1
    grep -Fq "Tag updated successfully!" "$TEST_DIR/edit.log"
    view_contains "$file" "$expected"
}

echo "Running MP3 Tag Reader/Editor tests..."
echo

cp assets/sample.mp3 "$TEST_DIR/working.mp3"

run_test "View existing title" view_contains "$TEST_DIR/working.mp3" "Title       :  Portfolio Melody - Original Test Track"
run_test "View existing artist" view_contains "$TEST_DIR/working.mp3" "Artist      :  Synthetic Audio Demo"
run_test "View existing album" view_contains "$TEST_DIR/working.mp3" "Album       :  MP3 Tag Editor Test Suite"
run_test "View existing comment" view_contains "$TEST_DIR/working.mp3" "Comment     :  Original generated melody for metadata testing"
run_test "Missing year is displayed safely" view_contains "$TEST_DIR/working.mp3" "Year        :  (not set)"
run_test "Missing genre is displayed safely" view_contains "$TEST_DIR/working.mp3" "Genre       :  (not set)"

run_test "Edit title" edit_and_check -t "Updated Test Title" "Title       :  Updated Test Title" "$TEST_DIR/working.mp3"
run_test "Edit artist" edit_and_check -A "Updated Test Artist" "Artist      :  Updated Test Artist" "$TEST_DIR/working.mp3"
run_test "Edit album" edit_and_check -a "Updated Test Album" "Album       :  Updated Test Album" "$TEST_DIR/working.mp3"
run_test "Add year frame" edit_and_check -y "2026" "Year        :  2026" "$TEST_DIR/working.mp3"
run_test "Add genre frame" edit_and_check -c "Electronic" "Genre       :  Electronic" "$TEST_DIR/working.mp3"
run_test "Edit comment" edit_and_check -C "Updated test comment" "Comment     :  Updated test comment" "$TEST_DIR/working.mp3"

if ./mp3tag -e -z "$TEST_DIR/working.mp3" >/dev/null 2>&1; then
    echo "[FAIL] Reject invalid edit option"
    FAIL=$((FAIL + 1))
else
    echo "[PASS] Reject invalid edit option"
    PASS=$((PASS + 1))
fi

if command -v ffmpeg >/dev/null 2>&1; then
    if ffmpeg -v error -i "$TEST_DIR/working.mp3" -f null - >/dev/null 2>&1; then
        echo "[PASS] Edited MP3 audio stream remains decodable (FFmpeg)"
        PASS=$((PASS + 1))
    else
        echo "[FAIL] Edited MP3 audio stream remains decodable (FFmpeg)"
        FAIL=$((FAIL + 1))
    fi
else
    echo "[SKIP] FFmpeg audio-decode check (FFmpeg not installed)"
fi

printf 'not an mp3 file\n' > "$TEST_DIR/invalid.mp3"
if ./mp3tag -e -t "$TEST_DIR/invalid.mp3" </dev/null >"$TEST_DIR/invalid.log" 2>&1; then
    if grep -Fq "Unsupported ID3 format" "$TEST_DIR/invalid.log"; then
        echo "[PASS] Reject invalid MP3/ID3 header"
        PASS=$((PASS + 1))
    else
        echo "[FAIL] Reject invalid MP3/ID3 header"
        FAIL=$((FAIL + 1))
    fi
else
    echo "[PASS] Reject invalid MP3/ID3 header"
    PASS=$((PASS + 1))
fi

echo
echo "--------------------------------"
echo "Tests passed: $PASS"
echo "Tests failed: $FAIL"
echo "--------------------------------"

if [ "$FAIL" -ne 0 ]; then
    exit 1
fi
