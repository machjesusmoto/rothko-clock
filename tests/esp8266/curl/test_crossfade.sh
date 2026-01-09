#!/bin/bash
# ============================================================
# Test Script: Crossfade Digit Transitions (002-expanded-animations)
# ============================================================
# Tests crossfade and animation speed API endpoints
# Usage: ./test_crossfade.sh [ESP_IP]
# ============================================================

ESP_IP="${1:-192.168.4.1}"
BASE_URL="http://${ESP_IP}"
PASS=0
FAIL=0

# Colors for output
RED='\033[0;31m'
GREEN='\033[0;32m'
YELLOW='\033[1;33m'
NC='\033[0m' # No Color

log_pass() { echo -e "${GREEN}[PASS]${NC} $1"; ((PASS++)); }
log_fail() { echo -e "${RED}[FAIL]${NC} $1"; ((FAIL++)); }
log_info() { echo -e "${YELLOW}[INFO]${NC} $1"; }

# Test helper function
test_endpoint() {
    local method="$1"
    local endpoint="$2"
    local data="$3"
    local expected="$4"
    local description="$5"

    if [ "$method" = "GET" ]; then
        response=$(curl -s -X GET "${BASE_URL}${endpoint}")
    else
        response=$(curl -s -X POST -H "Content-Type: application/json" -d "$data" "${BASE_URL}${endpoint}")
    fi

    if echo "$response" | grep -q "$expected"; then
        log_pass "$description"
        return 0
    else
        log_fail "$description (got: $response)"
        return 1
    fi
}

echo "============================================================"
echo "Crossfade & Animation Speed Test Suite"
echo "Target: ${BASE_URL}"
echo "============================================================"
echo ""

# ============================================================
# Crossfade Tests
# ============================================================
log_info "=== Crossfade Tests ==="

# Test 1: Enable crossfade
log_info "Testing POST /animation/crossfade (enable)..."
test_endpoint "POST" "/animation/crossfade" '{"enabled":true}' "ok" "Enable crossfade"

# Test 2: Verify crossfade enabled in profile
sleep 0.5
response=$(curl -s "${BASE_URL}/animation/profile")
if echo "$response" | grep -q '"crossfadeEnabled":true'; then
    log_pass "Verify crossfade enabled in profile"
else
    log_fail "Verify crossfade enabled (got: $response)"
fi

# Test 3: Disable crossfade
log_info "Testing POST /animation/crossfade (disable)..."
test_endpoint "POST" "/animation/crossfade" '{"enabled":false}' "ok" "Disable crossfade"

# Test 4: Verify crossfade disabled
response=$(curl -s "${BASE_URL}/animation/profile")
if echo "$response" | grep -q '"crossfadeEnabled":false'; then
    log_pass "Verify crossfade disabled"
else
    log_fail "Verify crossfade disabled (got: $response)"
fi

# ============================================================
# Animation Speed Tests
# ============================================================
echo ""
log_info "=== Animation Speed Tests ==="

# Test 5: Set speed to 50% (slowest)
log_info "Testing POST /animation/speed (50%)..."
test_endpoint "POST" "/animation/speed" '{"speed":50}' "ok" "Set speed to 50%"

# Test 6: Verify speed in profile
response=$(curl -s "${BASE_URL}/animation/profile")
if echo "$response" | grep -q '"speed":50'; then
    log_pass "Verify speed is 50%"
else
    log_fail "Verify speed is 50% (got: $response)"
fi

# Test 7: Set speed to 100% (normal)
log_info "Testing POST /animation/speed (100%)..."
test_endpoint "POST" "/animation/speed" '{"speed":100}' "ok" "Set speed to 100%"

# Test 8: Set speed to 150%
log_info "Testing POST /animation/speed (150%)..."
test_endpoint "POST" "/animation/speed" '{"speed":150}' "ok" "Set speed to 150%"

# Test 9: Set speed to 200% (fastest)
log_info "Testing POST /animation/speed (200%)..."
test_endpoint "POST" "/animation/speed" '{"speed":200}' "ok" "Set speed to 200%"

# Test 10: Invalid speed (too low) should fail
log_info "Testing invalid speed (too low)..."
response=$(curl -s -X POST -H "Content-Type: application/json" -d '{"speed":25}' "${BASE_URL}/animation/speed")
if echo "$response" | grep -q "error"; then
    log_pass "Invalid speed (25%) rejected"
else
    log_fail "Invalid speed not rejected (got: $response)"
fi

# Test 11: Invalid speed (too high) should fail
log_info "Testing invalid speed (too high)..."
response=$(curl -s -X POST -H "Content-Type: application/json" -d '{"speed":300}' "${BASE_URL}/animation/speed")
if echo "$response" | grep -q "error"; then
    log_pass "Invalid speed (300%) rejected"
else
    log_fail "Invalid speed not rejected (got: $response)"
fi

# Reset to default
curl -s -X POST -H "Content-Type: application/json" -d '{"speed":100}' "${BASE_URL}/animation/speed" > /dev/null

# ============================================================
# Animation Status Verification
# ============================================================
echo ""
log_info "=== Animation Status Verification ==="

# Test 12: Check animation status contains all fields
response=$(curl -s "${BASE_URL}/animation/status")
all_fields=true
for field in "globalProfile" "speed" "crossfadeEnabled" "antiPoisonEnabled" "tubeProfiles"; do
    if ! echo "$response" | grep -q "$field"; then
        log_fail "Animation status missing field: $field"
        all_fields=false
    fi
done
if [ "$all_fields" = true ]; then
    log_pass "Animation status contains all required fields"
fi

echo ""
echo "============================================================"
echo "Crossfade & Animation Speed Test Results"
echo "============================================================"
echo -e "Passed: ${GREEN}${PASS}${NC}"
echo -e "Failed: ${RED}${FAIL}${NC}"
echo ""

if [ $FAIL -eq 0 ]; then
    echo -e "${GREEN}All tests passed!${NC}"
    exit 0
else
    echo -e "${RED}Some tests failed.${NC}"
    exit 1
fi
