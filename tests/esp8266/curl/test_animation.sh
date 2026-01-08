#!/bin/bash
# Test script for /animation endpoint
# Usage: ./test_animation.sh [host]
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

echo "=== Animation Endpoint Tests ==="
echo "Target: ${BASE_URL}"
echo ""

# Test 1: Get initial config (includes animationProfile)
info "Test 1: GET /config - Check initial animation profile"
RESPONSE=$(curl -s "${BASE_URL}/config")
echo "Response: ${RESPONSE}"
if echo "$RESPONSE" | grep -q '"animationProfile"'; then
    pass "Config contains animationProfile field"
else
    fail "Config missing animationProfile field"
fi
echo ""

# Test 2: Get status (includes animProfile from AVR)
info "Test 2: GET /status - Check animProfile in status"
RESPONSE=$(curl -s "${BASE_URL}/status")
echo "Response: ${RESPONSE}"
if echo "$RESPONSE" | grep -q '"animProfile"'; then
    pass "Status contains animProfile field"
else
    # May fail if AVR not connected, warn but continue
    echo -e "${YELLOW}⚠ WARN${NC}: Status missing animProfile (AVR may not be connected)"
fi
echo ""

# Test 3: Set animation to FULL
info "Test 3: POST /animation - Set to FULL"
RESPONSE=$(curl -s -X POST "${BASE_URL}/animation" \
    -H "Content-Type: application/json" \
    -d '{"mode": "FULL"}')
echo "Response: ${RESPONSE}"
if echo "$RESPONSE" | grep -q '"ok"'; then
    pass "Animation set to FULL"
else
    fail "Failed to set animation to FULL"
fi
echo ""

# Test 4: Verify config was updated to FULL
info "Test 4: GET /config - Verify animationProfile=FULL"
RESPONSE=$(curl -s "${BASE_URL}/config")
echo "Response: ${RESPONSE}"
if echo "$RESPONSE" | grep -q '"animationProfile":"FULL"'; then
    pass "Animation profile persisted as FULL"
else
    fail "Animation profile not persisted correctly"
fi
echo ""

# Test 5: Set animation to MINIMAL
info "Test 5: POST /animation - Set to MINIMAL"
RESPONSE=$(curl -s -X POST "${BASE_URL}/animation" \
    -H "Content-Type: application/json" \
    -d '{"mode": "MINIMAL"}')
echo "Response: ${RESPONSE}"
if echo "$RESPONSE" | grep -q '"ok"'; then
    pass "Animation set to MINIMAL"
else
    fail "Failed to set animation to MINIMAL"
fi
echo ""

# Test 6: Verify config was updated to MINIMAL
info "Test 6: GET /config - Verify animationProfile=MINIMAL"
RESPONSE=$(curl -s "${BASE_URL}/config")
echo "Response: ${RESPONSE}"
if echo "$RESPONSE" | grep -q '"animationProfile":"MINIMAL"'; then
    pass "Animation profile persisted as MINIMAL"
else
    fail "Animation profile not persisted correctly"
fi
echo ""

# Test 7: Trigger STARTUP_SLOT demo animation
info "Test 7: POST /animation - Trigger STARTUP_SLOT demo"
RESPONSE=$(curl -s -X POST "${BASE_URL}/animation" \
    -H "Content-Type: application/json" \
    -d '{"mode": "STARTUP_SLOT"}')
echo "Response: ${RESPONSE}"
if echo "$RESPONSE" | grep -q '"ok"'; then
    pass "Demo animation triggered"
else
    fail "Failed to trigger demo animation"
fi
echo ""

# Test 8: Verify STARTUP_SLOT did NOT persist (should still be MINIMAL)
info "Test 8: GET /config - Verify STARTUP_SLOT not persisted"
RESPONSE=$(curl -s "${BASE_URL}/config")
echo "Response: ${RESPONSE}"
if echo "$RESPONSE" | grep -q '"animationProfile":"MINIMAL"'; then
    pass "STARTUP_SLOT correctly not persisted (still MINIMAL)"
else
    fail "STARTUP_SLOT incorrectly persisted to config"
fi
echo ""

# Test 9: Invalid mode
info "Test 9: POST /animation - Invalid mode (should fail)"
RESPONSE=$(curl -s -X POST "${BASE_URL}/animation" \
    -H "Content-Type: application/json" \
    -d '{"mode": "INVALID"}')
echo "Response: ${RESPONSE}"
if echo "$RESPONSE" | grep -q '"error"'; then
    pass "Correctly rejected invalid mode"
else
    fail "Should have rejected invalid mode"
fi
echo ""

# Test 10: Missing mode field
info "Test 10: POST /animation - Missing mode (should fail)"
RESPONSE=$(curl -s -X POST "${BASE_URL}/animation" \
    -H "Content-Type: application/json" \
    -d '{}')
echo "Response: ${RESPONSE}"
if echo "$RESPONSE" | grep -q '"error"'; then
    pass "Correctly rejected missing mode"
else
    fail "Should have rejected missing mode"
fi
echo ""

# Test 11: Malformed JSON
info "Test 11: POST /animation - Malformed JSON (should fail)"
RESPONSE=$(curl -s -X POST "${BASE_URL}/animation" \
    -H "Content-Type: application/json" \
    -d 'not json')
echo "Response: ${RESPONSE}"
if echo "$RESPONSE" | grep -q '"error"'; then
    pass "Correctly rejected malformed JSON"
else
    fail "Should have rejected malformed JSON"
fi
echo ""

# Test 12: CORS preflight
info "Test 12: OPTIONS /animation - CORS preflight"
RESPONSE=$(curl -s -X OPTIONS "${BASE_URL}/animation" -I 2>&1)
echo "Response headers:"
echo "$RESPONSE" | head -10
if echo "$RESPONSE" | grep -qi "Access-Control-Allow"; then
    pass "CORS headers present"
else
    fail "CORS headers missing"
fi
echo ""

# Test 13: Restore default (FULL)
info "Test 13: POST /animation - Restore to FULL"
RESPONSE=$(curl -s -X POST "${BASE_URL}/animation" \
    -H "Content-Type: application/json" \
    -d '{"mode": "FULL"}')
if echo "$RESPONSE" | grep -q '"ok"'; then
    pass "Animation restored to FULL"
else
    fail "Failed to restore animation"
fi
echo ""

echo "=== All Animation Tests Complete ==="
