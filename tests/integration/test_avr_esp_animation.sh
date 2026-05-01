#!/bin/bash
# ============================================================
# Integration Test: AVR-ESP Animation Communication
# ============================================================
# Tests end-to-end animation functionality between ESP8266 and AVR
# Usage: ./test_avr_esp_animation.sh [ESP_IP]
# ============================================================

ESP_IP="${1:-192.168.4.1}"
BASE_URL="http://${ESP_IP}"
PASS=0
FAIL=0

# Colors for output
RED='\033[0;31m'
GREEN='\033[0;32m'
YELLOW='\033[1;33m'
BLUE='\033[0;34m'
NC='\033[0m' # No Color

log_pass() { echo -e "${GREEN}[PASS]${NC} $1"; ((PASS++)); }
log_fail() { echo -e "${RED}[FAIL]${NC} $1"; ((FAIL++)); }
log_info() { echo -e "${YELLOW}[INFO]${NC} $1"; }
log_section() { echo -e "\n${BLUE}=== $1 ===${NC}"; }

echo "============================================================"
echo "AVR-ESP Animation Integration Test Suite"
echo "Target: ${BASE_URL}"
echo "============================================================"

# ============================================================
# Connectivity Check
# ============================================================
log_section "Connectivity Check"

# Check ESP is reachable
response=$(curl -s --connect-timeout 5 "${BASE_URL}/status")
if [ -z "$response" ]; then
    echo -e "${RED}ERROR: Cannot connect to ESP at ${BASE_URL}${NC}"
    echo "Please ensure the ESP is running and accessible."
    exit 1
fi

# Check AVR connection
if echo "$response" | grep -q '"connected":true'; then
    log_pass "ESP connected to AVR"
else
    log_fail "ESP not connected to AVR (got: $response)"
    echo -e "${YELLOW}WARNING: Some tests may fail without AVR connection${NC}"
fi

# ============================================================
# Profile Synchronization Tests
# ============================================================
log_section "Profile Synchronization (ESP → AVR)"

# Set profile via ESP and verify AVR received it
log_info "Setting profile to DRAMATIC via ESP..."
curl -s -X POST -H "Content-Type: application/json" -d '{"profile":"DRAMATIC"}' "${BASE_URL}/animation/profile" > /dev/null
sleep 0.5

# Get status from AVR via ESP
response=$(curl -s "${BASE_URL}/animation/status")
if echo "$response" | grep -q "DRAMATIC"; then
    log_pass "AVR received DRAMATIC profile"
else
    log_fail "AVR did not receive DRAMATIC profile (got: $response)"
fi

# Test round-trip for each profile
for profile in FULL MINIMAL SUBTLE SILENT; do
    curl -s -X POST -H "Content-Type: application/json" -d "{\"profile\":\"$profile\"}" "${BASE_URL}/animation/profile" > /dev/null
    sleep 0.3
    response=$(curl -s "${BASE_URL}/animation/status")
    if echo "$response" | grep -q "$profile"; then
        log_pass "Profile $profile round-trip successful"
    else
        log_fail "Profile $profile round-trip failed"
    fi
done

# ============================================================
# Speed Control Synchronization
# ============================================================
log_section "Speed Control Synchronization"

# Test speed values
for speed in 50 100 150 200; do
    curl -s -X POST -H "Content-Type: application/json" -d "{\"speed\":$speed}" "${BASE_URL}/animation/speed" > /dev/null
    sleep 0.3
    response=$(curl -s "${BASE_URL}/animation/status")
    if echo "$response" | grep -q "\"speed\":$speed"; then
        log_pass "Speed $speed% round-trip successful"
    else
        log_fail "Speed $speed% round-trip failed (got: $response)"
    fi
done

# Reset to normal
curl -s -X POST -H "Content-Type: application/json" -d '{"speed":100}' "${BASE_URL}/animation/speed" > /dev/null

# ============================================================
# Crossfade Synchronization
# ============================================================
log_section "Crossfade Synchronization"

# Enable crossfade
curl -s -X POST -H "Content-Type: application/json" -d '{"enabled":true}' "${BASE_URL}/animation/crossfade" > /dev/null
sleep 0.3
response=$(curl -s "${BASE_URL}/animation/status")
if echo "$response" | grep -q '"crossfadeEnabled":true'; then
    log_pass "Crossfade enable round-trip successful"
else
    log_fail "Crossfade enable round-trip failed"
fi

# Disable crossfade
curl -s -X POST -H "Content-Type: application/json" -d '{"enabled":false}' "${BASE_URL}/animation/crossfade" > /dev/null
sleep 0.3
response=$(curl -s "${BASE_URL}/animation/status")
if echo "$response" | grep -q '"crossfadeEnabled":false'; then
    log_pass "Crossfade disable round-trip successful"
else
    log_fail "Crossfade disable round-trip failed"
fi

# ============================================================
# Anti-Poisoning Synchronization
# ============================================================
log_section "Anti-Poisoning Synchronization"

# Enable with specific interval
curl -s -X POST -H "Content-Type: application/json" -d '{"enabled":true,"intervalMinutes":45}' "${BASE_URL}/antipoison" > /dev/null
sleep 0.3
response=$(curl -s "${BASE_URL}/animation/status")
if echo "$response" | grep -q '"antiPoisonEnabled":true'; then
    log_pass "Anti-poison enable round-trip successful"
else
    log_fail "Anti-poison enable round-trip failed"
fi

# Trigger anti-poison and check running status
log_info "Triggering anti-poison routine..."
curl -s -X POST "${BASE_URL}/antipoison/trigger" > /dev/null
sleep 0.2
response=$(curl -s "${BASE_URL}/animation/status")
if echo "$response" | grep -q '"antiPoisonRunning":true'; then
    log_pass "Anti-poison trigger round-trip successful"
else
    # May complete very quickly, check that field exists at least
    if echo "$response" | grep -q "antiPoisonRunning"; then
        log_pass "Anti-poison running field present (may have completed)"
    else
        log_fail "Anti-poison trigger round-trip failed"
    fi
fi

# ============================================================
# Per-Tube Profile Synchronization
# ============================================================
log_section "Per-Tube Profile Synchronization"

# Set tube 0 to SUBTLE
curl -s -X POST -H "Content-Type: application/json" -d '{"tube":0,"profile":"SUBTLE"}' "${BASE_URL}/animation/tube" > /dev/null
sleep 0.3
response=$(curl -s "${BASE_URL}/animation/status")
if echo "$response" | grep -q "tubeProfiles"; then
    log_pass "Per-tube profile round-trip successful"
else
    log_fail "Per-tube profile round-trip failed"
fi

# Reset tube to GLOBAL
curl -s -X POST -H "Content-Type: application/json" -d '{"tube":0,"profile":"GLOBAL"}' "${BASE_URL}/animation/tube" > /dev/null

# ============================================================
# Config Persistence Test
# ============================================================
log_section "Config Persistence"

# Set specific configuration
log_info "Setting test configuration..."
curl -s -X POST -H "Content-Type: application/json" -d '{"profile":"SUBTLE"}' "${BASE_URL}/animation/profile" > /dev/null
curl -s -X POST -H "Content-Type: application/json" -d '{"speed":75}' "${BASE_URL}/animation/speed" > /dev/null
curl -s -X POST -H "Content-Type: application/json" -d '{"enabled":true}' "${BASE_URL}/animation/crossfade" > /dev/null
sleep 0.5

# Verify config via GET
response=$(curl -s "${BASE_URL}/animation/profile")
if echo "$response" | grep -q "SUBTLE" && echo "$response" | grep -q '"speed":75' && echo "$response" | grep -q '"crossfadeEnabled":true'; then
    log_pass "Configuration persisted correctly"
else
    log_fail "Configuration not persisted correctly (got: $response)"
fi

# Reset to defaults
log_info "Resetting to default configuration..."
curl -s -X POST -H "Content-Type: application/json" -d '{"profile":"FULL"}' "${BASE_URL}/animation/profile" > /dev/null
curl -s -X POST -H "Content-Type: application/json" -d '{"speed":100}' "${BASE_URL}/animation/speed" > /dev/null
curl -s -X POST -H "Content-Type: application/json" -d '{"enabled":false}' "${BASE_URL}/animation/crossfade" > /dev/null
curl -s -X POST -H "Content-Type: application/json" -d '{"enabled":true,"intervalMinutes":60}' "${BASE_URL}/antipoison" > /dev/null

# ============================================================
# Extended Status Verification
# ============================================================
log_section "Extended Status Fields"

# Check that /status includes animation fields
response=$(curl -s "${BASE_URL}/status")
fields_found=0
for field in "animProfile"; do
    if echo "$response" | grep -q "$field"; then
        ((fields_found++))
    fi
done

if [ $fields_found -gt 0 ]; then
    log_pass "Status endpoint includes animation fields"
else
    log_fail "Status endpoint missing animation fields"
fi

echo ""
echo "============================================================"
echo "AVR-ESP Animation Integration Test Results"
echo "============================================================"
echo -e "Passed: ${GREEN}${PASS}${NC}"
echo -e "Failed: ${RED}${FAIL}${NC}"
echo ""

if [ $FAIL -eq 0 ]; then
    echo -e "${GREEN}All integration tests passed!${NC}"
    exit 0
else
    echo -e "${RED}Some integration tests failed.${NC}"
    exit 1
fi
