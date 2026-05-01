#!/bin/bash
# ============================================================
# Test Script: Animation Profiles (002-expanded-animations)
# ============================================================
# Tests animation profile API endpoints on ESP8266
# Usage: ./test_animation_profiles.sh [ESP_IP]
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
echo "Animation Profiles Test Suite"
echo "Target: ${BASE_URL}"
echo "============================================================"
echo ""

# Test 1: Get current profile
log_info "Testing GET /animation/profile..."
test_endpoint "GET" "/animation/profile" "" "globalProfile" "Get current animation profile"

# Test 2: Set profile to MINIMAL
log_info "Testing POST /animation/profile (MINIMAL)..."
test_endpoint "POST" "/animation/profile" '{"profile":"MINIMAL"}' "ok" "Set profile to MINIMAL"

# Test 3: Verify profile changed
sleep 0.5
test_endpoint "GET" "/animation/profile" "" "MINIMAL" "Verify profile is MINIMAL"

# Test 4: Set profile to SUBTLE
log_info "Testing POST /animation/profile (SUBTLE)..."
test_endpoint "POST" "/animation/profile" '{"profile":"SUBTLE"}' "ok" "Set profile to SUBTLE"

# Test 5: Set profile to DRAMATIC
log_info "Testing POST /animation/profile (DRAMATIC)..."
test_endpoint "POST" "/animation/profile" '{"profile":"DRAMATIC"}' "ok" "Set profile to DRAMATIC"

# Test 6: Set profile to SILENT
log_info "Testing POST /animation/profile (SILENT)..."
test_endpoint "POST" "/animation/profile" '{"profile":"SILENT"}' "ok" "Set profile to SILENT"

# Test 7: Set profile back to FULL
log_info "Testing POST /animation/profile (FULL)..."
test_endpoint "POST" "/animation/profile" '{"profile":"FULL"}' "ok" "Set profile to FULL"

# Test 8: Invalid profile should fail
log_info "Testing invalid profile..."
response=$(curl -s -X POST -H "Content-Type: application/json" -d '{"profile":"INVALID"}' "${BASE_URL}/animation/profile")
if echo "$response" | grep -q "error"; then
    log_pass "Invalid profile rejected"
else
    log_fail "Invalid profile not rejected (got: $response)"
fi

# Test 9: Get animation status from AVR
log_info "Testing GET /animation/status..."
test_endpoint "GET" "/animation/status" "" "globalProfile" "Get animation status from AVR"

echo ""
echo "============================================================"
echo "Animation Profiles Test Results"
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
