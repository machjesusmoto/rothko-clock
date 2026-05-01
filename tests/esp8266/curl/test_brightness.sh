#!/bin/bash
# Test script for /brightness endpoint
# Usage: ./test_brightness.sh [host]
# Default host: 192.168.4.1 (ESP8266 AP mode)

set -e

HOST="${1:-192.168.4.1}"
BASE_URL="http://${HOST}"

# Colors for output
RED='\033[0;31m'
GREEN='\033[0;32m'
YELLOW='\033[1;33m'
NC='\033[0m' # No Color

pass() { echo -e "${GREEN}✓ PASS${NC}: $1"; }
fail() { echo -e "${RED}✗ FAIL${NC}: $1"; exit 1; }
info() { echo -e "${YELLOW}→${NC} $1"; }

echo "=== Brightness Endpoint Tests ==="
echo "Target: ${BASE_URL}"
echo ""

# Test 1: Get initial status (includes brightness)
info "Test 1: GET /status - Check initial brightness"
RESPONSE=$(curl -s "${BASE_URL}/status")
echo "Response: ${RESPONSE}"
if echo "$RESPONSE" | grep -q '"brightness"'; then
    pass "Status contains brightness field"
else
    fail "Status missing brightness field"
fi
echo ""

# Test 2: Get config (includes brightness)
info "Test 2: GET /config - Check config brightness"
RESPONSE=$(curl -s "${BASE_URL}/config")
echo "Response: ${RESPONSE}"
if echo "$RESPONSE" | grep -q '"brightness"'; then
    pass "Config contains brightness field"
else
    fail "Config missing brightness field"
fi
echo ""

# Test 3: Set brightness to valid value (128)
info "Test 3: POST /brightness - Set to 128"
RESPONSE=$(curl -s -X POST "${BASE_URL}/brightness" \
    -H "Content-Type: application/json" \
    -d '{"value": 128}')
echo "Response: ${RESPONSE}"
if echo "$RESPONSE" | grep -q '"ok"'; then
    pass "Brightness set to 128"
else
    fail "Failed to set brightness to 128"
fi
echo ""

# Test 4: Verify brightness was set
info "Test 4: GET /config - Verify brightness=128"
RESPONSE=$(curl -s "${BASE_URL}/config")
echo "Response: ${RESPONSE}"
if echo "$RESPONSE" | grep -q '"brightness":128'; then
    pass "Brightness persisted as 128"
else
    fail "Brightness not persisted correctly"
fi
echo ""

# Test 5: Set brightness to minimum (0)
info "Test 5: POST /brightness - Set to 0 (minimum)"
RESPONSE=$(curl -s -X POST "${BASE_URL}/brightness" \
    -H "Content-Type: application/json" \
    -d '{"value": 0}')
echo "Response: ${RESPONSE}"
if echo "$RESPONSE" | grep -q '"ok"'; then
    pass "Brightness set to 0"
else
    fail "Failed to set brightness to 0"
fi
echo ""

# Test 6: Set brightness to maximum (255)
info "Test 6: POST /brightness - Set to 255 (maximum)"
RESPONSE=$(curl -s -X POST "${BASE_URL}/brightness" \
    -H "Content-Type: application/json" \
    -d '{"value": 255}')
echo "Response: ${RESPONSE}"
if echo "$RESPONSE" | grep -q '"ok"'; then
    pass "Brightness set to 255"
else
    fail "Failed to set brightness to 255"
fi
echo ""

# Test 7: Invalid request - missing value
info "Test 7: POST /brightness - Missing value (should fail)"
RESPONSE=$(curl -s -X POST "${BASE_URL}/brightness" \
    -H "Content-Type: application/json" \
    -d '{}')
echo "Response: ${RESPONSE}"
if echo "$RESPONSE" | grep -q '"error"'; then
    pass "Correctly rejected missing value"
else
    fail "Should have rejected missing value"
fi
echo ""

# Test 8: Invalid request - malformed JSON
info "Test 8: POST /brightness - Malformed JSON (should fail)"
RESPONSE=$(curl -s -X POST "${BASE_URL}/brightness" \
    -H "Content-Type: application/json" \
    -d 'not json')
echo "Response: ${RESPONSE}"
if echo "$RESPONSE" | grep -q '"error"'; then
    pass "Correctly rejected malformed JSON"
else
    fail "Should have rejected malformed JSON"
fi
echo ""

# Test 9: CORS preflight
info "Test 9: OPTIONS /brightness - CORS preflight"
RESPONSE=$(curl -s -X OPTIONS "${BASE_URL}/brightness" -I 2>&1)
echo "Response headers:"
echo "$RESPONSE" | head -10
if echo "$RESPONSE" | grep -qi "Access-Control-Allow"; then
    pass "CORS headers present"
else
    fail "CORS headers missing"
fi
echo ""

# Test 10: Restore default brightness
info "Test 10: POST /brightness - Restore to 255"
RESPONSE=$(curl -s -X POST "${BASE_URL}/brightness" \
    -H "Content-Type: application/json" \
    -d '{"value": 255}')
if echo "$RESPONSE" | grep -q '"ok"'; then
    pass "Brightness restored to 255"
else
    fail "Failed to restore brightness"
fi
echo ""

echo "=== All Brightness Tests Complete ==="
