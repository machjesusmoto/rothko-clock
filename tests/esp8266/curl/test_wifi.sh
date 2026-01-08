#!/bin/bash
# Test script for /wifi, /wifi/status, /wifi/scan endpoints
# Usage: ./test_wifi.sh [host]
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

echo "=== WiFi Endpoint Tests ==="
echo "Target: ${BASE_URL}"
echo ""

# Test 1: GET /wifi/status
info "Test 1: GET /wifi/status - Check WiFi status"
RESPONSE=$(curl -s "${BASE_URL}/wifi/status")
echo "Response: ${RESPONSE}"
if echo "$RESPONSE" | grep -q '"connected"'; then
    pass "WiFi status endpoint returns connected field"
else
    fail "WiFi status missing connected field"
fi
echo ""

# Test 2: Check AP info in status
info "Test 2: GET /wifi/status - Check AP info"
if echo "$RESPONSE" | grep -q '"ap"'; then
    pass "WiFi status contains AP info"
else
    fail "WiFi status missing AP info"
fi
echo ""

# Test 3: GET /wifi/scan
info "Test 3: GET /wifi/scan - Scan for networks"
RESPONSE=$(curl -s "${BASE_URL}/wifi/scan")
echo "Response: ${RESPONSE}"
if echo "$RESPONSE" | grep -q '"networks"'; then
    pass "WiFi scan returns networks array"
else
    fail "WiFi scan missing networks array"
fi
echo ""

# Test 4: Check scan count
info "Test 4: GET /wifi/scan - Check count field"
if echo "$RESPONSE" | grep -q '"count"'; then
    pass "WiFi scan includes count field"
else
    fail "WiFi scan missing count field"
fi
echo ""

# Test 5: POST /wifi - Missing SSID (should fail)
info "Test 5: POST /wifi - Missing SSID (should fail)"
RESPONSE=$(curl -s -X POST "${BASE_URL}/wifi" \
    -H "Content-Type: application/json" \
    -d '{"password": "testpass123"}')
echo "Response: ${RESPONSE}"
if echo "$RESPONSE" | grep -q '"error"'; then
    pass "Correctly rejected missing SSID"
else
    fail "Should have rejected missing SSID"
fi
echo ""

# Test 6: POST /wifi - Empty SSID (should fail)
info "Test 6: POST /wifi - Empty SSID (should fail)"
RESPONSE=$(curl -s -X POST "${BASE_URL}/wifi" \
    -H "Content-Type: application/json" \
    -d '{"ssid": "", "password": "testpass123"}')
echo "Response: ${RESPONSE}"
if echo "$RESPONSE" | grep -q '"error"'; then
    pass "Correctly rejected empty SSID"
else
    fail "Should have rejected empty SSID"
fi
echo ""

# Test 7: POST /wifi - Password too short (should fail)
info "Test 7: POST /wifi - Password too short (should fail)"
RESPONSE=$(curl -s -X POST "${BASE_URL}/wifi" \
    -H "Content-Type: application/json" \
    -d '{"ssid": "TestNetwork", "password": "short"}')
echo "Response: ${RESPONSE}"
if echo "$RESPONSE" | grep -q '"error"'; then
    pass "Correctly rejected short password"
else
    fail "Should have rejected password under 8 chars"
fi
echo ""

# Test 8: POST /wifi - Malformed JSON (should fail)
info "Test 8: POST /wifi - Malformed JSON (should fail)"
RESPONSE=$(curl -s -X POST "${BASE_URL}/wifi" \
    -H "Content-Type: application/json" \
    -d 'not json')
echo "Response: ${RESPONSE}"
if echo "$RESPONSE" | grep -q '"error"'; then
    pass "Correctly rejected malformed JSON"
else
    fail "Should have rejected malformed JSON"
fi
echo ""

# Test 9: POST /wifi - Valid credentials (SSID only, open network)
info "Test 9: POST /wifi - Valid SSID only (open network)"
RESPONSE=$(curl -s -X POST "${BASE_URL}/wifi" \
    -H "Content-Type: application/json" \
    -d '{"ssid": "OpenNetwork", "password": ""}')
echo "Response: ${RESPONSE}"
if echo "$RESPONSE" | grep -q '"ok"'; then
    pass "Accepted SSID with empty password (open network)"
else
    fail "Should accept open network configuration"
fi
echo ""

# Test 10: Verify config was updated
info "Test 10: GET /config - Verify WiFi config updated"
RESPONSE=$(curl -s "${BASE_URL}/config")
echo "Response: ${RESPONSE}"
if echo "$RESPONSE" | grep -q '"ssid":"OpenNetwork"'; then
    pass "WiFi SSID saved correctly"
else
    fail "WiFi SSID not saved"
fi
echo ""

# Test 11: POST /wifi - Valid credentials with password
info "Test 11: POST /wifi - Valid SSID with password"
RESPONSE=$(curl -s -X POST "${BASE_URL}/wifi" \
    -H "Content-Type: application/json" \
    -d '{"ssid": "TestNetwork", "password": "testpassword123"}')
echo "Response: ${RESPONSE}"
if echo "$RESPONSE" | grep -q '"ok"'; then
    pass "Accepted valid SSID and password"
else
    fail "Should accept valid credentials"
fi
echo ""

# Test 12: Verify password not exposed in config
info "Test 12: GET /config - Verify password not exposed"
RESPONSE=$(curl -s "${BASE_URL}/config")
echo "Response: ${RESPONSE}"
if echo "$RESPONSE" | grep -q '"configured":true'; then
    if ! echo "$RESPONSE" | grep -q '"password"'; then
        pass "Password not exposed in config response"
    else
        fail "Password should not be exposed in config"
    fi
else
    fail "Config should show configured=true"
fi
echo ""

# Test 13: GET /setup - Check setup page loads
info "Test 13: GET /setup - Check setup page loads"
RESPONSE=$(curl -s -o /dev/null -w "%{http_code}" "${BASE_URL}/setup")
echo "HTTP Status: ${RESPONSE}"
if [ "$RESPONSE" = "200" ]; then
    pass "Setup page loads successfully"
else
    fail "Setup page should return 200"
fi
echo ""

# Test 14: Captive portal redirect
info "Test 14: GET /generate_204 - Captive portal redirect"
RESPONSE=$(curl -s -o /dev/null -w "%{http_code}" -L "${BASE_URL}/generate_204")
echo "HTTP Status: ${RESPONSE}"
if [ "$RESPONSE" = "200" ]; then
    pass "Captive portal redirects to setup"
else
    echo -e "${YELLOW}⚠ WARN${NC}: Captive portal redirect returned ${RESPONSE}"
fi
echo ""

# Test 15: CORS preflight on /wifi
info "Test 15: OPTIONS /wifi - CORS preflight"
RESPONSE=$(curl -s -X OPTIONS "${BASE_URL}/wifi" -I 2>&1)
echo "Response headers:"
echo "$RESPONSE" | head -10
if echo "$RESPONSE" | grep -qi "Access-Control-Allow"; then
    pass "CORS headers present"
else
    fail "CORS headers missing"
fi
echo ""

# Test 16: CORS preflight on /wifi/status
info "Test 16: OPTIONS /wifi/status - CORS preflight"
RESPONSE=$(curl -s -X OPTIONS "${BASE_URL}/wifi/status" -I 2>&1)
if echo "$RESPONSE" | grep -qi "Access-Control-Allow"; then
    pass "CORS headers present on wifi/status"
else
    fail "CORS headers missing on wifi/status"
fi
echo ""

# Test 17: CORS preflight on /wifi/scan
info "Test 17: OPTIONS /wifi/scan - CORS preflight"
RESPONSE=$(curl -s -X OPTIONS "${BASE_URL}/wifi/scan" -I 2>&1)
if echo "$RESPONSE" | grep -qi "Access-Control-Allow"; then
    pass "CORS headers present on wifi/scan"
else
    fail "CORS headers missing on wifi/scan"
fi
echo ""

echo "=== All WiFi Tests Complete ==="
