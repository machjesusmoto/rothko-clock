#!/bin/bash
# ============================================================
# Test Script: Per-Tube Animation Control (002-expanded-animations)
# ============================================================
# Tests per-tube profile API endpoints
# Usage: ./test_per_tube.sh [ESP_IP]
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
echo "Per-Tube Animation Control Test Suite"
echo "Target: ${BASE_URL}"
echo "============================================================"
echo ""

# Tube positions:
# 0 = H10 (hours tens)
# 1 = H1  (hours ones)
# 2 = M10 (minutes tens)
# 3 = M1  (minutes ones)
# 4 = S10 (seconds tens)
# 5 = S1  (seconds ones)

TUBE_NAMES=("H10" "H1" "M10" "M1" "S10" "S1")

# ============================================================
# Per-Tube Profile Tests
# ============================================================

# Test 1: Get tube profile (using query param)
log_info "Testing GET /animation/tube?tube=0..."
test_endpoint "GET" "/animation/tube?tube=0" "" "profile" "Get tube 0 (H10) profile"

# Test 2-7: Set each tube to a different profile
log_info "Setting different profiles per tube..."

# Set hours (0,1) to DRAMATIC
test_endpoint "POST" "/animation/tube" '{"tube":0,"profile":"DRAMATIC"}' "ok" "Set tube 0 (H10) to DRAMATIC"
test_endpoint "POST" "/animation/tube" '{"tube":1,"profile":"DRAMATIC"}' "ok" "Set tube 1 (H1) to DRAMATIC"

# Set minutes (2,3) to SUBTLE
test_endpoint "POST" "/animation/tube" '{"tube":2,"profile":"SUBTLE"}' "ok" "Set tube 2 (M10) to SUBTLE"
test_endpoint "POST" "/animation/tube" '{"tube":3,"profile":"SUBTLE"}' "ok" "Set tube 3 (M1) to SUBTLE"

# Set seconds (4,5) to MINIMAL
test_endpoint "POST" "/animation/tube" '{"tube":4,"profile":"MINIMAL"}' "ok" "Set tube 4 (S10) to MINIMAL"
test_endpoint "POST" "/animation/tube" '{"tube":5,"profile":"MINIMAL"}' "ok" "Set tube 5 (S1) to MINIMAL"

# Test 8: Verify in animation status
log_info "Verifying per-tube profiles in animation status..."
response=$(curl -s "${BASE_URL}/animation/status")
if echo "$response" | grep -q "tubeProfiles"; then
    log_pass "Animation status contains tubeProfiles array"
else
    log_fail "Animation status missing tubeProfiles (got: $response)"
fi

# Test 9: Reset all to GLOBAL
log_info "Resetting all tubes to GLOBAL..."
for i in 0 1 2 3 4 5; do
    test_endpoint "POST" "/animation/tube" "{\"tube\":$i,\"profile\":\"GLOBAL\"}" "ok" "Reset tube $i (${TUBE_NAMES[$i]}) to GLOBAL"
done

# Test 10: Verify tubeProfiles in GET /animation/profile
log_info "Verifying tubeProfiles in profile response..."
response=$(curl -s "${BASE_URL}/animation/profile")
if echo "$response" | grep -q "tubeProfiles"; then
    log_pass "Profile response contains tubeProfiles"
else
    log_fail "Profile response missing tubeProfiles (got: $response)"
fi

# ============================================================
# Error Handling Tests
# ============================================================
echo ""
log_info "=== Error Handling Tests ==="

# Test 11: Invalid tube index (negative)
log_info "Testing invalid tube index (-1)..."
response=$(curl -s -X POST -H "Content-Type: application/json" -d '{"tube":-1,"profile":"FULL"}' "${BASE_URL}/animation/tube")
if echo "$response" | grep -q "error"; then
    log_pass "Invalid tube index (-1) rejected"
else
    log_fail "Invalid tube index not rejected (got: $response)"
fi

# Test 12: Invalid tube index (too high)
log_info "Testing invalid tube index (6)..."
response=$(curl -s -X POST -H "Content-Type: application/json" -d '{"tube":6,"profile":"FULL"}' "${BASE_URL}/animation/tube")
if echo "$response" | grep -q "error"; then
    log_pass "Invalid tube index (6) rejected"
else
    log_fail "Invalid tube index not rejected (got: $response)"
fi

# Test 13: Invalid profile for tube
log_info "Testing invalid profile for tube..."
response=$(curl -s -X POST -H "Content-Type: application/json" -d '{"tube":0,"profile":"INVALID"}' "${BASE_URL}/animation/tube")
if echo "$response" | grep -q "error"; then
    log_pass "Invalid tube profile rejected"
else
    log_fail "Invalid tube profile not rejected (got: $response)"
fi

# Test 14: Missing tube parameter
log_info "Testing missing tube parameter..."
response=$(curl -s -X POST -H "Content-Type: application/json" -d '{"profile":"FULL"}' "${BASE_URL}/animation/tube")
if echo "$response" | grep -q "error"; then
    log_pass "Missing tube parameter rejected"
else
    log_fail "Missing tube parameter not rejected (got: $response)"
fi

echo ""
echo "============================================================"
echo "Per-Tube Animation Control Test Results"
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
