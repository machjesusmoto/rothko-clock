#!/bin/bash
# Integration test script for Rothko Clock ESP8266 + AVR communication
# Tests HTTP endpoints and verifies AVR serial protocol responses

set -e

# Configuration
CLOCK_IP="${CLOCK_IP:-192.168.1.100}"
TIMEOUT=5
VERBOSE=${VERBOSE:-0}
PASS_COUNT=0
FAIL_COUNT=0

# Colors
RED='\033[0;31m'
GREEN='\033[0;32m'
YELLOW='\033[1;33m'
NC='\033[0m' # No Color

log() {
    echo -e "$1"
}

log_pass() {
    ((PASS_COUNT++))
    log "${GREEN}✓ PASS${NC}: $1"
}

log_fail() {
    ((FAIL_COUNT++))
    log "${RED}✗ FAIL${NC}: $1"
}

log_info() {
    [[ $VERBOSE -eq 1 ]] && log "${YELLOW}INFO${NC}: $1"
}

# HTTP request helper
http_get() {
    local endpoint="$1"
    curl -s --max-time $TIMEOUT "http://${CLOCK_IP}${endpoint}"
}

http_post() {
    local endpoint="$1"
    local data="$2"
    curl -s --max-time $TIMEOUT -X POST \
        -H "Content-Type: application/json" \
        -d "$data" \
        "http://${CLOCK_IP}${endpoint}"
}

# Test functions
test_connectivity() {
    log "\n=== Connectivity Tests ==="

    # Test basic HTTP connectivity
    local response
    response=$(http_get "/status" 2>/dev/null) || true

    if [[ "$response" == STATUS* ]]; then
        log_pass "Basic connectivity to $CLOCK_IP"
    else
        log_fail "Cannot connect to clock at $CLOCK_IP"
        log "Make sure CLOCK_IP is set correctly: export CLOCK_IP=your.clock.ip"
        exit 1
    fi
}

test_status_endpoint() {
    log "\n=== Status Endpoint Tests ==="

    local response
    response=$(http_get "/status")

    # Check response format
    if [[ "$response" == STATUS* ]]; then
        log_pass "GET /status returns valid format"
        log_info "Response: $response"
    else
        log_fail "GET /status invalid format: $response"
    fi

    # Verify all expected fields
    local fields=("TIME" "MODE" "BR" "NIGHT" "NSTART" "NEND" "NDIM" "PROFILE")
    for field in "${fields[@]}"; do
        if [[ "$response" == *"$field="* ]]; then
            log_pass "Status contains $field"
        else
            log_fail "Status missing $field"
        fi
    done
}

test_time_endpoint() {
    log "\n=== Time Endpoint Tests ==="

    local response
    response=$(http_get "/time")

    # Check JSON response
    if echo "$response" | grep -q '"hour"'; then
        log_pass "GET /time returns JSON with hour"
    else
        log_fail "GET /time missing hour field"
    fi

    if echo "$response" | grep -q '"minute"'; then
        log_pass "GET /time returns JSON with minute"
    else
        log_fail "GET /time missing minute field"
    fi
}

test_brightness_endpoint() {
    log "\n=== Brightness Endpoint Tests ==="

    # Get current brightness
    local status
    status=$(http_get "/status")
    local original_br
    original_br=$(echo "$status" | grep -oP 'BR=\K[0-9]+')
    log_info "Original brightness: $original_br"

    # Set new brightness
    local response
    response=$(http_post "/brightness" '{"value": 128}')

    if echo "$response" | grep -q '"status":"OK"'; then
        log_pass "POST /brightness accepts valid value"
    else
        log_fail "POST /brightness rejected valid value: $response"
    fi

    # Verify change
    sleep 1
    status=$(http_get "/status")
    local new_br
    new_br=$(echo "$status" | grep -oP 'BR=\K[0-9]+')

    if [[ "$new_br" == "128" ]]; then
        log_pass "Brightness changed to 128"
    else
        log_fail "Brightness not changed: expected 128, got $new_br"
    fi

    # Test invalid value (out of range)
    response=$(http_post "/brightness" '{"value": 300}')
    if echo "$response" | grep -qi "error\|invalid\|bad"; then
        log_pass "POST /brightness rejects out-of-range value"
    else
        log_info "POST /brightness accepted 300 (may be clamped): $response"
    fi

    # Restore original brightness
    http_post "/brightness" "{\"value\": $original_br}" >/dev/null 2>&1
}

test_nightmode_endpoint() {
    log "\n=== Night Mode Endpoint Tests ==="

    local response
    response=$(http_post "/nightmode" '{"startHour": 22, "endHour": 6, "dim": 128}')

    if echo "$response" | grep -q '"status":"OK"'; then
        log_pass "POST /nightmode accepts valid config"
    else
        log_fail "POST /nightmode rejected valid config: $response"
    fi

    # Verify change in status
    sleep 1
    local status
    status=$(http_get "/status")

    if [[ "$status" == *"NSTART=22"* ]]; then
        log_pass "Night mode start hour set correctly"
    else
        log_fail "Night mode start hour not set"
    fi

    if [[ "$status" == *"NEND=6"* ]]; then
        log_pass "Night mode end hour set correctly"
    else
        log_fail "Night mode end hour not set"
    fi
}

test_animation_endpoint() {
    log "\n=== Animation Endpoint Tests ==="

    # Test FULL mode
    local response
    response=$(http_post "/animation" '{"mode": "FULL"}')

    if echo "$response" | grep -q '"status":"OK"'; then
        log_pass "POST /animation accepts FULL mode"
    else
        log_fail "POST /animation rejected FULL mode: $response"
    fi

    # Test MINIMAL mode
    response=$(http_post "/animation" '{"mode": "MINIMAL"}')

    if echo "$response" | grep -q '"status":"OK"'; then
        log_pass "POST /animation accepts MINIMAL mode"
    else
        log_fail "POST /animation rejected MINIMAL mode: $response"
    fi

    # Test invalid mode
    response=$(http_post "/animation" '{"mode": "INVALID"}')

    if echo "$response" | grep -qi "error\|invalid\|unknown"; then
        log_pass "POST /animation rejects invalid mode"
    else
        log_fail "POST /animation accepted invalid mode: $response"
    fi
}

test_health_endpoint() {
    log "\n=== Health Endpoint Tests ==="

    local response
    response=$(http_get "/health")

    # Check for heap info
    if echo "$response" | grep -q '"heap"'; then
        log_pass "GET /health returns heap info"

        local free_heap
        free_heap=$(echo "$response" | grep -oP '"free":\s*\K[0-9]+')
        if [[ -n "$free_heap" ]]; then
            log_info "Free heap: $free_heap bytes"

            if [[ "$free_heap" -gt 15000 ]]; then
                log_pass "Free heap > 15KB threshold ($free_heap bytes)"
            else
                log_fail "Free heap below 15KB threshold ($free_heap bytes)"
            fi
        fi
    else
        log_fail "GET /health missing heap info"
    fi

    # Check for WiFi info
    if echo "$response" | grep -q '"wifi"'; then
        log_pass "GET /health returns WiFi info"
    else
        log_fail "GET /health missing WiFi info"
    fi

    # Check for firmware info
    if echo "$response" | grep -q '"firmware"'; then
        log_pass "GET /health returns firmware info"
    else
        log_fail "GET /health missing firmware info"
    fi
}

test_wifi_status() {
    log "\n=== WiFi Status Tests ==="

    local response
    response=$(http_get "/wifi/status")

    if echo "$response" | grep -q '"connected"'; then
        log_pass "GET /wifi/status returns connection state"
    else
        log_fail "GET /wifi/status missing connection state"
    fi

    if echo "$response" | grep -q '"ssid"'; then
        log_pass "GET /wifi/status returns SSID"
    else
        log_fail "GET /wifi/status missing SSID"
    fi
}

test_config_endpoint() {
    log "\n=== Config Endpoint Tests ==="

    local response
    response=$(http_get "/config")

    if echo "$response" | grep -q '"brightness"'; then
        log_pass "GET /config returns brightness"
    else
        log_fail "GET /config missing brightness"
    fi

    if echo "$response" | grep -q '"nightMode"'; then
        log_pass "GET /config returns nightMode"
    else
        log_fail "GET /config missing nightMode"
    fi
}

test_sync_endpoint() {
    log "\n=== NTP Sync Tests ==="

    local response
    response=$(http_get "/sync")

    # Note: This test may fail if WiFi is in AP-only mode
    if echo "$response" | grep -q '"synced":true'; then
        log_pass "GET /sync successfully synchronized time"
    elif echo "$response" | grep -qi "not connected\|wifi"; then
        log_info "GET /sync failed (expected if AP-only mode): $response"
        log_pass "GET /sync properly reports WiFi requirement"
    else
        log_fail "GET /sync unexpected response: $response"
    fi
}

test_update_status() {
    log "\n=== OTA Update Status Tests ==="

    local response
    response=$(http_get "/update/status")

    if echo "$response" | grep -q '"version"'; then
        log_pass "GET /update/status returns version"
        local version
        version=$(echo "$response" | grep -oP '"version":\s*"\K[^"]+')
        log_info "Firmware version: $version"
    else
        log_fail "GET /update/status missing version"
    fi

    if echo "$response" | grep -q '"freeSpace"'; then
        log_pass "GET /update/status returns free space"
    else
        log_fail "GET /update/status missing free space"
    fi
}

# Summary
print_summary() {
    log "\n========================================"
    log "Test Summary"
    log "========================================"
    log "Passed: ${GREEN}$PASS_COUNT${NC}"
    log "Failed: ${RED}$FAIL_COUNT${NC}"
    log "Total:  $((PASS_COUNT + FAIL_COUNT))"
    log "========================================"

    if [[ $FAIL_COUNT -eq 0 ]]; then
        log "${GREEN}All tests passed!${NC}"
        return 0
    else
        log "${RED}Some tests failed${NC}"
        return 1
    fi
}

# Main
main() {
    log "========================================"
    log "Rothko Clock Integration Tests"
    log "========================================"
    log "Target: $CLOCK_IP"
    log "Timeout: ${TIMEOUT}s"
    log ""

    test_connectivity
    test_status_endpoint
    test_time_endpoint
    test_brightness_endpoint
    test_nightmode_endpoint
    test_animation_endpoint
    test_health_endpoint
    test_wifi_status
    test_config_endpoint
    test_sync_endpoint
    test_update_status

    print_summary
}

# Parse arguments
while [[ $# -gt 0 ]]; do
    case $1 in
        -v|--verbose)
            VERBOSE=1
            shift
            ;;
        -h|--help)
            echo "Usage: $0 [-v|--verbose] [-h|--help]"
            echo ""
            echo "Environment variables:"
            echo "  CLOCK_IP    IP address of the clock (default: 192.168.1.100)"
            echo "  VERBOSE     Set to 1 for verbose output"
            exit 0
            ;;
        *)
            CLOCK_IP="$1"
            shift
            ;;
    esac
done

main
