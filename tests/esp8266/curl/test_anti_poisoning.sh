#!/bin/bash
# ============================================================
# Test Script: Anti-Cathode Poisoning (002-expanded-animations)
# ============================================================
# Tests anti-poisoning API endpoints on ESP8266
# Usage: ./test_anti_poisoning.sh [ESP_IP]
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
echo "Anti-Cathode Poisoning Test Suite"
echo "Target: ${BASE_URL}"
echo "============================================================"
echo ""

# Test 1: Get current anti-poison config
log_info "Testing GET /antipoison..."
test_endpoint "GET" "/antipoison" "" "enabled" "Get anti-poisoning configuration"

# Test 2: Enable anti-poisoning with 30 minute interval
log_info "Testing POST /antipoison (enable, 30min)..."
test_endpoint "POST" "/antipoison" '{"enabled":true,"intervalMinutes":30}' "ok" "Enable anti-poisoning (30 min interval)"

# Test 3: Verify settings
sleep 0.5
response=$(curl -s "${BASE_URL}/antipoison")
if echo "$response" | grep -q '"enabled":true' && echo "$response" | grep -q '"intervalMinutes":30'; then
    log_pass "Verify anti-poisoning settings (enabled, 30min)"
else
    log_fail "Verify anti-poisoning settings (got: $response)"
fi

# Test 4: Set interval to 60 minutes
log_info "Testing POST /antipoison (60min interval)..."
test_endpoint "POST" "/antipoison" '{"intervalMinutes":60}' "ok" "Set interval to 60 minutes"

# Test 5: Disable anti-poisoning
log_info "Testing POST /antipoison (disable)..."
test_endpoint "POST" "/antipoison" '{"enabled":false}' "ok" "Disable anti-poisoning"

# Test 6: Verify disabled
response=$(curl -s "${BASE_URL}/antipoison")
if echo "$response" | grep -q '"enabled":false'; then
    log_pass "Verify anti-poisoning disabled"
else
    log_fail "Verify anti-poisoning disabled (got: $response)"
fi

# Test 7: Re-enable for trigger test
curl -s -X POST -H "Content-Type: application/json" -d '{"enabled":true}' "${BASE_URL}/antipoison" > /dev/null

# Test 8: Trigger anti-poisoning manually
log_info "Testing POST /antipoison/trigger..."
test_endpoint "POST" "/antipoison/trigger" '{}' "ok" "Trigger anti-poisoning routine"

# Test 9: Check animation status shows running
log_info "Checking if anti-poison is running..."
response=$(curl -s "${BASE_URL}/animation/status")
if echo "$response" | grep -q "antiPoisonRunning"; then
    log_pass "Anti-poison running status in animation status"
else
    log_fail "Anti-poison running status not found (got: $response)"
fi

# Test 10: Invalid interval should fail (too low)
log_info "Testing invalid interval (too low)..."
response=$(curl -s -X POST -H "Content-Type: application/json" -d '{"intervalMinutes":5}' "${BASE_URL}/antipoison")
if echo "$response" | grep -q "error"; then
    log_pass "Invalid interval (5 min) rejected"
else
    log_fail "Invalid interval not rejected (got: $response)"
fi

# Test 11: Invalid interval should fail (too high)
log_info "Testing invalid interval (too high)..."
response=$(curl -s -X POST -H "Content-Type: application/json" -d '{"intervalMinutes":1500}' "${BASE_URL}/antipoison")
if echo "$response" | grep -q "error"; then
    log_pass "Invalid interval (1500 min) rejected"
else
    log_fail "Invalid interval not rejected (got: $response)"
fi

echo ""
echo "============================================================"
echo "Anti-Cathode Poisoning Test Results"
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
