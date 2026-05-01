#!/bin/bash
# Test script for /nightmode endpoint
# Usage: ./test_nightmode.sh [host]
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

echo "=== Night Mode Endpoint Tests ==="
echo "Target: ${BASE_URL}"
echo ""

# Test 1: Get initial config (includes nightMode)
info "Test 1: GET /config - Check initial night mode"
RESPONSE=$(curl -s "${BASE_URL}/config")
echo "Response: ${RESPONSE}"
if echo "$RESPONSE" | grep -q '"nightMode"'; then
    pass "Config contains nightMode object"
else
    fail "Config missing nightMode object"
fi
echo ""

# Test 2: Get status (includes nightModeActive)
info "Test 2: GET /status - Check nightModeActive flag"
RESPONSE=$(curl -s "${BASE_URL}/status")
echo "Response: ${RESPONSE}"
if echo "$RESPONSE" | grep -q '"nightModeActive"'; then
    pass "Status contains nightModeActive field"
else
    fail "Status missing nightModeActive field"
fi
echo ""

# Test 3: Set valid night mode (22:00 to 06:00, dim=128)
info "Test 3: POST /nightmode - Set 22:00-06:00 dim=128"
RESPONSE=$(curl -s -X POST "${BASE_URL}/nightmode" \
    -H "Content-Type: application/json" \
    -d '{"startHour": 22, "endHour": 6, "dim": 128}')
echo "Response: ${RESPONSE}"
if echo "$RESPONSE" | grep -q '"ok"'; then
    pass "Night mode set (midnight crossing)"
else
    fail "Failed to set night mode"
fi
echo ""

# Test 4: Verify config was updated
info "Test 4: GET /config - Verify night mode persisted"
RESPONSE=$(curl -s "${BASE_URL}/config")
echo "Response: ${RESPONSE}"
if echo "$RESPONSE" | grep -q '"startHour":22' && echo "$RESPONSE" | grep -q '"endHour":6'; then
    pass "Night mode persisted correctly"
else
    fail "Night mode not persisted correctly"
fi
echo ""

# Test 5: Set daytime-only mode (09:00 to 17:00)
info "Test 5: POST /nightmode - Set 09:00-17:00 (no midnight crossing)"
RESPONSE=$(curl -s -X POST "${BASE_URL}/nightmode" \
    -H "Content-Type: application/json" \
    -d '{"startHour": 9, "endHour": 17, "dim": 64}')
echo "Response: ${RESPONSE}"
if echo "$RESPONSE" | grep -q '"ok"'; then
    pass "Daytime window set"
else
    fail "Failed to set daytime window"
fi
echo ""

# Test 6: Partial update - only dim level
info "Test 6: POST /nightmode - Update only dim level"
RESPONSE=$(curl -s -X POST "${BASE_URL}/nightmode" \
    -H "Content-Type: application/json" \
    -d '{"dim": 200}')
echo "Response: ${RESPONSE}"
if echo "$RESPONSE" | grep -q '"ok"'; then
    pass "Partial update (dim only) accepted"
else
    fail "Partial update failed"
fi
echo ""

# Test 7: Invalid hour - startHour > 23
info "Test 7: POST /nightmode - Invalid startHour=25 (should fail)"
RESPONSE=$(curl -s -X POST "${BASE_URL}/nightmode" \
    -H "Content-Type: application/json" \
    -d '{"startHour": 25, "endHour": 6, "dim": 128}')
echo "Response: ${RESPONSE}"
if echo "$RESPONSE" | grep -q '"error"'; then
    pass "Correctly rejected invalid startHour"
else
    fail "Should have rejected startHour > 23"
fi
echo ""

# Test 8: Invalid hour - endHour > 23
info "Test 8: POST /nightmode - Invalid endHour=30 (should fail)"
RESPONSE=$(curl -s -X POST "${BASE_URL}/nightmode" \
    -H "Content-Type: application/json" \
    -d '{"startHour": 22, "endHour": 30, "dim": 128}')
echo "Response: ${RESPONSE}"
if echo "$RESPONSE" | grep -q '"error"'; then
    pass "Correctly rejected invalid endHour"
else
    fail "Should have rejected endHour > 23"
fi
echo ""

# Test 9: Malformed JSON
info "Test 9: POST /nightmode - Malformed JSON (should fail)"
RESPONSE=$(curl -s -X POST "${BASE_URL}/nightmode" \
    -H "Content-Type: application/json" \
    -d 'not json')
echo "Response: ${RESPONSE}"
if echo "$RESPONSE" | grep -q '"error"'; then
    pass "Correctly rejected malformed JSON"
else
    fail "Should have rejected malformed JSON"
fi
echo ""

# Test 10: CORS preflight
info "Test 10: OPTIONS /nightmode - CORS preflight"
RESPONSE=$(curl -s -X OPTIONS "${BASE_URL}/nightmode" -I 2>&1)
echo "Response headers:"
echo "$RESPONSE" | head -10
if echo "$RESPONSE" | grep -qi "Access-Control-Allow"; then
    pass "CORS headers present"
else
    fail "CORS headers missing"
fi
echo ""

# Test 11: Boundary values - minimum (0:00 to 0:00)
info "Test 11: POST /nightmode - Boundary: 0:00-0:00 dim=0"
RESPONSE=$(curl -s -X POST "${BASE_URL}/nightmode" \
    -H "Content-Type: application/json" \
    -d '{"startHour": 0, "endHour": 0, "dim": 0}')
echo "Response: ${RESPONSE}"
if echo "$RESPONSE" | grep -q '"ok"'; then
    pass "Boundary values accepted"
else
    fail "Boundary values rejected"
fi
echo ""

# Test 12: Boundary values - maximum (23:00 to 23:00, dim=255)
info "Test 12: POST /nightmode - Boundary: 23:00-23:00 dim=255"
RESPONSE=$(curl -s -X POST "${BASE_URL}/nightmode" \
    -H "Content-Type: application/json" \
    -d '{"startHour": 23, "endHour": 23, "dim": 255}')
echo "Response: ${RESPONSE}"
if echo "$RESPONSE" | grep -q '"ok"'; then
    pass "Maximum boundary values accepted"
else
    fail "Maximum boundary values rejected"
fi
echo ""

# Test 13: Restore defaults
info "Test 13: POST /nightmode - Restore defaults (22:00-06:00, dim=128)"
RESPONSE=$(curl -s -X POST "${BASE_URL}/nightmode" \
    -H "Content-Type: application/json" \
    -d '{"startHour": 22, "endHour": 6, "dim": 128}')
if echo "$RESPONSE" | grep -q '"ok"'; then
    pass "Defaults restored"
else
    fail "Failed to restore defaults"
fi
echo ""

echo "=== All Night Mode Tests Complete ==="
